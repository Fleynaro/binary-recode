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

/// Canonical schema epoch for the immutable local graph body persisted by runtime analysis.
/// Bump this with any incompatible change to graph-body meaning or representation so durable DFG fingerprints cannot
/// reuse a body decoded under a different contract.
inline constexpr std::uint32_t global_dfg_local_graph_schema_version{7U};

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

    /// Compares the exact architectural register-write rule retained in machine-effect profiles.
    friend bool operator==(const GlobalDfgRegisterWriteRule&, const GlobalDfgRegisterWriteRule&) = default;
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

    /// Compares every stack, preservation, volatility, and register-alias effect exactly.
    friend bool operator==(const GlobalDfgMachineEffectProfile&, const GlobalDfgMachineEffectProfile&) = default;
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

/// Distinguishes a normal control continuation from a language/runtime exception route.
enum class GlobalDfgControlTransferKind : std::uint8_t {
    /// Ordinary execution continues to the destination under the edge predicate; this is the wire-compatible default.
    normal,
    /// Control transfers to an exception handler or unwind destination after a throwing operation; no exception type
    /// or catch predicate is inferred by this tag alone.
    exceptional,
    /// A call transfers to a known callee that cannot return normally; exception routes may still coexist separately.
    non_returning,
};

/// Names a comparison that can be preserved as a typed local CFG condition.
enum class GlobalDfgPredicateOperator : std::uint8_t {
    /// The compared bit vectors are equal.
    equal,
    /// The compared bit vectors differ.
    not_equal,
    /// The signed left bit vector is less than the right bit vector.
    signed_less,
    /// The signed left bit vector is less than or equal to the right bit vector.
    signed_less_equal,
    /// The signed left bit vector is greater than the right bit vector.
    signed_greater,
    /// The signed left bit vector is greater than or equal to the right bit vector.
    signed_greater_equal,
    /// The unsigned left bit vector is less than the right bit vector.
    unsigned_less,
    /// The unsigned left bit vector is less than or equal to the right bit vector.
    unsigned_less_equal,
    /// The unsigned left bit vector is greater than the right bit vector.
    unsigned_greater,
    /// The unsigned left bit vector is greater than or equal to the right bit vector.
    unsigned_greater_equal,
    /// The condition value is nonzero without a recovered comparison operation.
    nonzero,
    /// The condition value is zero without a recovered comparison operation.
    zero,
};

/// Retains the exact SSA operands behind one simple comparison guard without parsing presentation text.
struct GlobalDfgTypedPredicate final {
    /// SSA value consumed by CBRANCH after any COPY or BOOL_NEGATE wrappers.
    GlobalDfgId branch_condition_value{};
    /// Comparison operation that produced this predicate, or absent for a direct truth test.
    std::optional<GlobalDfgId> comparison_operation;
    /// Left SSA operand of the comparison, or the truth-tested SSA value.
    GlobalDfgId left_value{};
    /// Right SSA operand for a comparison; absent for a direct truth test.
    std::optional<GlobalDfgId> right_value;
    /// Effective comparison after accounting for boolean negation and taken/fallthrough edge polarity.
    GlobalDfgPredicateOperator predicate{GlobalDfgPredicateOperator::nonzero};
    /// Bit width of left_value as compared by Low P-code, or as directly tested for truth.
    std::uint32_t left_width_bits{};
    /// Bit width of right_value; zero when this is a direct truth test.
    std::uint32_t right_width_bits{};
};

/// Carries a provider-recovered successor for jump tables, indirect transfers, and exceptional call routes.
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
    /// Explicitly marks exception-handler routes; normal remains the default for existing jump-table inputs.
    GlobalDfgControlTransferKind transfer_kind{GlobalDfgControlTransferKind::normal};
};

/// Describes one contiguous source-code byte range retained as provenance without copying its bytes into PSM.
struct GlobalDfgSourceBodyRange final {
    /// Address of the first exact-byte decoded instruction in this contiguous range.
    Address start;
    /// Number of instruction bytes represented by the range; no padding for gaps is implied.
    std::uint64_t size_bytes{};
    /// Number of complete decoded instruction encodings included in the range digest.
    std::uint64_t instruction_count{};
    /// Digest over exact instruction addresses, encodings, masks, and decoder architecture labels in this range.
    std::string content_id;

    /// Compares portable range coordinates and identity labels exactly.
    friend bool operator==(const GlobalDfgSourceBodyRange&, const GlobalDfgSourceBodyRange&) = default;
};

/// Summarizes source bytes known at graph construction time while preserving missing coverage explicitly.
struct GlobalDfgSourceBodyManifest final {
    /// Digest of instruction locations, lengths, decoder labels, exact-byte digests, and missing-byte markers.
    std::string manifest_id;
    /// Exact-body digest, present only when every in-scope instruction has its complete encoded bytes.
    std::optional<std::string> complete_content_id;
    /// Number of unique in-scope decoded instructions used by the graph builder.
    std::uint64_t instruction_count{};
    /// Number of instructions whose byte vector exactly matches the decoded instruction length.
    std::uint64_t exact_instruction_count{};
    /// Number of source bytes available across all instruction byte vectors, including partial vectors.
    std::uint64_t observed_byte_count{};
    /// True only when every instruction has a nonempty byte vector matching its encoded length.
    bool exact_byte_coverage_complete{};
    /// Exact-byte contiguous runs, split at missing-byte instructions and address gaps.
    std::vector<GlobalDfgSourceBodyRange> exact_ranges;

    /// Compares digest labels and all observed coverage claims exactly.
    friend bool operator==(const GlobalDfgSourceBodyManifest&, const GlobalDfgSourceBodyManifest&) = default;
};

/// Checks one persisted source-body digest label without attempting to reproduce unavailable raw encodings.
/// @param value Digest label supplied by the portable graph snapshot.
/// @param prefix Versioned identity prefix required for the selected provenance category.
/// @return True when the label has the expected prefix and exactly 64 lowercase hexadecimal digits.
[[nodiscard]] inline bool global_dfg_source_body_digest_is_valid(std::string_view value,
                                                                 std::string_view prefix) {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    return std::ranges::all_of(value.substr(prefix.size()), [](char digit) {
        return (digit >= '0' && digit <= '9') || (digit >= 'a' && digit <= 'f');
    });
}

/// Validates the compact byte-coverage facts before snapshot persistence or graph restoration.
/// @param manifest Digest-only source facts associated with one function body.
/// @return True when digest labels, exact ranges, byte totals, and completeness claims agree structurally.
[[nodiscard]] inline bool global_dfg_source_body_manifest_is_valid(const GlobalDfgSourceBodyManifest& manifest) {
    constexpr std::size_t maximum_exact_range_count = 1000000U;
    if (!global_dfg_source_body_digest_is_valid(manifest.manifest_id,
                                                "gdf-source-body-manifest-sha256-v1-") ||
        manifest.instruction_count == 0U || manifest.exact_instruction_count > manifest.instruction_count ||
        manifest.exact_byte_coverage_complete !=
            (manifest.exact_instruction_count == manifest.instruction_count) ||
        manifest.complete_content_id.has_value() != manifest.exact_byte_coverage_complete ||
        (manifest.complete_content_id &&
         !global_dfg_source_body_digest_is_valid(*manifest.complete_content_id, "gdf-source-body-sha256-v1-")) ||
        manifest.exact_ranges.size() > maximum_exact_range_count)
        return false;

    std::uint64_t covered_instruction_count{};
    std::uint64_t covered_byte_count{};
    std::optional<std::tuple<std::string, std::uint64_t>> previous_range_key;
    std::optional<std::pair<std::string, std::uint64_t>> previous_range_end;
    for (const auto& range : manifest.exact_ranges) {
        const auto space = range.start.space.name();
        const auto range_key = std::tuple{space, range.start.offset};
        if (space.empty() || range.size_bytes == 0U || range.instruction_count == 0U ||
            range.size_bytes < range.instruction_count ||
            range.start.offset > std::numeric_limits<std::uint64_t>::max() - range.size_bytes ||
            !global_dfg_source_body_digest_is_valid(range.content_id, "gdf-source-body-range-sha256-v1-") ||
            (previous_range_key && *previous_range_key >= range_key) ||
            (previous_range_end && previous_range_end->first == space &&
             previous_range_end->second >= range.start.offset) ||
            range.instruction_count > std::numeric_limits<std::uint64_t>::max() - covered_instruction_count ||
            range.size_bytes > std::numeric_limits<std::uint64_t>::max() - covered_byte_count)
            return false;
        covered_instruction_count += range.instruction_count;
        covered_byte_count += range.size_bytes;
        previous_range_key = range_key;
        previous_range_end = std::pair{space, range.start.offset + range.size_bytes};
    }
    return covered_instruction_count == manifest.exact_instruction_count &&
           covered_byte_count <= manifest.observed_byte_count;
}

/// Describes one portable function input containing only decoded machine facts and Low P-code.
///
/// The optional source-body manifest is a digest-only fact restored by the portable snapshot codec. Ordinary
/// machine providers should leave it unset; the graph builder recomputes it whenever any source instruction bytes
/// are present and trusts a validated persisted value only after portable decoding has removed those bytes.
struct GlobalDfgFunctionInput final {
    /// Stable function identity and entry address used to scope this graph.
    FunctionSnapshot function;
    /// Immutable decoded instructions whose Low P-code is the sole semantic input to the graph builder.
    std::vector<Instruction> instructions;
    /// Explicit jump-table, indirect-flow, or exceptional successors not represented by the core FlowInfo shape.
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
    /// Validated digest-only source facts retained by schema-v5 portable snapshots; normal decoders leave this unset.
    std::optional<GlobalDfgSourceBodyManifest> source_body_manifest;
};

/// Stores checksummed canonical function-input records independently of the resident graph cache and PSM generation.
/// Implementations must be safe for concurrent readers and writers. A locator is immutable: writing the same bytes
/// again is idempotent, while reusing it for different bytes must report a conflict. The codec remains responsible
/// for record validation and digest checking after a read.
class IGlobalDfgFunctionBodyStore {
public:
    /// Destroys the body-store capability through its owning implementation.
    virtual ~IGlobalDfgFunctionBodyStore() = default;

    /// Persists one bounded encoded function-input record under a caller-generated content locator.
    /// @param locator Stable, filesystem-safe identity for the encoded function revision.
    /// @param encoded_record Checksummed canonical JSON returned by the Global DFG snapshot codec.
    /// @param aggregate_telemetry Suppresses per-record spans when a bulk publisher reports one aggregate stage.
    /// @return Success when this exact immutable record is present after the call.
    /// @errors Returns invalid_argument for invalid locators or record sizes, unavailable for storage failures, and
    ///         conflict when a locator already names different bytes.
    [[nodiscard]] virtual Result<void> write_function_body_record(std::string_view locator,
                                                                  std::string_view encoded_record,
                                                                  bool aggregate_telemetry = false) = 0;

    /// Persists a canonical input while supplying its already validated function identity and revision separately.
    /// Implementations with an indexed catalog should use this overload to avoid reparsing a potentially large body
    /// just to populate lookup keys. The compatibility default preserves existing body-store implementations.
    [[nodiscard]] virtual Result<void> write_function_body_record(std::string_view locator,
                                                                  std::string_view encoded_record,
                                                                  std::string_view stable_function_key,
                                                                  std::uint64_t body_revision,
                                                                  bool aggregate_telemetry = false) {
        static_cast<void>(stable_function_key);
        static_cast<void>(body_revision);
        return write_function_body_record(locator, encoded_record, aggregate_telemetry);
    }

    /// Persists both the graph publication revision and its original function-local source revision.
    /// Existing body stores may ignore the extra source key until they implement source-revision indexed restore.
    [[nodiscard]] virtual Result<void> write_function_body_record(std::string_view locator,
                                                                  std::string_view encoded_record,
                                                                  std::string_view stable_function_key,
                                                                  std::uint64_t graph_revision,
                                                                  std::uint64_t source_body_revision,
                                                                  bool aggregate_telemetry = false) {
        static_cast<void>(source_body_revision);
        return write_function_body_record(locator, encoded_record, stable_function_key, graph_revision,
                                          aggregate_telemetry);
    }

    /// Reads one canonical function-input record for revision-checked graph reconstruction.
    /// @param locator Stable locator previously accepted by write_function_body_record.
    /// @param aggregate_telemetry Suppresses per-record spans when a bulk reader reports one aggregate stage.
    /// @return Encoded record bytes; callers must decode and validate its checksum before use.
    /// @errors Returns unavailable when no record exists or storage cannot be read, and invalid_argument when the
    ///         stored record exceeds the service's bounded record size.
    [[nodiscard]] virtual Result<std::string> read_function_body_record(std::string_view locator,
                                                                        bool aggregate_telemetry = false) const = 0;

    /// Removes one immutable function-body record after its owning function revision is retired.
    /// @param locator Stable locator of the record to remove; deleting a missing locator is idempotent.
    /// @return Success after the record is absent.
    /// @errors Returns invalid_argument for an invalid locator and unavailable when the storage operation fails.
    [[nodiscard]] virtual Result<void> erase_function_body_record(std::string_view locator) = 0;
};

/// Provides one revision-pinned, bounded read view over persisted machine-image bytes.
class IGlobalDfgMachineDataProvider;

/// Configures optional service-wide defaults while allowing an individual function input to override them.
struct GlobalDfgServiceOptions final {
    /// Default resolved ABI profile applied only to functions without a per-function profile.
    std::optional<recode::core::AbiCallingConventionProfile> default_calling_convention_profile;
    /// Optional independent storage for canonical function inputs retained as a reload source for each graph revision.
    /// When supplied, publication persists the input before exposing the graph and keeps only its opaque locator in
    /// the body-record directory. The graph-body directory can rebuild an evicted body from this record.
    std::shared_ptr<IGlobalDfgFunctionBodyStore> function_body_store;
    /// Optional immutable range reader for project-backed machine data. It keeps image bytes outside graph-service
    /// RAM and materializes only the bounded range requested by a semantic query.
    std::shared_ptr<IGlobalDfgMachineDataProvider> machine_data_provider;
    /// Maximum concurrent holders of explicit lease_local_graph handles; compatibility shared pointers use a separate
    /// service-wide external-pin budget. Zero disables explicit leases without affecting get_local_graph.
    std::size_t maximum_active_graph_leases{128U};
    /// Maximum independent public graph-owner blocks retained across build, compatibility, snapshot, and lease APIs.
    /// Ordinary shared-pointer copies reuse their owner's one slot; APIs reject newly exposed handles at this limit.
    std::size_t maximum_external_graph_pin_handles{65'536U};
    /// Maximum approximate unique graph-body bytes retained by public graph-owner blocks across the service.
    /// Existing handles remain valid when the limit is reached; new graph-returning operations are rejected.
    std::size_t maximum_external_graph_pin_bytes{2ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Maximum number of graph bodies one compatibility inventory snapshot may retain at once.
    /// Larger inventories return an incomplete snapshot and must use metadata pages plus scoped leases.
    std::size_t maximum_compatibility_snapshot_graphs{256U};
    /// Maximum approximate aggregate body bytes one compatibility inventory snapshot may pin.
    /// A graph that would exceed the remaining allowance is not added to the returned snapshot.
    std::size_t maximum_compatibility_snapshot_body_bytes{128U * 1024U * 1024U};
    /// Maximum resumable value-flow worklists retained for short-lived page cursors; zero disables continuation.
    std::size_t maximum_value_flow_cursor_sessions{16U};
    /// Approximate aggregate bytes retained by value-flow checkpoints and results; zero disables continuation.
    std::size_t maximum_value_flow_cursor_bytes{32U * 1024U * 1024U};
    /// Maximum resumable slice worklists retained for clients; zero disables worklist cursors.
    std::size_t maximum_slice_cursor_sessions{16U};
    /// Approximate aggregate bytes retained by resumable slice worklists; zero disables worklist cursors.
    std::size_t maximum_slice_cursor_bytes{32U * 1024U * 1024U};
    /// Maximum idle time for either kind of process-local traversal cursor before it is discarded.
    /// Cursors are also bounded by session count and retained bytes; this timeout releases abandoned state even when
    /// the service receives no new query that would otherwise trigger LRU eviction.
    std::chrono::milliseconds cursor_idle_timeout{std::chrono::milliseconds{std::chrono::minutes{5}}};
    /// Approximate byte budget for graph bodies retained by the Global DFG directory.
    /// Bodies larger than this budget, or bodies that cannot fit after unpinned LRU eviction, remain transient and
    /// are reconstructed from the immutable body store (or compatibility source-input catalog) on next access.
    /// Zero disables resident graph-body caching; public graph owners may pin a body beyond this LRU budget subject to
    /// maximum_external_graph_pin_handles and maximum_external_graph_pin_bytes.
    std::size_t maximum_resident_graph_body_bytes{512U * 1024U * 1024U};
    /// Maximum aggregate estimated bytes of cold peer graph bodies retained by one grounded recursive-return SCC proof.
    /// Over-budget components fall back to ordinary conservative resolution before any peer body is acquired.
    std::size_t maximum_recursive_return_component_peer_body_bytes{128U * 1024U * 1024U};
    /// Maximum aggregate estimated bytes of cold peer graph bodies retained by one grounded recursive-memory SCC proof.
    /// Over-budget components fall back to ordinary conservative resolution before any peer body is acquired.
    std::size_t maximum_recursive_memory_component_peer_body_bytes{128U * 1024U * 1024U};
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

/// Selects whether exact return-only relays use an iterative matched-continuation summary or the recursive reference.
enum class GlobalDfgReturnResolutionMode : std::uint8_t {
    /// Iteratively summarize proven single-call/single-return relay functions without consuming the host stack.
    iterative_relay_summaries,
    /// Resolve return paths through the established recursive algorithm for differential checks and diagnosis.
    recursive_reference,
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
    /// Separates exception/unwind destinations from normal CFG continuation without inferring language semantics.
    GlobalDfgControlTransferKind transfer_kind{GlobalDfgControlTransferKind::normal};
    /// Optional switch value retained from a recovered case edge.
    std::optional<std::uint64_t> case_value;
    /// Bounded expression enabled along this exact edge, or unknown when it cannot be derived.
    std::string guard_expression{"unknown"};
    /// Typed simple predicate when the exact branch condition can be traced through SSA wrappers.
    std::optional<GlobalDfgTypedPredicate> typed_predicate;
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
    /// True when atomic ordering is present but no concurrency model can prove a stable memory value.
    bool atomic_access{};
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

/// Names one proven or possible byte interval inside a program-derived abstract memory region.
/// The same coordinate can connect accesses whose Low P-code pointer SSA bases differ, while completeness keeps
/// alias proofs from becoming stronger than the points-to evidence supplied by the analysis session.
struct GlobalDfgMemoryRegionCoordinate final {
    /// Stable, nonempty identity of the region; never an address of an in-memory object.
    std::string region_identity;
    /// Signed byte displacement from the beginning of the region, absent when only membership is known.
    std::optional<std::int64_t> byte_offset;
    /// Physical width of the access represented by this coordinate.
    std::uint32_t size_bytes{};
    /// True only when the complete target set denotes this one exact range.
    bool complete_single_target{};
    /// Certainty of the region/range evidence, kept separate from target-set completeness.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Owner of an activation-local stack frame. Such a coordinate is usable only in a root query for this exact
    /// function; it is never propagated through a call boundary without a dynamic activation binding.
    std::optional<FunctionKey> activation_owner;

    /// Compares the complete region coordinate and proof conditions.
    friend bool operator==(const GlobalDfgMemoryRegionCoordinate&,
                           const GlobalDfgMemoryRegionCoordinate&) = default;
};

/// Qualifies one memory-access identity across functions and graph revisions.
struct GlobalDfgMemoryAccessRef final {
    /// Function graph containing the LOAD or STORE.
    FunctionKey function;
    /// Immutable local graph revision that owns `access_id`.
    std::uint64_t graph_version{};
    /// Function-local memory-access identity.
    GlobalDfgId access_id{};

    /// Compares all graph- and access-identity coordinates.
    friend bool operator==(const GlobalDfgMemoryAccessRef&, const GlobalDfgMemoryAccessRef&) = default;
};

/// Sorts memory-access references by stable function identity, graph revision, and local access ID.
struct GlobalDfgMemoryAccessRefLess final {
    /// Orders two access references for deterministic logarithmic overlay lookup.
    /// @param left First function/revision/access triple.
    /// @param right Second function/revision/access triple.
    /// @return True when `left` precedes `right` in canonical identity order.
    [[nodiscard]] bool operator()(const GlobalDfgMemoryAccessRef& left,
                                  const GlobalDfgMemoryAccessRef& right) const {
        return std::tuple{left.function.entity.value(), left.function.entry.space.name(),
                          left.function.entry.offset, left.graph_version, left.access_id} <
               std::tuple{right.function.entity.value(), right.function.entry.space.name(),
                          right.function.entry.offset, right.graph_version, right.access_id};
    }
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

/// Captures one typed local predicate together with the exact CFG edge that selects it.
struct GlobalDfgGuardAtom final {
    /// Exact typed comparison selected on one path to a guarded operation.
    GlobalDfgTypedPredicate predicate;
    /// CFG edge occurrence that selects this predicate, preserving duplicate parallel routes.
    GlobalDfgId controlling_edge{};
};

/// Represents one conjunction of edge predicates along a local path to an operation.
struct GlobalDfgGuardAlternative final {
    /// Typed predicate atoms that all hold on this one route; sibling alternatives remain disjunctive.
    std::vector<GlobalDfgGuardAtom> atoms;
    /// False when this route crosses unresolved control flow, a cycle widening, or a path budget frontier.
    bool complete{true};
};

/// Stores a local path condition and its confidence without importing caller context.
struct GlobalDfgGuardResult final {
    /// Shared textual rendering of the local predicate expression.
    std::string expression{"true"};
    /// Precision classification derived from CFG and branch facts.
    GlobalDfgGuardPrecision precision{GlobalDfgGuardPrecision::unknown};
    /// False when unresolved control flow or a path budget could omit an execution path.
    bool complete{};
    /// Immutable typed per-path alternatives shared by operations in the same block; atoms within one row are
    /// conjunctive and different rows are alternatives. An empty pointer denotes that no typed path was produced.
    std::shared_ptr<const std::vector<GlobalDfgGuardAlternative>> typed_alternatives;
    /// False when the typed alternatives omit a route or include a widened path; this is separate from `complete`
    /// to preserve the established completeness contract for the readable guard expression.
    bool typed_alternatives_complete{};
    /// True when every reachable CFG route is enumerated, even if some route atoms remain untyped.
    /// Consumers may use known conjunctive atoms conservatively, but may rule out a context only when this flag is
    /// true for both sides. Cycles, route-budget exhaustion, incomplete CFG, and missing successors clear it.
    bool typed_route_coverage_complete{};
};

/// Bundles the immutable local graph and indexes shared by read-only analysis consumers.
struct GlobalDfgLocalGraph final {
    /// Function identity and source entry address owning every local node.
    FunctionKey function;
    /// Body revision used to invalidate nodes after a machine-body change.
    std::uint64_t graph_version{};
    /// Stable graph-format version for portable consumers.
    std::uint32_t schema_version{global_dfg_local_graph_schema_version};
    /// Compact digest and range directory for the source instruction bytes used by this graph.
    GlobalDfgSourceBodyManifest source_body_manifest;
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

/// Holds one immutable graph body under the service's bounded explicit-lease budget.
/// The graph reference is valid only while this move-only lease remains alive. Compatibility queries that return a
/// shared graph pointer remain available separately and are not counted by the lease budget.
class GlobalDfgLocalGraphLease final {
public:
    /// Creates a lease from a graph body, an opaque service-owned accounting token, and cache-release outcome.
    /// @param graph Immutable graph body captured at the requested revision.
    /// @param lease_token Nonempty lifetime token whose destructor returns one slot to the service lease budget.
    /// @param cached_body_reference_released True when this lease request removed the directory's LRU owner.
    /// @pre The service supplies both values; callers must not construct a lease with an empty graph or token.
    GlobalDfgLocalGraphLease(std::shared_ptr<const GlobalDfgLocalGraph> graph,
                             std::shared_ptr<const void> lease_token,
                             bool cached_body_reference_released = false)
        : graph_(std::move(graph)), lease_token_(std::move(lease_token)),
          cached_body_reference_released_{cached_body_reference_released} {}

    /// Transfers graph and accounting ownership without changing the active lease count.
    /// @param other Lease whose graph and permit are moved into this value.
    GlobalDfgLocalGraphLease(GlobalDfgLocalGraphLease&& other) noexcept = default;

    /// Transfers lease ownership, releasing any prior permit held by this value.
    /// @param other Lease whose graph and permit are moved into this value.
    /// @return This value after ownership transfer.
    GlobalDfgLocalGraphLease& operator=(GlobalDfgLocalGraphLease&& other) noexcept = default;

    /// Releases the service's active-lease permit when this value is destroyed.
    ~GlobalDfgLocalGraphLease() = default;

    /// Prevents duplicate values from bypassing the service's active-lease accounting.
    /// @param other Source value that cannot be copied.
    GlobalDfgLocalGraphLease(const GlobalDfgLocalGraphLease& other) = delete;

    /// Prevents copy assignment from duplicating the service-owned permit.
    /// @param other Source value that cannot be copied.
    /// @return No value; the operation is deleted by contract.
    GlobalDfgLocalGraphLease& operator=(const GlobalDfgLocalGraphLease& other) = delete;

    /// Provides pointer syntax while retaining the lease that owns the graph body.
    /// @return Pointer to the immutable graph, valid until this lease is moved from or destroyed.
    [[nodiscard]] const GlobalDfgLocalGraph* operator->() const noexcept { return graph_.get(); }

    /// Provides reference syntax while retaining the lease that owns the graph body.
    /// @return Immutable graph reference, valid until this lease is moved from or destroyed.
    /// @pre This lease is nonempty and has not been moved from.
    [[nodiscard]] const GlobalDfgLocalGraph& operator*() const noexcept { return *graph_; }

    /// Reports whether this value still owns a graph and its accounting permit.
    /// @return True while a live graph lease is held; false after moving from the value.
    [[nodiscard]] explicit operator bool() const noexcept { return graph_ && lease_token_; }

    /// Reports whether the lease request released the directory's cache reference for this exact body revision.
    /// This is diagnostic metadata only; it does not change graph lifetime or external owners.
    [[nodiscard]] bool cached_body_reference_released() const noexcept {
        return static_cast<bool>(*this) && cached_body_reference_released_;
    }

private:
    /// Immutable graph body whose lifetime is coupled to this lease.
    std::shared_ptr<const GlobalDfgLocalGraph> graph_;
    /// Service-owned token that decrements active-lease accounting after the final owner is released.
    std::shared_ptr<const void> lease_token_;
    /// Whether acquisition dropped one matching directory-owned LRU reference.
    bool cached_body_reference_released_{};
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

/// One stable invocation edge used to qualify a query-local dynamic stack activation.
struct GlobalDfgStackActivationStep final {
    /// Function graph containing the invocation call.
    FunctionKey caller_function;
    /// Immutable caller graph revision containing the invocation call.
    std::uint64_t caller_graph_version{};
    /// Stable call boundary selected by the resolver for this invocation.
    GlobalDfgCallSiteId call_site;
    /// Exact target function selected for this invocation edge.
    FunctionKey callee_function;
    /// Immutable callee graph revision bound at the same target snapshot.
    std::uint64_t callee_graph_version{};

    /// Compares one complete invocation identity edge.
    friend bool operator==(const GlobalDfgStackActivationStep&,
                           const GlobalDfgStackActivationStep&) = default;
};

/// Query-local identity for a stack address translated through exact call-frame transformations.
/// This is not persisted in the semantic model or graph. Public root-query entry points discard client-supplied
/// bindings; Global DFG creates the binding only after proving each invocation edge and stack-pointer transform.
struct GlobalDfgStackActivationBinding final {
    /// Function whose activation owns the original stack object.
    FunctionKey owner_function;
    /// Function whose entry-SP coordinate currently represents the same physical stack address.
    FunctionKey current_function;
    /// Immutable local graph revision associated with current_function.
    std::uint64_t current_graph_version{};
    /// Exact stack-pointer storage selected by the current function's machine-effect profile.
    StorageLocation current_stack_pointer;
    /// Signed address displacement from current_function's entry stack pointer.
    std::int64_t address_offset_from_entry_stack_pointer{};
    /// Exact owner-to-current call path; repeated call-site IDs remain distinct by their path position.
    std::vector<GlobalDfgStackActivationStep> invocation_path;

    /// Compares the complete query-local activation binding.
    friend bool operator==(const GlobalDfgStackActivationBinding&,
                           const GlobalDfgStackActivationBinding&) = default;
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
    /// Optional PSM-derived region coordinate for this memory-content query. It lets a query relate distinct SSA
    /// pointer bases while retaining Unknown whenever the supplied target set is open or non-singleton.
    std::optional<GlobalDfgMemoryRegionCoordinate> semantic_memory_range;
    /// True when `memory_base` names the value present at this function's entry. Interprocedural memory queries set
    /// this after an exact ABI substitution so a later write through the same register after reassignment cannot be
    /// mistaken for a write to the original object.
    bool memory_base_is_entry_value{};
    /// Resolver-created dynamic stack identity. It is present only while an exact owner-to-current call route and
    /// every intervening entry-SP transformation have been proven; public query entry points ignore caller values.
    std::optional<GlobalDfgStackActivationBinding> stack_activation_binding;
};

/// Forward declaration for an immutable analysis-local target view stored in query policies.
struct GlobalDfgQueryAnalysisTargetOverlay;

/// Forward declaration for a versioned semantic memory-coordinate view stored in query policies.
struct GlobalDfgQueryAnalysisMemoryOverlay;

/// Pins a family of queries to one Global DFG service and one coherent target/image revision.
/// A new immutable environment is required when an analysis publishes another target-overlay epoch; callers may
/// share the same environment across all queries that must observe the same candidate and memory-coordinate view.
struct GlobalDfgQueryTargetEnvironment;

/// Limits a value, path, or call-context query and makes its approximation explicit.
struct GlobalDfgQueryPolicy final {
    /// Maximum distinct local and global states visited before an incomplete result is returned.
    std::size_t maximum_visited_states{4096U};
    /// Maximum explicit traversal and call-summary route depth. Recursive call-summary expansion is capped at an
    /// implementation safety limit of 256 to protect the host stack; parent-linked slice routes remain iterative and
    /// can continue to this configured depth while marking deeper return-summary branches incomplete.
    std::size_t maximum_call_depth{8U};
    /// Maximum matched call-site frames expanded into the compatibility call_chain vectors of slice results.
    /// Deeper routes remain exact through result-local parent-linked call-context IDs.
    std::size_t maximum_materialized_call_chain_depth{64U};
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
    /// Optional process-local service identity copied from the inventory that produced this query session.
    std::optional<std::uint64_t> expected_service_instance;
    /// Immutable analysis-local target view. When present, its derived rows replace service-wide analysis rows for
    /// this query while manual/external targets and direct call targets remain visible. Every policy-consuming query
    /// validates its session identity, nonzero epoch, and pinned source target revision before using the view.
    std::shared_ptr<const GlobalDfgQueryAnalysisTargetOverlay> analysis_target_overlay;
    /// Optional immutable PSM-derived region coordinates for symbolic LOAD/STORE matching. The overlay is isolated
    /// per analysis session and is pinned to the same Global DFG target/graph revision as call-target overlays.
    std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay> memory_region_overlay;
    /// Optional immutable source snapshot and overlays shared by a coherent family of queries.
    std::shared_ptr<const GlobalDfgQueryTargetEnvironment> target_environment;
    /// Execution boundary used to interpret local/effective input-use proof states.
    GlobalDfgExitPolicy exit_policy{GlobalDfgExitPolicy::all_reachable_paths_including_divergence};
    /// Return-value route implementation; this controls only exact relay acceleration and leaves other summaries intact.
    GlobalDfgReturnResolutionMode return_resolution_mode{GlobalDfgReturnResolutionMode::iterative_relay_summaries};
    /// Suppresses per-call and nested cold-body reload/store spans when a bulk caller emits aggregate stage spans and
    /// counters instead. Keep disabled for ordinary queries so standalone calls retain detailed telemetry.
    bool aggregate_call_boundary_query_telemetry{};

    /// Binds compatibility preconditions to one immutable query environment.
    /// @param environment Target/image revisions and optional overlays captured from one inventory snapshot.
    /// @post The explicit environment and compatibility fields describe the same service, target revision, and views.
    /// @sideeffects Replaces any previously bound environment and its mirrored revision/overlay preconditions.
    void bind_target_environment(std::shared_ptr<const GlobalDfgQueryTargetEnvironment> environment);
};

/// Controls telemetry detail for local graph-body acquisition.
struct GlobalDfgGraphLeasePolicy final {
    /// Suppresses lease and nested cold graph-body reload/store spans when a bulk consumer records aggregate stage
    /// spans and counts. Keep disabled for standalone graph leases so ordinary graph access retains detailed telemetry.
    bool aggregate_telemetry{};
    /// Drops the service-owned cache reference after acquiring the body, while the returned lease keeps the exact
    /// revision alive. Bulk consumers that immediately create a compact projection can avoid retaining both copies.
    /// Other clients and external handles remain valid; this only releases the directory's LRU ownership.
    bool release_cached_body_after_acquire{};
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

/// Records the caller-side CFG condition associated with one exact interprocedural invocation.
struct GlobalDfgInvocationGuard final {
    /// Call-site identity whose caller block selected this callee invocation.
    GlobalDfgCallSiteId call_site;
    /// Complete readable caller predicate, or an explicit unknown marker when the caller CFG is incomplete.
    std::string expression{"unknown"};
    /// Exact caller-side symbolic object base used by a memory query, when this call forwards that object.
    std::optional<StorageLocation> caller_memory_base;
    /// Byte displacement of the requested range from caller_memory_base, when the exact range was translated.
    std::optional<std::int64_t> caller_memory_offset;
    /// Exact callee-side argument or access base whose passed pointer expression names the same address.
    std::optional<StorageLocation> callee_memory_base;
    /// Translated byte displacement from callee_memory_base to the same queried address.
    std::optional<std::int64_t> callee_memory_offset;

    /// Compares invocation context by call identity, reachability condition, and any exact memory-address binding.
    friend bool operator==(const GlobalDfgInvocationGuard&, const GlobalDfgInvocationGuard&) = default;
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
    /// Exact caller path predicates retained separately from `guard` so an unknown callee/effect guard cannot erase
    /// a known invocation context. Nested entries are accumulated as the resolver unwinds toward the root caller.
    std::vector<GlobalDfgInvocationGuard> call_context_guards;
};

/// Returns one or more reaching values and explicitly signals any unresolved remainder.
struct GlobalDfgResolutionResult final {
    /// Guarded concrete, symbolic, or unknown alternatives.
    std::vector<GlobalDfgResolutionAlternative> alternatives;
    /// True when unmodeled paths, calls, aliases, or query-budget truncation remain possible.
    bool has_unresolved_remainder{};
    /// Number of unique states examined by the bounded resolver.
    std::size_t visited_states{};
    /// Number of register-slice or memory-effect preservation summaries served from the revision-keyed cache.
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

/// One interned invocation-context step shared by every traversal edge using the same call prefix.
/// IDs are result-local and one-based; zero denotes the root context with no active call frames.
struct GlobalDfgSliceCallContext final {
    /// Stable result-local identifier used by slice edges and frontier records.
    std::uint32_t id{};
    /// Parent route ID, or zero when this is the first call boundary from the query root.
    std::uint32_t parent_id{};
    /// Exact call boundary selected for this invocation step.
    GlobalDfgCallSiteId call_site;
    /// Function body selected at this call boundary.
    FunctionKey callee;
    /// Number of parent-linked steps from the root; retained to bound legacy chain materialization.
    std::uint32_t depth{};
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
    /// Exact outer-to-inner route when its depth is within the query's materialization cap; otherwise empty.
    std::vector<GlobalDfgCallSiteId> call_chain;
    /// Exact overlapping absolute memory range for a cross-function global-memory dependency.
    std::optional<GlobalDfgLocation> global_memory_location;
    /// Result-local ID of the interned exact route; zero denotes a local/root-context edge.
    std::uint32_t call_context_id{};
    /// True when `call_chain` was omitted because the route is deeper than the configured materialization cap.
    bool call_chain_truncated{};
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

/// Identifies one concrete or summarized point where a bounded traversal could not continue soundly.
struct GlobalDfgTraversalFrontier final {
    /// Canonical local node or global-memory range nearest the incomplete relation, when one is known.
    std::optional<GlobalDfgNodeRef> node;
    /// Selected bit intervals at the affected value; empty means the frontier is not value-range specific.
    std::vector<GlobalDfgBitRange> ranges;
    /// Stable reason code compatible with the result's legacy first incomplete reason.
    std::string reason;
    /// Guard accumulated at this route; unknown means no route-specific condition is safely available.
    std::string guard{"unknown"};
    /// Matched outer-to-inner call-site context at the frontier, when the route is known.
    std::vector<GlobalDfgCallSiteId> call_chain;
    /// Confidence that this exact frontier route is reachable under the recorded guard.
    GlobalDfgProofState certainty{GlobalDfgProofState::unknown};
    /// Result-local interned route ID, or zero when no matched call context is active.
    std::uint32_t call_context_id{};
    /// True when the legacy vector is omitted because this route exceeds the materialization cap.
    bool call_chain_truncated{};
};

/// Maximum distinct frontier records materialized in one Global DFG result.
inline constexpr std::uint32_t global_dfg_max_frontiers_per_result = 256U;

/// Reports graph nodes reached by a bounded global backward or forward dependency traversal.
struct GlobalDfgSliceResult final {
    /// Stable local nodes reached by the traversal.
    std::vector<GlobalDfgNodeRef> nodes;
    /// Typed semantic relationships connecting nodes included in the traversal.
    std::vector<GlobalDfgSliceEdge> edges;
    /// Guarded dependency alternatives discovered on the traversal.
    std::vector<GlobalDfgResolutionAlternative> alternatives;
    /// Bounded locations and contexts where the traversal could not prove or model another relation.
    std::vector<GlobalDfgTraversalFrontier> frontiers;
    /// True when the frontier cap omitted additional distinct stopping points.
    bool frontiers_truncated{};
    /// True when a state, call-depth, alias, or target budget stopped exploration.
    bool incomplete{};
    /// Stable incomplete-result reason, empty after a complete traversal.
    std::string incomplete_reason;
    /// Number of normalized traversal states examined.
    std::size_t visited_states{};
    /// Number of positive interprocedural input summaries reused from this traversal's bounded local cache.
    std::size_t summary_cache_hits{};
    /// Coherent target-link snapshot used by every cross-function edge in the slice.
    std::uint64_t target_snapshot_version{};
    /// Parent-linked invocation routes shared by edges/frontiers to avoid copying long call chains per edge.
    std::vector<GlobalDfgSliceCallContext> call_contexts;
};

/// Opaque service-local continuation for one direction-specific slice worklist.
struct GlobalDfgSliceCursor final {
    /// Service-instance nonce prevents a cursor from addressing another service's checkpoint.
    std::uint64_t service_instance{};
    /// Session identity allocated by the owning service and never persisted across process restarts.
    std::uint64_t session_identity{};
    /// Target and graph snapshot revision pinned by the first page.
    std::uint64_t target_snapshot_version{};
    /// Direction captured on the first page; continuation requests must preserve it.
    bool forward{};
    /// Exact next page sequence; old cursor copies cannot replay a consumed page.
    std::uint64_t page_sequence{};
};

/// Maximum worklist states requested for one resumable slice page.
inline constexpr std::uint32_t global_dfg_max_slice_page_work_items = 4096U;

/// Starts or continues a bounded local/interprocedural DFG slice worklist.
struct GlobalDfgSlicePageRequest final {
    /// Required only on the first page; continuation pages resume its pinned pending-state queue.
    std::optional<GlobalDfgSliceOrigin> origin;
    /// Cursor returned by the previous page; mutually exclusive with origin.
    std::optional<GlobalDfgSliceCursor> cursor;
    /// Query policy used only for a new traversal; continuations retain the initial copy unchanged.
    GlobalDfgQueryPolicy policy;
    /// Maximum worklist states to expand before yielding, constrained by the global page-work maximum.
    std::uint32_t work_items{128U};
    /// True for consumers and false for dependencies; continuation must match the initial direction.
    bool forward{true};
};

/// One bounded slice page whose edges and call-context records append to earlier pages in sequence.
struct GlobalDfgSlicePage final {
    /// Newly discovered nodes, edges, alternatives, and frontiers; visited-state count and completeness are cumulative.
    GlobalDfgSliceResult result;
    /// Cursor for the next worklist page; absent when exhausted or retention limits prevent continuation.
    std::optional<GlobalDfgSliceCursor> next_cursor;
    /// True while exact pending states remain, including when bounded retention prevents another cursor.
    bool has_more{};
    /// Newly expanded unique top-level worklist states, excluding nested resolver summary states.
    std::size_t work_items_processed{};
    /// Nonempty when pending states remain but bounded cursor retention is unavailable.
    std::string continuation_unavailable_reason;
};

/// Appends one slice page to its aggregate so context IDs can be reconstructed across page boundaries.
/// @param aggregate Result receiving this page's newly discovered records and cumulative status.
/// @param page Page returned by the same cursor session, in its original page order.
/// @return No value; append every page in order before materializing route IDs referenced by its edges.
inline void append_global_dfg_slice_page(GlobalDfgSliceResult& aggregate, const GlobalDfgSlicePage& page) {
    aggregate.nodes.insert(aggregate.nodes.end(), page.result.nodes.begin(), page.result.nodes.end());
    aggregate.edges.insert(aggregate.edges.end(), page.result.edges.begin(), page.result.edges.end());
    aggregate.alternatives.insert(aggregate.alternatives.end(), page.result.alternatives.begin(),
                                  page.result.alternatives.end());
    aggregate.frontiers.insert(aggregate.frontiers.end(), page.result.frontiers.begin(), page.result.frontiers.end());
    aggregate.call_contexts.insert(aggregate.call_contexts.end(), page.result.call_contexts.begin(),
                                  page.result.call_contexts.end());
    aggregate.frontiers_truncated = aggregate.frontiers_truncated || page.result.frontiers_truncated;
    aggregate.incomplete = aggregate.incomplete || page.result.incomplete;
    if (aggregate.incomplete_reason.empty())
        aggregate.incomplete_reason = page.result.incomplete_reason;
    aggregate.visited_states = page.result.visited_states;
    aggregate.summary_cache_hits = page.result.summary_cache_hits;
    aggregate.target_snapshot_version = page.result.target_snapshot_version;
}

/// Reconstructs one exact outer-to-inner call chain from a slice result's interned route table.
/// @param result Slice result owning the result-local route table.
/// @param call_context_id Route ID stored on an edge/frontier; zero means the empty root route.
/// @return Complete call-site sequence, or no value for an invalid/corrupt route ID or parent chain.
[[nodiscard]] inline std::optional<std::vector<GlobalDfgCallSiteId>> materialize_slice_call_context(
    const GlobalDfgSliceResult& result, std::uint32_t call_context_id) {
    std::vector<GlobalDfgCallSiteId> route;
    if (call_context_id == 0U)
        return route;
    auto current = call_context_id;
    for (std::size_t remaining = result.call_contexts.size(); current != 0U && remaining > 0U; --remaining) {
        if (current > result.call_contexts.size())
            return std::nullopt;
        const auto& frame = result.call_contexts[current - 1U];
        if (frame.id != current || frame.parent_id >= current || frame.depth == 0U)
            return std::nullopt;
        route.push_back(frame.call_site);
        current = frame.parent_id;
    }
    if (current != 0U)
        return std::nullopt;
    std::ranges::reverse(route);
    return route;
}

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
    /// Bounded locations, contexts, and bit ranges where transparent propagation could not continue soundly.
    std::vector<GlobalDfgTraversalFrontier> frontiers;
    /// True when the frontier cap omitted additional distinct stopping points.
    bool frontiers_truncated{};
    /// True when a cycle, state/call budget, alias, memory frontier, or unsupported model limits exploration.
    bool incomplete{};
    /// Stable reason describing the first incomplete frontier, empty for a complete traversal.
    std::string incomplete_reason;
    /// Number of distinct node/range/guard/call-context states examined.
    std::size_t visited_states{};
    /// Coherent target-link snapshot used by all cross-function transitions.
    std::uint64_t target_snapshot_version{};
};

/// Opaque service-local continuation for one resumable semantic value-flow traversal.
struct GlobalDfgValueFlowCursor final {
    /// Service-instance nonce prevents a cursor from accidentally addressing another service's session.
    std::uint64_t service_instance{};
    /// Session identity allocated by the owning service and never persisted across process restarts.
    std::uint64_t session_identity{};
    /// Target-link snapshot captured before semantic worklist expansion began.
    std::uint64_t target_snapshot_version{};
    /// Direction captured on the first page; continuation requests must preserve it.
    bool forward{};
    /// Next node position to return, independent of transition paging.
    std::uint64_t next_node_index{};
    /// Next transition position to return in deterministic worklist discovery order.
    std::uint64_t next_transition_index{};
    /// Next structured frontier position to return in deterministic worklist discovery order.
    std::uint64_t next_frontier_index{};
    /// Exact next work-page sequence; older copies cannot replay a consumed checkpoint.
    std::uint64_t page_sequence{};
};

/// Maximum number of nodes and transitions returned for each collection in one value-flow page.
inline constexpr std::uint32_t global_dfg_max_value_flow_page_size = 4096U;

/// Maximum distinct semantic value-flow states expanded by one resumable page request.
inline constexpr std::uint32_t global_dfg_max_value_flow_page_work_items = 4096U;

/// Starts or continues a bounded view over a contextual value-flow result.
struct GlobalDfgValueFlowPageRequest final {
    /// Required only on the first page; continuation pages use the pinned cursor's original value and contexts.
    std::optional<GlobalDfgValueFlowOrigin> origin;
    /// Cursor returned by the preceding page; mutually exclusive with origin.
    std::optional<GlobalDfgValueFlowCursor> cursor;
    /// Optional upstream coverage limit discovered before traversal begins; the service retains it as an explicit
    /// frontier through every page so clients cannot mistake a partially restored call graph for a complete search.
    std::optional<std::string> query_preparation_incomplete_reason;
    /// Shared call, alias, state, and revision limits used only when origin starts a new traversal.
    GlobalDfgValueFlowPolicy policy;
    /// Number of nodes and transitions returned independently, constrained by the global page-size maximum.
    std::uint32_t limit{128U};
    /// Maximum unique semantic states expanded by this request before yielding; continuations retain prior work.
    std::uint32_t work_items{128U};
    /// True for consumers and false for dependency origins; continuation must match the initial direction.
    bool forward{true};
};

/// Returns one bounded page of contextual nodes and semantic value-flow transitions.
struct GlobalDfgValueFlowPage final {
    /// Graph values discovered by the resumed semantic worklist, in deterministic discovery order.
    std::vector<GlobalDfgNodeRef> nodes;
    /// Context-preserving transitions in deterministic discovery order; range maps and call routes stay intact.
    std::vector<GlobalDfgValueFlowTransition> transitions;
    /// Structured bounded frontiers including node, guard, call chain, and range context.
    std::vector<GlobalDfgTraversalFrontier> frontiers;
    /// True when the result's frontier cap omitted additional distinct stopping points.
    bool frontiers_truncated{};
    /// Cursor for another page; absent when the result is exhausted or retention limits prevent continuation.
    std::optional<GlobalDfgValueFlowCursor> next_cursor;
    /// Cumulative canonical node count discovered so far; final on the page where work completes.
    std::uint64_t total_node_count{};
    /// Cumulative semantic transition count discovered so far; final on the page where work completes.
    std::uint64_t total_transition_count{};
    /// Cumulative structured frontier count discovered so far; final on the page where work completes.
    std::uint64_t total_frontier_count{};
    /// True when the underlying value-flow traversal itself reached an unsupported or bounded frontier.
    bool incomplete{};
    /// Stable reason from the underlying traversal, empty when the traversal completed completely.
    std::string incomplete_reason;
    /// Nonempty when additional pages exist but the bounded session cache could not retain the result.
    std::string continuation_unavailable_reason;
    /// Cumulative number of distinct semantic states examined by this traversal.
    std::size_t visited_states{};
    /// Snapshot used by every transition, call route, and guard in this page sequence.
    std::uint64_t target_snapshot_version{};
    /// True when exact pending semantic work remains after this page, including pages with no new records.
    bool has_more{};
    /// Unique semantic states expanded during this request, excluding duplicate or nested resolver states.
    std::size_t work_items_processed{};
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

/// Identifies whether tag evidence comes from a guarded read or an exact current memory version.
enum class GlobalDfgDiscriminatorEvidenceKind : std::uint8_t {
    /// A typed branch comparison directly observes the candidate tag LOAD value.
    guarded_load_comparison,
    /// A bounded memory query proves one exact reaching STORE value is current at the field access.
    exact_reaching_store,
};

/// Describes one tag comparison or current-state fact linked to an object field access.
struct GlobalDfgDiscriminatorEvidence final {
    /// Function graph containing the guarded object field access.
    FunctionKey function;
    /// Field access whose local or contextual predicate supplies evidence.
    GlobalDfgId field_access{};
    /// LOAD compared by a guard, or the exact reaching STORE that establishes current state.
    std::optional<GlobalDfgId> discriminator_access;
    /// Function that owns discriminator_access when the tag is observed in a caller context.
    std::optional<FunctionKey> discriminator_function;
    /// Compared constant or current-state constant when it is statically established.
    std::optional<std::uint64_t> discriminator_value;
    /// Byte offset of the discriminator field relative to the candidate base.
    std::optional<std::int64_t> discriminator_offset;
    /// Local or caller-context predicate supporting the candidate interpretation.
    std::string guard{"unknown"};
    /// True when the evidence uses a shared machine-derived object base.
    bool same_object_proven{};
    /// True when this is caller-context evidence rather than a local graph fact.
    bool contextual{};
    /// Distinguishes historical branch comparison evidence from a proven current memory-state value.
    GlobalDfgDiscriminatorEvidenceKind kind{GlobalDfgDiscriminatorEvidenceKind::guarded_load_comparison};
    /// Resolver certainty for a current-state value; comparison-only evidence leaves this unknown.
    GlobalDfgProofState state_certainty{GlobalDfgProofState::unknown};
    /// Certainty of this STORE as one member of the complete current-state alternative set.
    GlobalDfgProofState state_alternative_certainty{GlobalDfgProofState::unknown};
    /// Exact resolver path that carries a reaching STORE; the ordinary guard remains branch-history evidence.
    std::string state_guard{"unknown"};
    /// Ordered invocation predicates retained by the memory resolver for this current-state STORE route.
    std::vector<GlobalDfgInvocationGuard> state_call_context_guards;
    /// True when every memory alternative at the access was resolved and agrees on the current value.
    bool state_alternatives_complete{};
    /// Ordered call-site and local graph provenance supporting the observation.
    std::vector<GlobalDfgNodeRef> provenance;
    /// Call-site chain whose guards and object binding produced this contextual observation.
    std::vector<GlobalDfgCallSiteId> context_call_chain;
};

/// Summarizes repeated machine field offsets without converting layout evidence into a source hierarchy claim.
struct GlobalDfgSharedLayoutObservation final {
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
    /// Shared field-layout observations derived from separately retained evidence contexts.
    std::vector<GlobalDfgSharedLayoutObservation> shared_layout_observations;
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
    /// True when the call boundary has a manual or producer-owned target overlay.
    bool explicit_overlay{};
    /// True while an unlisted target or unresolved candidate effect remains possible.
    bool residual_unknown{true};
    /// Target-set revision captured with the candidate lists.
    std::uint64_t version{};
    /// Last producer sequence accepted for this row, when updates use the ordered mutation contract.
    std::optional<std::uint64_t> source_change_sequence;
};

/// Carries one call-target fact owned by a replaceable analysis producer rather than the canonical graph.
struct GlobalDfgAnalysisCallTargetFact final {
    /// Stable call-boundary identity owned by the currently installed caller graph.
    std::string call_site;
    /// Candidate function identities whose bodies may already be installed.
    std::vector<FunctionKey> candidates;
    /// Candidate entry addresses retained while matching function bodies are pending or unavailable.
    std::vector<Address> candidate_entries;
    /// True while the producer cannot prove that its listed candidates are exhaustive.
    bool residual_unknown{true};

    /// Compares every durable target fact so overlays and snapshots can validate canonical row order.
    friend bool operator==(const GlobalDfgAnalysisCallTargetFact&,
                           const GlobalDfgAnalysisCallTargetFact&) = default;
};

/// Supplies one immutable, isolated set of dynamically discovered targets to a family of Global DFG queries.
/// The overlay is pinned to a base target revision and has an independent epoch, so one analysis can refine CALLIND
/// relations without publishing into or observing another analysis producer's mutable registry rows.
struct GlobalDfgQueryAnalysisTargetOverlay final {
    /// Stable nonempty identity for telemetry and cache separation; it is not an object address.
    std::string session_identity;
    /// Shared service target snapshot on which every call-site row was computed.
    std::uint64_t source_target_snapshot_version{};
    /// Monotone revision local to this immutable query view; changed rows require a larger epoch.
    std::uint64_t epoch{};
    /// Sorted rows keyed by stable call-site identity for logarithmic lookup during traversal.
    std::map<std::string, GlobalDfgAnalysisCallTargetFact, std::less<>> facts_by_call_site;
    /// Reverse candidate index keyed by function entry so interprocedural consumers can find query-local callers
    /// without rescanning every target fact. Producers rebuild this derived map after changing fact rows.
    std::map<Address, std::vector<GlobalDfgCallSiteId>> call_sites_by_candidate_entry;
};

/// Rebuilds the derived reverse index for one query-target view before it is published as an immutable epoch.
/// @param overlay Mutable overlay whose call-site facts are complete for its next published epoch.
/// @return No value; candidate function identities and pending entry addresses map to sorted unique call sites.
/// @sideeffects Replaces only `call_sites_by_candidate_entry`; canonical target rows and session identity are unchanged.
inline void rebuild_global_dfg_query_target_reverse_index(GlobalDfgQueryAnalysisTargetOverlay& overlay) {
    overlay.call_sites_by_candidate_entry.clear();
    for (const auto& [site, fact] : overlay.facts_by_call_site) {
        for (const auto& candidate : fact.candidates)
            overlay.call_sites_by_candidate_entry[candidate.entry].push_back(site);
        for (const auto& entry : fact.candidate_entries)
            overlay.call_sites_by_candidate_entry[entry].push_back(site);
    }
    for (auto& [entry, sites] : overlay.call_sites_by_candidate_entry) {
        static_cast<void>(entry);
        std::ranges::sort(sites);
        sites.erase(std::unique(sites.begin(), sites.end()), sites.end());
    }
}

/// Bounds exact direct-call target addresses that a query overlay can prove memory-write-free.
inline constexpr std::size_t global_dfg_query_no_write_call_target_limit{65536U};

/// Carries query-scoped region coordinates and memory no-write effects without changing installed graphs.
/// Coordinates are keyed by function, graph revision, and access identity so a stale local operation can never reuse
/// the memory meaning from a replaced body. Process/TLS coordinates may cross ordinary call summaries subject to
/// their own runtime-instance semantics. An activation owner marks a stack coordinate that is valid for root queries
/// in that function; the resolver rejects cross-function and nested-call use unless an exact pointer binding rebases
/// the query onto a caller-owned object or an exact call/stack transform creates a query-local activation binding.
/// A nested call may also preserve root-local history only when this exact query overlay includes a no-write contract
/// for that call's complete direct target. Otherwise the resolver returns
/// `stack_frame_activation_context_unavailable`. Owner-bound stack coordinates are valid for a root query in their
/// owner function; crossing into a callee requires an exact pointer-argument or entry-SP rebasing. The transient
/// binding records the exact owner-to-current call path and translated entry-SP displacement; it is query-local and
/// is not a runtime frame token. Static overlay rows remain activation-agnostic, so nested stack alias decisions use
/// the translated physical stack coordinate and preserve Unknown when that proof is unavailable. A producer should
/// publish a coordinate only when its region support is retained; incomplete or non-singleton targets must keep
/// `complete_single_target` false.
struct GlobalDfgQueryAnalysisMemoryOverlay final {
    /// Stable nonempty identity used with `epoch` for query-cache isolation and telemetry correlation. Equal identity
    /// and epoch pairs must denote the same immutable access rows and memory-effect contracts.
    std::string session_identity;
    /// Global DFG target/graph snapshot on which all access coordinates were computed.
    std::uint64_t source_target_snapshot_version{};
    /// Monotone revision local to the immutable memory view; changed rows require a new identity or larger epoch.
    std::uint64_t epoch{};
    /// Sorted access-to-region rows for logarithmic lookup in local memory resolution.
    std::map<GlobalDfgMemoryAccessRef, GlobalDfgMemoryRegionCoordinate, GlobalDfgMemoryAccessRefLess>
        ranges_by_access;
    /// Number of exact owner-bound function-frame access rows admitted to this bounded overlay, including recursive
    /// functions whose coordinates remain restricted to root queries and exact call-argument rebasing.
    std::uint64_t stack_frame_binding_count{};
    /// Eligible stack access rows omitted after the explicit overlay budget was reached.
    std::uint64_t stack_frame_binding_omitted_count{};
    /// Exact direct-call targets whose complete memory-write effect is proven empty for this query epoch.
    /// This narrows memory-state queries only; it says nothing about register clobbers, returns, exceptions, object
    /// lifetime, or indirect/residual targets. Targets are absolute machine addresses from the pinned image revision.
    std::vector<Address> no_write_call_targets;
};

/// Immutable target and image snapshot shared by queries belonging to one analysis session.
/// The service identity rejects same-counter snapshots from another repository instance, while both revisions make
/// graph/call mutations and image-byte replacements visible as stale-environment conflicts. Analysis overlays are
/// retained with the snapshot so every query in one epoch sees identical contextual target and memory facts.
struct GlobalDfgQueryTargetEnvironment final {
    /// Stable nonempty query-session identity used for diagnostics and cache separation.
    std::string session_identity;
    /// Process-local service identity copied from the inventory page; zero is never a valid bound identity.
    std::uint64_t service_instance{};
    /// Coherent graph and call-target revision captured by the first inventory page.
    std::uint64_t target_snapshot_version{};
    /// Static-image bytes and relocation revision captured by the same inventory snapshot.
    std::uint64_t machine_data_snapshot_version{};
    /// Immutable contextual target alternatives for this analysis epoch, when the producer has them.
    std::shared_ptr<const GlobalDfgQueryAnalysisTargetOverlay> analysis_target_overlay;
    /// Immutable semantic memory coordinates for this analysis epoch, when the producer has them.
    std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay> memory_region_overlay;
};

/// Copies one immutable query environment into the policy's legacy precondition fields for compatibility.
/// @param environment Target/image revisions and optional overlays captured from one inventory snapshot.
/// @return None; the policy retains the environment and mirrors its identity and overlays for existing query paths.
/// @sideeffects Replaces any previously bound environment and its mirrored revision/overlay preconditions.
inline void GlobalDfgQueryPolicy::bind_target_environment(
    std::shared_ptr<const GlobalDfgQueryTargetEnvironment> environment) {
    target_environment = std::move(environment);
    if (!target_environment) {
        expected_service_instance.reset();
        expected_target_snapshot_version.reset();
        analysis_target_overlay.reset();
        memory_region_overlay.reset();
        return;
    }
    expected_service_instance = target_environment->service_instance;
    expected_target_snapshot_version = target_environment->target_snapshot_version;
    analysis_target_overlay = target_environment->analysis_target_overlay;
    memory_region_overlay = target_environment->memory_region_overlay;
}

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

/// Pins a bounded set of installed immutable local graphs and the matching call-target coherence revision.
struct GlobalDfgFunctionInventorySnapshot final {
    /// Deterministically ordered immutable function graphs visible at target_snapshot_version when complete.
    /// Incomplete snapshots contain no graph handles so callers cannot mistake a prefix for a whole-program view.
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> functions;
    /// Monotonic service revision changed by graph publication/removal or call-target mutation.
    std::uint64_t target_snapshot_version{};
    /// Machine-data image revision captured under the same service lock as the graph inventory.
    std::uint64_t machine_data_snapshot_version{};
    /// Process-local repository identity that prevents snapshots from being rebound to another service instance.
    std::uint64_t service_instance{};
    /// False when body-count/byte limits are exceeded or the inventory cannot be acquired coherently.
    bool complete{true};
    /// Stable bounded reason for an incomplete compatibility snapshot; empty when `complete` is true.
    std::string incomplete_reason;
};

/// Maximum metadata rows returned by one paged function-inventory request.
inline constexpr std::uint32_t global_dfg_max_function_inventory_page_size = 4096U;

/// Continues one coherent metadata inventory without pinning any local graph body.
struct GlobalDfgFunctionInventoryCursor final {
    /// True after the first page has captured the service revisions and continuation key.
    bool initialized{};
    /// Process-local service identity; prevents a same-revision cursor from crossing service instances.
    std::uint64_t service_instance{};
    /// Opaque deterministic key of the final function returned by the previous page.
    std::string after_function_key;
    /// Target/call revision captured by the first page; later pages must match it exactly.
    std::uint64_t target_snapshot_version{};
    /// Machine-data revision captured by the first page; later pages must match it exactly.
    std::uint64_t machine_data_snapshot_version{};
};

/// Describes one installed graph using bounded metadata rather than a shared graph-body handle.
struct GlobalDfgFunctionInventoryEntry final {
    /// Stable identity required to acquire the graph body separately.
    FunctionKey function;
    /// Process-local body revision required when leasing the graph after enumeration.
    std::uint64_t graph_version{};
    /// Number of canonical Low P-code operations, for capacity planning before leasing.
    std::uint64_t operation_count{};
    /// Number of indexed SSA values, for capacity planning before leasing.
    std::uint64_t value_count{};
    /// Number of normalized memory observations available on the body.
    std::uint64_t memory_access_count{};
    /// Number of call-boundary records available on the body.
    std::uint64_t call_boundary_count{};
    /// Opaque stable ordering key to copy into the next cursor.
    std::string continuation_key;
};

/// One bounded page from a revision-pinned function inventory.
struct GlobalDfgFunctionInventoryPage final {
    /// Metadata rows in deterministic continuation-key order.
    std::vector<GlobalDfgFunctionInventoryEntry> functions;
    /// Total functions in the captured inventory, even when only one page is returned.
    std::uint64_t total_function_count{};
    /// Coherent target/call revision captured with this page.
    std::uint64_t target_snapshot_version{};
    /// Coherent static-image revision captured with this page.
    std::uint64_t machine_data_snapshot_version{};
    /// Process-local repository identity required to bind a query target environment.
    std::uint64_t service_instance{};
    /// Cursor for the next page; absent means the inventory is exhausted.
    std::optional<GlobalDfgFunctionInventoryCursor> next_cursor;
};

/// Bounds one inventory page and optionally continues a previously captured snapshot.
struct GlobalDfgFunctionInventoryPageRequest final {
    /// Cursor returned by the preceding page, or a default cursor for the first page.
    GlobalDfgFunctionInventoryCursor cursor;
    /// Requested metadata rows, constrained by global_dfg_max_function_inventory_page_size.
    std::uint32_t limit{256U};
};

/// Classifies how a checked data-image relocation computes its stored value.
enum class GlobalDfgRelocationKind : std::uint8_t {
    /// The relocated word is the target address plus the signed addend.
    absolute,
    /// The relocated word is the target address minus the relocation place plus the signed addend.
    relative_to_place,
    /// The relocated word is the target address minus the image base plus the signed addend.
    image_relative,
    /// The loader-specific expression is unavailable, so the stored bytes cannot be resolved as a pointer.
    unknown
};

/// Describes one immutable memory-image region and its exact loader access metadata.
struct GlobalDfgMachineDataRegion final {
    /// First address represented by bytes; each byte maps to the following address in this same space.
    Address start;
    /// Exact file/image bytes supplied by the owning loader, without zero-filling unmapped gaps.
    std::vector<std::uint8_t> bytes;
    /// True when the image marks this region non-writable; it still does not prove runtime immutability.
    bool read_only{};
    /// True when the region is executable in the image mapping.
    bool executable{};
    /// Optional byte order for data interpreted from this region; absence must not be guessed by consumers.
    std::optional<bool> memory_big_endian;
    /// Whether image permissions allow ordinary reads; defaults to readable for legacy in-memory fixtures.
    bool readable{true};
};

/// Preserves loader relocation semantics separately from the placeholder bytes at the relocation site.
struct GlobalDfgMachineDataRelocation final {
    /// Address of the first relocated byte in the mapped image.
    Address place;
    /// Number of contiguous bytes occupied by this relocation expression.
    std::uint8_t width_bytes{};
    /// Known target address, omitted when the loader could not resolve the relocation symbol.
    std::optional<Address> target;
    /// Signed loader addend applied after the selected relocation expression.
    std::int64_t addend{};
    /// Formula class required to interpret target and addend without guessing from placeholder bytes.
    GlobalDfgRelocationKind kind{GlobalDfgRelocationKind::unknown};

    /// Compares the exact loader expression used in the mapped image.
    /// @param left First relocation record.
    /// @param right Second relocation record.
    /// @return True only when place, width, target, addend, and formula are identical.
    friend bool operator==(const GlobalDfgMachineDataRelocation&, const GlobalDfgMachineDataRelocation&) = default;
};

/// Describes one mapped image region by content digest and access metadata without exposing its bytes.
struct GlobalDfgMachineDataRegionIdentity final {
    /// First address represented by the exact byte region in the current image mapping.
    Address start;
    /// Number of bytes covered by this region; adjacent regions remain separate observations.
    std::uint64_t size_bytes{};
    /// SHA-256 digest of the exact region bytes, independent of address and permissions.
    std::string content_id;
    /// Digest after zero-filling relocation slots so image bytes can be compared across load-base changes.
    /// The relocation expressions remain separate facts and must be included by consumers that derive image IDs.
    std::string relocation_normalized_content_id;
    /// Whether the image marks the region non-writable; this does not prove runtime immutability.
    bool read_only{};
    /// Whether the image marks the region executable.
    bool executable{};
    /// Optional data byte order supplied by the loader for this exact region.
    std::optional<bool> memory_big_endian;
    /// Whether the image permissions allow ordinary reads.
    bool readable{true};

    /// Compares every digest and range fact represented by the metadata-only row.
    friend bool operator==(const GlobalDfgMachineDataRegionIdentity&,
                           const GlobalDfgMachineDataRegionIdentity&) = default;
};

/// Pins the complete machine-data inventory currently published by one Global DFG service instance.
/// The rows cover every region and relocation stored by this service, not necessarily every byte of an executable
/// image. Consumers must compare the rows with their module mappings before claiming whole-image coverage.
struct GlobalDfgMachineDataManifest final {
    /// Monotone service-local revision used only to reject races during a larger semantic build.
    std::uint64_t snapshot_version{};
    /// Content digest of all exact region bytes, range metadata, read/write/execute permissions, byte order, and relocations.
    std::string content_id;
    /// Sum of all published region bytes; regions are validated non-overlapping before publication.
    std::uint64_t mapped_byte_count{};
    /// True only when the provider supplied an exhaustive relocation inventory for these mapped bytes.
    /// Region normalized digests are authoritative for ASLR identity only while this flag is true.
    bool relocation_inventory_complete{true};
    /// Canonically address-sorted region identities; no source bytes are retained in this return value.
    std::vector<GlobalDfgMachineDataRegionIdentity> regions;
    /// Canonically address-sorted loader relocation expressions stored with the regions.
    std::vector<GlobalDfgMachineDataRelocation> relocations;

    /// Compares deterministic inventory facts while including the service-local pin version.
    friend bool operator==(const GlobalDfgMachineDataManifest&, const GlobalDfgMachineDataManifest&) = default;
};

/// Identifies one contiguous mapped part of a checked read without inventing bytes for gaps.
struct GlobalDfgMachineDataChunk final {
    /// Byte offset from the requested read start where this contiguous chunk begins.
    std::uint32_t request_offset{};
    /// Exact mapped bytes copied from one image region.
    std::vector<std::uint8_t> bytes;
    /// Image read-only attribute of the region containing this chunk.
    bool read_only{};
    /// Image executable attribute of the region containing this chunk.
    bool executable{};
    /// Optional byte order supplied by the loader; missing layout prevents scalar pointer interpretation.
    std::optional<bool> memory_big_endian;
    /// Whether the mapped image region permits ordinary reads.
    bool readable{true};
};

/// Returns byte coverage and relocation provenance for one bounded machine-data request.
struct GlobalDfgMachineDataReadResult final {
    /// Address-space-qualified first byte requested by the caller.
    Address start;
    /// Number of requested bytes, including any unmapped gaps.
    std::uint32_t requested_size{};
    /// Machine-data snapshot revision under which all chunks and relocations were read.
    std::uint64_t snapshot_version{};
    /// Whether the returned relocation list exhaustively describes every relocation overlapping this read.
    /// An empty list cannot prove an ordinary absolute pointer when this flag is false.
    bool relocation_inventory_complete{true};
    /// Exact mapped chunks ordered by request offset; missing spans are deliberately absent.
    std::vector<GlobalDfgMachineDataChunk> chunks;
    /// Relocations whose storage overlaps the requested byte interval.
    std::vector<GlobalDfgMachineDataRelocation> relocations;
    /// Number of requested bytes covered by chunks, counted without duplicating overlaps.
    std::uint32_t mapped_byte_count{};
    /// True only when every requested byte is mapped, readable, and free of overlap ambiguity.
    bool complete{};
};

/// Bounds one read and optionally requires an exact machine-data revision.
struct GlobalDfgMachineDataReadPolicy final {
    /// Maximum requested bytes accepted by one query; keeps untrusted ranges from causing large allocations.
    std::uint32_t maximum_bytes{4096U};
    /// Optional version captured with the program inventory; a mismatch returns a stale-revision error.
    std::optional<std::uint64_t> expected_snapshot_version;
};

/// Supplies a stable digest-only machine-data manifest and bounded reads without loading whole image regions.
/// Implementations must keep the returned snapshot immutable for their lifetime and reject stale read pins.
class IGlobalDfgMachineDataProvider {
public:
    virtual ~IGlobalDfgMachineDataProvider() = default;

    /// Returns the provider's immutable snapshot identity used by Global DFG cursor and query pins.
    [[nodiscard]] virtual std::uint64_t snapshot_version() const noexcept = 0;

    /// Returns the complete metadata inventory without returning mapped bytes.
    [[nodiscard]] virtual Result<GlobalDfgMachineDataManifest> get_machine_data_manifest(
        std::optional<std::uint64_t> expected_snapshot_version = {}) const = 0;

    /// Reads one bounded address range and preserves gaps, permissions, byte order, and relocation facts.
    [[nodiscard]] virtual Result<GlobalDfgMachineDataReadResult> read_machine_data(
        const Address& start, std::uint32_t size, GlobalDfgMachineDataReadPolicy policy = {}) const = 0;

};

/// Portable rebuild input for an isolated service instance; contains no native pointers or derived graph handles.
struct GlobalDfgPortableSnapshot final {
    /// Snapshot schema version used by the deterministic JSON codec.
    std::uint32_t schema_version{6U};
    /// Raw function snapshots in canonical function-key order when serialized.
    std::vector<GlobalDfgFunctionInput> functions;
    /// Service default retained so later function builds after restore use the same optional convention policy.
    std::optional<recode::core::AbiCallingConventionProfile> default_calling_convention_profile;
    /// Explicit target overlays addressed by caller instruction and Low P-code ordinal.
    std::vector<GlobalDfgPortableCallTargetSet> call_targets;
    /// Checked image bytes and relocation records required to reproduce read-only machine-data queries.
    std::vector<GlobalDfgMachineDataRegion> machine_data_regions;
    /// Loader relocation expressions paired with the image regions above.
    std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations;
};

/// Provides independent Low P-code graph construction and virtual interprocedural queries.
class IGlobalDataFlowService {
public:
    /// Releases a service implementation through the backend-independent contract.
    virtual ~IGlobalDataFlowService() = default;

    /// Builds and publishes one immutable local graph from the supplied Low P-code snapshot.
    /// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
    /// @return A handle to the published function-local graph.
    /// @errors Returns an input diagnostic when addresses, P-code operands, or body identity are invalid, or
    ///         resource_unavailable if the service cannot reserve an external pin for the returned body.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgLocalGraph>> build_function(
        const GlobalDfgFunctionInput& input) = 0;

    /// Restores one immutable graph at the exact revision recorded by a durable DFG generation.
    /// @param input Canonical Low P-code snapshot whose body revision is the persisted graph revision.
    /// @param expected_graph_revision Exact local revision selected by the generation-pinned repository.
    /// @param source_body_revision Original caller-assigned revision retained separately from the graph revision.
    /// @return A graph handle retaining the supplied revision and stable value/operation identities.
    /// @errors Returns invalid_argument for a zero or mismatched revision, conflict if a different revision of this
    ///         function is already installed, or the ordinary build/storage diagnostic. This operation is reserved
    ///         for durable graph restoration; new source publications must use `build_function`.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgLocalGraph>> restore_function_at_revision(
        const GlobalDfgFunctionInput& input, std::uint64_t expected_graph_revision,
        std::uint64_t source_body_revision) = 0;

    /// Builds and publishes a coherent batch of isolated function graphs with one cross-function index refresh.
    /// @param inputs Function metadata, decoded instruction flow, and Low P-code machine facts to stage together.
    /// @return Graph handles in input order; an empty batch is a successful no-op.
    /// @errors Returns invalid_argument for duplicate function identities and the first input/build diagnostic, or
    ///         resource_unavailable if the complete result cannot reserve external pins; no graph or target relation
    ///         from the batch is published when staging or pin reservation fails.
    [[nodiscard]] virtual Result<std::vector<std::shared_ptr<const GlobalDfgLocalGraph>>> build_functions(
        std::span<const GlobalDfgFunctionInput> inputs) = 0;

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
    /// @return The immutable graph handle, or a typed not-found/external-pin-budget diagnostic.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgLocalGraph>> get_local_graph(
        const FunctionKey& function, std::optional<std::uint64_t> expected_graph_version = {}) const = 0;

    /// Acquires one move-only graph-body lease subject to the service's configured active-lease limit.
    /// @param function Stable function identity of the graph to lease.
    /// @param expected_graph_version Optional inventory revision that must still be installed.
    /// @param policy Allows bulk consumers to replace per-function spans with aggregate telemetry.
    /// @return Immutable graph access whose lifetime returns one slot to the bounded lease budget.
    /// @errors Returns resource_unavailable for a missing graph or exhausted lease/external-pin budget and
    ///         invalid_argument for a stale expected graph revision. Release the lease by moving it out of scope
    ///         before acquiring more bodies.
    [[nodiscard]] virtual Result<GlobalDfgLocalGraphLease> lease_local_graph(
        const FunctionKey& function, std::optional<std::uint64_t> expected_graph_version = {},
        GlobalDfgGraphLeasePolicy policy = {}) const = 0;

    /// Returns all installed local graphs when they fit the configured compatibility snapshot budgets.
    /// @return Immutable function inventory and target revision suitable for bounded automatic discovery.
    /// @errors Returns an incomplete snapshot with no graph handles when graph-count/byte limits or the shared
    /// external-pin budget are exceeded, a body is unavailable, or the inventory changes during acquisition. Use
    /// metadata pages and scoped leases for larger inventories; allocation failure follows the process policy.
    [[nodiscard]] virtual GlobalDfgFunctionInventorySnapshot get_function_inventory_snapshot() const = 0;

    /// Returns one revision-pinned page of graph metadata without copying or retaining body handles.
    /// @param request Page size and continuation returned by the prior page, if any.
    /// @return Deterministically ordered metadata, snapshot revisions, total count, and optional continuation.
    /// @errors Returns invalid_argument for malformed cursors or page sizes and conflict when a cursor belongs to
    /// another service instance or source revisions change between pages. Use get_local_graph(entry.function,
    /// entry.graph_version) to acquire one body.
    [[nodiscard]] virtual Result<GlobalDfgFunctionInventoryPage> get_function_inventory_page(
        const GlobalDfgFunctionInventoryPageRequest& request = {}) const = 0;

    /// Atomically replaces the read-only image bytes and relocation expressions visible to analysis clients.
    /// @param regions Non-overlapping address ranges with exact mapped image bytes and permissions.
    /// @param relocations Non-overlapping relocation expressions contained by one supplied region.
    /// @return New machine-data snapshot version after validation and publication.
    /// @errors Returns invalid_argument when ranges overlap, overflow, or carry invalid relocation spans.
    [[nodiscard]] virtual Result<std::uint64_t> replace_machine_data(
        std::vector<GlobalDfgMachineDataRegion> regions,
        std::vector<GlobalDfgMachineDataRelocation> relocations = {}) = 0;

    /// Returns the complete published machine-data inventory as digests and relocation metadata, without bytes.
    /// @param expected_snapshot_version Optional revision captured with the function inventory for coherence.
    /// @return Stable range/content identities for every stored region plus the exact machine-data snapshot pin.
    /// @errors Returns invalid_argument when the current image revision differs from the requested pin.
    [[nodiscard]] virtual Result<GlobalDfgMachineDataManifest> get_machine_data_manifest(
        std::optional<std::uint64_t> expected_snapshot_version = {}) const = 0;

    /// Reads mapped machine-data bytes without filling unmapped gaps or resolving unknown relocation formulas.
    /// @param start First address in the read range.
    /// @param size Requested byte count; must be nonzero and within policy.maximum_bytes.
    /// @param policy Optional image revision pin and allocation bound.
    /// @return Covered chunks, overlapping relocations, and a flag requiring both complete coverage and read permission.
    /// @errors Returns invalid_argument for invalid bounds or stale image revisions that must be refreshed.
    [[nodiscard]] virtual Result<GlobalDfgMachineDataReadResult> read_machine_data(
        const Address& start, std::uint32_t size, GlobalDfgMachineDataReadPolicy policy = {}) const = 0;

    /// Atomically replaces the project-backed machine-data snapshot used by subsequent manifest and range queries.
    /// Active readers already in progress retain their shared provider instance and finish against the version they
    /// pinned before replacement.
    /// @param provider Immutable metadata snapshot with bounded on-demand byte access and a newer source revision.
    /// @return New service-local machine-data snapshot version.
    /// @errors Returns invalid_argument for a missing provider, conflict for a stale source revision, or the
    ///         provider's manifest validation error.
    [[nodiscard]] virtual Result<std::uint64_t> replace_machine_data_provider(
        std::shared_ptr<IGlobalDfgMachineDataProvider> provider) = 0;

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

    /// Atomically replaces every derived call-target fact owned by one analysis producer.
    /// @param producer_id Stable nonempty owner identity used for deterministic replacement and retraction.
    /// @param facts Complete current producer output; an empty vector retracts all of that producer's facts.
    /// @return Monotone service-wide target revision, unchanged for an identical replay.
    /// @errors Returns invalid_argument for an empty producer or duplicate call sites, and resource_unavailable
    ///         when any fact references a call site that is not installed. No facts change on validation failure.
    [[nodiscard]] virtual Result<std::uint64_t> replace_analysis_call_targets(
        std::string producer_id, std::vector<GlobalDfgAnalysisCallTargetFact> facts) = 0;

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
    /// @errors Returns resource_unavailable when the call boundary is not installed, invalid_argument for a
    ///         malformed analysis target view, and conflict when its pinned target revision is stale.
    [[nodiscard]] virtual Result<GlobalDfgCallTargetSnapshot> get_call_targets(
        std::string_view call_site, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Reads one call boundary and its target set without scanning the installed function inventory.
    /// @param call_site Stable call-site identity returned by the owning local graph.
    /// @return Caller revision, exact local boundary, candidate target row, and global target-set revision.
    /// @errors Returns resource_unavailable when the call boundary is not installed, invalid_argument for a
    ///         malformed analysis target view, and conflict when its pinned target revision is stale.
    [[nodiscard]] virtual Result<GlobalDfgCallSiteSnapshot> get_call_site_snapshot(
        std::string_view call_site, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Resolves the value in one function immediately before or after a local operation.
    /// @param function Graph identity that owns point.
    /// @param point Local operation and before/after selection.
    /// @param location Register, stack, or memory-content location requested lazily.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Guarded symbolic alternatives including implicit entries or unknown effects when needed.
    /// @errors Returns not_found when the function or operation identity is absent, invalid_argument for a malformed
    ///         analysis target view, and conflict for a stale target view or pinned revision.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_value_at(
        const FunctionKey& function, GlobalDfgProgramPoint point, GlobalDfgLocation location,
        GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Resolves caller pre-call state for a storage location requested by the callee.
    /// @param call_site Stable call boundary being queried.
    /// @param callee_location Storage slice requested at the callee entry.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Caller-side alternatives; untouched transit is returned as a symbolic caller entry.
    /// @errors Returns not_found when the call boundary or owning graph is absent, invalid_argument for a malformed
    ///         analysis target view, and conflict for a stale target view or pinned revision.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_call_input(
        std::string_view call_site, GlobalDfgLocation callee_location, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Resolves caller post-call state for a demanded register/stack slice or memory-content location.
    /// @param call_site Stable call boundary whose effects are queried.
    /// @param caller_location Register/stack slice, or an absolute memory-content location requested after the call.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Register alternatives and bounded address-ordered memory fragments from target summaries; residual
    ///         targets, unsupported aliases, and unknown writes remain explicit.
    /// @errors Returns not_found when the call boundary or owning graph is absent, invalid_argument for a malformed
    ///         analysis target view, and conflict for a stale target view or pinned revision.
    [[nodiscard]] virtual Result<GlobalDfgResolutionResult> resolve_call_output(
        std::string_view call_site, GlobalDfgLocation caller_location, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Queries whether raw local operations consume a function's incoming storage bits.
    /// @param function Function whose local input behavior is summarized.
    /// @param storage Exact storage slice being classified.
    /// @param expected_graph_version Optional graph revision pinned by the caller's input identity.
    /// @return A conservative local May/Must/Unknown fact independent of call targets.
    /// @errors Returns not_found when the function graph is absent, invalid_argument for a malformed analysis target
    ///         view, and conflict for a stale target view or pinned revision.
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
    /// @return Matched-context graph nodes and an explicit truncation marker if limited or if the analysis target view
    ///         is malformed or stale (`invalid_analysis_target_overlay` / `stale_analysis_target_overlay`).
    [[nodiscard]] virtual GlobalDfgSliceResult backward_slice(
        GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Traverses several dependency roots with one worklist and one visited-state set.
    /// @param origins Local nodes or shared global-memory ranges whose origins are requested together.
    /// @param policy Shared state, call-depth, alias, and revision limits; expected_graph_version applies to every
    ///        local origin, so cross-revision batches should pin each origin individually instead.
    /// @return Union of matched-context nodes and edges; shared dependency cones are explored once per full context.
    /// @errors Malformed or stale analysis target overlays produce an incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgSliceResult backward_slice_many(
        std::span<const GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Traverses local SSA and indexed call links in the forward consumer direction.
    /// @param origin Local node from which dependent consumers are requested.
    /// @param policy Explicit state, call-depth, and alias budgets.
    /// @return Matched-context graph nodes and an explicit truncation marker if limited or if the analysis target view
    ///         is malformed or stale (`invalid_analysis_target_overlay` / `stale_analysis_target_overlay`).
    [[nodiscard]] virtual GlobalDfgSliceResult forward_slice(
        GlobalDfgSliceOrigin origin, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Traverses several consumer roots with one worklist and one visited-state set.
    /// @param origins Local nodes or shared global-memory ranges whose consumers are requested together.
    /// @param policy Shared state, call-depth, alias, and revision limits; expected_graph_version applies to every
    ///        local origin, so cross-revision batches should pin each origin individually instead.
    /// @return Union of matched-context nodes and edges; shared dependency cones are explored once per full context.
    /// @errors Malformed or stale analysis target overlays produce an incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgSliceResult forward_slice_many(
        std::span<const GlobalDfgSliceOrigin> origins, GlobalDfgQueryPolicy policy = {}) const = 0;

    /// Returns one bounded page from a resumable direction-specific slice worklist.
    /// @param request Exactly one of origin or cursor; cursor pages continue the same pinned graph/target snapshot.
    /// @return Newly discovered slice records and a cursor while exact pending work remains and fits the bounded cache.
    /// @errors Returns invalid_argument for malformed page requests, resource_unavailable for an expired cursor,
    ///         and conflict when a cursor belongs to another service or its pinned snapshot changed.
    [[nodiscard]] virtual Result<GlobalDfgSlicePage> slice_page(const GlobalDfgSlicePageRequest& request) const = 0;

    /// Releases retained worklist state when a client abandons a multi-page slice.
    /// @param cursor Any cursor issued by this service for the session to release.
    /// @return Success after release; releasing an already expired session is idempotent.
    /// @errors Returns conflict when the cursor belongs to another service instance.
    [[nodiscard]] virtual Result<void> release_slice_cursor(const GlobalDfgSliceCursor& cursor) const = 0;

    /// Traverses semantic value flow toward the origins of one selected value range.
    /// @param origin Function-owned data value and optional least-significant-bit ranges to explain.
    /// @param policy State/call limits and optional address, selector, or control dependencies to retain.
    /// @return Operation-hidden transitions with range mappings, transformation semantics, guards, and witnesses.
    /// @errors Invalid, stale, or missing origins and malformed/stale analysis target views are reported as an
    ///         incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgValueFlowResult backward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const = 0;

    /// Traverses semantic value flow toward consumers of one selected value range.
    /// @param origin Function-owned data value and optional least-significant-bit ranges to follow.
    /// @param policy State/call limits and optional address, selector, or control dependencies to retain.
    /// @return Operation-hidden transitions with range mappings, transformation semantics, guards, and witnesses.
    /// @errors Invalid, stale, or missing origins and malformed/stale analysis target views are reported as an
    ///         incomplete result with a stable reason.
    [[nodiscard]] virtual GlobalDfgValueFlowResult forward_value_flow(
        GlobalDfgValueFlowOrigin origin, GlobalDfgValueFlowPolicy policy = {}) const = 0;

    /// Returns the first or a subsequent bounded page of one contextual value-flow traversal.
    /// @param request Exactly one of origin or cursor; the initial origin is evaluated once and its result is retained
    ///                only within the service's configured bounded cursor cache.
    /// @return A node/transition page that preserves source/destination ranges, guards, provenance and call context.
    /// @errors Returns invalid_argument for malformed page inputs, resource_unavailable for an expired cursor, and
    ///         conflict when a cursor belongs to a different service or mismatches its retained snapshot/context.
    [[nodiscard]] virtual Result<GlobalDfgValueFlowPage> value_flow_page(
        const GlobalDfgValueFlowPageRequest& request) const = 0;

    /// Releases a retained value-flow page session before the service cache evicts it.
    /// @param cursor Any cursor issued by this service for the session to release.
    /// @return Success after releasing the session; an already expired session is treated as an idempotent release.
    /// @errors Returns conflict when the cursor belongs to a different service instance.
    [[nodiscard]] virtual Result<void> release_value_flow_cursor(
        const GlobalDfgValueFlowCursor& cursor) const = 0;

    /// Finds indexed caller contexts for one memory access without changing its local guard.
    /// @param function Function containing the queried access.
    /// @param memory_access Stable local memory access identity.
    /// @param policy Context count and call traversal budgets; root_call_site, when present, filters only the first
    ///        caller edge while retaining ancestors of that selected invocation.
    /// @return Context-specific caller conditions and machine-state binding confidence.
    /// @errors Returns not_found for an absent function/access, invalid_argument for a malformed analysis target view,
    ///         and conflict for a stale target view or pinned revision.
    [[nodiscard]] virtual Result<GlobalDfgContextSearchResult> find_contexts_of_access(
        const FunctionKey& function, GlobalDfgId memory_access, GlobalDfgContextSearchPolicy policy = {}) const = 0;

    /// Finds type-free discriminator comparisons associated with candidate object field accesses.
    /// @param candidate Base storage and byte range defining the object-family search.
    /// @param policy Explicit state, context, and alias budgets.
    /// @return Evidence with provenance and an incomplete flag; malformed/stale target views use stable reason codes;
    ///         this query never declares a C++ hierarchy.
    [[nodiscard]] virtual GlobalDfgDiscriminatorEvidenceResult analyze_discriminator(
        GlobalDfgObjectFamilyCandidate candidate, GlobalDfgQueryPolicy policy = {}) const = 0;
};

} // namespace recode::core::contracts
