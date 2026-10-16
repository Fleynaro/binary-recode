// Module purpose: This module defines the portable contract for a type-independent Low P-code DFG/CFG service. It
// owns value-only graph records, demand-driven resolution results, call-link updates, path context and evidence
// vocabulary so future runtime and analysis consumers can query the service without importing its implementation.
export module recode.core.contracts.global_dfg;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;

export namespace recode::core::contracts {

/// Uses a compact graph-local integer identity; the owning FunctionKey and graph version scope every value.
using GlobalDfgId = std::uint64_t;

/// Names a call boundary stably within one function graph revision family.
using GlobalDfgCallSiteId = std::string;

/// Selects how bits outside a narrower register write are defined in its containing machine register.
enum class GlobalDfgRegisterWriteMode : std::uint8_t {
    /// Preserve every unwritten bit from the prior full-width register value.
    preserve_unwritten_bits,
    /// Preserve lower bits and set every bit above the write to zero, as with x86 EAX-to-RAX writes.
    zero_extend_high_bits,
};

/// Defines a processor-grounded rule for composing a narrow register write into a wider read.
struct GlobalDfgRegisterWriteRule final {
    /// Exact storage slice emitted by the Low P-code write operation.
    StorageLocation written_storage;
    /// Full storage slice whose later reads must observe this write.
    StorageLocation full_storage;
    /// Architectural rule applied to bits outside the written slice.
    GlobalDfgRegisterWriteMode mode{GlobalDfgRegisterWriteMode::preserve_unwritten_bits};
};

/// Supplies only machine-level facts needed to interpret a specific caller/callee boundary.
struct GlobalDfgMachineEffectProfile final {
    /// Stable profile identity supplied by the architecture adapter.
    std::string id;
    /// Number of bytes pushed when a normal call enters its callee, when known.
    std::optional<std::uint32_t> return_address_size;
    /// Stack-pointer storage used to express ABI-relative stack ranges, when known.
    std::optional<StorageLocation> stack_pointer;
    /// Storage slices proven preserved across calls conforming to this profile.
    std::vector<StorageLocation> preserved_storage;
    /// Storage slices that may be overwritten by a conforming call.
    std::vector<StorageLocation> volatile_storage;
    /// Processor-specific rules for composing writes to aliased machine-register slices.
    std::vector<GlobalDfgRegisterWriteRule> register_write_rules;
    /// True only when the input's calling convention is known to follow this profile.
    bool convention_is_established{};
};

/// Identifies the branch meaning attached to one CFG edge.
enum class GlobalDfgEdgePredicate : std::uint8_t {
    /// The edge is unconditional under the supplied machine CFG.
    unconditional,
    /// A conditional branch takes its encoded target edge.
    branch_taken,
    /// A conditional branch follows its decoded fallthrough edge.
    branch_not_taken,
    /// The edge represents one recovered switch case value.
    switch_case,
    /// The edge represents a complete switch default route.
    switch_default,
    /// The edge exists but its branch meaning cannot be established.
    unknown,
};

/// Carries a provider-recovered successor for switch tables and otherwise indirect control transfers.
struct GlobalDfgControlSuccessor final {
    /// Instruction that emits the control transfer and owns this edge occurrence.
    Address source_instruction;
    /// Local or external machine destination, absent only when target recovery remains incomplete.
    std::optional<Address> target_instruction;
    /// Meaning of this edge as supplied by a jump-table or instruction-flow recovery boundary.
    GlobalDfgEdgePredicate predicate{GlobalDfgEdgePredicate::unknown};
    /// Integer switch value represented by this case edge when applicable.
    std::optional<std::uint64_t> case_value;
    /// Bounded machine predicate enabled along this edge, or unknown when not derivable.
    std::string guard_expression{"unknown"};
};

/// Describes one portable function input containing only decoded machine facts and Low P-code.
struct GlobalDfgFunctionInput final {
    /// Stable function identity and entry address used to scope this graph.
    FunctionSnapshot function;
    /// Immutable decoded instructions whose Low P-code is the sole semantic input to the graph builder.
    std::vector<Instruction> instructions;
    /// Explicit jump-table or indirect-flow successors not represented in the core FlowInfo shape.
    std::vector<GlobalDfgControlSuccessor> explicit_successors;
    /// Caller-assigned body revision; a changed body must use a new value to make graph identity explicit.
    std::uint64_t body_revision{1U};
    /// Whether the supplied instruction list is believed to contain every local CFG successor.
    bool cfg_successors_complete{true};
    /// Optional machine-level ABI facts; absent facts never cause eager ABI input creation.
    std::optional<GlobalDfgMachineEffectProfile> effect_profile;
    /// Optional resolved ABI argument/return map; when absent, the service-level default may be applied.
    std::optional<recode::core::AbiCallingConventionProfile> calling_convention_profile;
    /// Data byte order required to project address-ordered memory fragments onto scalar value-bit ranges.
    /// Unknown is the safe default because Low P-code alone does not identify the target language's data layout.
    std::optional<bool> memory_big_endian;
};

/// Configures optional service-wide defaults while allowing an individual function input to override them.
struct GlobalDfgServiceOptions final {
    /// Default resolved ABI profile applied only to functions without a per-function profile.
    std::optional<recode::core::AbiCallingConventionProfile> default_calling_convention_profile;
};

/// Distinguishes canonical values from analysis-created SSA and effect values.
enum class GlobalDfgValueKind : std::uint8_t {
    /// Constant bit-vector materialized from a Low P-code constant varnode.
    constant,
    /// Value produced by a machine-derived Low P-code operation.
    operation_output,
    /// Incoming storage used by a real local operation before any local reaching write.
    local_entry,
    /// Edge-indexed SSA join that retains one input slot per incoming CFG edge.
    phi,
    /// Opaque post-call state result created only when a local read consumes that storage afterward.
    call_effect,
    /// Full-width register value composed from an earlier state and a narrower processor-defined write.
    register_composition,
    /// Memory content result backed by one store or a query-time address-ordered byte composition.
    memory_result,
    /// Explicit top value used when the available machine facts cannot resolve a source.
    unknown,
};

/// Classifies why two local graph records are related during a query.
enum class GlobalDfgEdgeKind : std::uint8_t {
    /// An SSA definition supplies one ordered Low P-code input operand.
    value_def_use,
    /// A PHI alternative is enabled by one exact incoming edge identity.
    phi_incoming,
    /// A value contributes to the address expression of a LOAD or STORE.
    address_dependence,
    /// A prior memory state may supply bytes consumed by a LOAD.
    memory_content,
    /// A CFG predicate controls whether the operation can execute.
    control_dependence,
    /// A caller machine-state value maps to a callee input on demand.
    call_argument_binding,
    /// A callee summary or unresolved call effect maps to caller post-call state.
    call_effect,
    /// A return resumes the continuation belonging to its own call-site context.
    return_continuation,
    /// An alias relation is possible but not proven exact.
    may_alias,
    /// An alias relation is proven exact for the represented storage range.
    must_alias,
    /// An external, indirect, or otherwise incomplete relation remains unresolved.
    unknown_external,
    /// A local LOAD or STORE connects through a shared absolute-memory vertex to matching function graphs.
    global_memory_content,
};

/// Reports the strength of a conservative local or interprocedural input-use fact.
enum class GlobalDfgProofState : std::uint8_t {
    /// Complete modeled paths prove that the incoming bits are not consumed.
    proven_no,
    /// At least one modeled path may consume the incoming bits.
    may,
    /// Every path under the documented exit policy consumes the incoming bits.
    must,
    /// Missing CFG, call, or alias facts prevent a sound yes/no classification.
    unknown,
};

/// Describes whether a guard is exact under the supplied CFG model or was widened.
enum class GlobalDfgGuardPrecision : std::uint8_t {
    /// The predicate follows a complete and explicit local CFG edge model.
    exact_under_cfg,
    /// Some alternatives were conservatively joined or simplified.
    conservative,
    /// Missing successors or predicate details prevent a useful guard claim.
    unknown,
};

/// Distinguishes ordinary calls from call-shaped control transfers.
enum class GlobalDfgCallKind : std::uint8_t {
    /// A direct CALL with a constant target expression.
    direct,
    /// A CALLIND whose target expression may resolve to several functions.
    indirect,
    /// A tail transfer that does not create a normal return continuation.
    tail,
    /// A call-shaped operation whose target or continuation semantics are unclear.
    unknown,
};

/// Names the side of an operation at which a state query is evaluated.
enum class GlobalDfgPointPosition : std::uint8_t {
    /// Machine state immediately before the selected operation executes.
    before,
    /// Machine state immediately after the selected operation executes.
    after,
};

/// Defines which executions participate in local May/Must input-use classification.
enum class GlobalDfgExitPolicy : std::uint8_t {
    /// Include all reachable return, terminal, incomplete, and divergent paths; a value is Must only when every
    /// modeled execution consumes the incoming bits before any exit or non-terminating cycle preserves them.
    all_reachable_paths_including_divergence,
};

/// Identifies one absolute address range shared by global-memory operations across function graphs.
struct GlobalDfgGlobalMemoryLocation final {
    /// Address-space name used to keep equal offsets in different spaces distinct.
    std::string memory_space;
    /// Inclusive first byte of the global-memory region.
    std::uint64_t start_address{};
    /// Number of bytes represented by this shared memory vertex.
    std::uint64_t size_bytes{};

    /// Compares canonical global-memory identities by address space and full byte range.
    /// @param left First global-memory region.
    /// @param right Second global-memory region.
    /// @return True only when both regions identify the same address-space interval.
    friend bool operator==(const GlobalDfgGlobalMemoryLocation&, const GlobalDfgGlobalMemoryLocation&) = default;
};

/// References either one function-local node or one shared absolute-memory vertex.
struct GlobalDfgNodeRef final {
    /// Function whose immutable local graph owns the node; unused for global-memory vertices.
    FunctionKey function;
    /// Body revision used when a function-local node was built; zero for global-memory vertices.
    std::uint64_t graph_version{};
    /// Function-local operation or value identity selected by is_operation; zero for global-memory vertices.
    GlobalDfgId id{};
    /// Distinguishes an operation ID from a value ID that may have the same numeric spelling; false for global nodes.
    bool is_operation{};
    /// Present only for a shared global-memory vertex; unset for function-local nodes.
    std::optional<GlobalDfgGlobalMemoryLocation> global_memory_location;

    /// Compares local nodes by owner/revision/ID and shared vertices only by their canonical memory range.
    /// @param left First owner/revision/node tuple.
    /// @param right Second owner/revision/node tuple.
    /// @return True only when both references identify the same graph node and category.
    friend bool operator==(const GlobalDfgNodeRef& left, const GlobalDfgNodeRef& right) {
        if (left.global_memory_location || right.global_memory_location)
            return left.global_memory_location && right.global_memory_location &&
                   *left.global_memory_location == *right.global_memory_location;
        return left.function == right.function && left.graph_version == right.graph_version && left.id == right.id &&
               left.is_operation == right.is_operation;
    }
};

/// Records an ordered consumer of one SSA value.
struct GlobalDfgUseRef final {
    /// Operation or analysis value that consumes this value.
    GlobalDfgId consumer{};
    /// Zero-based input position retained even when the same value occurs more than once.
    std::uint32_t input_ordinal{};
    /// True when consumer names an analysis-created value instead of a Low P-code operation.
    bool consumer_is_value{};
};

/// Explains the inputs used to construct a full-width register value after a narrow write.
struct GlobalDfgRegisterComposition final {
    /// Byte slice replaced by the current Low P-code write.
    StorageLocation written_storage;
    /// Processor rule determining what happens to bits not explicitly written.
    GlobalDfgRegisterWriteMode mode{GlobalDfgRegisterWriteMode::preserve_unwritten_bits};
};

/// Stores one portable SSA value or symbolic machine-state result.
struct GlobalDfgValue final {
    /// Stable identity within the owning function graph.
    GlobalDfgId id{};
    /// Semantic category of the value, including sparse inputs and analysis effects.
    GlobalDfgValueKind kind{GlobalDfgValueKind::unknown};
    /// Storage slice represented by this value when the value has a machine location.
    std::optional<StorageLocation> storage;
    /// Defining P-code operation, absent for constants and implicit entry references.
    std::optional<GlobalDfgId> defining_operation;
    /// Constant bits when kind is constant; widths are carried by storage.
    std::optional<std::uint64_t> constant_value;
    /// Ordered source values for PHIs, partial-register compositions, or summary relations.
    std::vector<GlobalDfgId> inputs;
    /// Exact written slice and processor rule when kind is register_composition.
    std::optional<GlobalDfgRegisterComposition> register_composition;
    /// Incoming CFG edge for each PHI input; parallel edges remain distinct.
    std::vector<GlobalDfgId> phi_incoming_edges;
    /// Call boundary responsible for a symbolic call effect, when applicable.
    std::optional<GlobalDfgCallSiteId> call_site;
    /// Reverse ordered use index for demand-driven forward traversal.
    std::vector<GlobalDfgUseRef> uses;
    /// False only for ephemeral query values that were not persisted in the local graph.
    bool persistent{true};
};

/// Stores one Low P-code operation with its stable local identity and SSA operands.
struct GlobalDfgOperation final {
    /// Stable identity within the owning function graph.
    GlobalDfgId id{};
    /// Original machine-derived operation, retained without prototype-added operands.
    PcodeOp low_pcode;
    /// Address of the machine instruction that emitted this operation.
    Address instruction_address;
    /// Position in the original instruction's Low P-code sequence.
    std::uint32_t pcode_ordinal{};
    /// Basic block that owns this operation.
    GlobalDfgId parent_block{};
    /// Ordered SSA value identities consumed by the original Low P-code inputs.
    std::vector<GlobalDfgId> inputs;
    /// SSA value defined by the original output varnode, when present.
    std::optional<GlobalDfgId> output;
    /// Memory access record associated with LOAD or STORE, when present.
    std::optional<GlobalDfgId> memory_access;
    /// Marks a P-code operation synthesized only to preserve an architectural effect.
    bool synthetic{};
};

/// Describes one basic block and its ordered machine-derived operations.
struct GlobalDfgBlock final {
    /// Stable function-local identity assigned in address order.
    GlobalDfgId id{};
    /// Instruction addresses owned by this block in execution order.
    std::vector<Address> instructions;
    /// Ordered local operations belonging to this block.
    std::vector<GlobalDfgId> operations;
    /// Exact incoming CFG edge identities, including parallel routes.
    std::vector<GlobalDfgId> predecessors;
    /// Exact outgoing CFG edge identities, including unresolved successors.
    std::vector<GlobalDfgId> successors;
    /// Marks a block that contains a back edge into itself or an earlier block.
    bool is_loop_header{};
};

/// Ties one controlled block to the exact branch edge and condition that can select it.
struct GlobalDfgControlDependency final {
    /// Block whose outgoing decision controls the dependent block.
    GlobalDfgId controller_block{};
    /// Exact edge occurrence whose destination begins this controlled region.
    GlobalDfgId controlling_edge{};
    /// Predicate associated with controlling_edge, kept separate for parallel routes.
    std::string guard_expression{"unknown"};
    /// False when missing CFG facts or divergence can hide additional control routes.
    bool complete{};
};

/// Stores one exact directed control-flow edge occurrence.
struct GlobalDfgCfgEdge final {
    /// Stable function-local identity distinct for every edge occurrence.
    GlobalDfgId id{};
    /// Source basic block identity.
    GlobalDfgId source{};
    /// Position in the source block's ordered successor list.
    std::uint32_t outgoing_ordinal{};
    /// Known destination block, or empty for an unresolved branch target.
    std::optional<GlobalDfgId> destination;
    /// Address of a known out-of-function successor when destination is empty.
    std::optional<Address> external_target;
    /// Position in the destination's incoming edge list when the destination is known.
    std::optional<std::uint32_t> incoming_ordinal;
    /// Encoded branch polarity or switch meaning for this route.
    GlobalDfgEdgePredicate predicate{GlobalDfgEdgePredicate::unknown};
    /// Optional switch value retained from a recovered case edge.
    std::optional<std::uint64_t> case_value;
    /// Bounded expression enabled along this exact edge, or unknown when it cannot be derived.
    std::string guard_expression{"unknown"};
    /// True when the destination is earlier in the stable block order.
    bool is_back_edge{};
};

/// Retains one machine-grounded memory access separately from its address and content dependencies.
struct GlobalDfgMemoryAccess final {
    /// Stable identity within the owning function graph.
    GlobalDfgId id{};
    /// LOAD or STORE operation that owns this access.
    GlobalDfgId operation{};
    /// Address space named by the Low P-code memory operation.
    std::optional<AddressSpaceId> memory_space;
    /// SSA value that computes the accessed address, if it could be materialized.
    std::optional<GlobalDfgId> address_value;
    /// SSA value written by STORE or produced by LOAD.
    std::optional<GlobalDfgId> content_value;
    /// Byte width of the accessed value.
    std::uint32_t size_bytes{};
    /// True when the access changes memory contents.
    bool is_write{};
    /// True when the original P-code source marks this operation volatile or externally observable.
    bool volatile_access{};
    /// Immediate predecessor access IDs in the compact ordered memory chain. Transitive may-reach candidates are
    /// recovered by following predecessor links, avoiding one stored edge for every earlier access.
    std::vector<GlobalDfgId> may_reach_accesses;
    /// Symbolic base storage and signed offset when simple pointer arithmetic was recognized.
    std::optional<StorageLocation> normalized_base;
    /// Normalized byte offset from normalized_base, when known.
    std::optional<std::int64_t> normalized_offset;
    /// True when an unknown call or alias set may affect this access.
    bool has_unknown_effect{};
};

/// Maps a query byte interval to an address-ordered fragment of one Low P-code STORE value.
struct GlobalDfgMemoryComponent final {
    /// SSA value written by the STORE that supplies this fragment.
    GlobalDfgNodeRef source_value;
    /// First byte position of the fragment in the requested memory result.
    std::uint32_t destination_byte_offset{};
    /// First address-ordered byte within the source STORE's value.
    std::uint32_t source_byte_offset{};
    /// Number of consecutive bytes supplied by this source value.
    std::uint32_t size_bytes{};
    /// Exact STORE operation that established this fragment when the resolver retained it.
    std::optional<GlobalDfgNodeRef> source_store;

    /// Compares one component by its source and both byte intervals.
    /// @param left First source value and byte mapping.
    /// @param right Second source value and byte mapping.
    /// @return True when the source reference and destination/source ranges all match.
    friend bool operator==(const GlobalDfgMemoryComponent&, const GlobalDfgMemoryComponent&) = default;
};

/// Describes one opaque machine-state boundary even when no callee is known.
struct GlobalDfgCallBoundary final {
    /// Stable call-site identity within this function graph family.
    GlobalDfgCallSiteId id;
    /// Low P-code call operation that establishes the boundary.
    GlobalDfgId operation{};
    /// Basic block containing the call operation.
    GlobalDfgId block{};
    /// Direct, indirect, tail, or unresolved transfer classification.
    GlobalDfgCallKind kind{GlobalDfgCallKind::unknown};
    /// Target value expression from raw P-code operand zero.
    std::optional<GlobalDfgId> target_value;
    /// Direct target address bits when the raw target is constant.
    std::optional<std::uint64_t> direct_target;
    /// Local graph point representing the state before this call.
    GlobalDfgId before_operation{};
    /// Local graph point representing the state after this call.
    GlobalDfgId after_operation{};
    /// True while one or more unmodeled target/effect alternatives remain possible.
    bool residual_unknown_target{true};
    /// Target-set revision captured when this immutable graph was assembled.
    std::uint64_t target_set_version{};
};

/// Records which original machine-entry slice reaches a real Low P-code operand use.
struct GlobalDfgLocalInputRead final {
    /// Original local-entry byte slice contributing to the operand after SSA/PHI origin tracing.
    StorageLocation storage;
    /// Operation whose operand consumes the traced entry value, even when the raw operand names derived storage.
    GlobalDfgId operation{};
    /// Ordered input position carrying this entry-origin dependency.
    std::uint32_t input_ordinal{};
};

/// Summarizes whether a function can consume incoming bits overlapping one storage slice locally.
struct GlobalDfgInputSummary final {
    /// Tracked storage interval whose original entry bits are classified.
    StorageLocation storage;
    /// Conservative local May/Must/Unknown classification.
    GlobalDfgProofState state{GlobalDfgProofState::unknown};
};

/// Stores a local path condition and its confidence without importing caller context.
struct GlobalDfgGuardResult final {
    /// Shared textual rendering of the local predicate expression.
    std::string expression{"true"};
    /// Precision classification derived from CFG and branch facts.
    GlobalDfgGuardPrecision precision{GlobalDfgGuardPrecision::unknown};
    /// False when an unresolved edge or guard budget could omit an execution path.
    bool complete{};
};

/// Bundles the immutable local graph and indexes shared by read-only analysis consumers.
struct GlobalDfgLocalGraph final {
    /// Function identity and source entry address owning every local node.
    FunctionKey function;
    /// Body revision used to invalidate nodes after a machine-body change.
    std::uint64_t graph_version{};
    /// Stable graph-format version for portable consumers.
    std::uint32_t schema_version{4U};
    /// Address-ordered immutable local blocks.
    std::vector<GlobalDfgBlock> blocks;
    /// Individually identified CFG edge occurrences.
    std::vector<GlobalDfgCfgEdge> cfg_edges;
    /// Low P-code operations in deterministic instruction and ordinal order.
    std::vector<GlobalDfgOperation> operations;
    /// Constants, sparse local entries, SSA definitions, PHIs, and call effects.
    std::vector<GlobalDfgValue> values;
    /// LOAD and STORE facts plus conservative memory-order relations.
    std::vector<GlobalDfgMemoryAccess> memory_accesses;
    /// Call boundary rows retained regardless of target availability.
    std::vector<GlobalDfgCallBoundary> call_boundaries;
    /// Actual machine-backed entry reads by storage slice.
    std::vector<GlobalDfgLocalInputRead> local_input_reads;
    /// Per-storage local May/Must/Unknown summaries.
    std::vector<GlobalDfgInputSummary> input_summaries;
    /// Optional machine-level call policy captured with this local graph revision.
    std::optional<GlobalDfgMachineEffectProfile> effect_profile;
    /// Effective resolved ABI argument/return map for this function revision, if configured.
    std::optional<recode::core::AbiCallingConventionProfile> calling_convention_profile;
    /// Data byte order captured from the provider; absent layout keeps partial byte-to-bit projections unresolved.
    std::optional<bool> memory_big_endian;
    /// Local path condition for each operation, kept separate from caller contexts.
    std::unordered_map<GlobalDfgId, GlobalDfgGuardResult> operation_guards;
    /// Stable operation-to-block index.
    std::unordered_map<GlobalDfgId, GlobalDfgId> operation_blocks;
    /// Graph-vector positions keyed by stable operation IDs for bounded indexed service queries.
    std::unordered_map<GlobalDfgId, std::size_t> operation_index;
    /// Per-block operation ordinals keyed by stable operation IDs for constant-time program-point lookup.
    std::unordered_map<GlobalDfgId, std::size_t> operation_ordinals;
    /// Graph-vector positions keyed by stable value IDs for bounded indexed service queries.
    std::unordered_map<GlobalDfgId, std::size_t> value_index;
    /// Graph-vector positions keyed by stable memory-access IDs for bounded indexed service queries.
    std::unordered_map<GlobalDfgId, std::size_t> memory_access_index;
    /// LOAD operation IDs grouped by exact output storage to locate possible pointer-producing definitions.
    std::unordered_map<std::string, std::vector<GlobalDfgId>> load_operations_by_output_storage;
    /// Immediate dominator block for each reachable block, excluding the synthetic function-entry node.
    std::unordered_map<GlobalDfgId, GlobalDfgId> immediate_dominators;
    /// Blocks in each reachable block's dominance frontier, retaining deterministic block order.
    std::unordered_map<GlobalDfgId, std::vector<GlobalDfgId>> dominance_frontiers;
    /// Immediate post-dominator block for blocks that can reach an explicit modeled exit.
    std::unordered_map<GlobalDfgId, GlobalDfgId> immediate_post_dominators;
    /// Edge-specific control dependencies keyed by the block whose execution is controlled.
    std::unordered_map<GlobalDfgId, std::vector<GlobalDfgControlDependency>> control_dependencies;
    /// False when some local block is unreachable or the CFG has an unresolved control edge.
    bool dominance_complete{};
    /// False when exits are unresolved, blocks diverge, or the CFG has a cycle under the terminating-path model.
    bool post_dominance_complete{};
    /// Stable call-site-to-boundary index.
    std::unordered_map<GlobalDfgCallSiteId, std::size_t> call_site_index;
    /// True when at least one reachable indirect or out-of-body CFG edge remains unresolved.
    bool cfg_incomplete{};
    /// True when the input body contained an operation whose control semantics are not modeled.
    bool has_unmodeled_control_flow{};
};

/// Selects a program point immediately before or after one local operation.
struct GlobalDfgProgramPoint final {
    /// Operation identity whose surrounding machine state is queried.
    GlobalDfgId operation{};
    /// Selects whether the operation's own output or effects have been applied.
    GlobalDfgPointPosition position{GlobalDfgPointPosition::before};
    /// Optional graph revision captured with the operation ID; stale references are rejected when supplied.
    std::optional<std::uint64_t> graph_version;
};

/// Selects a storage value or memory-content location for demand-driven resolution.
struct GlobalDfgLocation final {
    /// Register/stack/unique slice, or absolute `const`-space address when requesting memory contents.
    StorageLocation storage;
    /// True when the query requests contents at an address rather than the value held in the storage slice.
    bool memory_contents{};
    /// Memory address space to use for a content query; this commonly differs from the `const` pseudo-space.
    std::optional<AddressSpaceId> memory_space;
    /// Symbolic address base for an object/stack field query; when set, memory_offset is required and names bytes
    /// relative to this exact Low P-code base expression instead of treating storage.offset as an absolute address.
    std::optional<StorageLocation> memory_base;
    /// Signed byte displacement from memory_base; the query remains conservative when an address is not proven.
    std::optional<std::int64_t> memory_offset;
};

/// Limits a value, path, or call-context query and makes its approximation explicit.
struct GlobalDfgQueryPolicy final {
    /// Maximum distinct local and global states visited before an incomplete result is returned.
    std::size_t maximum_visited_states{4096U};
    /// Maximum nested call boundaries represented explicitly before summaries are used.
    std::size_t maximum_call_depth{8U};
    /// Maximum may-alias candidates retained for one memory query.
    std::size_t maximum_alias_candidates{128U};
    /// Maximum nested LOAD-produced pointer values followed when resolving a symbolic memory address.
    std::size_t maximum_pointer_dereference_depth{8U};
    /// Whether unresolved machine effects are retained as explicit alternatives.
    bool include_unknown_remainders{true};
    /// Optional root-graph revision precondition for queries that name only a function identity.
    std::optional<std::uint64_t> expected_graph_version;
    /// Optional coherent call-target snapshot precondition for interprocedural queries.
    std::optional<std::uint64_t> expected_target_snapshot_version;
    /// Execution boundary used to interpret local/effective input-use proof states.
    GlobalDfgExitPolicy exit_policy{GlobalDfgExitPolicy::all_reachable_paths_including_divergence};
};

/// Describes a local or global symbolic value without requiring graph pointer identity.
struct GlobalDfgSymbolicValue final {
    /// Semantic form of this result value.
    GlobalDfgValueKind kind{GlobalDfgValueKind::unknown};
    /// Function whose local graph produced the value, when one exists.
    std::optional<FunctionKey> function;
    /// Local graph revision owning value_id; required for every persistent graph value.
    std::optional<std::uint64_t> graph_version;
    /// Local SSA value identity when the result refers to a persistent graph value.
    std::optional<GlobalDfgId> value_id;
    /// Storage slice represented by this result when applicable.
    std::optional<StorageLocation> storage;
    /// Constant bit pattern for a constant result.
    std::optional<std::uint64_t> constant_value;
    /// Bounded explanatory detail such as an implicit entry or unresolved call effect.
    std::string detail;
    /// Address-ordered byte fragments for query-time memory compositions; scalar endianness is not inferred.
    std::vector<GlobalDfgMemoryComponent> memory_components;
    /// True when uncovered bytes in a memory composition reach this function's incoming memory state unchanged.
    bool memory_reaches_entry{};
};

/// One guarded value alternative returned by a resolver or slice query.
struct GlobalDfgResolutionAlternative final {
    /// Symbolic value that may reach the requested point.
    GlobalDfgSymbolicValue value;
    /// Human-readable interned guard expression for this alternative.
    std::string guard{"true"};
    /// Proof strength attached to the alternative.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Ordered stable graph nodes that explain how the alternative was derived.
    std::vector<GlobalDfgNodeRef> provenance;
};

/// Returns one or more reaching values and explicitly signals any unresolved remainder.
struct GlobalDfgResolutionResult final {
    /// Guarded concrete, symbolic, or unknown alternatives.
    std::vector<GlobalDfgResolutionAlternative> alternatives;
    /// True when unmodeled paths, calls, aliases, or query-budget truncation remain possible.
    bool has_unresolved_remainder{};
    /// Number of unique states examined by the bounded resolver.
    std::size_t visited_states{};
    /// Number of call-graph storage-preservation summaries served from the revision-keyed cache.
    std::size_t summary_cache_hits{};
    /// Stable reason code for an incomplete result, or empty when no budget/remainder was hit.
    std::string incomplete_reason;
    /// Revision of the root function graph in which the query point was interpreted.
    std::uint64_t graph_version{};
    /// Coherent target-link snapshot used by all nested call expansions in this result.
    std::uint64_t target_snapshot_version{};
};

/// Identifies one local node or shared global-memory vertex at which traversal begins.
struct GlobalDfgSliceOrigin final {
    /// Function owning the local operation or value where traversal starts; unused for a global-memory origin.
    FunctionKey function;
    /// Local operation or value identity selected by is_operation.
    GlobalDfgId node{};
    /// True when node is an operation; false when it is an SSA value.
    bool is_operation{};
    /// Optional graph revision captured with node; stale references are rejected when supplied.
    std::optional<std::uint64_t> graph_version;
    /// Optional global-memory vertex used to start at a shared absolute-address region directly; when set, the local
    /// function, node, operation flag, and graph version fields are ignored.
    std::optional<GlobalDfgGlobalMemoryLocation> global_memory_location;
};

/// Exposes one typed dependency discovered while traversing a bounded global slice.
/// The endpoints use semantic dependency direction even when the query walks backward.
struct GlobalDfgSliceEdge final {
    /// Value or operation that supplies the dependency.
    GlobalDfgNodeRef dependency;
    /// Value or operation whose result or execution depends on the dependency.
    GlobalDfgNodeRef dependent;
    /// Relationship category kept distinct for consumers that explain or filter a slice.
    GlobalDfgEdgeKind kind{GlobalDfgEdgeKind::unknown_external};
    /// Guard under which this particular dependency route is reachable.
    std::string guard{"true"};
    /// Confidence that the represented relationship exists under its recorded guard.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Exact outer-to-inner static call-site route that selected this edge; empty for a local-only dependency.
    std::vector<GlobalDfgCallSiteId> call_chain;
    /// Exact overlapping absolute memory range for a cross-function global-memory dependency.
    std::optional<GlobalDfgLocation> global_memory_location;
};

/// Reports graph nodes reached by a bounded global backward or forward dependency traversal.
struct GlobalDfgSliceResult final {
    /// Stable local nodes reached by the traversal.
    std::vector<GlobalDfgNodeRef> nodes;
    /// Typed semantic relationships connecting nodes included in the traversal.
    std::vector<GlobalDfgSliceEdge> edges;
    /// Guarded dependency alternatives discovered on the traversal.
    std::vector<GlobalDfgResolutionAlternative> alternatives;
    /// True when a state, call-depth, alias, or target budget stopped exploration.
    bool incomplete{};
    /// Stable incomplete-result reason, empty after a complete traversal.
    std::string incomplete_reason;
    /// Number of normalized traversal states examined.
    std::size_t visited_states{};
    /// Coherent target-link snapshot used by every cross-function edge in the slice.
    std::uint64_t target_snapshot_version{};
};

/// Selects a half-open range of bits in one fixed-width Low P-code value, numbered from its least significant bit.
struct GlobalDfgBitRange final {
    /// Inclusive index of the first selected bit, where bit zero is the value's least significant bit.
    std::uint32_t begin_bit{};
    /// Exclusive index immediately after the last selected bit.
    std::uint32_t end_bit{};

    /// Compares normalized bit intervals by both endpoints.
    /// @param left First half-open interval.
    /// @param right Second half-open interval.
    /// @return True only when both intervals select the same bits.
    friend bool operator==(const GlobalDfgBitRange&, const GlobalDfgBitRange&) = default;
};

/// Describes how selected source bits contribute to selected destination bits.
enum class GlobalDfgValueFlowSemantics : std::uint8_t {
    /// Source and destination bits are identical under the recorded range map.
    exact_identity,
    /// Source bits are selected or repositioned without changing their contents.
    extraction_or_composition,
    /// Source bits are inverted before reaching the destination.
    inversion,
    /// A source sign bit is replicated into one or more destination positions.
    sign_replication,
    /// The destination range is supplied by known literal bits or an architectural fill.
    constant_fill,
    /// Source bits can affect the result, but the output bits are computed rather than copied.
    computed_dependency,
    /// Available facts do not define a sound source-to-destination mapping.
    unresolved_dependency,
};

/// Distinguishes exact bit equality from conservative influence and unsupported range models.
enum class GlobalDfgValueFlowPrecision : std::uint8_t {
    /// The source and destination intervals are proven to contain equal bits.
    exact_mapping,
    /// The intervals soundly bound influence, but do not claim bit equality.
    conservative_support,
    /// Layout, alias, opcode, or value facts are insufficient to map the ranges soundly.
    unresolved,
};

/// Classifies why a value-flow transition exists so payload movement stays distinct from addressing and selection.
enum class GlobalDfgValueFlowRole : std::uint8_t {
    /// Bits are used as data payload or contribute to a computed data result.
    payload,
    /// Bits determine a memory or pointer address, not the addressed contents.
    address,
    /// Bits choose a shift amount, lane, or other data-selection parameter.
    selector,
    /// Bits control whether a CFG route executes.
    control,
    /// The modeled operation does not expose a narrower semantic role.
    unknown,
};

/// Selects a graph value and an optional set of its bit ranges as a value-flow query origin.
struct GlobalDfgValueFlowOrigin final {
    /// Function whose immutable graph owns the starting value.
    FunctionKey function;
    /// Persistent local SSA value identity, not a fabricated bit or operation node.
    GlobalDfgId value{};
    /// Optional graph revision captured with value; stale explicit references are rejected.
    std::optional<std::uint64_t> graph_version;
    /// Selected value-bit ranges; empty selects the complete storage width of the value.
    std::vector<GlobalDfgBitRange> ranges;
};

/// Exposes one semantic data transition while retaining the original operation and interprocedural evidence.
struct GlobalDfgValueFlowTransition final {
    /// Source SSA value, absent only for an explicit literal or external-memory frontier.
    std::optional<GlobalDfgNodeRef> source;
    /// Destination SSA value or terminal memory operation receiving the selected bits or influence.
    GlobalDfgNodeRef destination;
    /// Source value ranges in least-significant-bit coordinates; empty for literal/external sources.
    std::vector<GlobalDfgBitRange> source_ranges;
    /// Destination value ranges in least-significant-bit coordinates.
    std::vector<GlobalDfgBitRange> destination_ranges;
    /// Data transformation represented by the edge, independent of whether the mapping is exact.
    GlobalDfgValueFlowSemantics semantics{GlobalDfgValueFlowSemantics::unresolved_dependency};
    /// Precision of the range relationship, kept separate from path certainty.
    GlobalDfgValueFlowPrecision precision{GlobalDfgValueFlowPrecision::unresolved};
    /// Repeated value for a constant-fill transition; absent for all other relations.
    std::optional<bool> constant_bit_value;
    /// Whether the relation carries payload, address, selector, control, or unknown influence.
    GlobalDfgValueFlowRole role{GlobalDfgValueFlowRole::unknown};
    /// Original Low P-code opcode responsible for the transformation, when a local operation exists.
    PcodeOpcode operation{PcodeOpcode::unknown};
    /// Input ordinal whose selected bits produced this transition, when applicable.
    std::optional<std::uint32_t> input_ordinal;
    /// Guard under which this route is possible.
    std::string guard{"true"};
    /// Confidence that the represented route exists under its guard.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Static call-site route retained when the transition crosses function boundaries.
    std::vector<GlobalDfgCallSiteId> call_chain;
    /// Canonical Low P-code and effect nodes explaining any hidden intermediate steps.
    std::vector<GlobalDfgNodeRef> witnesses;
    /// Stable explanatory label for non-identity transformations or explicit frontiers.
    std::string detail;
};

/// Bounds a transparent range-aware traversal and selects optional non-payload dependencies.
struct GlobalDfgValueFlowPolicy final {
    /// Shared state, call-depth, alias, and graph-revision limits used by the underlying global slice.
    GlobalDfgQueryPolicy query;
    /// Include address-value transitions in addition to payload flow when true.
    bool include_address_dependencies{};
    /// Include variable shift/lane selectors in addition to payload flow when true.
    bool include_selector_dependencies{};
    /// Include branch predicates in addition to payload flow when true.
    bool include_control_dependencies{};
};

/// Returns semantic range transitions reached by one bounded forward or backward value-flow query.
struct GlobalDfgValueFlowResult final {
    /// Canonical data nodes reached; intermediate operation nodes are retained only in transition witnesses.
    std::vector<GlobalDfgNodeRef> nodes;
    /// Semantic transitions connecting the selected source and destination bit ranges.
    std::vector<GlobalDfgValueFlowTransition> transitions;
    /// True when a cycle, state/call budget, alias, memory frontier, or unsupported model limits exploration.
    bool incomplete{};
    /// Stable reason describing the first incomplete frontier, empty for a complete traversal.
    std::string incomplete_reason;
    /// Number of distinct node/range/guard/call-context states examined.
    std::size_t visited_states{};
    /// Coherent target-link snapshot used by all cross-function transitions.
    std::uint64_t target_snapshot_version{};
};

/// Selects how many reverse caller edges and unknown target cases contextual queries follow.
struct GlobalDfgContextSearchPolicy final {
    /// Shared traversal limits used by each caller and callee resolution step.
    GlobalDfgQueryPolicy query;
    /// Maximum number of caller edges included in one contextual result.
    std::size_t maximum_contexts{256U};
    /// Optional direct call edge that must be the first hop from the observed function toward its callers.
    /// Ancestors of that selected invocation may still be explored, but sibling callers are excluded at the root.
    std::optional<GlobalDfgCallSiteId> root_call_site;
};

/// Classifies whether a caller's object-tag predicates can execute a callee-local guarded access.
enum class GlobalDfgContextCompatibility : std::uint8_t {
    /// Shared-object tag constraints do not contradict the local access predicate.
    compatible,
    /// At least one shared-object tag field is constrained to contradictory constants.
    incompatible,
    /// Available guards do not expose enough same-object tag facts to decide compatibility.
    unknown,
};

/// Binds one local access to a caller chain without changing the callee's local guard.
struct GlobalDfgContextualAccess final {
    /// Function containing the local memory access.
    FunctionKey function;
    /// Memory access identity in the local graph.
    GlobalDfgId memory_access{};
    /// Ordered call sites that lead from the observed caller into this function.
    std::vector<GlobalDfgCallSiteId> call_chain;
    /// Caller-side path condition retained as context-specific evidence.
    std::string caller_guard{"true"};
    /// Callee-local path condition for the selected access.
    GlobalDfgGuardResult local_guard;
    /// Whether the accumulated caller path permits, contradicts, or cannot classify this local guard.
    GlobalDfgContextCompatibility compatibility{GlobalDfgContextCompatibility::unknown};
    /// True only when a machine-state binding ties the caller object to the accessed base.
    bool object_binding_proven{};
    /// True when an unresolved target or alias leaves another context possible.
    bool unresolved_context{};
    /// Graph revision that owns memory_access and its local guard.
    std::uint64_t graph_version{};
    /// Target-link snapshot used to discover this caller chain.
    std::uint64_t target_snapshot_version{};
};

/// Reports contextual accesses together with explicit completeness and shared-budget accounting.
struct GlobalDfgContextSearchResult final {
    /// Caller contexts retained in deterministic traversal order.
    std::vector<GlobalDfgContextualAccess> contexts;
    /// Number of fully classified caller paths omitted because their tag constraints contradict local guards.
    std::size_t filtered_incompatible_contexts{};
    /// Number of recursive call edges widened to terminate a cyclic caller-context traversal.
    std::size_t cycle_edges_widened{};
    /// True when caller, depth, target, or nested-resolution limits omit possible contexts.
    bool incomplete{};
    /// Stable explanation for an incomplete caller-context traversal.
    std::string incomplete_reason;
    /// Aggregate states examined by the traversal and all nested point resolutions.
    std::size_t visited_states{};
    /// Coherent target-link snapshot used by the whole traversal.
    std::uint64_t target_snapshot_version{};
};

/// Names a base storage and byte range for a type-free field-access query.
struct GlobalDfgObjectFamilyCandidate final {
    /// Function graph in which a candidate object base was observed.
    FunctionKey function;
    /// Machine storage location used as the candidate object base.
    StorageLocation base_storage;
    /// Inclusive/exclusive byte interval expected relative to the base.
    std::int64_t first_field_offset{};
    /// One-past-last field offset included in the candidate search.
    std::int64_t end_field_offset{};
    /// Optional graph revision captured with the candidate's function and storage identity.
    std::optional<std::uint64_t> graph_version;
};

/// Describes one tag comparison linked to a field access through a local guard.
struct GlobalDfgDiscriminatorEvidence final {
    /// Function graph containing the guarded object field access.
    FunctionKey function;
    /// Field access whose local or contextual predicate supplies evidence.
    GlobalDfgId field_access{};
    /// Access that loaded the candidate discriminator field.
    std::optional<GlobalDfgId> discriminator_access;
    /// Function that owns discriminator_access when the tag is observed in a caller context.
    std::optional<FunctionKey> discriminator_function;
    /// Constant compared with the loaded discriminator when it is statically evident.
    std::optional<std::uint64_t> discriminator_value;
    /// Byte offset of the discriminator field relative to the candidate base.
    std::optional<std::int64_t> discriminator_offset;
    /// Local or caller-context predicate supporting the candidate interpretation.
    std::string guard{"unknown"};
    /// True when the evidence uses a shared machine-derived object base.
    bool same_object_proven{};
    /// True when this is caller-context evidence rather than a local graph fact.
    bool contextual{};
    /// Ordered call-site and local graph provenance supporting the observation.
    std::vector<GlobalDfgNodeRef> provenance;
    /// Call-site chain whose guards and object binding produced this contextual observation.
    std::vector<GlobalDfgCallSiteId> context_call_chain;
};

/// Summarizes repeated machine field offsets without converting layout evidence into a source hierarchy claim.
struct GlobalDfgSharedLayoutHypothesis final {
    /// Function whose distinct call contexts contributed the field observations.
    FunctionKey function;
    /// Storage slice used as the type-free candidate object base.
    StorageLocation base_storage;
    /// Distinct relative offsets observed under compatible discriminator values.
    std::vector<std::int64_t> common_field_offsets;
    /// Distinct discriminator constants retained with the field-layout evidence.
    std::vector<std::uint64_t> discriminator_values;
    /// Ordered instruction and call-boundary provenance supporting this tentative layout.
    std::vector<GlobalDfgNodeRef> provenance;
    /// Always false for this machine-evidence layer; C++ inheritance needs separate proof.
    bool proves_inheritance{};
};

/// Returns discriminator evidence without claiming recovered C++ types or inheritance.
struct GlobalDfgDiscriminatorEvidenceResult final {
    /// Distinct guarded discriminator observations tied to candidate field accesses.
    std::vector<GlobalDfgDiscriminatorEvidence> evidence;
    /// Tentative shared field-layout projections derived from separately retained evidence contexts.
    std::vector<GlobalDfgSharedLayoutHypothesis> shared_layout_hypotheses;
    /// True when unresolved flow, aliases, or context search may hide further evidence.
    bool incomplete{};
    /// Stable reason code when candidate analysis was truncated or rejected as stale.
    std::string incomplete_reason;
    /// Graph revision of the candidate function interpreted by the query.
    std::uint64_t graph_version{};
    /// Coherent target-link snapshot used to collect contextual evidence.
    std::uint64_t target_snapshot_version{};
};

/// Returns a local or interprocedural input-use fact with its owning immutable revisions and cost.
struct GlobalDfgInputSummaryResult final {
    /// May/Must/ProvenNo/Unknown classification selected by the query engine.
    GlobalDfgProofState state{GlobalDfgProofState::unknown};
    /// Root function graph revision used to interpret local input summaries.
    std::uint64_t graph_version{};
    /// Target-link snapshot used by effective interprocedural summaries.
    std::uint64_t target_snapshot_version{};
    /// Aggregate local and nested call-summary states examined by the query.
    std::size_t visited_states{};
    /// Stable reason explaining an incomplete or budget-limited result.
    std::string incomplete_reason;
    /// Exit interpretation under which the proof state was computed.
    GlobalDfgExitPolicy exit_policy{GlobalDfgExitPolicy::all_reachable_paths_including_divergence};
};

/// Preserves one authoritative call-target overlay without depending on graph-local call-site IDs.
struct GlobalDfgPortableCallTargetSet final {
    /// Caller function whose Low P-code operation owns this target relation.
    FunctionKey caller;
    /// Machine instruction address that contains the call operation.
    Address call_instruction;
    /// Original Low P-code ordinal that identifies the boundary after graph reload.
    std::uint32_t pcode_ordinal{};
    /// Candidate callees retained by the target registry.
    std::vector<FunctionKey> candidates;
    /// Candidate entry addresses supplied by external analysis without requiring callee entity identities.
    std::vector<Address> candidate_entries;
    /// True while an unlisted target/effect alternative remains possible.
    bool residual_unknown{true};
    /// Last producer sequence accepted for this target row, when the mutation source is ordered.
    std::optional<std::uint64_t> source_change_sequence;
};

/// Returns the currently indexed candidate functions and address-only targets for one call boundary.
struct GlobalDfgCallTargetSnapshot final {
    /// Candidate identities whose local function graphs are installed in this service.
    std::vector<FunctionKey> functions;
    /// Candidate entry addresses, including address-only targets whose function graph is not installed yet.
    std::vector<Address> entries;
    /// True when the call boundary has an explicit overlay supplied by an analysis client.
    bool explicit_overlay{};
    /// True while an unlisted target or unresolved candidate effect remains possible.
    bool residual_unknown{true};
    /// Target-set revision captured with the candidate lists.
    std::uint64_t version{};
    /// Last producer sequence accepted for this row, when updates use the ordered mutation contract.
    std::optional<std::uint64_t> source_change_sequence;
};

/// Captures one indexed call boundary, its caller revision, target row, and service-wide target revision coherently.
struct GlobalDfgCallSiteSnapshot final {
    /// Stable call boundary identity supplied by the caller.
    GlobalDfgCallSiteId call_site;
    /// Function graph that owns the call and its exact continuation.
    FunctionKey caller;
    /// Immutable local graph revision that qualifies the call operation ID.
    std::uint64_t caller_graph_version{};
    /// Local call boundary containing transfer kind, operation, and any raw direct target.
    GlobalDfgCallBoundary boundary;
    /// Candidate targets and residual uncertainty captured under the same service lock.
    GlobalDfgCallTargetSnapshot targets;
    /// Service-wide monotone revision used to reject any target-set mutation during a larger query.
    std::uint64_t target_snapshot_version{};
};

/// Pins the installed immutable local graphs and call-target coherence revision for whole-program discovery.
struct GlobalDfgFunctionInventorySnapshot final {
    /// Deterministically ordered immutable function graphs visible at target_snapshot_version.
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> functions;
    /// Monotonic service revision changed by graph publication/removal or call-target mutation.
    std::uint64_t target_snapshot_version{};
};

/// Portable rebuild input for an isolated service instance; contains no native pointers or derived graph handles.
struct GlobalDfgPortableSnapshot final {
    /// Snapshot schema version used by the deterministic JSON codec.
    std::uint32_t schema_version{1U};
    /// Raw function snapshots in canonical function-key order when serialized.
    std::vector<GlobalDfgFunctionInput> functions;
    /// Service default retained so later function builds after restore use the same optional convention policy.
    std::optional<recode::core::AbiCallingConventionProfile> default_calling_convention_profile;
    /// Explicit target overlays addressed by caller instruction and Low P-code ordinal.
    std::vector<GlobalDfgPortableCallTargetSet> call_targets;
};

/// Provides independent Low P-code graph construction and virtual interprocedural queries.
class IGlobalDataFlowService {
public:
    /// Releases a service implementation through the backend-independent contract.
    virtual ~IGlobalDataFlowService() = default;

    /// Builds and publishes one immutable local graph from the supplied Low P-code snapshot.
    /// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
    /// @return A handle to the published function-local graph.
    /// @errors Returns an input diagnostic when addresses, P-code operands, or body identity are invalid.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgLocalGraph>> build_function(
        const GlobalDfgFunctionInput& input) = 0;

    /// Removes one graph and its call links from the project-local service index.
    /// @param function Stable identity of the local graph to remove.
    /// @return Success when the graph existed and its links were removed.
    /// @errors Returns not_found when no graph with this exact identity is installed.
    [[nodiscard]] virtual Result<void> remove_function(const FunctionKey& function) = 0;

    /// Encodes portable Low P-code inputs and target overlays for deterministic graph reconstruction.
    /// @return Versioned JSON snapshot suitable for storage outside this service instance.
    /// @errors Returns a typed diagnostic if a source input or overlay cannot be encoded.
    [[nodiscard]] virtual Result<std::string> save_portable_snapshot() const = 0;

    /// Atomically replaces the service state after validating and rebuilding a portable snapshot.
    /// @param encoded_snapshot Versioned JSON previously returned by save_portable_snapshot.
    /// @return Success after all function graphs and call-target overlays are published together.
    /// @errors Returns an input/build diagnostic and preserves the current service state on failure.
    [[nodiscard]] virtual Result<void> load_portable_snapshot(std::string_view encoded_snapshot) = 0;

    /// Returns one immutable local graph by stable function identity.
    /// @param function Stable identity of the graph to find.
    /// @return The immutable graph handle, or a typed not-found diagnostic.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgLocalGraph>> get_local_graph(
        const FunctionKey& function, std::optional<std::uint64_t> expected_graph_version = {}) const = 0;

    /// Returns every installed local graph and the exact service revision observed under one read lock.
    /// @return Immutable function inventory and target revision suitable for automatic semantic discovery.
    /// @errors The current implementation has no recoverable failure path; allocation failure follows the process policy.
    [[nodiscard]] virtual GlobalDfgFunctionInventorySnapshot get_function_inventory_snapshot() const = 0;

    /// Publishes a candidate set for one call without rebuilding its owning local graph.
    /// @param call_site Stable call-boundary identity returned by the local graph.
    /// @param candidates Candidate target functions, retained as one coherent target-set revision.
    /// @param residual_unknown_target True unless the supplied target set is proven exhaustive.
    /// @param source_change_sequence Optional monotone sequence assigned by the mutation producer. Replaying the same
    ///        sequence and payload is idempotent; stale or same-sequence conflicting payloads are rejected. Omitting
    ///        the value retains legacy last-writer-wins behavior and clears the sequence watermark for this row.
    /// @return The new monotonic target-set revision, or the current revision for an idempotent replay.
    /// @errors Returns resource_unavailable when the call site does not belong to an installed local graph, or
    ///         conflict when a sequenced update is stale or reuses a sequence for different target facts.
    [[nodiscard]] virtual Result<std::uint64_t> update_call_targets(
        std::string_view call_site, std::vector<FunctionKey> candidates, bool residual_unknown_target,
        std::optional<std::uint64_t> source_change_sequence = {}) = 0;

    /// Publishes external target addresses for one CALL/CALLIND or modeled tail JMP instruction.
    /// Candidate entry addresses are resolved against installed function graphs as they become available.
    /// @param caller Function whose local graph contains the call or tail-transfer instruction.
    /// @param call_instruction Exact machine instruction address that owns the transfer.
    /// @param candidate_entries Possible function entry addresses identified by external analysis.
    /// @param residual_unknown_target True unless the supplied address set is proven exhaustive.
    /// @param source_change_sequence Optional monotone sequence assigned by the mutation producer; its replay and
    ///        stale-update behavior matches update_call_targets.
    /// @return The new monotonic target-set revision, or the current revision for an idempotent replay.
    /// @errors Returns resource_unavailable when the caller or matching transfer is not installed, invalid_argument
    ///         when multiple transfer boundaries share the exact instruction address, or conflict for a stale or
    ///         same-sequence conflicting producer update.
    [[nodiscard]] virtual Result<std::uint64_t> update_call_targets_at(
        const FunctionKey& caller, const Address& call_instruction, std::vector<Address> candidate_entries,
        bool residual_unknown_target, std::optional<std::uint64_t> source_change_sequence = {}) = 0;

    /// Reads the coherent candidate-target snapshot currently associated with one call boundary.
    /// @param call_site Stable boundary identity returned by the installed local graph.
    /// @return Resolved candidate functions, retained entry addresses, completeness, and target revision.
    /// @errors Returns resource_unavailable when the call boundary is not installed.
    [[nodiscard]] virtual Result<GlobalDfgCallTargetSnapshot> get_call_targets(
        std::string_view call_site) const = 0;

    /// Reads one call boundary and its target set without scanning the installed function inventory.
    /// @param call_site Stable call-site identity returned by the owning local graph.
    /// @return Caller revision, exact local boundary, candidate target row, and global target-set revision.
    /// @errors Returns resource_unavailable when the call boundary is not installed.
    [[nodiscard]] virtual Result<GlobalDfgCallSiteSnapshot> get_call_site_snapshot(
        std::string_view call_site) const = 0;

    /// Resolves the value in one function immediately before or after a local operation.
    /// @param function Graph identity that owns point.
    /// @param point Local operation and before/after selection.
    /// @param location Register, stack, or memory-content location requested lazily.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Guarded symbolic alternatives including implicit entries or unknown effects when needed.
    /// @errors Returns not_found when the function or operation identity is absent.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_value_at(
        const FunctionKey& function, GlobalDfgProgramPoint point, GlobalDfgLocation location,
        GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Resolves caller pre-call state for a storage location requested by the callee.
    /// @param call_site Stable call boundary being queried.
    /// @param callee_location Storage slice requested at the callee entry.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Caller-side alternatives; untouched transit is returned as a symbolic caller entry.
    /// @errors Returns not_found when the call boundary or owning graph is absent.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_call_input(
        std::string_view call_site, GlobalDfgLocation callee_location, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Resolves caller post-call state for a demanded register/stack slice or memory-content location.
    /// @param call_site Stable call boundary whose effects are queried.
    /// @param caller_location Register/stack slice, or an absolute memory-content location requested after the call.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Register alternatives and bounded address-ordered memory fragments from target summaries; residual
    ///         targets, unsupported aliases, and unknown writes remain explicit.
    /// @errors Returns not_found when the call boundary or owning graph is absent.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_call_output(
        std::string_view call_site, GlobalDfgLocation caller_location, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Queries whether raw local operations consume a function's incoming storage bits.
    /// @param function Function whose local input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param expected_graph_version Optional graph revision pinned by the caller's input identity.
    /// @return A conservative local May/Must/Unknown fact independent of call targets.
    /// @errors Returns not_found when the function graph is absent.
    [[nodiscard]] virtual Result<GlobalDfgInputSummaryResult> local_may_read_input(
        const FunctionKey& function, StorageLocation storage,
        std::optional<std::uint64_t> expected_graph_version = {}) const = 0;

    /// Queries local and transit consumers through the current call-target snapshot.
    /// @param function Function whose effective input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param policy Explicit call-depth and state budgets.
    /// @return May, proven-no, or unknown without materializing transit-only local entries.
    /// @errors Returns not_found when the function graph is absent.
    [[nodiscard]] virtual Result<GlobalDfgInputSummaryResult> effective_may_read_input(
        const FunctionKey& function, StorageLocation storage, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Returns the local CFG condition for one machine operation.
    /// @param function Function graph containing the operation.
    /// @param operation Stable local operation identity.
    /// @param expected_graph_version Optional graph revision pinned by the caller's operation identity.
    /// @return A local guard kept separate from every caller-specific path condition.
    /// @errors Returns not_found when the function or operation identity is absent.
    [[nodiscard]] virtual Result<GlobalDfgGuardResult> get_local_guard(
        const FunctionKey& function, GlobalDfgId operation,
        std::optional<std::uint64_t> expected_graph_version = {}) const = 0;

    /// Traverses local SSA and indexed call links in the backward dependency direction.
    /// @param origin Local node from which dependency origins are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context graph nodes and an explicit truncation marker if limited.
    [[nodiscard]] virtual GlobalDfgSliceResult backward_slice(
        GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Traverses local SSA and indexed call links in the forward consumer direction.
    /// @param origin Local node from which dependent consumers are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context graph nodes and an explicit truncation marker if limited.
    [[nodiscard]] virtual GlobalDfgSliceResult forward_slice(
        GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Traverses semantic value flow toward the origins of one selected value range.
    /// @param origin Function-owned data value and optional least-significant-bit ranges to explain.
    /// @param policy State/call limits and optional address, selector, or control dependencies to retain.
    /// @return Operation-hidden transitions with range mappings, transformation semantics, guards, and witnesses.
    /// @errors Invalid, stale, or missing origins are reported as an incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgValueFlowResult backward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const = 0;

    /// Traverses semantic value flow toward consumers of one selected value range.
    /// @param origin Function-owned data value and optional least-significant-bit ranges to follow.
    /// @param policy State/call limits and optional address, selector, or control dependencies to retain.
    /// @return Operation-hidden transitions with range mappings, transformation semantics, guards, and witnesses.
    /// @errors Invalid, stale, or missing origins are reported as an incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgValueFlowResult forward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const = 0;

    /// Finds indexed caller contexts for one memory access without changing its local guard.
    /// @param function Function containing the queried access.
    /// @param memory_access Stable local memory access identity.
    /// @param policy Context count and call traversal budgets; root_call_site, when present, filters only the first
    ///        caller edge while retaining ancestors of that selected invocation.
    /// @return Context-specific caller conditions and machine-state binding confidence.
    [[nodiscard]] virtual Result<GlobalDfgContextSearchResult> find_contexts_of_access(
        const FunctionKey& function, GlobalDfgId memory_access, GlobalDfgContextSearchPolicy policy = {}) const = 0;

    /// Finds type-free discriminator comparisons associated with candidate object field accesses.
    /// @param candidate Base storage and byte range defining the object-family search.
    /// @param policy Explicit state, context, and alias budgets.
    /// @return Evidence with provenance and an incomplete flag; never declares a C++ hierarchy.
    [[nodiscard]] virtual GlobalDfgDiscriminatorEvidenceResult analyze_discriminator(
        GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = {}) const = 0;
};

} // namespace recode::core::contracts
