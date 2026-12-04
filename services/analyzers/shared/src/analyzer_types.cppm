// Module purpose: This module defines the analyzer's portable address, event, listing, function, proposal, and option
// values. Its records preserve discovery evidence before legacy normalization so runtime adapters can publish
// alternatives without coupling the analyzer to project storage.
export module analyzer_types;

import std;
export import pe_loader;
export import sleigh_runtime;
export import recode.core.contracts.project_query;

// This module is the native value-model boundary for the analyzer pipeline.
// The types preserve the observable contracts of Ghidra's Program, Listing,
// Function, ReferenceManager, and analysis option objects without depending on
// the original database implementation.
// Original references:
// Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Function.java,
// ghidra/program/model/listing/Listing.java, ghidra/program/model/symbol/Reference.java,
// ghidra/app/plugin/core/analysis/AutoAnalysisManager.java, and
// ghidra/app/plugin/core/analysis/AnalysisOptions.java.

export namespace recode::analyzer {

using Address = std::uint64_t;

/// Identifies a contiguous address range in the loaded program image.
struct AddressRange {
    Address start{};
    Address end{};

    /// Supports exact normalized range comparisons in structured tests.
    friend bool operator==(const AddressRange&, const AddressRange&) = default;

    /// Reports whether an address belongs to this inclusive range.
    [[nodiscard]] bool contains(Address address) const noexcept {
        return address >= start && address <= end;
    }
};

/// Identifies the state mutation that can wake one or more analyzers.
enum class EventKind : std::uint8_t {
    memory_added,
    external_added,
    external_changed,
    external_entry_added,
    code_added,
    data_added,
    data_archive_added,
    address_table_added,
    embedded_media_added,
    symbol_added,
    pdb_symbol_added,
    pdb_type_added,
    reference_added,
    function_added,
    function_changed,
    flow_changed,
    constant_added,
    /// A local function's primary name or name source changed, without conflating the update with body mutations.
    function_name_changed,
    /// A function's address-set body changed and may need function-scope analyzers to revisit its entry.
    function_body_changed,
    /// A Ghidra FUNCTION_MODIFIERS change (thunk, inline, no-return, call-fixup, or purge metadata).
    function_modifier_changed,
};

enum class ReferenceKind : std::uint8_t;
enum class ReferenceAccess : std::uint8_t;

/// Carries one committed mutation to synchronous observers without allocating an address vector.
struct AnalysisMutation {
    /// Stable mutation family that changed in the context.
    EventKind kind{};
    /// Address associated with this one mutation.
    Address address{};
    /// Monotonic sequence assigned when this mutation commits.
    std::uint64_t sequence{};
    /// True when the mutation removes state instead of adding or updating it.
    bool removed{};
    /// Inclusive end for an affected code unit, when the mutation describes one instruction.
    std::optional<Address> address_end;
    /// Destination for reference mutations; absent for mutations without a relation endpoint.
    std::optional<Address> reference_target;
    /// Native reference category for relation mutations.
    std::optional<ReferenceKind> reference_kind;
    /// Operand index for an operand-scoped relation; absent for non-operand references.
    std::optional<std::size_t> reference_operand_index;
    /// Read/write access evidence for a relation when available.
    std::optional<ReferenceAccess> reference_access;
    /// True when this mutation's address belongs to Ghidra's EXTERNAL address space rather than PE RAM.
    bool external_space_address{};
    /// Primary name for an external function mutation, which is not stored in the local function map.
    std::optional<std::string> external_function_name;
    /// True when the event only requeues analyzer work (for example Ghidra's functionDefined callback).
    bool scheduler_notification{};
};

/// Describes a consecutive source callback represented inside one coalesced event-family batch.
struct AnalysisEventAddressBatch {
    /// Zero-based first address in the enclosing event's `addresses` vector.
    std::size_t first_address_index{};
    /// Number of consecutive addresses produced by the source callback represented by this batch.
    std::size_t address_count{};
    /// Sequence of the callback's first mutation, used to replay callback ordering across event families.
    std::uint64_t first_sequence{};
    /// Sequence of the callback's last mutation, or zero when a budget truncates the batch.
    std::uint64_t last_sequence{};
};

/// Carries a coalesced program event and the affected addresses for manager scheduling.
struct AnalysisEvent {
    /// Stable mutation family consumed by analyzer subscriptions.
    EventKind kind{};
    /// Affected addresses kept in first-seen order for this event family.
    std::vector<Address> addresses;
    /// Sequence of the first source mutation represented by this batch.
    std::uint64_t sequence{};
    /// True when the source mutation removes state instead of adding or updating it.
    bool removed{};
    /// Number of original context mutations represented by this batch, including duplicate addresses.
    std::uint64_t source_event_count{1U};
    /// Sequence of the last represented mutation; zero means a coalesced batch's end is unknown.
    std::uint64_t last_sequence{};
    /// Inclusive memory blocks covered by a bulk memory-added event; point seeds leave this empty.
    std::vector<AddressRange> memory_ranges;
    /// Inclusive ranges in the external address space; kept separate so image analyzers never scan them as PE bytes.
    std::vector<AddressRange> external_memory_ranges;
    /// Compact source-callback slices retained for code/table mutations whose order changes analyzer semantics.
    std::vector<AnalysisEventAddressBatch> address_batches;
    /// True when this event is the synthetic full-address-set callback queued by Ghidra's initial reAnalyzeAll().
    /// The flag is scheduler state and is intentionally omitted from analyzer JSONL records.
    bool reanalyze_all_scope{};
    /// Legacy serialized priority annotation retained for trace/cache readers; it no longer restricts dispatch.
    std::int32_t minimum_analyzer_priority{};
    /// JSONL-only projection of source code-added mutations whose Ghidra callback input contains full CodeUnit bytes.
    /// These vectors are populated only while analyzer tracing is enabled and keep aliased source kinds distinct.
    std::vector<Address> trace_code_unit_addresses;
    /// Inclusive CodeUnit length aligned with `trace_code_unit_addresses`; zero means the trace should query context.
    std::vector<std::uint8_t> trace_code_unit_lengths;
    /// JSONL-only projection of source override notifications whose Ghidra callback input contains only the changed
    /// address point, even when native scheduling aliases the event to `code_added`.
    std::vector<Address> trace_point_addresses;
};

/// Represents a priority-ordered disassembly command requested by an analyzer without mutating Listing state inline.
struct AnalysisDeferredDisassembly final {
    /// Manager priority at which the scheduled decode becomes eligible; lower values run first.
    std::int32_t priority{};
    /// Addresses that Ghidra's equivalent compound disassembly command processes in this callback scope.
    std::vector<Address> targets;
};

/// Represents one Ghidra-style function-creation command, including its ordered entry set, deferred until its priority.
struct AnalysisDeferredFunctionCreation final {
    /// Manager priority at which the scheduled function creation becomes eligible; lower values run first.
    std::int32_t priority{};
    /// Ordered entries processed by one compound CreateFunctionCmd-equivalent command.
    std::vector<Address> entries;
    /// Analyzer that requested this command, retained for candidate provenance and diagnostics.
    std::string producer;
    /// Whether existing one-byte placeholder functions should have their bodies repaired by this command.
    bool repair_placeholders{};
};

/// Stores one deferred analyzer callback and its fully coalesced input at a phase-cache boundary.
struct AnalyzerPhaseCacheTask final {
    /// Stable analyzer display name used to reconnect the task to the current registry.
    std::string name;
    /// Scheduler priority copied from the validated analyzer descriptor.
    std::int32_t priority{};
    /// Tie-breaking sequence that preserves insertion order among equal-priority callbacks.
    std::uint64_t sequence{};
    /// Coalesced events and address batches that the deferred callback observes after restore.
    std::vector<AnalysisEvent> events;
};

/// Stores invocation evidence for callbacks completed before the cache boundary.
struct AnalyzerPhaseCacheInvocation final {
    /// Stable analyzer name whose callback count was captured.
    std::string name;
    /// Number of callbacks captured for this analyzer in the preferred phase.
    std::size_t invocation_count{};
};

/// Stores one scheduled disassembly command across an analyzer phase-cache boundary.
struct AnalyzerPhaseCacheDisassembly final {
    /// Manager priority at which the command becomes eligible after ordinary earlier work drains.
    std::int32_t priority{};
    /// Stable insertion order used to break ties between commands with equal priorities.
    std::uint64_t sequence{};
    /// Disassembly seeds retained as one Ghidra-style compound command.
    std::vector<Address> targets;
};

/// Stores one function-creation command across an analyzer phase-cache boundary.
struct AnalyzerPhaseCacheFunctionCreation final {
    /// Manager priority at which the command becomes eligible after restore.
    std::int32_t priority{};
    /// Stable insertion order used to break ties between commands with equal priorities.
    std::uint64_t sequence{};
    /// Ordered entries processed by one compound CreateFunctionCmd-equivalent command.
    std::vector<Address> entries;
    /// Analyzer that requested this command, retained for candidate provenance and diagnostics.
    std::string producer;
    /// Whether existing one-byte placeholder functions should have their bodies repaired by this command.
    bool repair_placeholders{};
};

/// Stores the portable scheduler continuation paired with an AnalysisContext checkpoint.
struct AnalyzerPhaseCacheSchedulerState final {
    /// Schema number rejects incompatible queue layouts before any deferred work is resumed.
    std::uint32_t schema_version{9U};
    /// Digest binding this continuation to executable, profile, analyzer selection, and source implementations.
    std::string cache_key;
    /// Next sequence number assigned to a newly scheduled callback after restore.
    std::uint64_t schedule_sequence{1U};
    /// Count of callback tasks processed before this checkpoint was written.
    std::size_t processed_events{};
    /// Number of source mutations accepted by manager dispatch before the boundary.
    std::size_t dispatched_events{};
    /// Number of analyzer/event subscriptions reached by accepted source mutations.
    std::size_t triggered_dispatches{};
    /// Number of duplicate source mutations coalesced into existing callback batches.
    std::size_t coalesced_events{};
    /// Analyzer subscriptions skipped because their priority preceded a delayed operation's phase boundary.
    std::size_t priority_suppressed_dispatches{};
    /// Number of analyzer entries first scheduled before the boundary.
    std::size_t scheduled_analyzers{};
    /// Largest combined cache-preferred and ordinary queue size seen before the boundary.
    std::size_t maximum_queue_depth{};
    /// Total wall time spent executing cache-preferred callbacks, in milliseconds.
    std::uint64_t cache_phase_milliseconds{};
    /// Analyzer callback invocation counts preserved for warm-run progress details.
    std::vector<AnalyzerPhaseCacheInvocation> invocations;
    /// Ordinary callbacks held until the cache-preferred queue drained.
    std::vector<AnalyzerPhaseCacheTask> deferred_tasks;
    /// Delayed commands preserved so cache restore keeps the same scheduler continuation as a cold pass.
    std::vector<AnalyzerPhaseCacheDisassembly> deferred_disassembly_commands;
    /// Function creation commands preserved so restore cannot move them across analyzer priority boundaries.
    std::vector<AnalyzerPhaseCacheFunctionCreation> deferred_function_creations;
};

/// Describes the observable kind of a reference in the native listing model.
enum class ReferenceKind : std::uint8_t {
    fallthrough,
    conditional_jump,
    unconditional_jump,
    conditional_call,
    unconditional_call,
    computed_jump,
    computed_call,
    data,
    scalar,
    stack,
    external,
    /// Ghidra parameter-storage reference proving a propagated value reaches a call argument.
    parameter,
    /// Ghidra flow reference from a computed transfer instruction to the pointer cell it dereferences.
    indirection,
};

/// One persisted instruction boundary needed by the undefined-function coverage pass.
struct ProjectCoverageInstruction final {
    /// RAM address of the instruction start.
    Address address{};
    /// Exact number of bytes occupied by the instruction.
    std::uint32_t length{};
    /// Whether the decoded instruction's control-flow kind is a direct or computed call.
    bool call_flow{};
    /// Exact instruction fallthrough address when the decoder reports a fallthrough path.
    std::optional<Address> fallthrough;
};

/// One bounded keyset page from the persisted Listing used by coverage reconciliation.
struct ProjectCoverageInstructionPage final {
    /// Instruction starts returned in ascending address order, capped at 512 rows.
    std::vector<ProjectCoverageInstruction> instructions;
    /// Exclusive cursor for the next page, absent when the RAM instruction stream is complete.
    std::optional<Address> next_cursor;
};

/// Receives one bounded ascending batch from a persisted Listing scan.
using ProjectCoverageInstructionBatchVisitor =
    std::function<std::expected<void, std::string>(std::span<const ProjectCoverageInstruction>)>;

/// Receives one bounded batch of complete persisted Listing records.
using ProjectListingRecordBatchVisitor = std::function<std::expected<void, std::string>(
    std::span<const recode::core::contracts::ListingQueryRecord>)>;

/// Reads one bounded set-oriented page of outgoing references for a Listing instruction batch.
using ProjectOutgoingReferencePageReader = std::function<std::expected<
    std::vector<recode::core::ReferencePage>, std::string>(
    std::span<const recode::core::Address>, std::size_t, std::size_t)>;

/// Reads one bounded set-oriented page of incoming references for a Listing target batch.
using ProjectIncomingReferencePageReader = std::function<std::expected<
    std::vector<recode::core::ReferencePage>, std::string>(
    std::span<const recode::core::Address>, std::size_t, std::size_t)>;

/// One persisted reference associated with an instruction in the same bounded Listing batch.
struct ProjectInstructionReference final {
    /// Index into the instruction batch that owns this outgoing edge.
    std::size_t instruction_index{};
    /// Persisted source-target relation from the pinned project revision.
    recode::core::Reference reference;
};

/// Receives one short-lived Listing batch and its bounded outgoing-reference page.
using ProjectInstructionReferenceBatchVisitor = std::function<std::expected<void, std::string>(
    std::span<const ProjectCoverageInstruction>, std::span<const ProjectInstructionReference>)>;

/// Receives one short-lived bounded page of persisted FunctionSnapshots.
using ProjectFunctionSnapshotBatchVisitor =
    std::function<std::expected<void, std::string>(std::span<const recode::core::FunctionSnapshot>)>;

/// Reads one bounded keyset page of persisted functions after an optional stable function cursor.
using ProjectFunctionSnapshotPageReader = std::function<std::expected<
    recode::core::contracts::ProjectModelFunctionCursorPage, std::string>(
    std::optional<recode::core::contracts::ProjectModelFunctionCursor>, std::size_t)>;

/// Receives one short-lived bounded page of references sourced from current project memory ranges.
using ProjectMemoryReferenceBatchVisitor =
    std::function<std::expected<void, std::string>(std::span<const recode::core::Reference>)>;

/// Receives one short-lived page of persisted selected data objects from a single address range.
using ProjectDataObjectBatchVisitor =
    std::function<std::expected<void, std::string>(std::span<const recode::core::DataObject>)>;

/// Reads one bounded page of selected data-object roots from an inclusive address range.
using ProjectDataObjectRangePageReader = std::function<std::expected<
    recode::core::contracts::ProjectModelDataObjectRangePage, std::string>(
    recode::core::AddressRange, std::optional<recode::core::Address>, std::size_t)>;

/// Resolves the selected data objects covering a bounded set of addresses.
using ProjectDataObjectCoveringAddressReader = std::function<std::expected<
    std::vector<recode::core::DataObject>, std::string>(std::span<const recode::core::Address>)>;

/// Optional bounded project-model readers used when the legacy PE context does not contain persisted rows.
///
/// The runtime supplies bounded Listing, owner, reference, and function-entry callbacks so analyzers can consult prior
/// project facts without cloning project-sized instruction, reference, or function sets into the PE context.
struct ProjectModelReadSource final {
    /// Revision-pinned canonical project view shared with this analysis run.
    ///
    /// Legacy analyzers may use its bounded cursor, batch, and exact-address APIs to read persisted facts without
    /// cloning project-sized collections into the mutable compatibility context. The runtime must keep this query at
    /// the same revision as the `AnalysisSnapshot` for the complete lifetime of the context.
    std::shared_ptr<const recode::core::contracts::IProjectQuery> query;
    /// Executable RAM extents retained from the bounded mapped-memory region catalog.
    std::vector<AddressRange> executable_ranges;
    /// Reads one keyset page after an optional exclusive address cursor.
    std::function<std::expected<ProjectCoverageInstructionPage, std::string>(std::optional<Address>, std::size_t)>
        instruction_page;
    /// Streams the persisted Listing in ascending batches of at most 512 rows, loading each scope once.
    std::function<std::expected<void, std::string>(const ProjectCoverageInstructionBatchVisitor&)>
        visit_instruction_batches;
    /// Streams complete persisted Listing records in ascending batches without converting or copying their payloads.
    std::function<std::expected<void, std::string>(const ProjectListingRecordBatchVisitor&)>
        visit_listing_record_batches;
    /// Reads pinned outgoing-reference pages for one bounded batch of instruction source addresses.
    ProjectOutgoingReferencePageReader references_from_pages;
    /// Reads pinned incoming-reference pages for one bounded batch of Listing target addresses.
    ProjectIncomingReferencePageReader references_to_pages;
    /// Reads bounded globally ordered function snapshots without hydrating the context's function map.
    ProjectFunctionSnapshotPageReader function_page;
    /// Reads persisted selected data-object roots through the address-indexed keyset query.
    ProjectDataObjectRangePageReader data_object_range_page;
    /// Resolves selected data roots covering one bounded address batch, including roots before a range start.
    ProjectDataObjectCoveringAddressReader data_objects_covering_addresses;
    /// Streams persisted references sourced from the project's merged memory-region ranges.
    std::function<std::expected<void, std::string>(const ProjectMemoryReferenceBatchVisitor&)>
        visit_memory_reference_batches;
    /// Resolves exact persisted Listing instruction flags for a bounded batch of RAM addresses.
    std::function<std::expected<std::vector<std::uint8_t>, std::string>(std::span<const Address>)>
        has_listing_instruction;
    /// Streams project Listing instructions joined with bounded outgoing-reference pages for each source.
    std::function<std::expected<void, std::string>(const ProjectInstructionReferenceBatchVisitor&)>
        visit_instruction_reference_batches;
    /// Returns one byte flag per address indicating whether a persisted function body owns that address.
    std::function<std::expected<std::vector<std::uint8_t>, std::string>(std::span<const Address>)>
        has_function_owner;
    /// Returns one byte flag per entry indicating whether a persisted function starts at that exact address.
    std::function<std::expected<std::vector<std::uint8_t>, std::string>(std::span<const Address>)>
        has_function_entry;
    /// Returns a byte flag per target indicating at least one persisted indirect-flow or code-pointer reference.
    std::function<std::expected<std::vector<std::uint8_t>, std::string>(std::span<const Address>)>
        has_inferred_reference;
};

/// Distinguishes the memory access modes exposed by Ghidra's ReferenceType predicates.
enum class ReferenceAccess : std::uint8_t {
    /// The producer did not preserve the access direction for this relation.
    unspecified,
    /// The source reads the referenced memory location.
    read,
    /// The source writes the referenced memory location.
    write,
    /// The source both reads and writes the referenced memory location.
    read_write,
};

/// Preserves Ghidra's source-priority ordering for symbols and function signatures.
enum class SymbolSource : std::uint8_t {
    /// Dynamically produced/default metadata, which the demangler analyzer skips.
    default_source,
    /// Metadata created by an analyzer or equivalent automated analysis pass.
    analysis,
    /// Metadata assisted by an AI workflow, at the same precedence as analyzer output.
    ai,
    /// Metadata imported from a trusted external database or binary symbol table.
    imported,
    /// Metadata explicitly supplied or protected by a user action.
    user_defined,
};

/// Returns the Ghidra-compatible priority rank for one source category.
/// @param source Source category whose relative precedence is requested.
/// @return A stable rank where higher values have stronger precedence.
[[nodiscard]] constexpr std::uint8_t symbol_source_priority(SymbolSource source) noexcept {
    switch (source) {
        case SymbolSource::default_source:
            return 1U;
        case SymbolSource::analysis:
        case SymbolSource::ai:
            return 2U;
        case SymbolSource::imported:
            return 3U;
        case SymbolSource::user_defined:
            return 4U;
    }
    return 0U;
}

/// Describes an explicit flow override applied to an instruction reference.
enum class FlowOverride : std::uint8_t {
    none,
    call_return,
};

/// Describes one source-to-destination relation and its analyzer provenance.
struct Reference {
    Address source{};
    Address target{};
    ReferenceKind kind{ReferenceKind::data};
    std::optional<std::size_t> operand_index;
    std::optional<Address> fallthrough;
    FlowOverride flow_override{FlowOverride::none};
    bool analysis_source{};
    std::optional<std::int64_t> stack_offset;
    std::optional<ReferenceKind> flow_original_kind;
    std::optional<Address> flow_original_fallthrough;
    /// Read/write direction when the relation represents a memory access; flow edges use `unspecified`.
    ReferenceAccess access{ReferenceAccess::unspecified};
    /// Event sequence at which this edge entered the ReferenceManager model, independent of source-code age.
    std::uint64_t reference_added_sequence{};
    /// Identifies an x86 flow-evaluator edge when comparing event chronology and reference provenance with Ghidra.
    bool x86_constant_reference_source{};
};

/// Owns one decoded instruction and the references originating from it.
struct InstructionRecord {
    /// Decoded instruction whose immutable flow metadata produced the outgoing references below.
    sleigh_runtime::Instruction instruction;
    /// Indices into the context reference vector for relations emitted by this instruction.
    std::vector<std::size_t> reference_indices;
    /// Event sequence of the code-added mutation that made this instruction visible to analyzers.
    std::uint64_t code_added_sequence{};
    /// Preserves candidate eligibility when benchmark mode discards the much larger ordered p-code vector.
    bool has_load_store_pcode{};
    /// Distinguishes unresolved indirect control-transfer p-code from a concrete flow target after compaction.
    bool has_indirect_control_transfer_pcode{};
    /// Protects completed flow expansion from being repeated for every overlapping seed address.
    bool flow_expanded{};
    /// Avoids allocating a per-address tree node every time a flow traversal visits this instruction.
    std::uint64_t last_flow_visit_generation{};
    /// Marks membership in the current function-body walk without constructing a temporary hash set per candidate.
    std::uint64_t last_function_body_visit_generation{};
    /// Records positive membership in AnalysisContext's append-only Shared Return instruction-iterator cache.
    /// This avoids repeating a hash-table insertion attempt for the same instruction in overlapping candidate walks.
    bool shared_return_instruction_iterator_cached{};
    /// Identifies instructions introduced by Reference's deferred code discovery so later data edges can receive
    /// the source-scoped callback Ghidra performs after that newly discovered code is analyzed.
    bool code_added_by_reference{};
    /// Analysis-run tag of the latest completed Reference source callback; zero means no callback has completed.
    std::uint8_t reference_code_callback_generation{};
};

/// Short-lived view of one persisted instruction or same-run instruction in a merged Listing stream.
///
/// Exactly one record pointer is non-null. The persisted pointer is valid only during the batch visitor callback and
/// points into the pinned query page; the local pointer refers to the stable node in AnalysisContext's instruction
/// map. Equal addresses prefer the current-run local instruction because that is the candidate state being analyzed.
struct ProjectListingInstructionView final {
    /// RAM address shared by the persisted and compatibility-context Listing models.
    Address address{};
    /// Complete immutable canonical instruction, or null when this view uses the local run overlay.
    const recode::core::Instruction* persisted{};
    /// Mutable-context instruction record, or null when this view uses the pinned project row.
    const InstructionRecord* local{};

    /// Returns the byte length from the active instruction representation.
    [[nodiscard]] std::size_t length() const noexcept {
        if (local != nullptr)
            return local->instruction.length;
        return persisted != nullptr ? persisted->length : 0U;
    }
};

/// Receives one short-lived bounded batch from the merged persisted and local Listing.
using ProjectListingInstructionViewBatchVisitor = std::function<std::expected<void, std::string>(
    std::span<const ProjectListingInstructionView>)>;

/// Receives one full-instruction batch with one bounded outgoing-reference page per source.
using ProjectListingInstructionReferenceBatchVisitor = std::function<std::expected<void, std::string>(
    std::span<const ProjectListingInstructionView>, std::span<const ProjectInstructionReference>, std::size_t, bool)>;

/// Represents one non-overlapping CFG block view of a function body.
struct BasicBlock {
    Address start{};
    Address end{};
    std::vector<Address> instructions;
    std::vector<Address> successors;
    std::vector<Address> predecessors;

    /// Supports exact CFG-change detection before function-change events.
    friend bool operator==(const BasicBlock&, const BasicBlock&) = default;
};

/// Represents one stack storage object inferred from p-code or operands.
struct StackVariable {
    std::int64_t offset{};
    std::uint32_t size{};
    std::string name;
    bool parameter{};
};

/// Describes one recovered formal parameter in a function signature.
struct FunctionParameter {
    std::string name;
    std::string type;
    std::string storage;
    std::int64_t storage_offset{};
    std::uint32_t size{};
    bool indirect{};

    /// Supports exact signature-change detection in the analysis context.
    friend bool operator==(const FunctionParameter&, const FunctionParameter&) = default;
};

/// Represents one function, including its body, CFG, and no-return property.
struct Function {
    Address entry{};
    std::string name;
    std::set<Address> body;
    std::vector<BasicBlock> blocks;
    std::vector<StackVariable> stack_variables;
    bool external{};
    bool no_return{};
    /// Maximum inclusive PE unwind-row end, including validated AMD64 chained fragments.
    /// This metadata never acts as a function-flow barrier.
    std::optional<Address> provider_end;
    bool thunk{};
    std::uint32_t stack_frame_size{};
    std::int64_t stack_pointer_delta{};
    std::optional<std::string> frame_pointer;
    std::vector<AddressRange> body_ranges;
    /// Instruction starts retained as flow/body-construction evidence; global Listing instructions remain in context.
    std::set<Address> instruction_starts;
    // BasicBlockModel blocks retain calls; SimpleBlockModel blocks split on
    // every flow instruction, including calls.
    std::vector<BasicBlock> simple_blocks;
    /// Resolved local function entry or imported IAT slot used as this thunk's destination.
    /// Import slots map back to their ExternalSymbol in AnalysisContext, preserving the external linkage identity.
    std::optional<Address> thunk_target;
    std::string calling_convention;
    std::string return_type{"void"};
    std::vector<FunctionParameter> parameters;
    bool variadic{};
    bool signature_committed{};
    bool parameter_id_complete{};
    bool switch_recovered{};
    /// CodeView TPI index that supplied this imported prototype; retained until project promotion resolves exact IDs.
    std::optional<std::uint32_t> pdb_signature_type_index;
    /// Compiler-spec call-fixup name attached to this function, when one was resolved.
    std::optional<std::string> call_fixup_name;
    /// Whether the attached call-fixup's p-code continues at the caller's fall-through address.
    bool call_fixup_fallthrough{};
    /// Source priority of the primary function name used to protect stronger names from analyzers.
    SymbolSource name_source{SymbolSource::default_source};
    /// Source priority of the current calling convention, return type, and parameter list.
    SymbolSource signature_source{SymbolSource::default_source};
    /// Whether this analysis context has already run a successful parameter pass without a commit-capable result.
    bool parameter_id_attempted{};
    /// Namespace path associated with the primary function label, kept separate for scoped decompiler symbols.
    std::string namespace_name;
    /// Low-confidence origin assigned by analyzers that materialize inferred or residual coverage functions.
    std::string analysis_provenance;
    /// Marks a low-confidence function created by undefined-function coverage reconciliation.
    bool undefined{};
};

/// Retains one discovered function interpretation before the legacy selected map trims overlapping body ranges.
struct FunctionCandidateProposal final {
    /// Candidate entry address used to group competing function-body interpretations.
    Address entry{};
    /// Name observed alongside this proposal; downstream identity treats it as separate evidence from the body.
    std::string name;
    /// Complete pre-carving body ranges proposed by the active analyzer.
    std::vector<AddressRange> body_ranges;
    /// Decoded instruction starts belonging to the proposed body before selected-map overlap normalization.
    std::vector<Address> instruction_starts;
    /// Analyzer or explicit adapter identity that supplied this candidate evidence.
    std::string producer;
    /// Stable compiled-SLA digest and PE-machine identity, recorded as derivation provenance rather than body meaning.
    std::string decoder_identity;
    /// Original decoded instruction bytes aligned with instruction_starts before legacy body carving.
    std::vector<recode::core::FunctionInstructionEvidence> instruction_evidence;
};

/// Represents one explicitly defined data object in program memory.
struct DataObject {
    Address address{};
    std::uint32_t size{};
    std::string type;
    std::string value;
    bool read_only{};
    bool alignment{};
    bool string_data{};
    std::uint32_t character_width{1};
    /// Resolved address carried by a pointer code unit, when the listing model has one.
    std::optional<Address> referenced_address;
    /// Analyzer that most recently retained this address-backed value; empty inputs inherit the active analyzer.
    std::string producer;
};

/// Represents one PE import without treating the external namespace as local code.
struct ExternalSymbol {
    std::string library;
    std::string name;
    Address iat_address{};
    std::optional<std::uint16_t> ordinal;
    bool delay_loaded{};
    bool no_return{};
    bool function{};
    bool external_entry{};
    std::string demangled_name;
    /// Ghidra external-space identity assigned in import-location creation order; zero means no location exists.
    Address external_space_address{};
};

/// Stores one string model result, including the terminator and encoding rules.
struct StringRecord {
    Address address{};
    std::uint32_t size{};
    std::uint32_t character_width{1};
    std::string value;
    std::string type{"string"};
    bool terminated{};
    bool aligned{};
    bool existing{};
    /// Analyzer that accepted this string candidate, used to reconcile only the producer's current outputs.
    std::string producer;
};

/// Stores one local or external symbol after demangling and namespace recovery.
struct SymbolRecord {
    Address address{};
    std::string mangled_name;
    std::string demangled_name;
    std::string namespace_name;
    std::string kind;
    bool external{};
    bool primary{};
    /// Provenance controls whether this symbol is eligible for demangling and can replace a primary symbol.
    SymbolSource source{SymbolSource::analysis};
    /// Analyzer that most recently retained this symbol, used to scope durable reconciliation.
    std::string producer;
};

/// Describes one datatype archive selected by Apply Data Archives.
struct DataArchiveRecord {
    std::filesystem::path path;
    std::string name;
    std::string source_language;
    std::vector<std::string> types;
    bool built_in{};
    bool applied{};
    std::string error;
};

/// Stores a validated address table and the pointers it contributed.
struct AddressTableRecord {
    /// Address of the first pointer entry in the primary table.
    Address address{};
    /// Encoded width of each primary table pointer.
    std::uint32_t entry_size{};
    /// Absolute targets decoded from the primary table in entry order.
    std::vector<Address> targets;
    /// True when the primary entries are relative displacements instead of absolute pointers.
    bool relative{};
    /// True when relocation records were used to validate primary entries.
    bool relocation_backed{};
    /// True when the primary table was split from a longer candidate run.
    bool split{};
    /// Address of a detected byte index array immediately following the primary pointers, when present.
    std::optional<Address> secondary_index_address;
    /// Byte values mapping switch case ordinals to positions in `targets`, when a secondary index is present.
    std::vector<std::uint8_t> secondary_index_values;
};

/// Stores the semantic result of a discovered embedded media object.
struct EmbeddedMediaRecord {
    Address address{};
    std::uint32_t size{};
    std::string type;
    bool validated{};
};

/// Stores one PDB symbol applied to the native program model.
struct PdbSymbolRecord {
    /// Preferred-image address resolved from the PDB section and offset.
    Address address{};
    /// Original PDB symbol spelling preserved for navigation and identity.
    std::string name;
    /// Namespace path decoded from PDB metadata, when the provider supplies one.
    std::string namespace_name;
    /// Symbol category retained for project queries, such as function or data.
    std::string type;
    /// Extent reported by the PDB record, or zero when no extent is available.
    std::uint32_t size{};
    /// True when the symbol denotes a procedure rather than data.
    bool function{};
    /// True when the PDB record belongs to an external namespace.
    bool external{};
    /// Explicit CodeView non-returning procedure attribute; false when the provider does not expose it.
    bool no_return{};
    /// CodeView TPI identity for the data declaration or procedure signature when it is available.
    std::uint32_t type_index{};
    /// Normalized unqualified source name for project materialization when it differs from the original spelling.
    std::string display_name;
};

/// Describes one CodeView member or base-class edge in a PDB type graph.
struct PdbTypeFieldRecord {
    /// Source-level member spelling, empty for an unnamed base class or padding declaration.
    std::string name;
    /// CodeView type index that determines the member's declared type and storage width.
    std::uint32_t type_index{};
    /// Byte offset of the member within its complete object layout.
    std::uint32_t offset{};
    /// Least-significant-bit offset within the member's storage unit for bit-fields.
    std::uint32_t bit_offset{};
    /// Number of declared bits for a bit-field; zero denotes an ordinary member.
    std::uint32_t bit_size{};
    /// True when this edge contributes an inherited base-subobject layout.
    bool base_class{};
    /// True when the base is virtual and its object offset cannot be represented as a fixed field offset.
    bool virtual_base{};
    /// True when this record describes a static member with no instance-layout offset.
    bool static_member{};
};

/// Describes one named enumerator and its signed 64-bit value from an LF_FIELDLIST.
struct PdbTypeEnumValueRecord {
    /// Source-level enumerator identifier.
    std::string name;
    /// Exact signed numeric value decoded from the CodeView numeric leaf.
    std::int64_t value{};
};

/// Stores one resolvable CodeView TPI node retained by the analyzer applicator.
/// Unnamed pointer/array/procedure nodes are kept because named aliases and fields can refer to them by index.
struct PdbTypeRecord {
    /// Stable one-based TPI identity used by references from fields, aliases, and prototypes.
    std::uint32_t type_index{};
    /// Source spelling for named records, or an empty string for anonymous graph nodes.
    std::string name;
    /// Namespace portion of a qualified PDB name, excluding the final type identifier.
    std::string namespace_name;
    /// Semantic CodeView category such as `struct`, `enum`, `typedef`, `pointer`, or `procedure`.
    std::string kind;
    /// Declared byte size when CodeView carries a fixed size; zero means incomplete or target-dependent.
    std::uint32_t size{};
    /// Referenced type for aliases, modifiers, pointers, arrays, and bit-fields.
    std::uint32_t element_type_index{};
    /// Number of elements for array nodes when its dimension is known.
    std::uint32_t element_count{};
    /// Return type index for ordinary or member-function prototype records.
    std::uint32_t return_type_index{};
    /// Containing class type index for LF_MFUNCTION records.
    std::uint32_t class_type_index{};
    /// Ordered explicit parameter type indices; the hidden member receiver is recorded separately.
    std::vector<std::uint32_t> parameter_type_indices;
    /// Ordered instance members, base-class edges, and static members of named aggregates.
    std::vector<PdbTypeFieldRecord> fields;
    /// Ordered enumerators for named enumeration declarations.
    std::vector<PdbTypeEnumValueRecord> enum_values;
    /// Source calling-convention spelling retained from CodeView procedure metadata.
    std::string calling_convention;
    /// Bit width and position for a standalone LF_BITFIELD node.
    std::uint32_t bit_size{};
    /// Bit position for a standalone LF_BITFIELD node.
    std::uint32_t bit_offset{};
    /// True when CodeView marks the declaration as a forward reference.
    bool forward_reference{};
    /// True when CodeView marks a composite as explicitly packed, which constrains its ABI alignment to one byte.
    bool packed{};
    /// True when CodeView marks the composite itself as nested in another type.
    bool nested{};
    /// True when a procedure's final argument-list entry is the variadic sentinel.
    bool variadic{};
    /// True for LF_MFUNCTION records whose first logical parameter is the implicit receiver.
    bool member_function{};
};

/// Represents one analysis bookmark retained in the observable state.
struct Bookmark {
    Address address{};
    std::string category;
    std::string comment;
};

/// Represents a value known at one instruction and storage location.
struct ConstantFact {
    Address instruction{};
    sleigh_runtime::Varnode location;
    std::uint64_t value{};
    bool path_stable{};
    Address function_entry{};
};

/// Maps one compiler-spec target function to its fixup payload and flow policy.
/// The analysis profile carries these records because the analyzer context does not parse compiler-spec XML itself.
struct CallFixupRule {
    /// Function symbol spelling from a compiler-spec call-fixup target entry.
    std::string target_name;
    /// P-code injection payload name assigned when the target function matches.
    std::string fixup_name;
    /// Whether the payload terminates control flow and marks the target function no-return.
    bool no_return{};
    /// Whether the injected payload falls through to the original call continuation.
    bool fallthrough{true};
};

/// Controls optional analyzers and their Ghidra-compatible thresholds.
struct AnalysisOptions {
    /// Controls executable-memory checks for EntryPointAnalyzer seeds and Reference pointer-to-code candidates.
    bool respect_execute_flag{true};
    /// Controls the program-level Disassembler restriction; Ghidra defaults this to false for initialized memory.
    bool restrict_disassembly_to_execute_memory{};
    bool disassemble_entry_points{true};
    bool function_start_search{true};
    /// Ghidra exposes the pre-disassembly byte-pattern analyzer separately from Function Start Search.
    bool function_start_pre_search{true};
    bool function_start_after_code{};
    bool function_start_after_data{};
    bool subroutine_references{true};
    bool reference{true};
    /// Enables OperandReferenceAnalyzer's nested ASCII string-reference probe independently from ASCII Strings.
    bool reference_ascii_strings{true};
    /// Enables OperandReferenceAnalyzer's nested UTF-16 string-reference probe independently from ASCII Strings.
    bool reference_unicode_strings{true};
    /// Enables OperandReferenceAnalyzer's referenced-pointer CodeUnit creation independently from Data Reference.
    bool reference_pointer_references{true};
    /// Restricts referenced-pointer candidates to PE relocation targets when the image has relocation entries.
    bool reference_relocation_guide{true};
    /// Aligns ASCII strings created from references to the active processor instruction alignment; Ghidra defaults off.
    bool reference_align_strings{};
    /// Address alignment required for pointer values discovered by Reference; Ghidra defaults to one byte.
    std::uint32_t reference_pointer_alignment{1};
    /// Minimum visible character count for Reference's ASCII probe; Ghidra's Unicode probe has a fixed four-unit limit.
    std::uint32_t reference_minimum_string_length{5};
    bool data_reference{true};
    bool scalar_operand_references{true};
    bool stack{true};
    bool constant_propagation{true};
    bool non_returning_functions{true};
    bool known_non_returning_functions{true};
    bool discovered_non_returning_functions{true};
    /// Mirrors Ghidra's default-on ClearFlowAndRepairCmd pass after no-return call flow changes.
    bool non_returning_repair_flow_damage{true};
    bool create_analysis_bookmarks{true};
    bool seed_provider_functions{true};
    // CreateFunctionCmd excludes existing function bodies unless explicitly
    // requested by a shared-return or thunk recovery mode.
    bool allow_shared_function_body{};
    // FunctionAnalyzer's createOnlyThunks mode filters missing call targets
    // through CreateThunkFunctionCmd before scheduling function creation.
    bool create_only_thunks{};
    /// Enables Ghidra's default-on priority-202 thunk-only callback before normal Subroutine References.
    bool create_thunks_early{true};
    bool create_stack_parameters{};
    std::uint32_t non_return_threshold{3};
    /// Worker count for the immutable discovered no-return evidence scan; one preserves the serial reference path.
    std::size_t non_returning_evidence_workers{1};
    std::size_t maximum_disassembly_instructions{100000};
    /// Maximum scheduler events per run; SIZE_MAX disables the policy cap.
    std::size_t maximum_events{std::numeric_limits<std::size_t>::max()};
    /// Keeps per-instruction p-code for analyzers that consume the decoded listing directly; CLI benchmarks may turn
    /// this off only when selected analyzers re-decode p-code on demand or do not use it.
    bool retain_decoded_pcode{true};
    std::filesystem::path pattern_root;
    /// Optional Ghidra no-return name file; an empty path uses repository defaults.
    std::filesystem::path no_return_names_file;
    bool aggressive_instruction_finder{};
    bool apply_data_archives{};
    bool ascii_strings{true};
    bool call_convention_id{};
    bool call_fixup_installer{true};
    /// Compiler-spec mappings used by Call-Fixup Installer; an empty list leaves the adapter without target rules.
    std::vector<CallFixupRule> call_fixup_rules;
    bool condense_filler_bytes{true};
    bool create_address_tables{};
    bool decompiler_parameter_id{};
    bool decompiler_switch_analysis{};
    bool demangler_microsoft{true};
    bool embedded_media{true};
    bool external_entry_references{true};
    bool function_id{true};
    /// Keeps the legacy DIA-backed reader opt-in because the raw universal reader is the portable default.
    bool pdb_msdia{};
    /// Imports a matching local PDB by default, as Ghidra's PDB Universal analyzer does.
    bool pdb_universal{true};
    bool shared_return_calls{true};
    bool shared_return_assume_contiguous_functions_only{true};
    bool shared_return_allow_conditional_jumps{};
    bool variadic_function_signature_override{};
    bool windows_pe_x86_propagate_external_parameters{true};
    bool windows_resource_reference{true};
    bool x86_constant_reference{true};
    /// Creates low-confidence owners for decoded executable instructions left outside every function body.
    bool undefined_function_coverage{};
    /// Discovers inferred undefined functions from existing data references outside executable memory.
    bool data_referenced_function_discovery{true};
    /// Requires an incoming reference to the block-model-selected entry before creating a semantic undefined function.
    bool undefined_function_require_entry_reference{true};
    std::uint32_t aggressive_minimum_functions{20};
    std::uint32_t ascii_minimum_length{5};
    std::uint32_t ascii_alignment{1};
    std::uint32_t ascii_end_alignment{4};
    bool ascii_require_null_termination{true};
    bool ascii_allow_middle_references{true};
    bool ascii_allow_existing_substrings{true};
    bool ascii_search_accessible_memory{true};
    bool ascii_force_model_reload{};
    std::filesystem::path ascii_model_file{"StringModel.sng"};
    bool ascii_create_one_time{true};
    std::uint32_t filler_minimum_length{1};
    std::uint8_t filler_byte{0};
    bool filler_auto_detect{true};
    /// Zero selects the image-size-derived candidate threshold used by Ghidra.
    std::uint32_t address_table_minimum_entries{};
    std::uint32_t address_table_alignment{4};
    std::uint32_t address_table_pointer_alignment{1};
    /// Compiler data-organization shift for 32-bit address-table values, matching Ghidra's pointer shift.
    std::uint32_t address_table_pointer_shift{};
    std::uint64_t address_table_minimum_pointer_address{0x1024};
    std::uint32_t address_table_maximum_distance{0xffffff};
    /// Worker limit for read-only address-table snapshot indexes; one preserves the serial baseline.
    std::size_t address_table_index_workers{1};
    /// Creates one analysis bookmark per accepted table, matching AddressTableAnalyzer's default-on option.
    bool address_table_create_bookmarks{true};
    bool address_table_auto_label{};
    bool address_table_relocation_guide{true};
    bool address_table_allow_offcuts{};
    /// Allows Function ID to apply labels and bookmarks despite imported or user-defined entry symbols.
    bool function_id_always_apply_labels{};
    /// Enables Ghidra's default-off `Ignore Database Filters` option for Function ID libraries.
    bool function_id_ignore_database_filters{};
    /// Minimum body instruction count before a function is hashed; Ghidra's default FID short-hash floor is four.
    std::uint32_t function_id_minimum_instructions{4};
    std::uint32_t function_id_maximum_matches{3};
    std::chrono::milliseconds decompiler_timeout{std::chrono::seconds(30)};
    std::vector<std::filesystem::path> data_archive_paths;
    std::vector<std::filesystem::path> fid_database_paths;
    std::filesystem::path pdb_path;
    /// Optional PE-relative procedure starts imported by PDB Universal; empty keeps the complete PDB function set.
    std::vector<std::uint64_t> pdb_function_rvas;
    std::string source_language;
    bool apply_source_language_archives{true};
    bool demangler_apply_function_signatures{true};
    bool demangler_apply_namespaces{true};
    /// Rejects Microsoft decorated functions with trailing bytes, matching Ghidra's default demangler option.
    bool demangler_error_on_remaining_chars{true};
    /// Selects Ghidra's encoded `_anon_XXXXXXXX` namespace spelling for Microsoft demangled output.
    bool demangler_use_encoded_anonymous_namespace{true};
    /// Retains UDT tags in Microsoft template and function-argument spellings when enabled.
    bool demangler_apply_udt_argument_type_tag{};
};

/// Identifies the state immediately preceding a Function Start Search match.
enum class FunctionStartAfter : std::uint8_t {
    none,
    function,
    instruction,
    data,
    pointer,
    defined,
};

/// Describes the valid-code predicate attached to a function-start action.
struct FunctionStartValidCode {
    bool existing_function{};
    bool subroutine{};
    std::uint32_t minimum_instructions{};
    std::optional<std::uint32_t> maximum_instructions;
    bool contiguous{true};
};

/// Preserves the action attributes needed by delayed Function Start phases.
struct FunctionStartProperties {
    FunctionStartAfter after{FunctionStartAfter::none};
    FunctionStartValidCode valid_code;
    std::optional<std::string> section;
    std::optional<std::string> label;
    bool possible{};
    /// True only after a pattern action failed because its required exact function did not yet exist.
    bool pending_existing_function_match{};
    bool thunk{};
    bool no_return{};
    std::size_t pattern_mark_offset{};
    std::int64_t alignment_mark{};
    std::uint32_t alignment_bits{};
};

/// Describes the registration contract used by the priority scheduler.
struct AnalyzerDescriptor {
    /// Creates the empty descriptor used by storage containers before analyzer registration.
    AnalyzerDescriptor() = default;

    /// Captures the stable scheduling contract and the source file that defined its analyzer.
    /// @param analyzer_name Stable display and cache identity used by manager scheduling.
    /// @param analyzer_priority Queue priority; lower numeric values run first.
    /// @param analyzer_triggers Event families that can schedule this implementation.
    /// @param analyzer_prerequisites Analyzer names that must have a strictly higher priority.
    /// @param source Location captured at the descriptor call site for implementation fingerprinting.
    AnalyzerDescriptor(std::string analyzer_name, std::int32_t analyzer_priority,
                       std::set<EventKind> analyzer_triggers, std::vector<std::string> analyzer_prerequisites,
                       std::source_location source = std::source_location::current())
        : name(std::move(analyzer_name)), priority(analyzer_priority), triggers(std::move(analyzer_triggers)),
          prerequisites(std::move(analyzer_prerequisites)), implementation_file(source.file_name()) {}

    /// Stable display and cache identity used by manager scheduling.
    std::string name;
    /// Queue priority; lower numeric values run first.
    std::int32_t priority{};
    /// True when the analyzer is eligible only for its first successful analysis callback in this manager lifetime.
    bool one_time{};
    /// Event families that can schedule this implementation.
    std::set<EventKind> triggers;
    /// Optional analyzer callback family invoked once for the initial loaded address set, like Ghidra reAnalyzeAll().
    /// This event is synthetic scheduler input and does not represent a program mutation.
    std::optional<EventKind> initial_reanalysis_event;
    /// Maps mutation notifications onto the callback family Ghidra's AutoAnalysisManager exposes to analyzers.
    std::map<EventKind, EventKind> callback_event_aliases;
    /// Analyzer names that must have a strictly higher priority.
    std::vector<std::string> prerequisites;
    /// Source file captured at the descriptor call site for automatic cache invalidation.
    std::string implementation_file;
    /// Legacy descriptor annotation retained during subscription migration; all subscribed events now allow reentry.
    /// Ghidra's global queue does not require an opt-in exception for notifications from later-priority callbacks.
    std::set<EventKind> priority_reentry_triggers;
};

/// Reports the result of a deterministic event-driven analysis run.
/// @remarks Cache metadata describes scheduler-only warm starts and never represents persisted project events or a
/// replacement for the canonical analysis result.
struct AnalysisResult {
    /// Whether the opt-in analyzer phase cache was enabled for this run.
    bool cache_enabled{};
    /// Whether a prior cache phase was restored and its callbacks were skipped.
    bool cache_restored{};
    /// Whether this run wrote a reusable cache phase before running deferred callbacks.
    bool cache_stored{};
    /// Number of selected analyzer invocations captured in or skipped by the phase cache.
    std::size_t cacheable_invocations{};
    /// Stable cache directory key used for this executable, profile, and analyzer implementation set.
    std::string cache_key;
    /// Path to the versioned phase cache files when caching was enabled.
    std::string cache_directory;
    /// Run-specific directory containing the opt-in native analyzer JSONL traces, empty when disabled.
    std::string jsonl_trace_directory;
    /// Number of queued analyzer and finalization callback invocations written to the JSONL trace.
    std::size_t jsonl_trace_invocation_count{};
    /// Time spent reading and rebuilding state from the cache, in milliseconds.
    std::uint64_t cache_restore_milliseconds{};
    /// Time spent serializing the phase checkpoint, in milliseconds.
    std::uint64_t cache_write_milliseconds{};
    /// Aggregate wall-clock duration for every scheduled analyzer callback that ran before the cache boundary.
    std::uint64_t cache_phase_milliseconds{};
    /// True when all dispatched and finalization callbacks returned without a scheduler error or cancellation.
    bool completed{};
    /// True when cooperative cancellation stopped the event loop before it drained.
    bool cancelled{};
    /// Human-readable scheduler, analyzer, and lifecycle failures collected during this run.
    std::vector<std::string> errors;
    /// Analyzer names in the order their callbacks were actually executed during this pass.
    std::vector<std::string> executed_analyzers;
};

/// Reports bounded work from one in-progress flow traversal without retaining decoded artifacts.
struct DisassemblyFlowProgress {
    /// Number of worklist addresses examined in the current seed traversal.
    std::uint64_t addresses_examined{};
    /// Number of new instructions decoded by this seed traversal.
    std::uint64_t instructions_decoded{};
    /// Number of pending addresses left on the flow worklist at this update.
    std::size_t pending_addresses{};
    /// True when this update is the final checkpoint for the current seed traversal.
    bool finished{};
    /// True when cooperative cancellation stopped this seed traversal.
    bool cancelled{};
};

/// Receives periodic per-seed traversal checkpoints on the analysis thread.
using DisassemblyFlowProgressHandler = std::function<void(const DisassemblyFlowProgress&)>;

/// Summarizes the active seed batch for user-facing progress and benchmark reports.
struct DisassemblyProgressSnapshot {
    /// Number of seeds whose flow traversal has returned, including the active seed when its callback finished.
    std::size_t seeds_completed{};
    /// Number of unique sorted seeds received by the entry-point analyzer.
    std::size_t seed_count{};
    /// Number of seeds skipped because an earlier completed traversal already expanded them.
    std::size_t reused_seed_flows{};
    /// Number of seeds that decoded at least one new instruction in this analyzer invocation.
    std::size_t seeds_with_new_instructions{};
    /// Address currently being traversed or the most recently completed seed.
    Address current_seed{};
    /// Cumulative worklist addresses examined across all seed traversals in this analyzer invocation.
    std::uint64_t addresses_examined{};
    /// Worklist addresses examined for the current seed only.
    std::uint64_t current_seed_addresses_examined{};
    /// New instructions decoded while traversing the current seed.
    std::uint64_t current_seed_instructions_decoded{};
    /// Pending worklist addresses for the current seed.
    std::size_t pending_addresses{};
};

/// Receives best-effort aggregate disassembly progress from the active analyzer.
using DisassemblyProgressHandler = std::function<void(const DisassemblyProgressSnapshot&)>;

/// Summarizes bounded work inside a long-running analyzer callback without exposing artifact payloads.
struct AnalyzerWorkProgressSnapshot {
    /// Stable analyzer name owning the current work interval.
    std::string analyzer;
    /// Short phase such as reference indexing, evidence scanning, or fixed-point propagation.
    std::string phase;
    /// Number of items processed in the current phase.
    std::uint64_t completed{};
    /// Total items expected in the current phase, or zero when the amount is not known in advance.
    std::uint64_t total{};
    /// Number of instruction records inspected by this invocation so far.
    std::uint64_t instructions_examined{};
    /// Number of reference records inspected by this invocation so far.
    std::uint64_t references_examined{};
    /// Number of function records inspected by this invocation so far.
    std::uint64_t functions_examined{};
    /// True when this snapshot closes the analyzer callback and must bypass progress throttling.
    bool is_final{};
};

/// Receives best-effort, bounded analyzer-internal work checkpoints on the analysis thread.
using AnalyzerWorkProgressHandler = std::function<void(const AnalyzerWorkProgressSnapshot&)>;

/// Identifies the coarse native lifecycle stage represented by a progress snapshot.
enum class AnalysisProgressPhase : std::uint8_t {
    /// Inputs are being loaded or validated before analyzer dispatch.
    preparing,
    /// The event-driven analyzer scheduler is dispatching work.
    running,
    /// Analyzer dispatch ended and the adapter is collecting or publishing its results.
    finalizing,
    /// All selected analyzers and post-analysis publication work completed successfully.
    completed,
    /// The enclosing analysis operation ended with a validation, analyzer, or publication error.
    failed
};

/// Describes the latest known state of one registered analyzer implementation.
enum class AnalyzerProgressState : std::uint8_t {
    /// The enabled analyzer has not yet received a scheduler event.
    pending,
    /// The analyzer is currently processing one scheduled event batch.
    running,
    /// At least one scheduled invocation completed without an error.
    completed,
    /// The pipeline ended before this enabled analyzer received an event.
    skipped,
    /// The user's effective options disable this analyzer.
    disabled,
    /// An invocation of this analyzer failed.
    failed
};

/// Reports net cardinality changes across independent analysis artifact collections.
/// Positive values mean records were added; negative values mean records were removed. Updates to an existing record
/// that leave its collection size unchanged are intentionally not represented.
struct AnalyzerProgressEntityDelta {
    /// Net number of decoded instruction records added or removed.
    std::int64_t instructions{};
    /// Net number of discovered function records added or removed.
    std::int64_t functions{};
    /// Net number of reference records added or removed.
    std::int64_t references{};
    /// Net number of data records added or removed.
    std::int64_t data_items{};
    /// Net number of symbol records added or removed.
    std::int64_t symbols{};
    /// Net number of stack-variable facts added or removed.
    std::int64_t stack_variables{};
    /// Net number of constant facts added or removed.
    std::int64_t constants{};
    /// Net number of bookmark records added or removed.
    std::int64_t bookmarks{};
    /// Net number of address-table records added or removed.
    std::int64_t address_tables{};
    /// Net number of embedded-media records added or removed.
    std::int64_t embedded_media{};
    /// Net number of imported PDB symbol records added or removed.
    std::int64_t pdb_symbols{};
    /// Net number of imported PDB type records added or removed.
    std::int64_t pdb_types{};
    /// Net number of data-archive records added or removed.
    std::int64_t data_archives{};
    /// Net number of external-entry records added or removed.
    std::int64_t external_entries{};
    /// Net number of recovered string records added or removed.
    std::int64_t strings{};
    /// Net number of function-start candidate records added or removed.
    std::int64_t function_start_candidates{};
    /// Net number of function-candidate proposal records added or removed.
    std::int64_t function_candidate_proposals{};
};

/// Records one registered analyzer's user-visible progress without claiming internal work percentages.
struct AnalyzerProgressEntry {
    /// Stable native descriptor name used to correlate row updates within the analysis run.
    std::string id;
    /// Human-readable analyzer descriptor name shown in the progress ledger.
    std::string name;
    /// Latest lifecycle state of the analyzer row.
    AnalyzerProgressState state{AnalyzerProgressState::pending};
    /// Number of event batches dispatched to this analyzer so far.
    std::size_t invocation_count{};
    /// Sum of time spent in analyze/removed and analysis-ended callbacks, excluding scheduler/output accounting.
    std::uint64_t elapsed_microseconds{};
    /// Number of coalesced event records delivered across all invocations; one record can cover multiple addresses.
    std::uint64_t input_event_count{};
    /// Sum of distinct input addresses per invocation; repeated addresses in later runs are counted again.
    std::uint64_t input_address_count{};
    /// Number of raw state-change event records emitted across all invocations.
    std::uint64_t emitted_event_count{};
    /// Net artifact collection cardinality changes observed around this analyzer's callbacks.
    AnalyzerProgressEntityDelta entity_delta;
    /// Optional bounded explanation for a skipped or failed stage.
    std::string detail;
};

/// Carries one full, small scheduler snapshot from native analysis toward the RPC progress notification.
struct AnalysisProgressSnapshot {
    /// Coarse pipeline phase that frames the active stage message.
    AnalysisProgressPhase phase{AnalysisProgressPhase::preparing};
    /// Stable machine-readable identifier for the current coarse stage.
    std::string stage;
    /// Short user-facing description of the current work.
    std::string message;
    /// One row for each analyzer registered in the native legacy profile.
    std::vector<AnalyzerProgressEntry> analyzers;
    /// Stable analyzer ID for the currently running row, when dispatch is active.
    std::optional<std::string> active_analyzer_id;
    /// Stable analyzer ID whose most recent invocation completed successfully.
    std::optional<std::string> last_completed_analyzer_id;
    /// Number of distinct enabled analyzers that completed at least one invocation.
    std::size_t completed_analyzer_count{};
    /// Number of distinct analyzers enabled by the effective profile.
    std::size_t total_analyzer_count{};
    /// Whether the environment-gated preferred phase cache is active for this scheduler run.
    bool phase_cache_enabled{};
    /// Whether a previously serialized context and scheduler continuation were restored.
    bool phase_cache_restored{};
    /// Whether the completed preferred phase has been atomically committed to the cache directory.
    bool phase_cache_stored{};
    /// Stable directory digest for the current cache selection, empty when the feature is disabled.
    std::string phase_cache_key;
    /// Number of analyzer callback calls represented by the cache phase so far.
    std::size_t phase_cache_invocation_count{};
    /// Milliseconds spent restoring the serialized context and continuation.
    std::uint64_t phase_cache_restore_milliseconds{};
    /// Milliseconds spent writing the serialized context and continuation.
    std::uint64_t phase_cache_write_milliseconds{};
};

/// Receives best-effort analysis snapshots; observers must not control native analysis correctness.
using AnalysisProgressHandler = std::function<void(const AnalysisProgressSnapshot&)>;

} // namespace recode::analyzer
