// Module purpose: This module owns PE/Sleigh analysis state, legacy selected-map behavior, and versioned analyzer-cache
// checkpoints. It retains discovery evidence before duplicate rejection and overlap carving, then rebuilds pointer-
// based indexes when a checkpoint is restored so deferred analyzers can safely resume.
export module analyzer_context;

import analyzer_types;
import analyzer_cancellation_token;
import recode.observability.telemetry;
import std;

// MSVC does not emit inline definitions from independently compiled named
// module interfaces unless the owning class is explicitly exported. The
// static library still needs those symbols for importing analyzer modules.
#if defined(_MSC_VER)
#define GHIDRA_ANALYZER_MODULE_EXPORT __declspec(dllexport)
#else
#define GHIDRA_ANALYZER_MODULE_EXPORT
#endif

export namespace recode::analyzer {

class AutoAnalysisManager;
class AnalysisContext;

/// Observes one synchronous state mutation after its context change has committed.
/// @param context Read-only analysis state containing the mutation represented by the event.
/// @param mutation Event kind, one affected address, sequence, and removal marker emitted by that mutation.
/// @remarks Observers run before the manager dispatches queued work. An exception propagates to the active analyzer
/// callback so diagnostic tools can stop the current run when an invariant fails.
using AnalysisMutationObserver = std::function<void(const AnalysisContext&, const AnalysisMutation&)>;
/// Yields from an active analyzer to queued callbacks with numerically lower priority.
using AnalysisPriorityYieldHandler = std::function<void(std::int32_t)>;
/// Receives function creation decisions without taking ownership of diagnostic storage.
using FunctionCandidateDecisionHandler =
    std::function<void(Address, std::string_view, std::string_view, std::string_view, std::optional<Address>)>;
/// Optional causal facts that make a candidate decision reproducible in differential traces.
using FunctionCandidateDecisionFacts = std::map<std::string, std::string, std::less<>>;
/// Receives a function-candidate decision together with analyzer-specific causal facts such as its source reference.
using FunctionCandidateDecisionFactsHandler =
    std::function<void(Address, std::string_view, std::string_view, std::string_view, std::optional<Address>,
                       const FunctionCandidateDecisionFacts&)>;
/// Receives bounded analyzer-specific diagnostic records without changing analysis state.
using AnalyzerDiagnosticHandler = std::function<void(std::string_view, const FunctionCandidateDecisionFacts&)>;
/// Receives one entry-point seed-set decision with its stage and optional symbol or decode facts.
using EntryPointSeedDecisionHandler =
    std::function<void(Address, std::string_view, std::string_view, std::string_view,
                       const FunctionCandidateDecisionFacts&)>;

/// Observes committed function insertion, body-change, and removal events while a body-dependent index is active.
/// @param context Read-only analysis state after the function mutation has been applied.
/// @param entry Function entry whose current body range set should be reindexed.
using FunctionBodyMutationObserver = std::function<void(const AnalysisContext&, Address)>;

/// Observes one new instruction committed by a flow traversal before its outgoing edges are processed.
/// @param address Start address of the newly inserted instruction.
/// @param length Length of the new instruction in bytes.
/// @remarks The callback is synchronous and runs after normal mutation observers; it may update a local index without
/// retaining the instruction or changing analyzer-manager event scheduling.
using DisassemblyFlowInstructionHandler = std::function<void(Address, std::uint32_t)>;

/// Holds exact aggregate artifact totals maintained by committed context mutations.
/// @remarks Scheduler and CLI progress snapshots read this value in constant time instead of rescanning the growing
/// function and reference collections before and after every analyzer callback.
export struct AnalysisContextArtifactStatistics final {
    /// Current number of retained stack-variable records across all local functions.
    std::size_t stack_variables{};
    /// Current number of functions whose primary name source is not the default source.
    std::size_t named_functions{};
    /// Current number of functions with a committed signature.
    std::size_t committed_signatures{};
    /// Current number of functions marked as non-returning.
    std::size_t no_return_functions{};
    /// Current number of functions marked as thunks.
    std::size_t thunk_functions{};
    /// Current number of functions with any nonempty stack-frame metadata or stack variables.
    std::size_t functions_with_stack_frames{};
    /// Current number of references whose flow kind is overridden.
    std::size_t flow_overrides{};
    /// Current number of imported external symbols marked as non-returning.
    std::size_t external_no_return_symbols{};
};

/// Reports exact counters for the bounded per-context pseudo-instruction flow cache.
export struct InstructionFlowCacheStatistics final {
    /// Number of flow-decode requests served through the cache boundary.
    std::uint64_t lookups{};
    /// Number of requests satisfied from a retained flow fact.
    std::uint64_t hits{};
    /// Number of requests that invoked Sleigh after a cache miss.
    std::uint64_t misses{};
    /// Number of older facts evicted to preserve the fixed entry bound.
    std::uint64_t evictions{};
    /// Number of currently retained address facts.
    std::size_t entries{};
};

/// Owns PE memory, Sleigh decoding, and all mutable analysis artifacts.
///
/// The implementation follows the observable contracts of Ghidra's
/// `ProgramDB`, `Listing`, `ReferenceManager`, `CreateFunctionCmd`,
/// `BasicBlockModel`, and `SimpleBlockModel` while keeping this native context
/// independent from the Java database layer.
export class GHIDRA_ANALYZER_MODULE_EXPORT AnalysisContext final {
private:
    /// Keeps aggregate counts for one canonical mutation family while excluding individual addresses and payloads.
    struct MutationCounts {
        /// Number of calls reaching this mutation boundary.
        std::size_t attempted{};
        /// Number of calls that changed the selected analysis state.
        std::size_t applied{};
        /// Number of calls that refined an existing relation without adding a second record.
        std::size_t merged{};
        /// Number of calls that found an identical or already-satisfied state.
        std::size_t duplicate_noop{};
        /// Number of calls blocked by a stronger source-priority fact.
        std::size_t superseded_by_priority{};
        /// Number of calls blocked by an existing code or data range.
        std::size_t overlap_rejected{};
        /// Number of calls rejected by validation or missing prerequisites.
        std::size_t rejected{};
    };

    /// Holds compact instruction-flow facts for the immutable image owned by this analysis context.
    struct InstructionFlowCache final {
        std::mutex mutex;
        std::unordered_map<Address, sleigh_runtime::InstructionFlow> facts;
        std::deque<Address> insertion_order;
        std::uint64_t lookups{};
        std::uint64_t hits{};
        std::uint64_t misses{};
        std::uint64_t evictions{};
    };

    /// Exact duplicate key matching the relation fields used by add_reference before access refinement.
    using ReferenceIdentity =
        std::tuple<Address, Address, ReferenceKind, std::optional<std::size_t>, std::optional<std::int64_t>>;
    /// Source lookup key for finding the first stronger non-analysis relation at the same destination.
    using ReferenceSourceKey = std::tuple<Address, Address, std::optional<std::size_t>>;
    /// Orders stable function-node pointers by their immutable entry so page queries retain deterministic map order.
    struct FunctionBodyOwnerLess final {
        /// Compares function owners by entry while the backing std::map node is alive.
        /// @param left First non-null owner pointer held by a page bucket.
        /// @param right Second non-null owner pointer held by a page bucket.
        /// @return True when left has the lower function entry.
        /// @remarks Function nodes stay stable in functions_; removal erases these pointers before destroying a node.
        [[nodiscard]] bool operator()(const Function* left, const Function* right) const noexcept {
            return left->entry < right->entry;
        }
    };
    /// Stable ordered-map iterator retained by the Shared Return hot-path lookup cache.
    using FunctionBodyInstructionIterator = std::map<Address, InstructionRecord>::iterator;
    /// Current candidate body as disjoint inclusive ranges keyed by each range's first byte.
    using MutableBodyRangeIndex = std::map<Address, Address>;

    /// Retains exact owner intersections for one clipped candidate body until that page's owners change.
    struct FunctionBodyPageOverlapCacheEntry final {
        /// Exact candidate ranges clipped to this cache entry's 4 KiB page.
        std::vector<AddressRange> candidate_ranges;
        /// Stable function nodes whose current bodies intersected those exact clipped ranges.
        std::vector<Function*> intersecting_owners;
    };

    /// Holds one existing function's body state while a candidate body is reconciled against Ghidra's overlap rules.
    struct PlannedFunctionBodyEdit final {
        /// Existing function entry whose body will be replaced after the new candidate survives validation.
        Address entry{};
        /// Retained instruction starts used to rebuild the owner's normalized ranges and control-flow graph.
        std::set<Address> instruction_starts;
        /// Coarse pages currently indexed for the original owner body.
        std::vector<Address> old_pages;
        /// Coarse pages that must index the owner's rebuilt body after the edit commits.
        std::vector<Address> new_pages;
    };

    /// Bounds the transient iterator cache so a large binary cannot retain one hash node for every decoded target.
    static constexpr std::size_t maximum_shared_return_instruction_cache_entries = 524288U;
    /// Bounds retained page-local overlap evidence for the duration of one analysis context.
    static constexpr std::size_t maximum_function_body_page_overlap_cache_entries = 32768U;

    /// Compact identity used only when a transient caller counts proposals without retaining their body evidence.
    struct CandidateProposalFingerprint final {
        /// Exact entry address remains part of proposal identity.
        Address entry{};
        /// First independent rolling digest over proposal metadata and stable instruction identities.
        std::uint64_t first{};
        /// Second independent rolling digest reduces collisions in benchmark-only de-duplication.
        std::uint64_t second{};

        /// Compares compact proposal identities without retaining any range or instruction payload.
        [[nodiscard]] bool operator==(const CandidateProposalFingerprint&) const noexcept = default;
    };

    /// Hashes a compact proposal fingerprint for membership in the transient accounting set.
    struct CandidateProposalFingerprintHash final {
        /// Produces a well-mixed bucket value from both proposal digests and the exact entry.
        /// @param fingerprint Compact identity created while validating one complete proposal.
        /// @return Hash-table bucket value; equality still compares all fingerprint fields.
        [[nodiscard]] std::size_t operator()(const CandidateProposalFingerprint& fingerprint) const noexcept {
            const std::uint64_t mixed = fingerprint.entry ^ std::rotl(fingerprint.first, 19) ^
                                        std::rotl(fingerprint.second, 43);
            return static_cast<std::size_t>(mixed ^ (mixed >> 32U));
        }
    };

    /// Commits exactly one bounded result category when a canonical mutation method exits.
    class MutationScope final {
    public:
        /// Starts an aggregate mutation record for one stable artifact family.
        /// @param context Analysis context whose aggregate counters receive this attempt.
        /// @param family Stable low-cardinality mutation family name.
        MutationScope(AnalysisContext& context, std::string_view family) noexcept : context_(context), family_(family) {}

        /// Records the completed outcome without exposing the mutation's payload or address.
        ~MutationScope() noexcept {
            context_.record_mutation(family_, outcome_);
        }

        /// Prevents a mutation record from being counted twice through scope copying.
        MutationScope(const MutationScope&) = delete;

        /// Prevents a mutation record from being reassigned to another family.
        MutationScope& operator=(const MutationScope&) = delete;

        /// Selects the terminal result category reported when this mutation method returns.
        /// @param outcome Stable result category such as applied, merged, duplicate_noop, or rejected.
        void finish(std::string_view outcome) noexcept {
            outcome_ = outcome;
        }

    private:
        /// Analysis context that owns aggregate mutation totals.
        AnalysisContext& context_;
        /// Static family name identifying the canonical mutation boundary.
        std::string_view family_;
        /// Terminal result used when this scope leaves its mutation method.
        std::string_view outcome_{"rejected"};
    };

    /// Returns whether a function contributes to the aggregate stack-frame count.
    /// @param function Function record whose recovered frame and variable state is inspected.
    /// @return True when any stack-frame metadata or stack-variable record is present.
    [[nodiscard]] static bool has_stack_frame_metadata(const Function& function) noexcept {
        return function.stack_frame_size != 0U || function.stack_pointer_delta != 0 ||
               function.frame_pointer.has_value() || !function.stack_variables.empty();
    }

    /// Increments aggregate mutation totals and contains allocation failures so telemetry cannot alter analysis.
    /// @param family Stable low-cardinality artifact family name.
    /// @param outcome Terminal result category selected by the mutation boundary.
    void record_mutation(std::string_view family, std::string_view outcome) noexcept {
        try {
            // Heterogeneous lookup avoids constructing a temporary string for every decoded instruction mutation.
            auto found = mutation_counts_.find(family);
            if (found == mutation_counts_.end()) {
                found = mutation_counts_.try_emplace(std::string{family}).first;
            }
            auto& counts = found->second;
            ++counts.attempted;
            if (outcome == "applied") {
                ++counts.applied;
            } else if (outcome == "merged") {
                ++counts.merged;
            } else if (outcome == "duplicate_noop") {
                ++counts.duplicate_noop;
            } else if (outcome == "superseded_by_priority") {
                ++counts.superseded_by_priority;
            } else if (outcome == "overlap_rejected") {
                ++counts.overlap_rejected;
            } else {
                ++counts.rejected;
            }
        } catch (...) {
            // Mutation accounting is best-effort and must never change program-analysis behavior.
        }
    }

    /// Aggregate counts are differenced by the manager around each analyzer invocation.
    std::map<std::string, MutationCounts, std::less<>> mutation_counts_;
    /// Cached observable entity totals updated only when the corresponding committed mutation changes state.
    AnalysisContextArtifactStatistics artifact_statistics_;

    /// Builds path-independent provenance from the exact compiled decoder selected by the loaded runtime.
    /// @param decoder Already initialized decoder whose immutable compiled-byte identity produced instructions.
    /// @param machine PE machine value that selects the processor-context mode for this analysis.
    /// @return Stable schema-qualified digest that changes when the decoder bytes or machine mode changes.
    /// @throws std::runtime_error when the decoder did not expose its loaded compiled-byte identity.
    [[nodiscard]] static std::string decoder_identity_for(const sleigh_runtime::Decoder& decoder,
                                                         pe::Machine machine) {
        constexpr std::string_view specification_prefix{"sleigh-spec-sha256-v1-"};
        const auto loaded_specification = decoder.specification_fingerprint();
        if (!loaded_specification.starts_with(specification_prefix) ||
            loaded_specification.size() != specification_prefix.size() + 64U)
            throw std::runtime_error("Loaded Sleigh runtime has no valid compiled-byte identity");

        // Candidate provenance follows the immutable translator selected at construction, even if the file path is
        // replaced after loading; rereading the path here could misidentify the decoder that produced the evidence.
        return "sleigh-sla-sha256-v1:" + loaded_specification.substr(specification_prefix.size()) +
               ":pe-machine:" + std::to_string(static_cast<std::uint16_t>(machine));
    }

    /// Combines access evidence when independent decoders identify the same memory relation.
    /// @param left Access classification already stored on the relation.
    /// @param right New access classification supplied by the current producer.
    /// @return The least restrictive union, preserving a known read or write direction.
    [[nodiscard]] static ReferenceAccess merge_reference_access(ReferenceAccess left, ReferenceAccess right) {
        if (left == ReferenceAccess::unspecified) {
            return right;
        }
        if (right == ReferenceAccess::unspecified || left == right || left == ReferenceAccess::read_write) {
            return left;
        }
        return ReferenceAccess::read_write;
    }

    /// Adds a displacement to an address without allowing wraparound.
    [[nodiscard]] static std::optional<Address> checked_add(Address address, std::uint64_t displacement) {
        if (displacement > std::numeric_limits<Address>::max() - address) {
            return std::nullopt;
        }
        return address + displacement;
    }

    /// Returns the end address of a decoded instruction without permitting an overflowing length.
    [[nodiscard]] static std::optional<Address> instruction_end(Address address, std::size_t length) {
        if (length == 0) {
            return std::nullopt;
        }
        return checked_add(address, static_cast<std::uint64_t>(length - 1));
    }

    /// Promotes common decoder flow facts to the compact persisted Listing scan record.
    [[nodiscard]] static ProjectCoverageInstruction project_coverage_instruction(Address address, std::uint32_t length,
                                                                                   bool call_flow,
                                                                                   bool has_fallthrough) {
        const auto fallthrough = has_fallthrough ? checked_add(address, length) : std::nullopt;
        return ProjectCoverageInstruction{address, length, call_flow, fallthrough};
    }

    /// Number of low address bits used to group exact instruction intervals into 4 KiB overlap-query pages.
    static constexpr unsigned int instruction_overlap_page_shift = 12U;

    /// Stores one exact instruction interval clipped to a page in the lazily built data-overlap index. Records are
    /// ordered by their clipped start within each page bucket so an overlap query can bound candidates by address.
    struct InstructionPageRange final {
        /// First byte of the instruction interval within this page.
        Address start{};
        /// Last byte of the instruction interval within this page.
        Address end{};
    };

    /// Owns the portable mutable analysis state persisted at a cache-phase boundary.
    /// Pointer-bearing indexes and observers are excluded because restore rebuilds or preserves them from live context.
    struct CacheSnapshot final {
        /// Schema marker that rejects snapshots from incompatible state layouts.
        std::uint32_t schema_version{10U};
        /// Current manager-run tag used to distinguish callbacks within one analysis from later manual phases.
        std::uint8_t analysis_run_generation{};
        /// Flow traversal generation used to keep visit stamps unique across resumed work.
        std::uint64_t flow_visit_generation{};
        /// Function-body traversal generation used to keep body-walk stamps unique across resumed work.
        std::uint64_t function_body_visit_generation{};
        /// Cumulative number of function owners edited during rebuilt-body overlap reconciliation.
        std::uint64_t rebuilt_body_overlap_owner_edit_count{};
        /// Canonical decoded instructions and their outgoing reference-index lists.
        std::map<Address, InstructionRecord> instructions;
        /// Sparse exact BRANCHIND instruction starts, persisted to avoid rebuilding from the full Listing on restore.
        std::set<Address> indirect_branch_addresses;
        /// False when the persisted sparse index reached its explicit bound and callers require exact fallback.
        bool indirect_branch_index_complete{true};
        /// Whether ordered-neighbor checks remain exact for all code units.
        bool instruction_code_units_non_overlapping{true};
        /// Exact page-clipped instruction intervals used by the permissive overlap fallback.
        std::unordered_map<Address, std::vector<InstructionPageRange>> instruction_ranges_by_page;
        /// Whether the overlap index has already been constructed for this context.
        bool instruction_overlap_index_built{};
        /// Number of page-clipped intervals retained by the overlap index.
        std::size_t instruction_overlap_indexed_interval_count{};
        /// Number of data-overlap queries served by the page index.
        std::size_t instruction_overlap_query_count{};
        /// Time spent building the instruction-overlap index in microseconds.
        std::uint64_t instruction_overlap_index_build_microseconds{};
        /// Exact total byte length of all retained decoded instructions.
        std::size_t instruction_byte_count{};
        /// Ordered canonical references.
        std::vector<Reference> references;
        /// Destination to stable relation positions retained after an incoming query builds the index.
        std::unordered_map<Address, std::vector<std::size_t>> reference_target_indices;
        /// Whether the saved incoming-reference index reflects the complete reference vector.
        bool reference_target_index_built{};
        /// Relations awaiting their source instruction, preserving provider-created edge ordering.
        std::map<Address, std::vector<std::size_t>> pending_reference_indices_by_source;
        /// Canonical defined data units keyed by their starting address.
        std::map<Address, DataObject> data;
        /// Sorted virtual string fields retained separately from their non-overlapping top-level Listing owners.
        std::map<Address, std::vector<DataObject>> string_components_by_owner;
        /// Canonical function map keyed by stable entry address.
        std::map<Address, Function> functions;
        /// Reverse unresolved body-extension targets keyed by newly decoded boundary addresses.
        std::unordered_map<Address, std::vector<Address>> function_body_extension_owners_by_target;
        /// Unresolved extension targets retained per function entry for exact repair scheduling.
        std::unordered_map<Address, std::vector<Address>> function_body_extension_targets_by_entry;
        /// Newly decoded but not yet flow-expanded targets awaiting a body repair.
        std::unordered_map<Address, std::vector<Address>> pending_function_body_repair_targets_by_entry;
        /// User-visible bookmarks retained by analysis.
        std::vector<Bookmark> bookmarks;
        /// Ordered constant propagation facts.
        std::vector<ConstantFact> constant_facts;
        /// Imported and discovered external symbol records.
        std::vector<ExternalSymbol> external_symbols;
        /// Strings committed to the Listing model.
        std::vector<StringRecord> strings;
        /// Local and external symbols committed by analyzers.
        std::vector<SymbolRecord> symbols;
        /// Data archives processed by the analysis.
        std::vector<DataArchiveRecord> data_archives;
        /// Address tables discovered and retained by analyzers.
        std::vector<AddressTableRecord> address_tables;
        /// Embedded media objects discovered in mapped memory.
        std::vector<EmbeddedMediaRecord> embedded_media;
        /// Symbols imported from PDB metadata.
        std::vector<PdbSymbolRecord> pdb_symbols;
        /// Type graph imported from PDB metadata.
        std::vector<PdbTypeRecord> pdb_types;
        /// External procedure entries available to call-reference consumers.
        std::set<Address> external_entries;
        /// Function-start candidates awaiting one of the delayed search phases.
        std::map<Address, std::size_t> potential_function_starts;
        /// Per-candidate matching and validation properties used by later phases.
        std::map<Address, FunctionStartProperties> potential_function_properties;
        /// Complete candidate proposals retained before selected-map body normalization.
        std::vector<FunctionCandidateProposal> function_candidate_proposals;
        /// Proposal positions grouped by entry for duplicate-aware candidate comparison.
        std::unordered_map<Address, std::vector<std::size_t>> function_candidate_proposal_indices_by_entry;
        /// Whether complete proposal payloads remain retained in this benchmark context.
        bool retain_function_candidate_proposals{true};
        /// Number of distinct complete proposals, including compact benchmark-only records.
        std::size_t function_candidate_proposal_count{};
        /// Compact duplicate proposal identities retained when complete bodies are intentionally discarded.
        std::unordered_set<CandidateProposalFingerprint, CandidateProposalFingerprintHash>
            transient_candidate_proposal_fingerprints;
        /// Unique transient proposal entries grouped by producer for bounded benchmark diagnosis.
        std::map<std::string, std::unordered_set<Address>, std::less<>> transient_candidate_entries_by_producer;
        /// Aggregate mutation outcomes used by progress attribution and analyzer benchmark reports.
        std::map<std::string, MutationCounts, std::less<>> mutation_counts;
        /// Exact artifact totals maintained by committed context mutations.
        AnalysisContextArtifactStatistics artifact_statistics;
        /// Next monotonic sequence assigned to a committed context event.
        std::uint64_t next_event_sequence{1U};
        /// Number of instructions decoded during the retained context lifetime.
        std::size_t total_disassembled{};
    };

    /// Adds one instruction's exact interval to every page it intersects.
    /// @param start First address of the instruction code unit.
    /// @param end Inclusive final address of the instruction code unit.
    /// @remarks The initial map walk visits instructions in address order and appends to sorted page vectors. Once the
    /// index is published, later insertions use ordered insertion so permissive direct instruction additions remain
    /// visible to subsequent data-overlap checks.
    void add_instruction_range_to_overlap_index(Address start, Address end) {
        if (end < start) {
            return;
        }
        const Address first_page = start >> instruction_overlap_page_shift;
        const Address last_page = end >> instruction_overlap_page_shift;
        Address page = first_page;
        for (;;) {
            const Address page_start = page << instruction_overlap_page_shift;
            const Address page_end = page_start | ((Address{1U} << instruction_overlap_page_shift) - 1U);
            const InstructionPageRange range{std::max(start, page_start), std::min(end, page_end)};
            auto& page_ranges = instruction_ranges_by_page_[page];
            if (!instruction_overlap_index_built_) {
                page_ranges.push_back(range);
            } else {
                const auto insertion = std::lower_bound(
                    page_ranges.begin(), page_ranges.end(), range.start,
                    [](const InstructionPageRange& existing, Address candidate_start) {
                        return existing.start < candidate_start;
                    });
                page_ranges.insert(insertion, range);
            }
            ++instruction_overlap_indexed_interval_count_;
            if (page == last_page) {
                return;
            }
            ++page;
        }
    }

    /// Builds the exact page broad phase once, retaining overlapping code-unit intervals rather than losing old owners.
    /// @remarks This work is deferred until permissive overlapping code makes the neighbor-only test insufficient.
    /// Later instruction insertions extend the completed index through `add_instruction_range_to_overlap_index`.
    void ensure_instruction_overlap_index() {
        if (instruction_overlap_index_built_) {
            return;
        }
        const auto build_started = std::chrono::steady_clock::now();
        instruction_ranges_by_page_.clear();
        instruction_ranges_by_page_.reserve(instructions_.size() / 512U + 1U);
        std::size_t instructions_indexed{};
        for (const auto& [address, record] : instructions_) {
            if ((instructions_indexed % 65536U) == 0U) {
                report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = active_analyzer_name_.empty() ? "Data Overlap Index" : active_analyzer_name_,
                    .phase = "indexing instruction ranges for data overlap checks",
                    .completed = instructions_indexed,
                    .total = instructions_.size(),
                    .instructions_examined = instructions_indexed,
                });
            }
            ++instructions_indexed;
            const auto end = instruction_end(address, record.instruction.length);
            if (end) {
                add_instruction_range_to_overlap_index(address, *end);
            }
        }
        instruction_overlap_index_built_ = true;
        instruction_overlap_index_build_microseconds_ = static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - build_started)
                .count());
    }

    /// Tests a data range against exact instruction intervals in only the pages it can intersect.
    /// @param start First byte of the candidate data object.
    /// @param end Inclusive final byte of the candidate data object.
    /// @return True when at least one decoded code unit overlaps the data range.
    /// @remarks Page membership narrows the candidates; the final inclusive interval check preserves behavior for
    /// overlapping instruction starts and code units that cross page boundaries.
    [[nodiscard]] bool instruction_ranges_overlap(Address start, Address end) {
        ensure_instruction_overlap_index();
        ++instruction_overlap_query_count_;
        const Address first_page = start >> instruction_overlap_page_shift;
        const Address last_page = end >> instruction_overlap_page_shift;
        Address page = first_page;
        for (;;) {
            const auto page_ranges = instruction_ranges_by_page_.find(page);
            if (page_ranges != instruction_ranges_by_page_.end()) {
                const Address page_start = page << instruction_overlap_page_shift;
                const Address page_end = page_start | ((Address{1U} << instruction_overlap_page_shift) - 1U);
                const Address query_start = std::max(start, page_start);
                const Address query_end = std::min(end, page_end);
                const auto after = std::upper_bound(
                    page_ranges->second.begin(), page_ranges->second.end(), query_end,
                    [](Address query, const InstructionPageRange& range) { return query < range.start; });
                for (auto candidate = page_ranges->second.begin(); candidate != after; ++candidate) {
                    if (candidate->end >= query_start) {
                        return true;
                    }
                }
            }
            if (page == last_page) {
                return false;
            }
            ++page;
        }
    }

public:
    /// Classifies the isolated Listing's reserved undefined types for pointer, string, and alignment replacement.
    /// @param type Stored native type spelling for one data object.
    /// @return True when the object models Ghidra undefined data and carries no user-defined interpretation.
    /// @remarks This pure trait does not authorize replacement by itself; callers still preflight mapping and overlap.
    [[nodiscard]] static bool is_undefined_data_type(std::string_view type) noexcept {
        return type == "undefined" || type.starts_with("undefined");
    }

private:
    /// Finds an existing instruction code unit containing an address in
    /// logarithmic time, preserving Listing offcut rejection without scanning
    /// every decoded instruction.
    [[nodiscard]] static bool is_instruction_offcut(const AnalysisContext& context, Address address) {
        const auto iterator = context.instructions_.upper_bound(address);
        if (iterator == context.instructions_.begin()) {
            return false;
        }
        const auto previous = std::prev(iterator);
        if (address == previous->first) {
            return false;
        }
        const auto end = instruction_end(previous->first, previous->second.instruction.length);
        return end && address <= *end;
    }

    /// Formats default function names with Ghidra's lowercase hexadecimal address spelling.
    [[nodiscard]] static std::string address_name(Address address) {
        std::ostringstream stream;
        stream << "FUN_" << std::nouppercase << std::hex << address;
        return stream.str();
    }

    /// Maps a decoded flow kind to the reference category used by the listing.
    [[nodiscard]] static std::optional<ReferenceKind> reference_kind(sleigh_runtime::FlowKind kind) {
        switch (kind) {
            case sleigh_runtime::FlowKind::branch:
                return ReferenceKind::unconditional_jump;
            case sleigh_runtime::FlowKind::conditional_branch:
                return ReferenceKind::conditional_jump;
            case sleigh_runtime::FlowKind::conditional_call:
                return ReferenceKind::conditional_call;
            case sleigh_runtime::FlowKind::call:
                return ReferenceKind::unconditional_call;
            case sleigh_runtime::FlowKind::indirect_branch:
                return ReferenceKind::computed_jump;
            case sleigh_runtime::FlowKind::indirect_call:
                return ReferenceKind::computed_call;
            default:
                return std::nullopt;
        }
    }

    /// Returns whether a p-code value names the decoded memory operand at one mapped address.
    [[nodiscard]] static bool is_target_memory_location(const sleigh_runtime::Varnode& location, Address target) {
        const std::string_view space = location.space.name();
        return location.offset == target && space != "const" && space != "register" && space != "unique";
    }

    /// Derives the read/write access Ghidra records for one decoded operand reference.
    [[nodiscard]] static ReferenceAccess operand_reference_access(const sleigh_runtime::Instruction& instruction,
                                                                  std::size_t operand_index, Address target) {
        ReferenceAccess access = ReferenceAccess::unspecified;
        for (const auto& operation : instruction.pcode) {
            ReferenceAccess current = ReferenceAccess::unspecified;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::load ||
                operation.opcode == sleigh_runtime::PcodeOpcode::store) {
                const std::size_t source_operand =
                    operation.source_operand.value_or(operation.opcode == sleigh_runtime::PcodeOpcode::load ? 1U : 0U);
                if (source_operand != operand_index) {
                    continue;
                }
                current = operation.opcode == sleigh_runtime::PcodeOpcode::load ? ReferenceAccess::read
                                                                                : ReferenceAccess::write;
            } else {
                const bool reads_target =
                    std::ranges::any_of(operation.inputs, [target](const auto& input) {
                        return is_target_memory_location(input, target);
                    });
                const bool writes_target =
                    operation.output && is_target_memory_location(*operation.output, target);
                if (reads_target && writes_target) {
                    current = ReferenceAccess::read_write;
                } else if (reads_target) {
                    current = ReferenceAccess::read;
                } else if (writes_target) {
                    current = ReferenceAccess::write;
                }
            }
            if (current == ReferenceAccess::unspecified) {
                continue;
            }
            if (access == ReferenceAccess::unspecified || access == current) {
                access = current;
            } else {
                access = ReferenceAccess::read_write;
            }
        }
        return access;
    }

    /// Resolves a memory target encoded by an instruction's structured operand objects.
    [[nodiscard]] std::optional<Address> operand_memory_target(const sleigh_runtime::Instruction& instruction,
                                                               std::size_t operand_index) const {
        const auto& operand = instruction.operands[operand_index];
        if (operand.kind != sleigh_runtime::OperandKind::memory && operand.kind != sleigh_runtime::OperandKind::address) {
            return std::nullopt;
        }
        if (operand.value) {
            const Address target = *operand.value;
            if (image_->find_memory_region(target) ||
                std::ranges::any_of(instruction.pcode, [target](const auto& operation) {
                    if (operation.output && is_target_memory_location(*operation.output, target)) {
                        return true;
                    }
                    return std::ranges::any_of(operation.inputs, [target](const auto& input) {
                        return is_target_memory_location(input, target);
                    });
                })) {
                return target;
            }
        }
        for (const auto& object : operand.objects) {
            if (object.kind != sleigh_runtime::Operand::HashObject::Kind::address || object.value < 0) {
                continue;
            }
            const Address target = static_cast<Address>(object.value);
            return target;
        }
        // On x86, Sleigh exposes absolute memory operands as scalar hash objects. Usually p-code directly names the
        // target; a displacement in [RAX+0x3000] must not become a reference, so require a matching non-constant
        // memory-space p-code varnode. A strict printed [0xADDRESS] literal is also accepted above because some
        // instructions such as PREFETCHW do not emit LOAD/STORE p-code despite carrying a concrete operand address.
        // Keep unmapped absolute addresses too, matching Ghidra CodeManager.addReferencesForInstruction(), which
        // creates default references independent of memory mapping.
        for (const auto& object : operand.objects) {
            if (object.kind != sleigh_runtime::Operand::HashObject::Kind::scalar || object.value < 0) {
                continue;
            }
            const Address target = static_cast<Address>(object.value);
            // Some x86 instructions (notably PREFETCHW) print a resolved memory operand as [0xADDRESS] but do not
            // emit LOAD/STORE p-code. In that case Sleigh's scalar hash object is the effective address, not a
            // displacement. Accept it only when the complete bracket expression is the same literal and has no
            // segment override; GS:[0x58] is a thread-local offset, not the RAM address 0x58. Expressions such as
            // [RAX + 0xADDRESS] still require p-code to name the target.
            const auto open_bracket = operand.text.find('[');
            const auto close_bracket = operand.text.find(']', open_bracket == std::string::npos ? 0U : open_bracket + 1U);
            if (open_bracket != std::string::npos && close_bracket != std::string::npos &&
                operand.text.substr(0U, open_bracket).find(':') == std::string::npos) {
                std::string_view expression{operand.text.data() + open_bracket + 1U,
                                            close_bracket - open_bracket - 1U};
                while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.front())) != 0) {
                    expression.remove_prefix(1U);
                }
                while (!expression.empty() && std::isspace(static_cast<unsigned char>(expression.back())) != 0) {
                    expression.remove_suffix(1U);
                }
                if (expression.starts_with("0x") || expression.starts_with("0X")) {
                    expression.remove_prefix(2U);
                    Address printed_address{};
                    const auto [parsed_end, parse_error] =
                        std::from_chars(expression.data(), expression.data() + expression.size(), printed_address, 16);
                    if (parse_error == std::errc{} && parsed_end == expression.data() + expression.size() &&
                        printed_address == target) {
                        return target;
                    }
                }
            }
            const bool names_target = std::ranges::any_of(instruction.pcode, [target](const auto& operation) {
                if (operation.output && is_target_memory_location(*operation.output, target)) {
                    return true;
                }
                return std::ranges::any_of(operation.inputs, [target](const auto& input) {
                    return is_target_memory_location(input, target);
                });
            });
            if (names_target) {
                return target;
            }
        }
        for (const auto& operation : instruction.pcode) {
            if (operation.opcode != sleigh_runtime::PcodeOpcode::load &&
                operation.opcode != sleigh_runtime::PcodeOpcode::store) {
                continue;
            }
            const std::size_t source_operand =
                operation.source_operand.value_or(operation.opcode == sleigh_runtime::PcodeOpcode::load ? 1U : 0U);
            if (source_operand != operand_index || operation.inputs.empty()) {
                continue;
            }
            const std::size_t address_input = operation.opcode == sleigh_runtime::PcodeOpcode::store &&
                                                      operation.inputs.size() >= 2U
                                                  ? operation.inputs.size() - 2U
                                                  : operation.inputs.size() - 1U;
            const auto& address_operand = operation.inputs[address_input];
            const Address target = address_operand.offset;
            if (address_operand.space.name() != "const" && address_operand.space.name() != "register" &&
                address_operand.space.name() != "unique") {
                return target;
            }
        }
        return std::nullopt;
    }

    /// Returns whether a reference is a call reference.
    [[nodiscard]] static bool is_call_reference(ReferenceKind kind) {
        return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
               kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
    }

    /// Tracks register dataflow across the short instruction sequence examined for one possible thunk.
    /// @remarks Ghidra's CreateThunkFunctionCmd keeps definitions and uses across instructions, then rejects any
    /// unconsumed visible register output before accepting the final transfer.
    struct ThunkRegisterState final {
        /// Wide register outputs that may be side effects unless a later p-code operation consumes them.
        std::vector<sleigh_runtime::Varnode> written_registers;
        /// Register inputs consumed by p-code operations in the candidate sequence.
        std::vector<sleigh_runtime::Varnode> used_registers;
    };

    /// Returns whether one earlier register definition contains the requested alias or subregister.
    /// @param definitions Register values already established by earlier p-code outputs.
    /// @param requested Register input whose known-value dependency must be checked.
    /// @return True when a definition in the same register space fully covers the requested storage range.
    [[nodiscard]] static bool thunk_register_is_defined(const std::vector<sleigh_runtime::Varnode>& definitions,
                                                        const sleigh_runtime::Varnode& requested) {
        return std::ranges::any_of(definitions, [&requested](const sleigh_runtime::Varnode& definition) {
            return definition.space == requested.space && definition.offset <= requested.offset &&
                   definition.size >= requested.size &&
                   requested.offset - definition.offset <= definition.size - requested.size;
        });
    }

    /// Applies Ghidra-compatible register-use checks to one instruction's p-code operations.
    /// @param instruction Decoded instruction whose ordered operations contribute to the candidate thunk.
    /// @param state Mutable definitions and uses accumulated from earlier instructions in the same candidate.
    /// @return True when the instruction has no rejected memory/call effects and every wide register input is known.
    /// @sideeffects Adds register definitions and uses to `state`; byte-sized register outputs remain intentionally
    /// untracked because Ghidra treats them as ignorable flag-like effects on the PE address spaces handled here.
    [[nodiscard]] static bool has_thunk_side_effects(const sleigh_runtime::Instruction& instruction,
                                                     ThunkRegisterState& state) {
        for (const auto& operation : instruction.pcode) {
            if (operation.opcode == sleigh_runtime::PcodeOpcode::store ||
                operation.opcode == sleigh_runtime::PcodeOpcode::call ||
                operation.opcode == sleigh_runtime::PcodeOpcode::call_ind ||
                operation.opcode == sleigh_runtime::PcodeOpcode::call_other ||
                operation.opcode == sleigh_runtime::PcodeOpcode::cbranch) {
                return true;
            }

            const bool output_is_register = operation.output && operation.output->space == "register";
            const bool output_is_ignored_byte_register = output_is_register && operation.output->size <= 1U;
            if (operation.opcode == sleigh_runtime::PcodeOpcode::copy && operation.output &&
                operation.output->space != "unique" && !output_is_register) {
                // Ghidra rejects COPY into an address space and STORE to memory, but permits arithmetic p-code that
                // updates RAM in place; GTA5 thunk wrappers use AND [global], 0 before their tail jump.
                return true;
            }

            for (const auto& input : operation.inputs) {
                if (input.space != "register") {
                    continue;
                }
                // Ghidra permits byte-sized register inputs without a prior definition but requires wider values to
                // come from the processor context or an earlier p-code output. PE contexts do not retain those
                // initial register values, so the native approximation accepts only definitions seen in this walk.
                if (input.size > 1U && !thunk_register_is_defined(state.written_registers, input)) {
                    return true;
                }
                if (!operation.output || operation.output->size >= input.size) {
                    if (std::ranges::find(state.used_registers, input) == state.used_registers.end()) {
                        state.used_registers.push_back(input);
                    }
                }
            }

            if (output_is_register && !output_is_ignored_byte_register) {
                if (std::ranges::find(state.written_registers, *operation.output) == state.written_registers.end()) {
                    state.written_registers.push_back(*operation.output);
                }
                std::erase(state.used_registers, *operation.output);
            }
        }
        return false;
    }

    /// Returns whether an earlier wide register output remains a visible side effect after p-code use tracking.
    /// @param state Register definitions and uses collected for one thunk candidate.
    /// @return True when any written register has no exactly matching later use; hidden-register exceptions are not
    /// available from the current Sleigh adapter and therefore remain conservatively rejected.
    [[nodiscard]] static bool has_unconsumed_thunk_register_writes(const ThunkRegisterState& state) {
        return std::ranges::any_of(state.written_registers, [&state](const sleigh_runtime::Varnode& written) {
            return std::ranges::find(state.used_registers, written) == state.used_registers.end();
        });
    }

    /// Returns whether a reference is a flow reference usable by CFG construction.
    [[nodiscard]] static bool is_flow_reference(ReferenceKind kind) {
        return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump ||
               kind == ReferenceKind::computed_jump;
    }

    /// Resolves a body-flow address through the Shared Return cache before falling back to the ordered instruction map.
    /// @param address Instruction address whose exact decoded record is requested.
    /// @param cache_hit Output flag set when the existing transient cache supplied the stable iterator.
    /// @param shared_return_cache_enabled True only while the Shared Return body-walk optimization is active.
    /// @return The decoded instruction iterator, or the ordered-map end iterator when the address is undecoded.
    /// @remarks Only positive entries are cached. Instruction-map insertions preserve existing std::map iterators, and
    /// a previously missing address is looked up again so later decoding cannot be hidden by a negative cache entry.
    [[nodiscard]] FunctionBodyInstructionIterator find_function_body_instruction(Address address, bool& cache_hit,
                                                                                 bool shared_return_cache_enabled) {
        cache_hit = false;
        if (shared_return_cache_enabled) {
            if (const auto cached = shared_return_instruction_iterator_cache_.find(address);
                cached != shared_return_instruction_iterator_cache_.end()) {
                cache_hit = true;
                return cached->second;
            }
        }
        const auto instruction = instructions_.find(address);
        if (instruction != instructions_.end() && shared_return_cache_enabled &&
            shared_return_instruction_iterator_cache_.size() < maximum_shared_return_instruction_cache_entries) {
            shared_return_instruction_iterator_cache_.try_emplace(address, instruction);
            // The positive cache is append-only, so later body walks can test this flag instead of rehashing the key.
            instruction->second.shared_return_instruction_iterator_cached = true;
        }
        return instruction;
    }

    /// Remembers a reached instruction iterator so later candidate walks can avoid another tree lookup.
    /// @param instruction Stable iterator for an instruction already accepted by the current body traversal.
    /// @remarks Call only while the Shared Return cache is enabled; the marker avoids repeating a negative hash probe.
    /// @return No value; insertion is skipped after the bounded cache reaches capacity or when this address is known.
    /// The ordered instruction map is append-only for the lifetime of AnalysisContext, so its node iterators survive
    /// later disassembly insertions and remain valid while candidate functions are created.
    void cache_function_body_instruction(FunctionBodyInstructionIterator instruction) {
        if (shared_return_instruction_cache_has_capacity() &&
            !instruction->second.shared_return_instruction_iterator_cached) {
            shared_return_instruction_iterator_cache_.try_emplace(instruction->first, instruction);
            instruction->second.shared_return_instruction_iterator_cached = true;
        }
    }

    /// Reports whether another positive instruction iterator can be retained by the bounded Shared Return cache.
    /// @return True while the append-only lookup cache remains below its configured entry cap.
    [[nodiscard]] bool shared_return_instruction_cache_has_capacity() const noexcept {
        return shared_return_instruction_iterator_cache_.size() < maximum_shared_return_instruction_cache_entries;
    }

    /// Converts only an address-space p-code target into a mapped code address.
    /// @param context PE image used to translate an image-relative code target when needed.
    /// @param target Sleigh flow target; absent targets and non-RAM varnodes are values or storage locations, not code
    /// addresses.
    /// @return A mapped virtual address for a RAM-space target, or no value for an indirect/non-address target.
    /// @invariant Register, constant, unique, and other non-RAM space offsets must never be reinterpreted as PE RVAs.
    [[nodiscard]] static std::optional<Address> concrete_target(const AnalysisContext& context,
                                                                const std::optional<sleigh_runtime::Varnode>& target) {
        if (!target || target->space != "ram") {
            // P-code temporary offsets can numerically resemble image RVAs; translating them invents direct flow.
            return std::nullopt;
        }
        if (context.image().find_memory_region(target->offset)) {
            return target->offset;
        }
        const auto translated = context.image().rva_to_va(static_cast<pe::Rva>(target->offset));
        if (translated && context.image().find_memory_region(*translated)) {
            return *translated;
        }
        return std::nullopt;
    }

    /// Distinguishes concrete direct destinations from indirect operands while honoring compact benchmark records.
    /// @param record Instruction listing entry with stable flow metadata and the precomputed indirect-p-code marker.
    /// @return True when a target can be followed as a concrete instruction address without emulating indirect state.
    /// @remarks The Sleigh adapter preserves `BRANCHIND` and `CALLIND` operands as varnodes; those are not resolved
    /// Ghidra Listing flows unless a separate analysis materializes a reference. The marker is computed before p-code
    /// can be released, so both retained and compact records follow the same flow rule.
    [[nodiscard]] static bool has_concrete_decoded_flow_target(const InstructionRecord& record) {
        return record.instruction.flow.target.has_value() && !record.has_indirect_control_transfer_pcode;
    }

    /// Follows flow and fall-through references to construct a function body, reporting costly Shared Return scans.
    /// @param context Mutable analysis context supplying decoded instructions and active analyzer progress callbacks.
    /// @param entry Function entry whose reachable instruction body is collected.
    /// @param work_item_index Optional one-based outer candidate position shown in Shared Return progress checkpoints.
    /// @param work_item_total Optional outer candidate count shown beside the active body traversal.
    /// @return Sorted stable instruction iterators reachable from entry after provider-bound and function-entry guards.
    /// @sideeffects Marks decoded instructions with a context-local traversal epoch and emits bounded checkpoints only
    /// while Shared Return is following a large candidate body. Iterators remain valid because instruction records
    /// live in an append-only ordered map for the context's lifetime.
    [[nodiscard]] static std::vector<FunctionBodyInstructionIterator> follow_function_body(
        AnalysisContext& context, Address entry, std::size_t work_item_index = 0U,
        std::size_t work_item_total = 0U, bool shared_return_command_body = false) {
        std::vector<FunctionBodyInstructionIterator> body;
        using InstructionIterator = decltype(context.instructions_.begin());
        std::vector<InstructionIterator> work;
        work.reserve(4096U);
        std::uint64_t visit_generation = ++context.function_body_visit_generation_;
        if (visit_generation == 0U) {
            // A full epoch wrap is practically unreachable, but clearing markers keeps the sentinel value unambiguous.
            for (auto& [unused_address, instruction] : context.instructions_) {
                static_cast<void>(unused_address);
                instruction.last_function_body_visit_generation = 0U;
            }
            visit_generation = ++context.function_body_visit_generation_;
        }
        const auto enqueue_once = [&](InstructionIterator instruction) {
            // The instruction map is stable during this read-only walk, so its records can own the visited marker and
            // the queue can retain iterators instead of allocating one hash-table node per reached instruction.
            if (instruction->second.last_function_body_visit_generation != visit_generation) {
                instruction->second.last_function_body_visit_generation = visit_generation;
                work.push_back(instruction);
            }
        };
        if (const auto start = context.instructions_.find(entry); start != context.instructions_.end()) {
            enqueue_once(start);
        }
        // Shared Return queues function creation until its callback scope has closed. Preserve the producer identity
        // on that deferred body walk so it still uses the bounded iterator cache and reports its long-body progress.
        const bool report_shared_return_progress = shared_return_command_body ||
                                                   context.active_analyzer_name_ == "Shared Return Calls";
        std::string progress_phase;
        if (report_shared_return_progress) {
            progress_phase = work_item_total == 0U
                                 ? "following candidate body at " + address_name(entry)
                                 : std::format("following candidate {}/{} body at {}", work_item_index,
                                               work_item_total, address_name(entry));
        }
        std::uint64_t instructions_examined{};
        std::uint64_t flow_target_cache_hits{};
        std::uint64_t flow_target_cold_lookups{};
        const auto body_walk_started = std::chrono::steady_clock::now();
        for (std::size_t next_work_index = 0U; next_work_index < work.size(); ++next_work_index) {
            InstructionIterator instruction = work[next_work_index];
            while (instruction != context.instructions_.end()) {
                const Address address = instruction->first;
                if (address != entry && !context.options().allow_shared_function_body &&
                    context.function_entry_index_.contains(address)) {
                    // FollowFlow's ownership boundary is an exact function entry; unwind metadata does not stop flow.
                    break;
                }
                if (report_shared_return_progress) {
                    context.cache_function_body_instruction(instruction);
                }
                body.push_back(instruction);
                ++instructions_examined;
                if (report_shared_return_progress && (instructions_examined % 4096U) == 0U) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Shared Return Calls",
                        .phase = progress_phase +
                                 std::format(" | target cache {} hits / {} uncached / {} entries",
                                             flow_target_cache_hits, flow_target_cold_lookups,
                                             context.shared_return_instruction_iterator_cache_.size()),
                        .completed = instructions_examined,
                        .instructions_examined = instructions_examined,
                        .functions_examined = context.functions().size(),
                    });
                }

                const auto& decoded = instruction->second.instruction;
                const auto next = checked_add(address, decoded.length);
                bool suppressed_call_return = false;
                for (const auto reference_index : instruction->second.reference_indices) {
                    const auto& reference = context.references()[reference_index];
                    suppressed_call_return = suppressed_call_return ||
                                             (is_call_reference(reference.kind) &&
                                              reference.flow_override == FlowOverride::call_return);
                    // CreateFunctionCmd/FollowFlow follows control-flow references only. Data, scalar, stack, and
                    // external operands must not expand a body merely because their target has a decoded instruction.
                    if (!is_flow_reference(reference.kind)) {
                        continue;
                    }
                    bool cache_hit{};
                    const auto target = context.find_function_body_instruction(
                        reference.target, cache_hit, report_shared_return_progress);
                    flow_target_cache_hits += cache_hit ? 1U : 0U;
                    flow_target_cold_lookups += cache_hit ? 0U : 1U;
                    if (target != context.instructions_.end()) {
                        // PE unwind rows describe exceptions, while CreateFunctionCmd reconciles competing bodies
                        // after flow discovery; a row interior alone is not a traversal boundary.
                        enqueue_once(target);
                    }
                }

                if (suppressed_call_return ||
                    (!decoded.flow.has_fallthrough && decoded.flow.kind != sleigh_runtime::FlowKind::none) || !next) {
                    break;
                }
                // Consume a fresh contiguous fall-through node directly instead of pushing and later popping it from
                // the work vector. Branch destinations remain queued, so visited-generation semantics still prevent
                // duplicates when a branch also targets this node. Direct instruction insertion remains permissive
                // for overlapping code units, so an overlapping map neighbor can precede the exact fall-through
                // address; retain the legacy exact-address lookup for that uncommon representation.
                const auto fallthrough = std::next(instruction);
                if (fallthrough == context.instructions_.end() || fallthrough->first != *next) {
                    if (const auto exact_fallthrough = context.instructions_.find(*next);
                        exact_fallthrough != context.instructions_.end()) {
                        if (*next != entry && !context.options().allow_shared_function_body &&
                            context.function_entry_index_.contains(*next)) {
                            // Do not queue a sequential successor already owned by another function.
                            break;
                        }
                        enqueue_once(exact_fallthrough);
                    }
                    break;
                }
                if (fallthrough->first != entry && !context.options().allow_shared_function_body &&
                    context.function_entry_index_.contains(fallthrough->first)) {
                    // The fall-through path stops at an existing entry even when the instruction is already decoded.
                    break;
                }
                if (fallthrough->second.last_function_body_visit_generation == visit_generation) {
                    break;
                }
                fallthrough->second.last_function_body_visit_generation = visit_generation;
                instruction = fallthrough;
            }
        }
        // The former ordered body set exposed ascending addresses. Most large Shared Return bodies are linear and
        // already arrive in address order, so checking that invariant avoids an unnecessary O(n log n) sort while
        // retaining the exact ascending result for branching bodies.
        const auto body_sort_started = std::chrono::steady_clock::now();
        // Compare map keys while retaining the stable instruction nodes as the body representation.
        const auto instruction_address = [](FunctionBodyInstructionIterator instruction) {
            return instruction->first;
        };
        const bool body_was_already_sorted = std::ranges::is_sorted(body, {}, instruction_address);
        if (!body_was_already_sorted) {
            std::ranges::sort(body, {}, instruction_address);
        }
        const auto body_sort_finished = std::chrono::steady_clock::now();
        if (report_shared_return_progress && instructions_examined >= 4096U) {
            // Publish traversal and ordering time so a stalled candidate can be separated from a slow body sort.
            const auto walk_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(
                                               body_sort_started - body_walk_started)
                                               .count();
            const auto order_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(
                                                body_sort_finished - body_sort_started)
                                                .count();
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = std::format("{} | body walk {:.2f} ms; order {} {:.2f} ms; target cache {} hits / {} "
                                     "uncached / {} entries",
                                     progress_phase,
                                     static_cast<double>(walk_microseconds) / 1000.0,
                                     body_was_already_sorted ? "already sorted" : "sort",
                                     static_cast<double>(order_microseconds) / 1000.0, flow_target_cache_hits,
                                     flow_target_cold_lookups,
                                     context.shared_return_instruction_iterator_cache_.size()),
                .completed = instructions_examined,
                .instructions_examined = instructions_examined,
                .functions_examined = context.functions().size(),
            });
        }
        return body;
    }

    /// Converts instruction starts into the complete byte AddressSet used by Ghidra bodies.
    /// Coalesces sorted instruction starts into inclusive byte ranges for function ownership and oracle comparison.
    /// @tparam BodyStarts Ordered range of unique instruction addresses.
    /// @param context Analysis state supplying the decoded byte length for each instruction start.
    /// @param body Sorted starts whose complete instruction bytes form the returned ranges.
    /// @return Normalized, non-overlapping byte ranges in ascending address order.
    template <std::ranges::input_range BodyStarts>
    [[nodiscard]] static std::vector<AddressRange> build_body_ranges(const AnalysisContext& context,
                                                                     const BodyStarts& body) {
        std::vector<AddressRange> ranges;
        for (const Address start : body) {
            const auto instruction = context.instructions().find(start);
            const auto length =
                instruction == context.instructions().end() || instruction->second.instruction.length == 0
                    ? 1U
                    : instruction->second.instruction.length;
            const auto end = instruction_end(start, length);
            if (!end) {
                continue;
            }
            const auto adjacent = ranges.empty() ? std::optional<Address>{} : checked_add(ranges.back().end, 1);
            const bool same_listing_range = !ranges.empty() && adjacent && start <= *adjacent;
            if (same_listing_range) {
                ranges.back().end = std::max(ranges.back().end, *end);
            } else {
                ranges.push_back(AddressRange{start, *end});
            }
        }
        return ranges;
    }

    /// Converts legacy byte membership into sorted maximal ranges without retaining a second byte-level set.
    /// @param body Sorted exact bytes from a function whose normalized ranges are unavailable.
    /// @return Non-overlapping inclusive ranges that represent exactly the supplied byte set.
    /// @remarks This fallback is limited to legacy records; normal function bodies already own normalized ranges.
    [[nodiscard]] static std::vector<AddressRange> body_ranges_from_bytes(const std::set<Address>& body) {
        std::vector<AddressRange> ranges;
        for (const Address address : body) {
            const bool adjacent = !ranges.empty() && ranges.back().end != std::numeric_limits<Address>::max() &&
                                  address == ranges.back().end + 1U;
            if (adjacent) {
                ranges.back().end = address;
            } else {
                ranges.push_back(AddressRange{address, address});
            }
        }
        return ranges;
    }

    /// Tests one address against sorted, non-overlapping inclusive body ranges.
    /// @param ranges Normalized body ranges in ascending address order.
    /// @param address Address whose exact body membership is requested.
    /// @return True only when one range contains the address.
    [[nodiscard]] static bool body_ranges_contain_address(const std::vector<AddressRange>& ranges, Address address) {
        const auto after = std::upper_bound(
            ranges.begin(), ranges.end(), address,
            [](Address query, const AddressRange& range) { return query < range.start; });
        return after != ranges.begin() && std::prev(after)->contains(address);
    }

    /// Checks whether one normalized body intersects a requested inclusive address interval.
    /// @param ranges Sorted, non-overlapping body ranges to query.
    /// @param interval_start First address in the inclusive query interval.
    /// @param interval_end Last address in the inclusive query interval; values below the start yield no match.
    /// @return True only when at least one body byte lies in the requested interval.
    /// @remarks The lower-bound probe avoids scanning a large candidate body for each small existing owner.
    [[nodiscard]] static bool body_ranges_intersect_interval(const std::vector<AddressRange>& ranges,
                                                             Address interval_start, Address interval_end) {
        if (ranges.empty() || interval_start > interval_end) {
            return false;
        }
        const auto first = std::lower_bound(
            ranges.begin(), ranges.end(), interval_start,
            [](const AddressRange& range, Address query) { return range.end < query; });
        return first != ranges.end() && first->start <= interval_end;
    }

    /// Tests whether two normalized bodies intersect outside an inclusive interval that must be preserved.
    /// @param owner_ranges Existing owner's sorted body ranges before any planned carving.
    /// @param candidate_ranges New function's sorted candidate ranges after prior owners were processed.
    /// @param keep_start First address whose overlap must remain available to the new function.
    /// @param keep_end Last address whose overlap must remain available to the new function.
    /// @return True only when the bodies share bytes below or above the preserved interval.
    /// @remarks Iterating the smaller range list bounds each query to binary searches in the larger list; endpoint
    ///          guards preserve inclusive interval semantics without wrapping the address type.
    [[nodiscard]] static bool body_intersects_candidate_outside_keep(
        const std::vector<AddressRange>& owner_ranges, const std::vector<AddressRange>& candidate_ranges,
        Address keep_start, Address keep_end) {
        if (owner_ranges.empty() || candidate_ranges.empty() || keep_start > keep_end) {
            return false;
        }

        // Clip each probe around the keep interval before using the indexed body for exact membership checks.
        const auto intersects_outside_keep = [keep_start, keep_end](
                                                  const AddressRange& probe,
                                                  const std::vector<AddressRange>& indexed_ranges) {
            if (keep_start != 0U && probe.start < keep_start) {
                const Address lower_end = std::min(probe.end, keep_start - 1U);
                if (probe.start <= lower_end &&
                    body_ranges_intersect_interval(indexed_ranges, probe.start, lower_end)) {
                    return true;
                }
            }
            if (keep_end != std::numeric_limits<Address>::max() && probe.end > keep_end) {
                const Address upper_start = std::max(probe.start, keep_end + 1U);
                if (upper_start <= probe.end &&
                    body_ranges_intersect_interval(indexed_ranges, upper_start, probe.end)) {
                    return true;
                }
            }
            return false;
        };

        if (owner_ranges.size() <= candidate_ranges.size()) {
            return std::ranges::any_of(owner_ranges, [&](const AddressRange& owner_range) {
                return intersects_outside_keep(owner_range, candidate_ranges);
            });
        }
        return std::ranges::any_of(candidate_ranges, [&](const AddressRange& candidate_range) {
            return intersects_outside_keep(candidate_range, owner_ranges);
        });
    }

    /// Checks one inclusive interval against a mutable sorted map of disjoint body ranges.
    /// @param ranges Candidate body ranges keyed by start address with inclusive end addresses as values.
    /// @param interval_start First address in the inclusive query interval.
    /// @param interval_end Last address in the inclusive query interval; values below the start yield no match.
    /// @return True only when at least one indexed range intersects the requested interval.
    /// @remarks This keeps high-overlap candidates queryable after local range removals without rebuilding a vector.
    [[nodiscard]] static bool body_range_index_intersects_interval(const MutableBodyRangeIndex& ranges,
                                                                   Address interval_start, Address interval_end) {
        if (ranges.empty() || interval_start > interval_end) {
            return false;
        }
        auto first = ranges.lower_bound(interval_start);
        if (first != ranges.begin()) {
            const auto previous = std::prev(first);
            if (previous->second >= interval_start) {
                // A range keyed before the query may still extend across its first byte.
                return true;
            }
        }
        return first != ranges.end() && first->first <= interval_end;
    }

    /// Checks an existing function body against the mutable candidate interval index.
    /// @param function Existing owner whose body ranges or legacy exact byte set are queried.
    /// @param candidate_ranges Current candidate body after earlier owners have carved it.
    /// @return True only when at least one candidate byte is still shared with the owner.
    /// @remarks The normal range representation is probed by the smaller range list; legacy bodies use set lookups.
    [[nodiscard]] static bool body_intersects_candidate(const Function& function,
                                                        const MutableBodyRangeIndex& candidate_ranges) {
        if (candidate_ranges.empty() || (function.body_ranges.empty() && function.body.empty())) {
            return false;
        }
        if (function.body_ranges.empty()) {
            // Preserve legacy byte-set membership without expanding candidate intervals back into individual bytes.
            for (const auto& [candidate_start, candidate_end] : candidate_ranges) {
                const auto first = function.body.lower_bound(candidate_start);
                if (first != function.body.end() && *first <= candidate_end) {
                    return true;
                }
            }
            return false;
        }
        if (function.body_ranges.size() <= candidate_ranges.size()) {
            return std::ranges::any_of(function.body_ranges, [&](const AddressRange& owner_range) {
                return body_range_index_intersects_interval(candidate_ranges, owner_range.start, owner_range.end);
            });
        }
        return std::ranges::any_of(candidate_ranges, [&](const auto& candidate_range) {
            return body_ranges_intersect_interval(function.body_ranges, candidate_range.first, candidate_range.second);
        });
    }

    /// Tests whether an owner still overlaps the candidate outside a preserved carve interval.
    /// @param owner_ranges Existing owner's sorted body ranges before its planned carve.
    /// @param candidate_ranges Candidate body index after all preceding owner removals.
    /// @param keep_start First address whose overlap must remain available to the new function.
    /// @param keep_end Last address whose overlap must remain available to the new function.
    /// @return True only when the bodies share bytes below or above the preserved interval.
    /// @remarks Owner ranges are probed against the mutable index, avoiding a full scan of a broad candidate body.
    [[nodiscard]] static bool body_intersects_candidate_outside_keep(
        const std::vector<AddressRange>& owner_ranges, const MutableBodyRangeIndex& candidate_ranges,
        Address keep_start, Address keep_end) {
        if (owner_ranges.empty() || candidate_ranges.empty() || keep_start > keep_end) {
            return false;
        }
        for (const auto& owner_range : owner_ranges) {
            if (keep_start != 0U && owner_range.start < keep_start) {
                const Address lower_end = std::min(owner_range.end, keep_start - 1U);
                if (owner_range.start <= lower_end &&
                    body_range_index_intersects_interval(candidate_ranges, owner_range.start, lower_end)) {
                    return true;
                }
            }
            if (keep_end != std::numeric_limits<Address>::max() && owner_range.end > keep_end) {
                const Address upper_start = std::max(owner_range.start, keep_end + 1U);
                if (upper_start <= owner_range.end &&
                    body_range_index_intersects_interval(candidate_ranges, upper_start, owner_range.end)) {
                    return true;
                }
            }
        }
        return false;
    }

    /// Removes one inclusive interval from a mutable candidate range index.
    /// @param ranges Candidate ranges keyed by start address with inclusive end addresses as values.
    /// @param remove_start First byte to remove from the candidate body.
    /// @param remove_end Last byte to remove; reversed intervals have no effect.
    /// @return No direct value; intersecting ranges are erased or split around the removed interval.
    /// @remarks Strict endpoint comparisons guarantee address subtraction and addition cannot wrap.
    static void subtract_interval_from_body_range_index(MutableBodyRangeIndex& ranges, Address remove_start,
                                                        Address remove_end) {
        if (ranges.empty() || remove_start > remove_end) {
            return;
        }
        auto current = ranges.lower_bound(remove_start);
        if (current != ranges.begin()) {
            const auto previous = std::prev(current);
            if (previous->second >= remove_start) {
                // The range containing the interval start sorts just before lower_bound(remove_start).
                current = previous;
            }
        }
        while (current != ranges.end() && current->first <= remove_end) {
            if (current->second < remove_start) {
                // Skip a predecessor that starts before the interval but ends before it as well.
                ++current;
                continue;
            }
            const Address original_start = current->first;
            const Address original_end = current->second;
            current = ranges.erase(current);
            if (original_start < remove_start) {
                // Retain bytes before the removed interval as a separate left fragment.
                ranges.emplace_hint(current, original_start, remove_start - 1U);
            }
            if (original_end > remove_end) {
                // Retain the right fragment; later keys start beyond this original range and cannot overlap.
                ranges.emplace_hint(current, remove_end + 1U, original_end);
                break;
            }
        }
    }

    /// Carves an owner's overlapping bytes from the mutable candidate index outside the keep interval.
    /// @param candidate Current candidate body index updated in place after this owner is applied.
    /// @param owner Sorted existing body ranges whose overlap may be removed from the candidate.
    /// @param keep_start First address whose overlap must remain available to the new function.
    /// @param keep_end Last address whose overlap must remain available to the new function.
    /// @return No direct value; candidate ranges lose owner overlap outside the inclusive keep interval.
    /// @remarks Each owner probes and edits only candidate intervals it actually intersects.
    static void carve_owner_overlap(MutableBodyRangeIndex& candidate, const std::vector<AddressRange>& owner,
                                    Address keep_start, Address keep_end) {
        for (const auto& owner_range : owner) {
            if (keep_start != 0U && owner_range.start < keep_start) {
                const Address remove_end = std::min(owner_range.end, keep_start - 1U);
                if (owner_range.start <= remove_end) {
                    subtract_interval_from_body_range_index(candidate, owner_range.start, remove_end);
                }
            }
            if (keep_end != std::numeric_limits<Address>::max() && owner_range.end > keep_end) {
                const Address remove_start = std::max(owner_range.start, keep_end + 1U);
                if (remove_start <= owner_range.end) {
                    subtract_interval_from_body_range_index(candidate, remove_start, owner_range.end);
                }
            }
        }
    }

    /// Materializes sorted normalized ranges after mutable-index carving is complete.
    /// @param ranges Candidate body ranges keyed by start address and storing inclusive ends.
    /// @return Ascending disjoint inclusive ranges with exactly the bytes retained by the index.
    /// @remarks Conversion occurs once after the ordered high-overlap owner edits finish.
    [[nodiscard]] static std::vector<AddressRange> body_range_vector_from_index(const MutableBodyRangeIndex& ranges) {
        std::vector<AddressRange> result;
        result.reserve(ranges.size());
        for (const auto& [start, end] : ranges) {
            result.push_back(AddressRange{start, end});
        }
        return result;
    }

    /// Tests whether a normalized body retains every byte of one decoded instruction.
    /// @param context Analysis context supplying the instruction length at the requested start.
    /// @param ranges Sorted body ranges to inspect after any planned overlap carving.
    /// @param start Instruction entry whose complete byte range must remain in one body segment.
    /// @return True only when the instruction is decoded, non-wrapping, and fully contained in one range.
    [[nodiscard]] static bool body_ranges_contain_instruction(const AnalysisContext& context,
                                                              const std::vector<AddressRange>& ranges,
                                                              Address start) {
        const auto instruction = context.instructions_.find(start);
        if (instruction == context.instructions_.end()) {
            return false;
        }
        const auto end = instruction_end(start, instruction->second.instruction.length);
        if (!end) {
            return false;
        }
        const auto after = std::upper_bound(
            ranges.begin(), ranges.end(), start,
            [](Address query, const AddressRange& range) { return query < range.start; });
        return after != ranges.begin() && std::prev(after)->start <= start && std::prev(after)->end >= *end;
    }

    /// Removes sorted byte intervals from sorted body ranges without expanding either set to individual addresses.
    /// @param body Sorted, non-overlapping inclusive ranges whose remaining bytes are retained.
    /// @param removed Sorted, non-overlapping inclusive ranges to carve from the body.
    /// @return A new normalized range vector containing exactly the bytes in body but not in removed.
    /// @remarks Address arithmetic is guarded at both endpoints so a body ending at the maximum address cannot wrap.
    [[nodiscard]] static std::vector<AddressRange> subtract_body_ranges(const std::vector<AddressRange>& body,
                                                                       const std::vector<AddressRange>& removed) {
        std::vector<AddressRange> result;
        std::size_t first_relevant_removal{};
        for (const auto& body_range : body) {
            while (first_relevant_removal < removed.size() &&
                   removed[first_relevant_removal].end < body_range.start) {
                ++first_relevant_removal;
            }
            Address retained_start = body_range.start;
            bool fully_removed = false;
            std::size_t removal_index = first_relevant_removal;
            while (removal_index < removed.size() && removed[removal_index].start <= body_range.end) {
                const auto& removal = removed[removal_index];
                if (removal.start > retained_start) {
                    result.push_back(AddressRange{retained_start, removal.start - 1U});
                }
                if (removal.end >= body_range.end) {
                    fully_removed = true;
                    break;
                }
                if (removal.end >= retained_start) {
                    // The preceding bound proves removal.end is below body_range.end, so increment cannot wrap.
                    retained_start = removal.end + 1U;
                }
                ++removal_index;
            }
            first_relevant_removal = removal_index;
            if (!fully_removed && retained_start <= body_range.end) {
                result.push_back(AddressRange{retained_start, body_range.end});
            }
        }
        return result;
    }

    /// Carves an existing owner's overlapping bytes from a candidate except inside the legacy keep interval.
    /// @param candidate Sorted candidate ranges updated in place after overlap reconciliation.
    /// @param owner Sorted existing body ranges whose overlap may be removed from candidate.
    /// @param keep_start First address whose overlap must remain available to the new function.
    /// @param keep_end Last address whose overlap must remain available to the new function.
    /// @return No direct value; candidate contains the same bytes as before minus owner overlap outside keep bounds.
    /// @remarks This preserves CreateFunctionCmd's directional carve rule while doing work per range, not per byte.
    static void carve_owner_overlap(std::vector<AddressRange>& candidate, const std::vector<AddressRange>& owner,
                                    Address keep_start, Address keep_end) {
        std::vector<AddressRange> removals;
        std::size_t first_owner_range{};
        for (const auto& candidate_range : candidate) {
            while (first_owner_range < owner.size() && owner[first_owner_range].end < candidate_range.start) {
                ++first_owner_range;
            }
            for (std::size_t owner_index = first_owner_range;
                 owner_index < owner.size() && owner[owner_index].start <= candidate_range.end; ++owner_index) {
                const auto& owner_range = owner[owner_index];
                const Address overlap_start = std::max(candidate_range.start, owner_range.start);
                const Address overlap_end = std::min(candidate_range.end, owner_range.end);
                if (overlap_start < keep_start) {
                    const Address remove_end = std::min(overlap_end, keep_start - 1U);
                    if (overlap_start <= remove_end) {
                        removals.push_back(AddressRange{overlap_start, remove_end});
                    }
                }
                if (overlap_end > keep_end && keep_end != std::numeric_limits<Address>::max()) {
                    const Address remove_start = std::max(overlap_start, keep_end + 1U);
                    if (remove_start <= overlap_end) {
                        removals.push_back(AddressRange{remove_start, overlap_end});
                    }
                }
            }
        }
        candidate = subtract_body_ranges(candidate, removals);
    }

    /// Checks a compact candidate body against an existing owner's exact byte membership.
    /// @param function Existing owner whose sorted body ranges or legacy byte set are inspected.
    /// @param candidate_body Sorted, non-overlapping ranges proposed for the new function before overlap carving.
    /// @return True only when the candidate and the owner's exact body share at least one byte.
    /// @remarks A legacy owner without ranges is queried by set lower_bound, avoiding expansion of the candidate.
    [[nodiscard]] static bool body_intersects_candidate(const Function& function,
                                                        const std::vector<AddressRange>& candidate_body) {
        if (candidate_body.empty() || (function.body_ranges.empty() && function.body.empty())) {
            return false;
        }
        if (function.body_ranges.empty()) {
            // Retain conservative behavior if a malformed legacy function has bytes but no normalized ranges.
            for (const auto& candidate_range : candidate_body) {
                const auto first = function.body.lower_bound(candidate_range.start);
                if (first != function.body.end() && *first <= candidate_range.end) {
                    return true;
                }
            }
            return false;
        }

        const auto& owner_ranges = function.body_ranges;
        const auto smaller_range_count = std::min(owner_ranges.size(), candidate_body.size());
        const auto larger_range_count = std::max(owner_ranges.size(), candidate_body.size());
        const auto binary_search_comparisons =
            smaller_range_count * static_cast<std::size_t>(std::bit_width(larger_range_count));
        const auto linear_merge_comparisons = owner_ranges.size() + candidate_body.size();
        if (binary_search_comparisons < linear_merge_comparisons) {
            // Large candidates commonly contain tens of thousands of disjoint ranges while a function owner has only
            // a few. Probe the larger sorted vector for each range in the smaller one instead of rescanning the whole
            // candidate for every owner in a broad page bucket.
            const auto& probes = owner_ranges.size() <= candidate_body.size() ? owner_ranges : candidate_body;
            const auto& indexed = owner_ranges.size() <= candidate_body.size() ? candidate_body : owner_ranges;
            for (const auto& probe : probes) {
                const auto overlap = std::lower_bound(
                    indexed.begin(), indexed.end(), probe.start,
                    [](const AddressRange& range, Address probe_start) { return range.end < probe_start; });
                if (overlap != indexed.end() && overlap->start <= probe.end) {
                    return true;
                }
            }
            return false;
        }

        // When both sides are similarly fragmented, one ordered merge walk is cheaper than a binary search per range.
        std::size_t owner_index{};
        std::size_t candidate_index{};
        while (owner_index < owner_ranges.size() && candidate_index < candidate_body.size()) {
            const auto& owner_range = owner_ranges[owner_index];
            const auto& candidate_range = candidate_body[candidate_index];
            if (owner_range.end < candidate_range.start) {
                ++owner_index;
            } else if (candidate_range.end < owner_range.start) {
                ++candidate_index;
            } else {
                return true;
            }
        }
        return false;
    }

    /// Returns whether a function has the one-byte placeholder body used by the import/provider repair paths.
    /// @param function Function whose compact ranges or legacy byte set must be interpreted.
    /// @return True only when the exact materialized body contains one byte.
    /// @remarks Compact CLI contexts retain body ranges, so placeholder detection must not depend on expanded bytes.
    [[nodiscard]] static bool has_single_byte_body(const Function& function) {
        if (!function.body_ranges.empty()) {
            return function.body_ranges.size() == 1U &&
                   function.body_ranges.front().start == function.body_ranges.front().end;
        }
        return function.body.size() == 1U;
    }

    /// Converts body ranges or legacy body bytes into unique coarse pages for indexed owner lookup.
    /// @param body_ranges Normalized sorted address ranges currently owned by a function.
    /// @param body Exact bytes used only when a legacy function has no normalized ranges.
    /// @return Sorted unique page numbers; malformed range-less bodies use their exact bytes as a fallback.
    /// @remarks Pages only narrow the candidate list. Callers must retain exact range/body membership checks.
    [[nodiscard]] static std::vector<Address> function_body_index_pages(
        const std::vector<AddressRange>& body_ranges, const std::set<Address>& body) {
        constexpr unsigned page_shift = 12U;
        std::vector<Address> pages;
        const auto append_range = [&pages](Address start, Address end) {
            constexpr unsigned local_page_shift = 12U;
            Address first_page = start >> local_page_shift;
            const Address last_page = end >> local_page_shift;
            if (!pages.empty()) {
                // Normalized ranges are sorted, so skip pages already covered by a prior disjoint range.
                if (first_page <= pages.back()) {
                    if (pages.back() == std::numeric_limits<Address>::max()) {
                        return;
                    }
                    first_page = pages.back() + 1U;
                }
            }
            for (Address page = first_page; page <= last_page; ++page) {
                pages.push_back(page);
                if (page == last_page) {
                    break;
                }
            }
        };

        if (!body_ranges.empty()) {
            for (const auto& range : body_ranges) {
                append_range(range.start, range.end);
            }
        } else {
            // Keep range-less legacy functions discoverable without changing exact fallback semantics.
            std::optional<Address> previous_page;
            for (const Address address : body) {
                const Address page = address >> page_shift;
                if (!previous_page || *previous_page != page) {
                    pages.push_back(page);
                    previous_page = page;
                }
            }
        }
        return pages;
    }

    /// Converts one function's current body into unique coarse pages for indexed owner lookup.
    /// @param function Function whose sorted ranges and exact byte fallback are inspected.
    /// @return Sorted unique page numbers occupied by the function's current body.
    [[nodiscard]] static std::vector<Address> function_body_index_pages(const Function& function) {
        return function_body_index_pages(function.body_ranges, function.body);
    }

    /// Tests exact body membership using normalized ranges, falling back to bytes for legacy records.
    /// @param function Function whose body is being queried.
    /// @param address Address whose ownership must be confirmed after a page-index hit.
    /// @return True only when the address is part of the function's exact current body.
    [[nodiscard]] static bool function_body_contains_address(const Function& function, Address address) {
        if (function.body_ranges.empty()) {
            return function.body.contains(address);
        }
        const auto after = std::upper_bound(
            function.body_ranges.begin(), function.body_ranges.end(), address,
            [](Address query, const AddressRange& range) { return query < range.start; });
        return after != function.body_ranges.begin() && std::prev(after)->contains(address);
    }

    /// Applies one function-body mutation to every cached exact result on the affected pages.
    /// @param owner Stable function node whose exact body was inserted, removed, or rebuilt in place.
    /// @param pages Sorted unique pages covered by the mutation being published.
    /// @param present True when the current owner body should be included; false when it has been removed.
    /// @remarks Incremental maintenance preserves hot candidate-page results while keeping their exact owner vectors
    /// synchronized with additions, removals, and same-page range edits.
    void update_function_body_page_overlap_cache(Function* owner, const std::vector<Address>& pages, bool present) {
        for (const Address page : pages) {
            const auto cached = function_body_page_overlap_cache_.find(page);
            if (cached == function_body_page_overlap_cache_.end()) {
                continue;
            }
            auto& intersecting_owners = cached->second.intersecting_owners;
            std::erase(intersecting_owners, owner);
            if (present && body_intersects_candidate(*owner, cached->second.candidate_ranges)) {
                intersecting_owners.push_back(owner);
            }
        }
    }

    /// Adds a stable function node to every coarse page occupied by its body.
    /// @param entry Stable function entry used to locate the canonical node in functions_.
    /// @param pages Sorted unique page numbers returned by function_body_index_pages().
    /// @remarks The page map is only a broad-phase index; storing the stable node pointer avoids one map lookup per
    /// candidate during overlap verification, and ownership changes remain checked against exact bodies.
    void add_function_body_index(Address entry, const std::vector<Address>& pages) {
        const auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return;
        }
        Function* const owner = std::addressof(function->second);
        update_function_body_page_overlap_cache(owner, pages, true);
        for (const Address page : pages) {
            function_body_page_owners_[page].insert(owner);
        }
    }

    /// Removes a stable function node from every coarse page occupied by its previous body.
    /// @param entry Stable function entry previously present in the page index.
    /// @param pages Sorted unique page numbers describing that previous body.
    /// @remarks The canonical function node must still exist because its pointer is the page-bucket key; empty page
    /// buckets are erased, and callers remove all pointers before deleting a function node.
    void remove_function_body_index(Address entry, const std::vector<Address>& pages) {
        const auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return;
        }
        Function* const owner = std::addressof(function->second);
        update_function_body_page_overlap_cache(owner, pages, false);
        for (const Address page : pages) {
            const auto owners = function_body_page_owners_.find(page);
            if (owners == function_body_page_owners_.end()) {
                continue;
            }
            owners->second.erase(owner);
            if (owners->second.empty()) {
                function_body_page_owners_.erase(owners);
            }
        }
    }

    /// Finds exact function-body intersections using only candidate ranges in each shared 4 KiB page.
    /// @param candidate_body Sorted normalized candidate ranges whose owners may need transactional carving.
    /// @param pages_examined Output receiving the number of candidate pages visited by the query.
    /// @param owner_page_records_examined Output receiving the number of page-owner pairs checked.
    /// @param cached_pages Output receiving the number of page-local exact results reused without rescanning owners.
    /// @param uncached_pages Output receiving the number of page-local exact results recomputed from current owners.
    /// @return Exact intersecting nodes in ascending entry order; range comparison is limited to one page per pair.
    /// @remarks Candidate ranges are clipped to each page because scanning the whole disjoint body for every owner
    /// turned the broad page index into a second quadratic pass over very large Shared Return bodies. Cached page
    /// results are incrementally updated with body mutations, so additions and carves preserve exact query semantics.
    /// @sideeffects Retains a bounded exact result only while Shared Return Calls is the active analyzer.
    [[nodiscard]] std::vector<Function*> function_body_page_intersections(
        const std::vector<AddressRange>& candidate_body, std::size_t& pages_examined,
        std::size_t& owner_page_records_examined, std::size_t& cached_pages, std::size_t& uncached_pages,
        bool shared_return_command_body = false) {
        std::vector<Function*> candidates;
        std::unordered_set<Function*> matched_owners;
        std::vector<AddressRange> page_candidate_ranges;
        page_candidate_ranges.reserve(8U);
        std::size_t candidate_range_index{};
        const auto candidate_pages = function_body_index_pages(candidate_body, {});
        pages_examined = candidate_pages.size();
        owner_page_records_examined = 0U;
        cached_pages = 0U;
        uncached_pages = 0U;
        // Deferred CreateFunctionCmd-style work may execute after the analyzer callback has returned, so retain the
        // producer identity passed with the command when deciding whether this bounded cache is eligible.
        const bool cache_enabled = shared_return_command_body || active_analyzer_name_ == "Shared Return Calls";
        // A positive owner match often recurs on hundreds of body pages; hash only those matches rather than paying
        // for a red-black-tree lookup on every owner-page record, then restore entry order before transactional edits.
        const std::size_t expected_owner_count =
            std::min(std::max(candidate_pages.size() / 2U, std::size_t{16U}), std::size_t{4096U});
        matched_owners.reserve(expected_owner_count);
        candidates.reserve(expected_owner_count);
        for (const Address page : candidate_pages) {
            const Address page_start = page << 12U;
            const Address page_end = page_start | 0xFFFU;
            while (candidate_range_index < candidate_body.size() &&
                   candidate_body[candidate_range_index].end < page_start) {
                ++candidate_range_index;
            }
            page_candidate_ranges.clear();
            for (std::size_t range_index = candidate_range_index;
                 range_index < candidate_body.size() && candidate_body[range_index].start <= page_end; ++range_index) {
                const auto& range = candidate_body[range_index];
                page_candidate_ranges.push_back(
                    AddressRange{std::max(range.start, page_start), std::min(range.end, page_end)});
            }
            while (candidate_range_index < candidate_body.size() &&
                   candidate_body[candidate_range_index].end <= page_end) {
                ++candidate_range_index;
            }
            if (page_candidate_ranges.empty()) {
                continue;
            }

            auto cached = cache_enabled ? function_body_page_overlap_cache_.find(page)
                                        : function_body_page_overlap_cache_.end();
            if (cached != function_body_page_overlap_cache_.end() &&
                cached->second.candidate_ranges == page_candidate_ranges) {
                ++cached_pages;
                for (Function* const owner : cached->second.intersecting_owners) {
                    if (matched_owners.insert(owner).second) {
                        candidates.push_back(owner);
                    }
                }
                continue;
            }

            ++uncached_pages;
            FunctionBodyPageOverlapCacheEntry refreshed;
            if (cache_enabled) {
                refreshed.candidate_ranges = page_candidate_ranges;
            }
            const auto owners = function_body_page_owners_.find(page);
            if (owners != function_body_page_owners_.end()) {
                for (Function* const owner : owners->second) {
                    ++owner_page_records_examined;
                    if (body_intersects_candidate(*owner, page_candidate_ranges)) {
                        if (cache_enabled) {
                            refreshed.intersecting_owners.push_back(owner);
                        }
                        if (matched_owners.insert(owner).second) {
                            candidates.push_back(owner);
                        }
                    }
                }
            }

            // Retain only bounded page evidence. Updating an existing key remains allowed at capacity so hot pages
            // can refresh after mutations without growing the context's cache beyond its fixed memory budget.
            if (cache_enabled) {
                if (cached != function_body_page_overlap_cache_.end()) {
                    cached->second = std::move(refreshed);
                } else if (function_body_page_overlap_cache_.size() <
                           maximum_function_body_page_overlap_cache_entries) {
                    function_body_page_overlap_cache_.try_emplace(page, std::move(refreshed));
                }
            }
        }
        std::ranges::sort(candidates, {}, [](const Function* function) { return function->entry; });
        return candidates;
    }

    /// Adds an address to a vector only once while preserving deterministic order.
    static void append_unique(std::vector<Address>& values, Address value) {
        if (std::find(values.begin(), values.end(), value) == values.end()) {
            values.push_back(value);
        }
    }

    /// Returns whether an instruction terminates a BasicBlockModel block.
    [[nodiscard]] static bool is_basic_block_terminator(const InstructionRecord& instruction,
                                                        const std::vector<Reference>& references) {
        const auto kind = instruction.instruction.flow.kind;
        if (kind == sleigh_runtime::FlowKind::branch || kind == sleigh_runtime::FlowKind::conditional_branch ||
            kind == sleigh_runtime::FlowKind::indirect_branch || kind == sleigh_runtime::FlowKind::return_op ||
            instruction.instruction.flow.terminal) {
            return true;
        }
        return std::any_of(instruction.reference_indices.begin(), instruction.reference_indices.end(),
                           [&](const auto index) { return is_flow_reference(references[index].kind); });
    }

    /// Builds the SimpleBlockModel view by splitting blocks after calls.
    /// Ported from Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/SimpleBlockModel.java
    /// and BasicBlockModel.java block-boundary rules.
    [[nodiscard]] static std::vector<BasicBlock> build_simple_blocks(const AnalysisContext& context,
                                                                     const Function& function,
                                                                     const std::vector<Reference>& references) {
        std::vector<BasicBlock> blocks;
        for (const auto& basic : function.blocks) {
            BasicBlock current;
            for (const Address address : basic.instructions) {
                const auto instruction = context.instructions().find(address);
                if (instruction == context.instructions().end()) {
                    continue;
                }
                if (current.instructions.empty()) {
                    current.start = address;
                }
                current.instructions.push_back(address);
                current.end = instruction_end(address, instruction->second.instruction.length).value_or(address);
                const bool call =
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::conditional_call ||
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::call ||
                    instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call;
                if (call) {
                    blocks.push_back(std::move(current));
                    current = BasicBlock{};
                }
            }
            if (!current.instructions.empty()) {
                blocks.push_back(std::move(current));
            }
        }
        std::map<Address, std::size_t> block_by_instruction;
        for (std::size_t index = 0; index < blocks.size(); ++index) {
            for (const Address address : blocks[index].instructions) {
                block_by_instruction.emplace(address, index);
            }
        }
        const auto is_simple_flow = [](ReferenceKind kind) {
            return is_flow_reference(kind) || is_call_reference(kind);
        };
        for (auto& block : blocks) {
            if (block.instructions.empty()) {
                continue;
            }
            const Address last = block.instructions.back();
            const auto instruction = context.instructions().find(last);
            if (instruction == context.instructions().end()) {
                continue;
            }
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = references[reference_index];
                if (is_simple_flow(reference.kind) && function.instruction_starts.contains(reference.target)) {
                    append_unique(block.successors, reference.target);
                }
            }
            const bool call_return =
                std::any_of(instruction->second.reference_indices.begin(), instruction->second.reference_indices.end(),
                            [&](const auto index) {
                                return is_call_reference(references[index].kind) &&
                                       references[index].flow_override == FlowOverride::call_return;
                            });
            if (!call_return && (instruction->second.instruction.flow.has_fallthrough ||
                                 instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::none)) {
                if (const auto next = checked_add(last, instruction->second.instruction.length);
                    next && function.instruction_starts.contains(*next)) {
                    append_unique(block.successors, *next);
                }
            }
            for (const Address successor : block.successors) {
                if (const auto target = block_by_instruction.find(successor); target != block_by_instruction.end()) {
                    append_unique(blocks[target->second].predecessors, block.start);
                }
            }
        }
        return blocks;
    }

    /// Rebuilds both CFG views from an already selected exact instruction-start set.
    /// @param context Analysis state supplying decoded instructions and flow/reference relations.
    /// @param function Function whose basic and simple blocks are replaced in place.
    /// @return No direct value; the function's CFG vectors are synchronized with its current body starts.
    /// @remarks Function creation has already performed its flow walk and overlap carving, so this helper must not
    /// perform a second discovery walk that could reclaim bytes deliberately assigned to an earlier owner.
    static void rebuild_function_control_flow_graph(AnalysisContext& context, Function& function) {
        function.blocks.clear();
        function.simple_blocks.clear();
        if (function.instruction_starts.empty()) {
            return;
        }
        std::set<Address> starts{function.entry};
        for (const Address address : function.instruction_starts) {
            const auto instruction = context.instructions_.find(address);
            if (instruction == context.instructions_.end()) {
                // Stale starts can survive provider updates; omitting them keeps the CFG limited to decoded code.
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = context.references_[reference_index];
                if (is_flow_reference(reference.kind) && function.instruction_starts.contains(reference.target)) {
                    // A flow edge can split this function's CFG only when its target remains in the carved body.
                    starts.insert(reference.target);
                }
            }
            if (is_basic_block_terminator(instruction->second, context.references_)) {
                if (const auto next = checked_add(address, decoded.length);
                    next && function.instruction_starts.contains(*next)) {
                    // The instruction after a terminator starts a disconnected block if the body retained it.
                    starts.insert(*next);
                }
            }
        }
        BasicBlock current;
        Address previous_end = 0;
        for (const Address address : function.instruction_starts) {
            const auto instruction = context.instructions_.find(address);
            const auto length = instruction == context.instructions_.end() ? 1U : instruction->second.instruction.length;
            const bool new_block = current.instructions.empty() || starts.contains(address) || address != previous_end;
            if (new_block && !current.instructions.empty()) {
                // A gap or an explicit control-flow boundary prevents sequential instructions from sharing a block.
                function.blocks.push_back(std::move(current));
                current = BasicBlock{};
            }
            if (current.instructions.empty()) {
                current.start = address;
            }
            current.instructions.push_back(address);
            previous_end = checked_add(address, length).value_or(address + 1);
            current.end = previous_end - 1;
        }
        if (!current.instructions.empty()) {
            function.blocks.push_back(std::move(current));
        }
        std::map<Address, std::size_t> block_by_instruction;
        for (std::size_t index = 0; index < function.blocks.size(); ++index) {
            for (const Address address : function.blocks[index].instructions) {
                block_by_instruction.emplace(address, index);
            }
        }
        for (auto& block : function.blocks) {
            if (block.instructions.empty()) {
                continue;
            }
            const Address last = block.instructions.back();
            const auto instruction = context.instructions_.find(last);
            if (instruction == context.instructions_.end()) {
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            for (const auto reference_index : instruction->second.reference_indices) {
                const auto& reference = context.references_[reference_index];
                if (is_flow_reference(reference.kind) && function.instruction_starts.contains(reference.target)) {
                    append_unique(block.successors, reference.target);
                }
            }
            const bool suppressed_call_return = std::any_of(
                instruction->second.reference_indices.begin(), instruction->second.reference_indices.end(),
                [&](auto index) {
                    const auto& reference = context.references_[index];
                    return is_call_reference(reference.kind) && reference.flow_override == FlowOverride::call_return;
                });
            if (!suppressed_call_return &&
                (decoded.flow.has_fallthrough || decoded.flow.kind == sleigh_runtime::FlowKind::none)) {
                // CALL_RETURN replaces the call's ordinary fall-through edge with a call edge and return site.
                if (const auto next = checked_add(last, decoded.length);
                    next && function.instruction_starts.contains(*next)) {
                    append_unique(block.successors, *next);
                }
            }
            for (const Address successor : block.successors) {
                const auto block_index = block_by_instruction.find(successor);
                if (block_index != block_by_instruction.end()) {
                    // Keep predecessor links within the same exact body so later CFG walks remain symmetric.
                    append_unique(function.blocks[block_index->second].predecessors, block.start);
                }
            }
        }
        function.simple_blocks = build_simple_blocks(context, function, context.references_);
    }

    /// Inserts every byte in an address range without wrapping at the address-space boundary.
    template <typename Set> static void insert_address_range(Set& addresses, const AddressRange& range) {
        for (Address address = range.start;;) {
            addresses.insert(address);
            if (address == range.end) {
                break;
            }
            ++address;
        }
    }

    /// Visits unresolved fall-through boundaries and direct jump destinations that can extend a committed function.
    /// @tparam TargetHandler Callable accepting one executable address whose later decode may change body ownership.
    /// @param function Function whose retained starts, outgoing flow references, and normalized ranges define gaps.
    /// @param target_handler Callback that records or removes one candidate successor address.
    /// @return No direct value; invokes the handler for each eligible unresolved edge or fall-through boundary.
    /// @remarks A jump target may be decoded only after its source function is committed. Indexing that target lets
    /// the completed flow pass rebuild the body before a later analyzer mistakes a reachable chunk for a new function.
    /// Call-return overrides suppress ordinary call fall-through, and call references never extend a caller body.
    template <typename TargetHandler>
    void visit_function_body_extension_targets(const Function& function, TargetHandler&& target_handler) const {
        const auto visit_missing_target = [&](Address target) {
            if (function.instruction_starts.contains(target) || !can_disassemble(target) ||
                is_instruction_offcut(*this, target)) {
                return;
            }
            target_handler(target);
        };

        for (const AddressRange& range : function.body_ranges) {
            auto last_start = function.instruction_starts.upper_bound(range.end);
            if (last_start == function.instruction_starts.begin()) {
                continue;
            }
            --last_start;
            const auto instruction = instructions_.find(*last_start);
            if (instruction == instructions_.end()) {
                continue;
            }
            const auto& decoded = instruction->second.instruction;
            const auto decoded_end = instruction_end(instruction->first, decoded.length);
            if (!decoded_end || *decoded_end != range.end ||
                (!decoded.flow.has_fallthrough && decoded.flow.kind != sleigh_runtime::FlowKind::none)) {
                continue;
            }

            // CALL_RETURN changes the edge contract from a call boundary into a non-fall-through call relation.
            const bool suppressed_call_return = std::ranges::any_of(
                instruction->second.reference_indices, [&](std::size_t reference_index) {
                    const auto& reference = references_[reference_index];
                    return is_call_reference(reference.kind) &&
                           reference.flow_override == FlowOverride::call_return;
                });
            const auto target = checked_add(range.end, 1U);
            if (!suppressed_call_return && target) {
                visit_missing_target(*target);
            }
        }

        for (const Address source : function.instruction_starts) {
            const auto instruction = instructions_.find(source);
            if (instruction == instructions_.end()) {
                continue;
            }
            for (const std::size_t reference_index : instruction->second.reference_indices) {
                const Reference& reference = references_[reference_index];
                if (is_flow_reference(reference.kind)) {
                    visit_missing_target(reference.target);
                }
            }
        }
    }

    /// Registers unresolved body-extension targets for constant-time instruction-insertion lookup.
    /// @param function Committed function whose body is represented by a stable node in `functions_`.
    /// @return No direct value; each eligible successor maps back to this function entry.
    /// @sideeffects Adds the function entry to the reverse owner list for each distinct boundary address.
    void add_function_body_extension_targets(const Function& function) {
        std::vector<Address> targets;
        visit_function_body_extension_targets(function, [&](Address target) { targets.push_back(target); });
        if (targets.empty()) {
            return;
        }
        for (const Address target : targets) {
            auto& owners = function_body_extension_owners_by_target_[target];
            if (std::ranges::find(owners, function.entry) == owners.end()) {
                owners.push_back(function.entry);
            }
        }
        function_body_extension_targets_by_entry_[function.entry] = std::move(targets);
    }

    /// Removes one committed function from every endpoint bucket before its body changes or is erased.
    /// @param function Existing function whose old body endpoints must stop scheduling refreshes.
    /// @return No direct value; empty target buckets are erased after their final owner is removed.
    /// @sideeffects Updates only the auxiliary endpoint index; function bodies and mutation events are untouched.
    void remove_function_body_extension_targets(const Function& function) {
        pending_function_body_repair_targets_by_entry_.erase(function.entry);
        const auto targets = function_body_extension_targets_by_entry_.find(function.entry);
        if (targets == function_body_extension_targets_by_entry_.end()) {
            return;
        }
        for (const Address target : targets->second) {
            const auto owners = function_body_extension_owners_by_target_.find(target);
            if (owners == function_body_extension_owners_by_target_.end()) {
                continue;
            }
            std::erase(owners->second, function.entry);
            if (owners->second.empty()) {
                function_body_extension_owners_by_target_.erase(owners);
            }
        }
        function_body_extension_targets_by_entry_.erase(targets);
    }

    /// Marks indexed function owners whose missing successor has just become a decoded instruction.
    /// @param address Newly committed instruction start whose exact address may end an existing body boundary.
    /// @return No direct value; candidate owners are deduplicated until a complete flow traversal can refresh them.
    /// @sideeffects Adds the target instruction to each matching function's deferred repair evidence.
    void queue_function_body_repairs(Address address) {
        if (function_entry_index_.contains(address)) {
            // A separate function entry remains a FollowFlow barrier, so its predecessor must not absorb this code.
            return;
        }
        const auto owners = function_body_extension_owners_by_target_.find(address);
        if (owners == function_body_extension_owners_by_target_.end()) {
            return;
        }
        for (const Address entry : owners->second) {
            auto& pending_targets = pending_function_body_repair_targets_by_entry_[entry];
            if (std::ranges::find(pending_targets, address) == pending_targets.end()) {
                pending_targets.push_back(address);
            }
        }
    }

    /// Refreshes function bodies only after every newly reached boundary instruction has completed flow expansion.
    /// @return No direct value; each still-existing ready candidate is rebuilt once per pending batch.
    /// @sideeffects May publish function-change events after completed flow or removal of an already-expanded entry.
    /// @remarks Incomplete/cancelled traversals retain targets whose `flow_expanded` marker was rolled back, so an
    /// unrelated completed pass cannot publish a partial body while an unfinished target remains.
    void repair_pending_function_bodies() {
        while (!pending_function_body_repair_targets_by_entry_.empty()) {
            std::vector<Address> ready_entries;
            for (auto pending = pending_function_body_repair_targets_by_entry_.begin();
                 pending != pending_function_body_repair_targets_by_entry_.end();) {
                const bool all_targets_expanded = std::ranges::all_of(pending->second, [&](Address target) {
                    const auto instruction = instructions_.find(target);
                    return instruction != instructions_.end() && instruction->second.flow_expanded;
                });
                if (all_targets_expanded) {
                    ready_entries.push_back(pending->first);
                    pending = pending_function_body_repair_targets_by_entry_.erase(pending);
                } else {
                    ++pending;
                }
            }
            if (ready_entries.empty()) {
                // A decoded boundary that belongs to an incomplete/cancelled flow is not yet a safe body snapshot.
                return;
            }
            for (const Address entry : ready_entries) {
                if (functions_.contains(entry)) {
                    static_cast<void>(rebuild_function_body(entry));
                }
            }
        }
    }

    /// Rebuilds normalized ranges and optionally the expanded byte-address set from instruction starts.
    /// @param context Analysis state selecting compact or expanded body storage for this run.
    /// @param function Function record whose previous body representation is replaced in place.
    /// @param starts Sorted instruction starts retained after candidate selection or overlap carving.
    /// @return No direct value; ranges and starts remain complete, while byte-set storage follows the context policy.
    /// @remarks Benchmark contexts can keep the exact interval model without allocating one tree node per body byte.
    static void assign_body_from_starts(const AnalysisContext& context, Function& function, std::set<Address> starts) {
        function.instruction_starts = std::move(starts);
        function.body_ranges = build_body_ranges(context, function.instruction_starts);
        function.body.clear();
        if (context.materialize_function_body_bytes_) {
            for (const auto& range : function.body_ranges) {
                insert_address_range(function.body, range);
            }
        }
    }

    /// Returns whether every byte of an instruction remains in a body after one inclusive carve interval is removed.
    /// @param context Analysis context supplying the decoded instruction length at the candidate start.
    /// @param body Existing normalized body ranges before carving.
    /// @param start Instruction start whose complete byte range is tested.
    /// @param carve_start First address removed by the pending overlap operation.
    /// @param carve_end Last address removed by the pending overlap operation.
    /// @return True only when the instruction is decoded, non-wrapping, and every byte survives both checks.
    /// @remarks This read-only predicate lets function creation plan a transactional edit without copying owner bodies.
    [[nodiscard]] static bool contains_instruction_after_carving(const AnalysisContext& context,
                                                                 const std::vector<AddressRange>& body, Address start,
                                                                 Address carve_start, Address carve_end) {
        const auto instruction = context.instructions_.find(start);
        if (instruction == context.instructions_.end()) {
            return false;
        }
        const auto end = instruction_end(start, instruction->second.instruction.length);
        if (!end) {
            return false;
        }
        return body_ranges_contain_instruction(context, body, start) &&
               (*end < carve_start || start > carve_end);
    }

    /// Recognizes bounded thunk flows using CreateThunkFunctionCmd.getThunkedAddr() semantics.
    /// @param entry Function entry whose current decoded flow is checked for a terminal thunk transfer.
    /// @return A local branch destination, known imported IAT slot, or a uniquely modeled local pointer target when
    /// the wrapper is a thunk; otherwise no value.
    /// @remarks Tracks p-code register definitions and uses across fall-through instructions, follows Ghidra's
    /// eight-byte local-branch rule only after the initial instruction shortcut, accepts a resolved direct jump only
    /// when no wide register side effect remains, and maps indirect jumps through known PE pointer CodeUnits to their
    /// target. Unmodeled indirect RAM operands remain unresolved rather than being guessed from raw bytes.
    [[nodiscard]] std::optional<Address> simple_thunk_target(Address entry,
                                                            bool* unresolved_indirect_candidate = nullptr) const {
        if (unresolved_indirect_candidate != nullptr) {
            *unresolved_indirect_candidate = false;
        }
        Address cursor = entry;
        std::set<Address> visited;
        ThunkRegisterState register_state;
        bool first_thunk_instruction = true;
        for (std::size_t count = 0; count < 8U && visited.insert(cursor).second; ++count) {
            const auto instruction = instructions_.find(cursor);
            if (instruction == instructions_.end()) {
                return std::nullopt;
            }
            const sleigh_runtime::Instruction* thunk_instruction = &instruction->second.instruction;
            std::optional<sleigh_runtime::Instruction> decoded_thunk_instruction;
            if (!options_.retain_decoded_pcode) {
                // Thunk acceptance depends on ordered register p-code, so reconstruct it only for the bounded candidate
                // walk instead of retaining that graph for every instruction in a benchmark context.
                auto decoded = decode(cursor);
                if (!decoded) {
                    return std::nullopt;
                }
                decoded_thunk_instruction.emplace(std::move(*decoded));
                thunk_instruction = &*decoded_thunk_instruction;
            }
            const auto& flow = instruction->second.instruction.flow;
            std::optional<Address> call_return_target;
            if (flow.kind == sleigh_runtime::FlowKind::call) {
                for (const std::size_t reference_index : instruction->second.reference_indices) {
                    const Reference& reference = references_[reference_index];
                    if (is_call_reference(reference.kind) &&
                        reference.flow_override == FlowOverride::call_return) {
                        call_return_target = reference.target;
                        break;
                    }
                }
            }
            const bool simple_direct_flow =
                first_thunk_instruction &&
                (flow.kind == sleigh_runtime::FlowKind::branch ||
                 (flow.kind == sleigh_runtime::FlowKind::call && (flow.terminal || call_return_target)));
            const bool call_return_flow = flow.kind == sleigh_runtime::FlowKind::call && call_return_target;
            if (simple_direct_flow && !call_return_flow &&
                std::ranges::any_of(thunk_instruction->pcode, [](const auto& operation) {
                    return operation.opcode == sleigh_runtime::PcodeOpcode::store ||
                           operation.opcode == sleigh_runtime::PcodeOpcode::call ||
                           operation.opcode == sleigh_runtime::PcodeOpcode::call_ind ||
                           operation.opcode == sleigh_runtime::PcodeOpcode::call_other;
                })) {
                return std::nullopt;
            }
            if (!simple_direct_flow && has_thunk_side_effects(*thunk_instruction, register_state)) {
                return std::nullopt;
            }
            if (flow.kind == sleigh_runtime::FlowKind::indirect_branch && flow.target &&
                flow.target->space == "ram") {
                std::optional<Address> indirect_target;
                if (is_external_iat_address(flow.target->offset)) {
                    // PE import metadata resolves this exact pointer slot to an external function. The IAT path stays
                    // distinct because its destination is an external symbol rather than a local Listing function.
                    indirect_target = concrete_target(*this, flow.target);
                } else if (const auto pointer = data_.find(flow.target->offset);
                           pointer != data_.end() && pointer->second.type == "pointer" &&
                           pointer->second.referenced_address) {
                    // Ghidra's CreateThunkFunctionCmd follows an indirect flow reference to its pointer CodeUnit, then
                    // follows that CodeUnit's unique DATA reference. Reuse only a pointer already established in the
                    // Listing model; decoding arbitrary RAM bytes here would invent references Ghidra did not create.
                    indirect_target = pointer->second.referenced_address;
                }
                if (indirect_target) {
                    // Ghidra's register-side-effect gate also rejects a wrapper with a prior unused wide output,
                    // even when its terminal indirect destination is a valid import or modeled pointer.
                    if (has_unconsumed_thunk_register_writes(register_state)) {
                        return std::nullopt;
                    }
                    return indirect_target;
                }
            }
            if (flow.kind == sleigh_runtime::FlowKind::indirect_branch) {
                // Ghidra returns Address.NO_ADDRESS for a side-effect-free register-indirect tail jump when the
                // terminal instruction has no reference that resolves its destination. CreateThunkAnalyzer still
                // schedules that call target at priority 202; CreateFunctionCmd later keeps it ordinary because
                // there is no concrete thunk destination. Preserve that distinction from an unresolved RAM slot,
                // which Ghidra rejects when its indirect reference cannot be followed.
                if ((!flow.target || flow.target->space != "ram") && unresolved_indirect_candidate != nullptr &&
                    !has_unconsumed_thunk_register_writes(register_state)) {
                    *unresolved_indirect_candidate = true;
                }
                return std::nullopt;
            }
            const bool has_direct_terminal_flow =
                flow.kind == sleigh_runtime::FlowKind::branch ||
                (flow.kind == sleigh_runtime::FlowKind::call && (flow.terminal || call_return_target));
            const auto target = call_return_target
                                    ? call_return_target
                                    : has_direct_terminal_flow ? concrete_target(*this, flow.target) : std::nullopt;
            if (target) {
                if (simple_direct_flow) {
                    // Ghidra handles a single direct jump or CALL_RETURN before checking p-code side effects.
                    return target;
                }
                if (flow.kind == sleigh_runtime::FlowKind::branch && !first_thunk_instruction) {
                    // Ghidra treats short unconditional branches as intra-function control flow while inspecting a
                    // multi-instruction thunk. Following the target can reveal a return or side effect that makes the
                    // preceding jump an ordinary local branch rather than a thunk transfer.
                    const Address distance = *target >= cursor ? *target - cursor : cursor - *target;
                    if (distance <= 8U) {
                        cursor = *target;
                        continue;
                    }
                }
                return has_unconsumed_thunk_register_writes(register_state) ? std::nullopt : target;
            }
            if (flow.kind != sleigh_runtime::FlowKind::none || !flow.has_fallthrough) {
                return std::nullopt;
            }
            first_thunk_instruction = false;
            const auto next = checked_add(cursor, instruction->second.instruction.length);
            if (!next) {
                return std::nullopt;
            }
            cursor = *next;
        }
        return std::nullopt;
    }

    /// Resolves Ghidra's dynamically inherited name for a thunk whose own symbol still has its default source.
    /// @param function Function whose thunk destination has just been resolved or refreshed.
    /// @return True when its stored display name changed; the source remains default so target naming stays authoritative.
    /// @remarks `FunctionSymbol.doGetName()` uses the imported target name directly, or prefixes `thunk_` when the
    /// target is a default-named local non-thunk function. Explicitly named wrapper symbols keep their own labels.
    [[nodiscard]] bool refresh_default_thunk_name(Function& function) const {
        if (!function.thunk || !function.thunk_target || function.name_source != SymbolSource::default_source ||
            function.name != address_name(function.entry)) {
            return false;
        }

        std::optional<std::string> target_name;
        if (const auto local_target = functions_.find(*function.thunk_target); local_target != functions_.end()) {
            const Function& target = local_target->second;
            if (target.name_source == SymbolSource::default_source && !target.thunk &&
                target.name == address_name(target.entry)) {
                target_name = "thunk_" + target.name;
            } else if (!target.name.empty()) {
                target_name = target.name;
            }
        } else {
            const auto imported_target = std::find_if(
                external_symbols_.begin(), external_symbols_.end(), [&function](const ExternalSymbol& symbol) {
                    return symbol.iat_address == *function.thunk_target;
                });
            if (imported_target != external_symbols_.end() && !imported_target->name.empty()) {
                target_name = imported_target->name;
            }
        }
        if (!target_name || target_name->empty() || function.name == *target_name) {
            return false;
        }
        function.name = std::move(*target_name);
        return true;
    }

    /// Records a mutation for the manager while notifying validators about the single original mutation.
    /// @param kind State family that changed and may schedule dependent analyzers.
    /// @param address Address associated with this mutation; manager batches preserve first-seen order.
    /// @param removed True when the event records removal of an existing state item.
    /// @param memory_range Inclusive mapped block represented by a bulk memory-added event; absent for point events.
    /// @remarks The pending manager queue stores one address vector per event family to avoid one heap allocation per
    /// decoded instruction. The optional observer receives a compact scalar mutation synchronously after the context
    /// change commits, so real-time oracle checks retain their original granularity without a per-event vector.
    /// Observer exceptions propagate.
    void emit(EventKind kind, Address address, bool removed = false,
              std::optional<AddressRange> memory_range = std::nullopt, bool external_space_address = false,
              const Reference* reference_details = nullptr, std::optional<Address> address_end = std::nullopt,
              std::optional<std::string_view> external_function_name = std::nullopt,
              bool scheduler_notification = false) {
        AnalysisMutation mutation{kind, address, next_event_sequence_++, removed};
        mutation.scheduler_notification = scheduler_notification;
        mutation.address_end = address_end;
        mutation.external_space_address = external_space_address;
        if (external_function_name) {
            mutation.external_function_name = std::string{*external_function_name};
        }
        if (reference_details != nullptr) {
            mutation.reference_target = reference_details->target;
            mutation.reference_kind = reference_details->kind;
            mutation.reference_operand_index = reference_details->operand_index;
            mutation.reference_access = reference_details->access;
        }
        const auto key = std::tuple{kind, removed, pending_event_priority_floor_};
        if (const auto pending = pending_event_index_.find(key); pending != pending_event_index_.end()) {
            auto& batch = pending_events_[pending->second];
            const auto address_index = batch.addresses.size();
            batch.addresses.push_back(address);
            if (trace_callback_ranges_enabled_ && kind == EventKind::code_added && !removed) {
                const std::uint64_t length = address_end && *address_end >= address ? *address_end - address + 1U : 0U;
                batch.trace_code_unit_lengths.push_back(
                    length > 0U && length <= std::numeric_limits<std::uint8_t>::max()
                        ? static_cast<std::uint8_t>(length)
                        : std::uint8_t{});
            }
            if (kind == EventKind::address_table_added) {
                // Every accepted CTA table is a Java `codeDefined(tableRange)` callback boundary.
                batch.address_batches.push_back(AnalysisEventAddressBatch{address_index, 1U, mutation.sequence,
                                                                          mutation.sequence});
            } else if (kind == EventKind::code_added) {
                // Instructions from one synchronous decode form a compact callback run; a different mutation family
                // starts a new run without retaining a sequence integer for every decoded instruction.
                if (last_pending_event_key_ == key && !batch.address_batches.empty() &&
                    batch.address_batches.back().first_address_index + batch.address_batches.back().address_count ==
                        address_index) {
                    ++batch.address_batches.back().address_count;
                    batch.address_batches.back().last_sequence = mutation.sequence;
                } else {
                    batch.address_batches.push_back(AnalysisEventAddressBatch{address_index, 1U, mutation.sequence,
                                                                              mutation.sequence});
                }
            }
            if (kind == EventKind::memory_added && memory_range &&
                std::ranges::find(batch.memory_ranges, *memory_range) == batch.memory_ranges.end()) {
                batch.memory_ranges.push_back(*memory_range);
            }
            if (external_space_address) {
                const AddressRange range{address, address};
                if (std::ranges::find(batch.external_memory_ranges, range) == batch.external_memory_ranges.end()) {
                    batch.external_memory_ranges.push_back(range);
                }
            }
            ++batch.source_event_count;
            batch.last_sequence = mutation.sequence;
        } else {
            const auto index = pending_events_.size();
            AnalysisEvent batch{kind, {address}, mutation.sequence, removed};
            batch.minimum_analyzer_priority = pending_event_priority_floor_;
            if (trace_callback_ranges_enabled_ && kind == EventKind::code_added && !removed) {
                const std::uint64_t length = address_end && *address_end >= address ? *address_end - address + 1U : 0U;
                batch.trace_code_unit_lengths.push_back(
                    length > 0U && length <= std::numeric_limits<std::uint8_t>::max()
                        ? static_cast<std::uint8_t>(length)
                        : std::uint8_t{});
            }
            if (kind == EventKind::address_table_added || kind == EventKind::code_added) {
                // The first entry starts a source-callback slice; later adjacent code mutations extend it above.
                batch.address_batches.push_back(
                    AnalysisEventAddressBatch{0U, 1U, mutation.sequence, mutation.sequence});
            }
            if (kind == EventKind::memory_added && memory_range) {
                batch.memory_ranges.push_back(*memory_range);
            }
            if (external_space_address) {
                batch.external_memory_ranges.push_back(AddressRange{address, address});
            }
            batch.last_sequence = mutation.sequence;
            pending_events_.push_back(std::move(batch));
            pending_event_index_.emplace(key, index);
        }
        last_pending_event_key_ = key;
        if (function_body_observer_ && (kind == EventKind::function_added || kind == EventKind::function_changed)) {
            // Body indexes need the committed map before the analyzer can process another candidate; keeping this
            // observer separate from diagnostic/oracle callbacks avoids replacing their per-mutation contract.
            function_body_observer_(*this, address);
        }
        if (event_observer_) {
            event_observer_(*this, mutation);
        }
    }

    /// Assigns the existing Ghidra external location address for an imported library/name pair, or the next ID.
    /// Ghidra's ExternalManager reuses a library/name location and allocates new external addresses from 1 upward.
    [[nodiscard]] Address external_space_address_for_import(std::string_view library,
                                                            std::string_view name) const noexcept {
        const auto same_library = [](std::string_view left, std::string_view right) noexcept {
            if (left.size() != right.size()) {
                return false;
            }
            return std::ranges::equal(left, right, [](char first, char second) noexcept {
                const auto upper = [](char value) noexcept {
                    return value >= 'a' && value <= 'z' ? static_cast<char>(value - ('a' - 'A')) : value;
                };
                return upper(first) == upper(second);
            });
        };

        Address next_address{1U};
        for (const ExternalSymbol& existing : external_symbols_) {
            if (same_library(existing.library, library) && existing.name == name) {
                return existing.external_space_address;
            }
            if (existing.external_space_address >= next_address &&
                existing.external_space_address != std::numeric_limits<Address>::max()) {
                next_address = existing.external_space_address + 1U;
            }
        }
        return next_address;
    }

    /// Promotes a parsed PE import location to an external function once a local thunk resolves to it.
    /// @param iat_address Imported function's local IAT slot.
    /// @return True when this call changed an external label into a function.
    /// @remarks Ghidra's CreateThunkFunctionCmd calls ExternalLocation.createFunction() when resolving an imported
    /// target. The address-to-row index is bounded by PE import metadata and avoids scanning that table per thunk.
    /// @sideeffects Marks the imported symbol as a function and emits symbol replacement plus function-added events
    /// in Ghidra's External address space before the local thunk is committed.
    [[nodiscard]] bool materialize_external_function_for_iat(Address iat_address) {
        const auto indexed = external_symbol_indices_by_iat_.find(iat_address);
        if (indexed == external_symbol_indices_by_iat_.end() || indexed->second >= external_symbols_.size()) {
            return false;
        }
        auto& symbol = external_symbols_[indexed->second];
        if (symbol.function || symbol.external_space_address == 0U) {
            return false;
        }
        symbol.function = true;
        const Address external_address = symbol.external_space_address;
        emit(EventKind::symbol_added, external_address, true, std::nullopt, true);
        emit(EventKind::symbol_added, external_address, false, std::nullopt, true);
        emit(EventKind::function_added, external_address, false, std::nullopt, true, nullptr, std::nullopt,
             symbol.name);
        return true;
    }

    /// Queues one bulk memory-add event for an imported address set.
    /// @param range_starts Minimum loaded addresses represented by the memory set.
    /// @param memory_ranges Inclusive loaded-memory ranges; adjacent ranges are already coalesced by the caller.
    /// @param external_memory_ranges External-space ranges retained separately from PE memory bytes.
    /// @remarks Ghidra's byte-analyzer scheduler receives the initial imported memory as one AddressSet. Keeping
    /// this as one source event avoids fabricating one callback mutation per section or metadata seed. The observer
    /// receives one representative mutation because AnalysisMutation currently models a single address.
    void emit_memory_added_set(std::span<const Address> range_starts, std::span<const AddressRange> memory_ranges,
                               std::span<const AddressRange> external_memory_ranges) {
        if (range_starts.empty()) {
            return;
        }
        const auto sequence = next_event_sequence_++;
        AnalysisEvent event{EventKind::memory_added, std::vector<Address>{range_starts.begin(), range_starts.end()},
                            sequence, false};
        event.source_event_count = 1U;
        event.memory_ranges.assign(memory_ranges.begin(), memory_ranges.end());
        event.external_memory_ranges.assign(external_memory_ranges.begin(), external_memory_ranges.end());
        event.last_sequence = sequence;
        const auto key = std::tuple{EventKind::memory_added, false, pending_event_priority_floor_};
        if (const auto pending = pending_event_index_.find(key); pending != pending_event_index_.end()) {
            // The initial image callback is emitted before dispatch; a pre-existing memory batch would mean the
            // manager mixed imported state with a genuine analysis mutation and cannot preserve Ghidra semantics.
            throw std::logic_error("A bulk initial memory set cannot be merged with pending memory mutations.");
        }
        const auto index = pending_events_.size();
        pending_events_.push_back(std::move(event));
        pending_event_index_.emplace(key, index);
        last_pending_event_key_ = key;
        if (event_observer_) {
            event_observer_(*this, AnalysisMutation{EventKind::memory_added, range_starts.front(), sequence, false});
        }
    }

    /// Builds the incoming-reference index only when a destination query first needs it.
    /// @return No direct value; stable vector positions are cached for later lookups and relation insertions.
    /// @remarks Delaying hash and per-target vector allocations avoids adding work to entry-point disassembly when
    /// no analyzer queries incoming references until a later stage.
    void ensure_reference_target_index() const {
        if (reference_target_index_built_) {
            return;
        }
        std::unordered_map<Address, std::vector<std::size_t>> index;
        index.reserve(references_.size());
        for (std::size_t reference_index = 0; reference_index < references_.size(); ++reference_index) {
            index[references_[reference_index].target].push_back(reference_index);
        }
        reference_target_indices_ = std::move(index);
        reference_target_index_built_ = true;
    }

    /// Transfers the current scheduler batch and resets its small event-family index.
    /// @return Ordered event-family batches containing every source address and mutation count.
    /// @remarks Swapping releases the old vector capacity after dispatch instead of retaining a peak-size event buffer.
    [[nodiscard]] std::vector<AnalysisEvent> take_pending_events() {
        std::vector<AnalysisEvent> events;
        events.swap(pending_events_);
        pending_event_index_.clear();
        last_pending_event_key_.reset();
        return events;
    }

    /// Drops queued manager work and releases buffers after cancellation.
    /// @remarks Context state and synchronous observer evidence remain intact; only follow-up scheduler work is lost.
    void clear_pending_events() noexcept {
        std::vector<AnalysisEvent>{}.swap(pending_events_);
        pending_event_index_.clear();
        last_pending_event_key_.reset();
        std::vector<AnalysisDeferredDisassembly>{}.swap(pending_disassembly_commands_);
        std::vector<AnalysisDeferredFunctionCreation>{}.swap(pending_function_creations_);
    }

    /// Transfers queued commands to AutoAnalysisManager after one analyzer callback completes.
    /// @return Requests in the order they were scheduled, preserving each compound callback boundary.
    /// @sideeffects Replaces the transient command vector with an empty one without changing analysis facts.
    [[nodiscard]] std::vector<AnalysisDeferredDisassembly> take_pending_disassembly_commands() {
        std::vector<AnalysisDeferredDisassembly> commands;
        commands.swap(pending_disassembly_commands_);
        return commands;
    }

    /// Transfers queued function-creation requests to AutoAnalysisManager after one analyzer callback completes.
    /// @return Requests in scheduling order, retaining the caller's analyzer provenance.
    [[nodiscard]] std::vector<AnalysisDeferredFunctionCreation> take_pending_function_creations() {
        std::vector<AnalysisDeferredFunctionCreation> commands;
        commands.swap(pending_function_creations_);
        return commands;
    }

    /// Seeds provisional functions from PE exception/unwind metadata.
    void seed_provider_functions(bool notify_analyzers = true) {
        // Index the exact PE rows because chained unwind records name their parent by its complete table tuple.
        const auto& runtime_functions = image_->exception_functions();
        std::map<pe::Rva, const pe::RuntimeFunction*> runtime_by_begin;
        for (const auto& runtime : runtime_functions) {
            runtime_by_begin.try_emplace(runtime.begin_rva, std::addressof(runtime));
        }

        // Resolve each chained fragment to its ultimate non-chained row so its maximum unwind end remains metadata
        // on the parent entry without treating the fragment start as an independent function.
        std::map<Address, Address> provider_end_by_root;
        for (const auto& runtime : runtime_functions) {
            if (!runtime.chained_function) {
                if (runtime.end_va > runtime.begin_va) {
                    auto& provider_end = provider_end_by_root[runtime.begin_va];
                    provider_end = std::max(provider_end, runtime.end_va - 1U);
                }
                continue;
            }
            auto parent_identity = runtime.chained_function;
            std::set<pe::Rva> visited{runtime.begin_rva};
            const pe::RuntimeFunction* root = nullptr;
            while (parent_identity && visited.insert(parent_identity->begin_rva).second) {
                const auto parent = runtime_by_begin.find(parent_identity->begin_rva);
                if (parent == runtime_by_begin.end()) {
                    break;
                }
                const auto& candidate = *parent->second;
                // Matching the full tuple avoids assigning a fragment to a duplicate-begin or stale unwind row.
                if (candidate.begin_rva != parent_identity->begin_rva ||
                    candidate.end_rva != parent_identity->end_rva ||
                    candidate.unwind_info_rva != parent_identity->unwind_info_rva) {
                    break;
                }
                if (!candidate.chained_function) {
                    root = std::addressof(candidate);
                    break;
                }
                parent_identity = candidate.chained_function;
            }
            // An orphan, cycle, or empty fragment cannot safely widen any real function's provider boundary.
            if (!root || root == std::addressof(runtime) || runtime.end_va <= runtime.begin_va) {
                continue;
            }
            auto& provider_end = provider_end_by_root[root->begin_va];
            provider_end = std::max(provider_end, runtime.end_va - 1U);
        }

        // Ghidra's PE loader marks only non-chained rows as function entries and initially gives them one-byte bodies.
        // Preserve the maximum unwind end as metadata, while reachable flow and CreateFunctionCmd-style overlap
        // carving determine body ownership; PE row interiors are not independent flow barriers.
        for (const auto& runtime : runtime_functions) {
            if (runtime.chained_function) {
                continue;
            }
            if (!image_->is_executable(runtime.begin_va) || functions_.contains(runtime.begin_va)) {
                continue;
            }
            std::optional<Address> provider_end;
            if (const auto provider = provider_end_by_root.find(runtime.begin_va);
                provider != provider_end_by_root.end()) {
                provider_end = provider->second;
            }
            std::string function_name = address_name(runtime.begin_va);
            SymbolSource function_name_source = SymbolSource::default_source;
            if (const auto exported = exported_function_name_indices_.find(runtime.begin_va);
                exported != exported_function_name_indices_.end()) {
                const auto& symbol = image_->exported_symbols()[exported->second];
                function_name = symbol.name.value_or("Ordinal_" + std::to_string(symbol.ordinal));
                function_name_source = SymbolSource::imported;
                ++artifact_statistics_.named_functions;
            }
            Function function{runtime.begin_va, std::move(function_name), {runtime.begin_va}, {}, {}, false, false,
                              provider_end};
            function.name_source = function_name_source;
            function.body_ranges = {AddressRange{runtime.begin_va, runtime.begin_va}};
            // The one-byte provider body establishes initial ownership only; Listing instruction evidence is added
            // later when a disassembler actually accepts an instruction at this address.
            const auto [inserted_function, inserted] = functions_.emplace(runtime.begin_va, std::move(function));
            if (inserted) {
                // Function-body traversal probes exact entries for every reached instruction; keep this compact hash
                // index in lockstep with the ordered public map so that hot membership checks avoid logarithmic work.
                function_entry_index_.emplace(runtime.begin_va, &inserted_function->second);
                add_function_body_index(runtime.begin_va, function_body_index_pages(inserted_function->second));
            }
                if (notify_analyzers) {
                    emit(EventKind::function_added, runtime.begin_va);
                }
        }
    }

    std::shared_ptr<pe::LoadedPeImage> image_;
    /// Resolved SLA path retained so read-only analyzer workers can own independent decoder runtimes.
    std::filesystem::path decoder_specification_path_;
    mutable sleigh_runtime::Decoder decoder_;
    /// Per-analysis flow facts are FIFO-evicted at 65,536 entries; this is a fixed, image-local memory ceiling.
    static constexpr std::size_t maximum_instruction_flow_cache_entries = 65'536U;
    mutable std::unique_ptr<InstructionFlowCache> instruction_flow_cache_{std::make_unique<InstructionFlowCache>()};
    /// Machine-independent SLA filename retained as a bounded decode-assumption identity for candidate recipes.
    std::string decoder_identity_;
    /// Canonical CLI profile digest used to prevent a phase checkpoint from crossing different analyzer options.
    std::string analyzer_cache_configuration_identity_;
    sleigh_runtime::ProcessorContext processor_context_;
    AnalysisOptions options_;
    /// Bounded project-query readers for persisted facts consulted by analyzers on repeated runs.
    std::shared_ptr<const ProjectModelReadSource> project_model_read_source_;
    /// Whether later function commits also allocate a tree node for every byte in their normalized body ranges.
    bool materialize_function_body_bytes_{true};
    /// Optional synchronous observer used by diagnostic tools to verify mutations before later dispatch.
    AnalysisMutationObserver event_observer_;
    /// Temporary manager callback used by Ghidra commands that synchronously yield to earlier-priority analyzers.
    AnalysisPriorityYieldHandler analysis_priority_yield_handler_;
    /// Optional compact capture of historical code-unit extents needed to project exact Ghidra callback AddressSets.
    bool trace_callback_ranges_enabled_{};
    /// Optional decision observer used by the differential CLI to preserve rejected-candidate provenance.
    FunctionCandidateDecisionHandler function_candidate_decision_handler_;
    FunctionCandidateDecisionFactsHandler function_candidate_decision_facts_handler_;
    AnalyzerDiagnosticHandler analyzer_diagnostic_handler_;
    EntryPointSeedDecisionHandler entry_point_seed_decision_handler_;
    /// Optional observer used by differential traces to preserve successful instruction-decode order.
    DisassemblyFlowInstructionHandler disassembly_instruction_trace_handler_;
    /// Optional synchronous observer used by temporary indexes that track function-body ownership mutations.
    FunctionBodyMutationObserver function_body_observer_;
    /// Optional bounded callback used by CLI and benchmark adapters to expose active flow work.
    DisassemblyProgressHandler disassembly_progress_handler_;
    /// Optional bounded callback used by benchmark adapters to expose long analyzer-internal loops.
    AnalyzerWorkProgressHandler analyzer_work_progress_handler_;
    /// Address filter supplied by diagnostic CLI runs; storage is replaced for each context and follows the bounded
    /// trace-address list rather than retaining analysis entities or growing with the binary.
    std::unordered_set<Address> diagnostic_trace_addresses_;
    /// Deduplicates `.pdata`-source notifications across the pre-clear and post-clear halves of one NRD callback.
    std::unordered_set<Address> no_return_flow_reanalysis_sources_;
    /// Monotonic context-local epoch used to mark instructions visited by the current flow traversal.
    std::uint64_t flow_visit_generation_{};
    /// Monotonic epoch used by sequential function-body walks to reuse instruction records as allocation-free visit marks.
    std::uint64_t function_body_visit_generation_{};
    /// Number of pre-existing bodies carved during rebuilt-body overlap reconciliation.
    std::uint64_t rebuilt_body_overlap_owner_edit_count_{};
    std::map<Address, InstructionRecord> instructions_;
    /// Sparse index of BRANCHIND starts, maintained with canonical instruction insertions and code removals.
    std::set<Address> indirect_branch_addresses_;
    /// Saturation marker prevents callers from treating a truncated index as complete.
    bool indirect_branch_index_complete_{true};
    /// At most two million 64-bit branch starts are retained; this is roughly 160 MiB at 80 bytes per tree node.
    static constexpr std::size_t maximum_indirect_branch_index_entries = 2'000'000U;
    /// Enables logarithmic range overlap probes while the listing's instruction code units remain non-overlapping.
    /// Direct fixture/provider insertion can retain overlapping starts, so that case uses an exact page index rather
    /// than a neighbor-only probe or a full-listing scan.
    bool instruction_code_units_non_overlapping_{true};
    /// Exact inclusive code-unit intervals grouped by every 4 KiB page they intersect after overlap fallback begins.
    std::unordered_map<Address, std::vector<InstructionPageRange>> instruction_ranges_by_page_;
    /// Keeps the page index lazy because normal disassembly proves code-unit non-overlap and never needs it.
    bool instruction_overlap_index_built_{};
    /// Number of page-clipped instruction intervals retained by the exact overlap index.
    std::size_t instruction_overlap_indexed_interval_count_{};
    /// Number of data-range overlap queries served by the page index.
    std::size_t instruction_overlap_query_count_{};
    /// Wall-clock time spent building the page index, in microseconds.
    std::uint64_t instruction_overlap_index_build_microseconds_{};
    /// Exact sum of retained instruction byte lengths; the listing is append-only during one analysis context.
    std::size_t instruction_byte_count_{};
    /// Bounded Shared Return lookup cache whose iterators stay valid as the ordered map receives new instructions.
    std::unordered_map<Address, FunctionBodyInstructionIterator> shared_return_instruction_iterator_cache_;
    std::vector<Reference> references_;
    /// Maps the exact duplicate relation identity to its stable position in references_.
    std::map<ReferenceIdentity, std::size_t> reference_identity_index_;
    /// Maps each source/target/operand tuple to its first stronger relation for source-priority checks.
    std::map<ReferenceSourceKey, std::size_t> reference_source_index_;
    /// Lazily maps destinations to stable relation indices once an analyzer needs incoming-reference queries.
    mutable std::unordered_map<Address, std::vector<std::size_t>> reference_target_indices_;
    /// Tracks whether the destination index reflects the current complete reference vector.
    mutable bool reference_target_index_built_{};
    /// Keeps references whose source instruction is not decoded yet so they can be attached when it is defined.
    std::map<Address, std::vector<std::size_t>> pending_reference_indices_by_source_;
    /// Non-overlapping top-level Listing units; virtual component fields cannot shadow these owners.
    std::map<Address, DataObject> data_;
    /// Only owners with string fields allocate metadata; no index is built from unrelated project entities.
    std::map<Address, std::vector<DataObject>> string_components_by_owner_;
    /// Exact bounded component count, maintained with owner replacement.
    std::size_t string_component_count_{};
    /// Conservative retained metadata allocation charge, including owner/vector nodes and text capacities.
    std::size_t string_component_memory_charge_{};
    /// Covers all section-name fields plus DOS/NT signatures at the COFF section-count ceiling.
    static constexpr std::size_t maximum_string_components = 65537U;
    /// Prevents a single composite from hiding an unbounded per-owner query.
    static constexpr std::size_t maximum_string_components_per_owner = 64U;
    /// Metadata memory ceiling independent of instruction/function/reference cardinality.
    static constexpr std::size_t maximum_string_component_memory = 32U * 1024U * 1024U;
    std::map<Address, Function> functions_;
    /// Exact function entries queried from the per-instruction body-walk loop; `functions_` remains canonical/orderable.
    /// Exact function entries mapped to stable ordered-map nodes for constant-time hot lookups.
    std::unordered_map<Address, Function*> function_entry_index_;
    /// Maps newly decoded fall-through starts to committed functions whose current body stops immediately before them.
    std::unordered_map<Address, std::vector<Address>> function_body_extension_owners_by_target_;
    /// Retains each function's registered endpoint keys so later flow overrides cannot stale the reverse index.
    std::unordered_map<Address, std::vector<Address>> function_body_extension_targets_by_entry_;
    /// Newly decoded boundary starts awaiting complete flow expansion before their owning body can be refreshed.
    std::unordered_map<Address, std::vector<Address>> pending_function_body_repair_targets_by_entry_;
    /// Maps 4 KiB pages to stable, entry-sorted function nodes; each node pointer is removed before its map entry dies.
    std::map<Address, std::set<Function*, FunctionBodyOwnerLess>> function_body_page_owners_;
    /// Caches exact page-clipped overlap results for Shared Return candidates, bounded by a fixed page count.
    std::unordered_map<Address, FunctionBodyPageOverlapCacheEntry> function_body_page_overlap_cache_;
    std::set<Address> function_creation_stack_;
    std::vector<Bookmark> bookmarks_;
    std::vector<ConstantFact> constant_facts_;
    /// Maps complete constant-fact hashes to retained positions while preserving the public vector's insertion order.
    std::unordered_multimap<std::size_t, std::size_t> constant_fact_identity_index_;
    /// Hash index of normal and delay-loaded import slots so indirect flow never decodes them as local code.
    std::unordered_set<Address> external_iat_addresses_;
    /// Resolves an IAT address to its retained import row so thunk creation promotes it in constant time.
    std::unordered_map<Address, std::size_t> external_symbol_indices_by_iat_;
    std::vector<ExternalSymbol> external_symbols_;
    std::vector<StringRecord> strings_;
    std::vector<SymbolRecord> symbols_;
    std::vector<DataArchiveRecord> data_archives_;
    std::vector<AddressTableRecord> address_tables_;
    std::vector<EmbeddedMediaRecord> embedded_media_;
    std::vector<PdbSymbolRecord> pdb_symbols_;
    std::vector<PdbTypeRecord> pdb_types_;
    std::set<Address> external_entries_;
    /// Maps non-forwarded PE export entry addresses to names without copying loader-owned strings.
    std::unordered_map<Address, std::size_t> exported_function_name_indices_;
    std::map<Address, std::size_t> potential_function_starts_;
    std::map<Address, FunctionStartProperties> potential_function_properties_;
    /// Candidate proposals retained before the legacy function map rejects duplicates or carves overlaps.
    std::vector<FunctionCandidateProposal> function_candidate_proposals_;
    /// Stores stable append-only proposal positions grouped by entry for exact, bounded duplicate checks.
    std::unordered_map<Address, std::vector<std::size_t>> function_candidate_proposal_indices_by_entry_;
    /// Whether complete replay evidence is retained; short-lived benchmark contexts can keep only a compact digest.
    bool retain_function_candidate_proposals_{true};
    /// Number of distinct complete proposals, including proposals whose payload a transient caller discards.
    std::size_t function_candidate_proposal_count_{};
    /// Compact duplicate identities used only when proposal payloads are intentionally not retained.
    std::unordered_set<CandidateProposalFingerprint, CandidateProposalFingerprintHash>
        transient_candidate_proposal_fingerprints_;
    /// Retains unique candidate entries and producer names for benchmark diagnosis without retaining proposal bodies.
    std::map<std::string, std::unordered_set<Address>, std::less<>> transient_candidate_entries_by_producer_;
    /// Analyzer currently mutating this context; used only to attribute candidate discovery evidence.
    std::string active_analyzer_name_;
    /// Priority of the currently executing analyzer callback, used to mirror AutoAnalysisManager command priority.
    std::int32_t active_analyzer_priority_{};
    /// Nonzero generation identifying the current AutoAnalysisManager run for source-callback provenance.
    std::uint8_t analysis_run_generation_{};
    std::vector<AnalysisEvent> pending_events_;
    /// Commands deferred by analyzers until the manager reaches their requested analysis priority.
    std::vector<AnalysisDeferredDisassembly> pending_disassembly_commands_;
    /// Function creation requested by analyzers that must wait for the manager's priority queue.
    std::vector<AnalysisDeferredFunctionCreation> pending_function_creations_;
    /// Maps each event family to its batch while preserving first-seen family order in `pending_events_`.
    std::map<std::tuple<EventKind, bool, std::int32_t>, std::size_t> pending_event_index_;
    /// Tracks adjacent event families so code additions can retain callback runs without per-instruction sequences.
    std::optional<std::tuple<EventKind, bool, std::int32_t>> last_pending_event_key_;
    /// Historical priority annotation applied to delayed-operation events; never a current dispatch gate.
    std::int32_t pending_event_priority_floor_{};
    std::uint64_t next_event_sequence_{1};
    std::size_t total_disassembled_{0};

    /// Validates a complete provider-declared field set before changing its owner or retained metadata.
    /// @param owner Defined non-string/non-pointer top-level unit containing every field.
    /// @param components Sorted, disjoint string fields with bounded type/value/extent sizes.
    /// @return True only for a wholly valid composite interpretation.
    [[nodiscard]] static bool valid_string_components(const DataObject& owner,
                                                      const std::vector<DataObject>& components) noexcept {
        if (owner.size == 0U || owner.string_data || owner.alignment || owner.type == "pointer" ||
            owner.referenced_address || is_undefined_data_type(owner.type) ||
            !checked_add(owner.address, owner.size - 1U) || components.size() > maximum_string_components_per_owner) {
            return false;
        }
        std::optional<Address> previous_end;
        for (const auto& field : components) {
            if (!field.string_data || field.alignment || field.referenced_address || field.size == 0U ||
                field.size > 4096U || field.type.empty() || field.type.size() > 128U || field.value.size() > field.size * 4U ||
                (field.character_width != 1U && field.character_width != 2U && field.character_width != 4U) ||
                field.address < owner.address || field.address - owner.address >= owner.size ||
                field.size > owner.size - (field.address - owner.address)) {
                return false;
            }
            const auto end = checked_add(field.address, field.size - 1U);
            if (!end || (previous_end && field.address <= *previous_end)) {
                return false;
            }
            previous_end = end;
        }
        return true;
    }

    /// Charges retained metadata conservatively without walking unrelated Listing units.
    /// @param fields One compact owned vector, including its actual capacity.
    /// @return Owner/vector/text allocation charge; bounded field lengths keep arithmetic representable.
    [[nodiscard]] static std::size_t string_component_charge(const std::vector<DataObject>& fields) noexcept {
        if (fields.empty()) {
            return 0U;
        }
        std::size_t charge = sizeof(std::pair<const Address, std::vector<DataObject>>) + 4U * sizeof(void*) +
                             fields.capacity() * sizeof(DataObject);
        for (const auto& field : fields) {
            // Charging short-string capacities twice is conservative when they reside inside DataObject.
            charge += field.type.capacity() + field.value.capacity() + 2U;
        }
        return charge;
    }

    /// Releases only the virtual fields of one replaced owner, not any global string collection.
    /// @param owner Exact top-level start whose old datatype interpretation is being replaced.
    /// @sideeffects Updates metadata budgets and diagnostic observers; no manager event is queued for virtual fields.
    void discard_string_components(Address owner) {
        const auto found = string_components_by_owner_.find(owner);
        if (found == string_components_by_owner_.end()) {
            return;
        }
        string_component_count_ -= found->second.size();
        string_component_memory_charge_ -= string_component_charge(found->second);
        auto removed = std::move(found->second);
        string_components_by_owner_.erase(found);
        if (event_observer_) {
            for (const auto& field : removed) {
                event_observer_(*this, AnalysisMutation{EventKind::data_added, field.address, 0U, true});
            }
        }
    }

    /// Defines the export DLL/name C strings before analyzers can reinterpret their bytes or extend their ranges.
    /// @remarks Follows ExportDataDirectory.markup's terminated-string creation, not its as-yet-unported table,
    /// comment, or reference markup. Names are read from the validated name-pointer table so aliases are not lost
    /// through the loader's ordinal-selected symbol catalog. Reads borrow at most 64 KiB (the PE parser's name
    /// bound); default ASCII decoding uses UTF-8 replacement glyphs for non-ASCII bytes without changing byte extents.
    /// @sideeffects Adds pre-analysis loader string/data records and coalesced data events; telemetry is stage-level.
    void import_pe_export_string_listing() {
        const auto& exports = image_->exports();
        if (!exports) {
            return;
        }
        using namespace recode::observability;
        telemetry::Span span{"pe_loader.export_string_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const Address base = image_->optional_header().image_base;
        std::size_t created{};
        std::size_t duplicates{};
        std::size_t rejected{};
        /// Places one null-terminated name without analyzer minimum-length, scoring, or end-padding policies.
        /// @param rva Validated export name RVA; zero is not a non-null IBO32 string target.
        /// @return True for a new or already equivalent string, false for missing terminators or Listing conflicts.
        const auto place_name = [&](std::uint32_t rva) {
            const auto address = checked_add(base, rva);
            if (!address || rva == 0U) {
                ++rejected;
                return false;
            }
            auto next_data = data_.upper_bound(*address);
            if (next_data != data_.begin()) {
                const auto previous = std::prev(next_data);
                const auto previous_end = previous->second.size == 0U
                                              ? std::optional<Address>{}
                                              : checked_add(previous->first, previous->second.size - 1U);
                if (!previous_end || *previous_end >= *address) {
                    if (previous->first == *address && previous->second.type == "TerminatedCString" &&
                        previous->second.string_data) {
                        ++duplicates;
                        return true;
                    }
                    if (!previous_end || !is_undefined_data_type(previous->second.type)) {
                        ++rejected;
                        return false;
                    }
                }
            }
            while (next_data != data_.end() && is_undefined_data_type(next_data->second.type)) {
                ++next_data;
            }
            const std::uint64_t maximum_bytes = next_data == data_.end()
                                                   ? 0x10000U
                                                   : std::min<std::uint64_t>(0x10000U, next_data->first - *address);
            std::string value;
            std::uint32_t size{};
            std::uint64_t consumed{};
            while (consumed < maximum_bytes) {
                const auto position = checked_add(*address, consumed);
                if (!position) {
                    break;
                }
                const auto bytes = image_->read_memory_window(*position, maximum_bytes - consumed);
                if (!bytes || bytes->empty()) {
                    break;
                }
                for (std::size_t index = 0U; index < bytes->size(); ++index) {
                    const auto byte = static_cast<unsigned char>((*bytes)[index]);
                    if (byte == 0U) {
                        size = static_cast<std::uint32_t>(consumed + index + 1U);
                        break;
                    }
                    // TerminatedStringDataType defaults to ASCII; display replacements do not expand stored bytes.
                    if (byte < 0x80U) {
                        value.push_back(static_cast<char>(byte));
                    } else {
                        value += "\xEF\xBF\xBD";
                    }
                }
                if (size != 0U) {
                    break;
                }
                consumed += bytes->size();
            }
            if (size == 0U || !image_->find_memory_region(*address, size) ||
                instruction_range_overlaps(*address, *address + size - 1U)) {
                ++rejected;
                return false;
            }
            const auto region = image_->find_memory_region(*address, size);
            // Constructor-owned markup permits empty C strings and already-decoded display text; analyzer
            // add_string's value-length heuristic is not a substitute for this verified raw terminator extent.
            if (!add_data(DataObject{*address, size, "TerminatedCString", value, !region->writable, false, true, 1U})) {
                ++rejected;
                return false;
            }
            strings_.push_back(StringRecord{*address, size, 1U, std::move(value), "TerminatedCString", true, false, true});
            ++created;
            return true;
        };

        // Java tests the signed DLL-name field for positivity, unlike IBO32 name-table targets.
        if (exports->name_rva > 0U && exports->name_rva <= 0x7fffffffU) {
            static_cast<void>(place_name(exports->name_rva));
        }
        // ExportDataDirectory.parse clears oversized or negative counts at NTHeader.MAX_SANE_COUNT (0x10000),
        // independently of the native loader's potentially looser resource limits.
        const auto name_count = exports->number_of_names <= 0x10000U ? exports->number_of_names : 0U;
        if (name_count != exports->number_of_names) {
            ++rejected;
        }
        for (std::uint64_t index = 0U; index < name_count; ++index) {
            const auto slot = checked_add(base, static_cast<std::uint64_t>(exports->address_of_names_rva) + index * 4U);
            if (!slot) {
                ++rejected;
                break;
            }
            const auto bytes = image_->read_memory_window(*slot, 4U);
            if (!bytes || bytes->size() != 4U) {
                ++rejected;
                break;
            }
            const std::uint32_t target = static_cast<std::uint32_t>((*bytes)[0]) |
                                         (static_cast<std::uint32_t>((*bytes)[1]) << 8U) |
                                         (static_cast<std::uint32_t>((*bytes)[2]) << 16U) |
                                         (static_cast<std::uint32_t>((*bytes)[3]) << 24U);
            if (target == 0U) {
                // Java's null IBO32 value cannot be used as an operand/string target; remaining name markup stops.
                ++rejected;
                break;
            }
            static_cast<void>(place_name(target));
        }
        span.attribute("recode.pe.export_strings.created_count", static_cast<std::int64_t>(created));
        span.attribute("recode.pe.export_strings.duplicate_count", static_cast<std::int64_t>(duplicates));
        span.attribute("recode.pe.export_strings.rejected_count", static_cast<std::int64_t>(rejected));
        span.attribute("recode.pe.export_strings.applied_name_count", static_cast<std::int64_t>(name_count));
        span.result(rejected == 0U ? "completed" : "partial");
    }

    /// Defines the PE loader's header structures before analyzers query defined versus undefined Listing bytes.
    /// @remarks Adapts PeLoader.layoutHeaders and the DOS/Rich/NT/section datatype extents without duplicating their
    /// full Java type hierarchy. DOSHeader includes its stub below the Java 64 KiB parsing cutoff; a Rich header
    /// truncates that stub. NT datatype size follows its actual directory count, not optional-header padding.
    /// Work and retained rows depend only on header/section metadata, not instructions, functions, or references.
    /// @sideeffects Emits data-defined events for successfully placed structures and bounded aggregate telemetry.
    void import_pe_header_listing() {
        using namespace recode::observability;
        telemetry::Span span{"pe_loader.header_listing_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const Address image_base = image_->optional_header().image_base;
        std::size_t created_count{};
        std::size_t rejected_count{};
        /// Places one mapped header structure, preserving Ghidra's best-effort CHECK_FOR_SPACE failure semantics.
        /// @param offset Validated image-relative header position; sums still use checked arithmetic.
        /// @param size Actual datatype byte extent, excluding untyped padding.
        /// @param type Ghidra structure name retained as isolated native datatype metadata.
        /// @param string_width Optional leading char-array field size; zero means this structure has no such field.
        /// @return True when the entire structure was defined; false on mapping or existing-data conflict.
        const auto place_header = [&](std::uint64_t offset, std::uint32_t size, std::string type,
                                      std::uint32_t string_width = 0U) {
            const auto address = checked_add(image_base, offset);
            if (!address) {
                ++rejected_count;
                return false;
            }
            const auto region = image_->find_memory_region(*address, size);
            if (!region ||
                !add_data(DataObject{*address, size, std::move(type), {}, !region->writable})) {
                ++rejected_count;
                return false;
            }
            ++created_count;
            if (string_width != 0U) {
                const auto bytes = image_->read_memory_window(*address, string_width);
                if (!bytes || bytes->size() != string_width) {
                    ++rejected_count;
                    return false;
                }
                std::string value;
                for (const auto raw : *bytes) {
                    const auto byte = static_cast<unsigned char>(raw);
                    if (byte == 0U) {
                        break;
                    }
                    // char-array fields use Ghidra's default ASCII display charset, not the parsed section name.
                    if (byte < 0x80U) {
                        value.push_back(static_cast<char>(byte));
                    } else {
                        value += "\xEF\xBF\xBD";
                    }
                }
                const DataObject component{*address, string_width, std::format("char[{}]", string_width),
                                            std::move(value), !region->writable, false, true, 1U};
                if (!set_string_components(*address, std::vector<DataObject>{component})) {
                    ++rejected_count;
                    return false;
                }
            }
            return true;
        };

        const auto nt_offset = image_->dos_header().e_lfanew;
        std::uint32_t dos_size = 64U;
        if (nt_offset < 0x10000U) {
            // DOSHeader.parse reads the intervening program only below its explicit 64 KiB cutoff.
            dos_size = std::max(dos_size, nt_offset);
            if (const auto& rich = image_->rich_header(); rich && rich->size != 0U && dos_size > 64U) {
                // PortableExecutable.decrementStub prevents the DOS datatype from consuming the Rich table.
                dos_size = static_cast<std::uint32_t>(std::max<std::uint64_t>(64U, rich->offset));
            }
        }
        static_cast<void>(place_header(0U, dos_size, "IMAGE_DOS_HEADER", 2U));
        if (const auto& rich = image_->rich_header(); rich && rich->size != 0U) {
            static_cast<void>(place_header(rich->offset, rich->size, "IMAGE_RICH_HEADER"));
        }

        const auto& optional = image_->optional_header();
        // OptionalHeader clamps out-of-range signed directory counts to its original sixteen-entry maximum.
        const auto directory_count = std::min(optional.number_of_rva_and_sizes, 16U);
        const std::uint32_t optional_prefix_size = optional.pe32_plus ? 112U : 96U;
        const std::uint32_t nt_size = 4U + 20U + optional_prefix_size + directory_count * 8U;
        static_cast<void>(place_header(nt_offset, nt_size,
                                       optional.pe32_plus ? "IMAGE_NT_HEADERS64" : "IMAGE_NT_HEADERS32", 4U));

        const std::uint64_t section_table_offset = static_cast<std::uint64_t>(nt_offset) + 4U + 20U +
                                                   image_->coff_header().size_of_optional_header;
        for (std::size_t index = 0U; index < image_->sections().size(); ++index) {
            static_cast<void>(place_header(section_table_offset + index * 40U, 40U, "IMAGE_SECTION_HEADER", 8U));
        }
        span.attribute("recode.pe.headers.created_count", static_cast<std::int64_t>(created_count));
        span.attribute("recode.pe.headers.rejected_count", static_cast<std::int64_t>(rejected_count));
        span.attribute("recode.pe.headers.section_count", static_cast<std::int64_t>(image_->sections().size()));
        span.attribute("recode.pe.headers.string_component_count", static_cast<std::int64_t>(string_component_count_));
        span.result(rejected_count == 0U ? "completed" : "partial");
    }

    /// Imports Guard CF/RF pointer cells, target labels, and function placeholders produced during Ghidra PE loading.
    /// @remarks Ghidra's `ControlFlowGuard.markup()` runs before byte analyzers, so these imported names must exist
    /// before call-fixup and thunk discovery callbacks inspect the program state.
    void import_control_flow_guard_listing() {
        using namespace recode::observability;
        telemetry::Span span{"pe_loader.control_flow_guard_markup", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pe_loader"};
        const auto& load_config = image_->load_config();
        if (!load_config) {
            span.result("no_load_config");
            return;
        }

        const std::uint32_t pointer_width = image_->optional_header().pe32_plus ? 8U : 4U;
        std::size_t pointer_slot_count{};
        std::size_t resolved_pointer_count{};
        std::size_t created_function_count{};
        std::size_t unreadable_pointer_count{};
        const auto import_function_pointer = [&](Address pointer_slot, std::string_view label) {
            if (pointer_slot == 0U) {
                return;
            }
            ++pointer_slot_count;

            // Ghidra first defines a pointer CodeUnit even when the pointer value later proves unreadable.
            static_cast<void>(add_data(DataObject{pointer_slot, pointer_width, "pointer"}));
            const auto pointer_bytes = image_->read_memory(pointer_slot, pointer_width);
            if (!pointer_bytes) {
                ++unreadable_pointer_count;
                return;
            }
            Address target{};
            for (std::size_t byte_index = 0; byte_index < pointer_bytes->size(); ++byte_index) {
                target |= static_cast<Address>((*pointer_bytes)[byte_index]) << (byte_index * 8U);
            }
            static_cast<void>(add_pointer_data(pointer_slot, pointer_width, target));

            const std::string name{label};
            static_cast<void>(add_symbol(SymbolRecord{target, name, name, {}, "function", false, true,
                                                      SymbolSource::imported}));
            if (!functions_.contains(target) && create_function_placeholder(target)) {
                ++created_function_count;
            }
            static_cast<void>(set_function_name(target, name, SymbolSource::imported));
            ++resolved_pointer_count;
        };

        // ControlFlowGuard.java dereferences each nonzero Load Config slot, labels its target, and asks the PE loader
        // to create a function there; the RF fields use the same pointer-cell markup path in Ghidra.
        import_function_pointer(load_config->guard_cf_check_function_pointer, "_guard_check_icall");
        import_function_pointer(load_config->guard_cf_dispatch_function_pointer, "_guard_dispatch_icall");
        import_function_pointer(load_config->guard_rf_failure_routine, "_guard_ss_verify_failure");
        import_function_pointer(load_config->guard_rf_failure_routine_function_pointer,
                                "_guard_ss_verify_failure_default");
        import_function_pointer(load_config->guard_rf_verify_stack_pointer_function_pointer,
                                "_guard_ss_verify_sp_default");

        span.attribute("recode.pe.cfg.pointer_slot_count", static_cast<std::int64_t>(pointer_slot_count));
        span.attribute("recode.pe.cfg.resolved_pointer_count", static_cast<std::int64_t>(resolved_pointer_count));
        span.attribute("recode.pe.cfg.created_function_count", static_cast<std::int64_t>(created_function_count));
        span.attribute("recode.pe.cfg.unreadable_pointer_count", static_cast<std::int64_t>(unreadable_pointer_count));
        span.result(unreadable_pointer_count == 0U ? "completed" : "partial");
    }

    /// Imports Ghidra's AMD64 exception-directory Listing rows and their default image-base-relative references.
    /// @remarks `ImageRuntimeFunctionEntries_X86.markup()` creates one 12-byte data row per runtime function; its
    ///          IBO32 fields at offsets 0 and 8 create loader-owned DATA references before analyzer callbacks run.
    void import_amd64_runtime_function_listing() {
        if (image_->coff_header().machine != pe::Machine::amd64 || !image_->optional_header().pe32_plus) {
            // The 12-byte IMAGE_RUNTIME_FUNCTION_ENTRY contract is specific to the AMD64 PE exception table.
            return;
        }

        const auto directory = std::ranges::find(image_->data_directories(), pe::DirectoryIndex::exception_table,
                                                 &pe::DataDirectory::index);
        const auto& runtime_functions = image_->exception_functions();
        constexpr std::uint32_t runtime_function_row_size = 12U;
        if (directory == image_->data_directories().end() || directory->size == 0U ||
            directory->size % runtime_function_row_size != 0U ||
            directory->size / runtime_function_row_size != runtime_functions.size()) {
            // A malformed, hybrid, or unsupported row layout must not be reinterpreted as ordinary AMD64 metadata.
            return;
        }

        const auto directory_start = checked_add(image_->optional_header().image_base, directory->rva);
        if (!directory_start) {
            // PE validation normally guarantees this sum; keep loader-model construction safe if that contract changes.
            return;
        }

        for (std::size_t index = 0; index < runtime_functions.size(); ++index) {
            const auto row_offset = static_cast<std::uint64_t>(index) * runtime_function_row_size;
            const auto row_start = checked_add(*directory_start, row_offset);
            if (!row_start || !image_->find_memory_region(*row_start, runtime_function_row_size)) {
                // Ghidra's loader logs and skips a row whose complete structure cannot be placed in mapped memory.
                continue;
            }
            if (!add_data(DataObject{*row_start, runtime_function_row_size, "_IMAGE_RUNTIME_FUNCTION_ENTRY"})) {
                // References only exist for the successfully created Data CodeUnit, matching PeUtils.createData().
                continue;
            }

            const auto& runtime = runtime_functions[index];
            Reference begin_reference;
            begin_reference.source = *row_start;
            begin_reference.target = runtime.begin_va;
            begin_reference.kind = ReferenceKind::data;
            static_cast<void>(add_reference(std::move(begin_reference)));

            const auto unwind_reference_source = checked_add(*row_start, 8U);
            if (unwind_reference_source) {
                Reference unwind_reference;
                unwind_reference.source = *unwind_reference_source;
                unwind_reference.target = runtime.unwind_info_va;
                unwind_reference.kind = ReferenceKind::data;
                static_cast<void>(add_reference(std::move(unwind_reference)));
            }
        }
    }

    /// Moves every serialized fact into one ownership bundle without duplicating a multi-gigabyte GTA5 listing.
    /// @return Snapshot owning the canonical mutable state and value-based lookup indexes.
    /// @remarks The cache writer restores this bundle before control returns to ordinary analyzer work.
    [[nodiscard]] CacheSnapshot take_cache_snapshot() {
        CacheSnapshot snapshot;
        snapshot.analysis_run_generation = analysis_run_generation_;
        snapshot.flow_visit_generation = std::exchange(flow_visit_generation_, 0U);
        snapshot.function_body_visit_generation = std::exchange(function_body_visit_generation_, 0U);
        snapshot.rebuilt_body_overlap_owner_edit_count =
            std::exchange(rebuilt_body_overlap_owner_edit_count_, 0U);
        snapshot.instructions = std::move(instructions_);
        snapshot.indirect_branch_addresses = std::move(indirect_branch_addresses_);
        snapshot.indirect_branch_index_complete = std::exchange(indirect_branch_index_complete_, true);
        snapshot.instruction_code_units_non_overlapping =
            std::exchange(instruction_code_units_non_overlapping_, true);
        snapshot.instruction_ranges_by_page = std::move(instruction_ranges_by_page_);
        snapshot.instruction_overlap_index_built = std::exchange(instruction_overlap_index_built_, false);
        snapshot.instruction_overlap_indexed_interval_count =
            std::exchange(instruction_overlap_indexed_interval_count_, 0U);
        snapshot.instruction_overlap_query_count = std::exchange(instruction_overlap_query_count_, 0U);
        snapshot.instruction_overlap_index_build_microseconds =
            std::exchange(instruction_overlap_index_build_microseconds_, 0U);
        snapshot.instruction_byte_count = std::exchange(instruction_byte_count_, 0U);
        snapshot.references = std::move(references_);
        snapshot.reference_target_indices = std::move(reference_target_indices_);
        snapshot.reference_target_index_built = std::exchange(reference_target_index_built_, false);
        snapshot.pending_reference_indices_by_source = std::move(pending_reference_indices_by_source_);
        snapshot.data = std::move(data_);
        snapshot.string_components_by_owner = std::move(string_components_by_owner_);
        string_component_count_ = 0U;
        string_component_memory_charge_ = 0U;
        snapshot.functions = std::move(functions_);
        snapshot.function_body_extension_owners_by_target =
            std::move(function_body_extension_owners_by_target_);
        snapshot.function_body_extension_targets_by_entry =
            std::move(function_body_extension_targets_by_entry_);
        snapshot.pending_function_body_repair_targets_by_entry =
            std::move(pending_function_body_repair_targets_by_entry_);
        snapshot.bookmarks = std::move(bookmarks_);
        snapshot.constant_facts = std::move(constant_facts_);
        snapshot.external_symbols = std::move(external_symbols_);
        snapshot.strings = std::move(strings_);
        snapshot.symbols = std::move(symbols_);
        snapshot.data_archives = std::move(data_archives_);
        snapshot.address_tables = std::move(address_tables_);
        snapshot.embedded_media = std::move(embedded_media_);
        snapshot.pdb_symbols = std::move(pdb_symbols_);
        snapshot.pdb_types = std::move(pdb_types_);
        snapshot.external_entries = std::move(external_entries_);
        snapshot.potential_function_starts = std::move(potential_function_starts_);
        snapshot.potential_function_properties = std::move(potential_function_properties_);
        snapshot.function_candidate_proposals = std::move(function_candidate_proposals_);
        snapshot.function_candidate_proposal_indices_by_entry =
            std::move(function_candidate_proposal_indices_by_entry_);
        snapshot.retain_function_candidate_proposals =
            std::exchange(retain_function_candidate_proposals_, true);
        snapshot.function_candidate_proposal_count =
            std::exchange(function_candidate_proposal_count_, 0U);
        snapshot.transient_candidate_proposal_fingerprints =
            std::move(transient_candidate_proposal_fingerprints_);
        snapshot.transient_candidate_entries_by_producer =
            std::move(transient_candidate_entries_by_producer_);
        snapshot.mutation_counts = std::move(mutation_counts_);
        snapshot.artifact_statistics = std::exchange(artifact_statistics_, AnalysisContextArtifactStatistics{});
        snapshot.next_event_sequence = std::exchange(next_event_sequence_, 1U);
        snapshot.total_disassembled = std::exchange(total_disassembled_, 0U);
        return snapshot;
    }

    /// Restores canonical facts and reconstructs all pointer-bearing function indexes.
    /// @param snapshot Complete decoded cache state validated by the BEVE reader.
    /// @param rebuild_relation_indexes True for disk restore; false only when restoring the exact collection nodes
    /// moved out of this same context immediately before a checkpoint write.
    /// @return No value; observers remain installed and receive a final-state seed after index reconstruction.
    /// @sideeffects Replaces mutable analysis records, clears process-local iterators, and rebuilds function-entry and
    /// body-owner indexes while preserving the existing PE image, decoder, options, and observers.
    void restore_cache_snapshot(CacheSnapshot snapshot, bool rebuild_relation_indexes = true) {
        std::size_t component_count{};
        std::size_t component_memory{};
        if (snapshot.string_components_by_owner.size() > maximum_string_components) {
            throw std::runtime_error("Analyzer checkpoint exceeds the string-component owner budget.");
        }
        // Only bounded component metadata is validated before replacing any live canonical state.
        for (const auto& [owner, fields] : snapshot.string_components_by_owner) {
            const auto parent = snapshot.data.find(owner);
            if (parent == snapshot.data.end() || fields.empty() || !valid_string_components(parent->second, fields)) {
                throw std::runtime_error("Analyzer checkpoint contains invalid or orphaned string components.");
            }
            component_count += fields.size();
            component_memory += string_component_charge(fields);
            if (component_count > maximum_string_components || component_memory > maximum_string_component_memory) {
                throw std::runtime_error("Analyzer checkpoint exceeds the string-component metadata budget.");
            }
        }
        analysis_run_generation_ = snapshot.analysis_run_generation;
        flow_visit_generation_ = snapshot.flow_visit_generation;
        function_body_visit_generation_ = snapshot.function_body_visit_generation;
        rebuilt_body_overlap_owner_edit_count_ = snapshot.rebuilt_body_overlap_owner_edit_count;
        if (snapshot.indirect_branch_addresses.size() > maximum_indirect_branch_index_entries) {
            throw std::runtime_error("Analyzer checkpoint exceeds the indirect-branch index budget.");
        }
        // Validate only sparse keys; rebuilding by walking all code during checkpoint restore would be unbounded work.
        for (const Address branch : snapshot.indirect_branch_addresses) {
            const auto instruction = snapshot.instructions.find(branch);
            if (instruction == snapshot.instructions.end() ||
                instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::indirect_branch) {
                throw std::runtime_error("Analyzer checkpoint contains a stale indirect-branch index entry.");
            }
        }
        instructions_ = std::move(snapshot.instructions);
        indirect_branch_addresses_ = std::move(snapshot.indirect_branch_addresses);
        indirect_branch_index_complete_ = snapshot.indirect_branch_index_complete;
        instruction_code_units_non_overlapping_ = snapshot.instruction_code_units_non_overlapping;
        instruction_ranges_by_page_ = std::move(snapshot.instruction_ranges_by_page);
        instruction_overlap_index_built_ = snapshot.instruction_overlap_index_built;
        instruction_overlap_indexed_interval_count_ = snapshot.instruction_overlap_indexed_interval_count;
        instruction_overlap_query_count_ = snapshot.instruction_overlap_query_count;
        instruction_overlap_index_build_microseconds_ = snapshot.instruction_overlap_index_build_microseconds;
        instruction_byte_count_ = snapshot.instruction_byte_count;
        references_ = std::move(snapshot.references);
        reference_target_indices_ = std::move(snapshot.reference_target_indices);
        reference_target_index_built_ = snapshot.reference_target_index_built;
        pending_reference_indices_by_source_ = std::move(snapshot.pending_reference_indices_by_source);
        data_ = std::move(snapshot.data);
        string_components_by_owner_ = std::move(snapshot.string_components_by_owner);
        string_component_count_ = component_count;
        string_component_memory_charge_ = component_memory;
        functions_ = std::move(snapshot.functions);
        function_body_extension_owners_by_target_ =
            std::move(snapshot.function_body_extension_owners_by_target);
        function_body_extension_targets_by_entry_ =
            std::move(snapshot.function_body_extension_targets_by_entry);
        pending_function_body_repair_targets_by_entry_ =
            std::move(snapshot.pending_function_body_repair_targets_by_entry);
        bookmarks_ = std::move(snapshot.bookmarks);
        constant_facts_ = std::move(snapshot.constant_facts);
        external_symbols_ = std::move(snapshot.external_symbols);
        strings_ = std::move(snapshot.strings);
        symbols_ = std::move(snapshot.symbols);
        data_archives_ = std::move(snapshot.data_archives);
        address_tables_ = std::move(snapshot.address_tables);
        embedded_media_ = std::move(snapshot.embedded_media);
        pdb_symbols_ = std::move(snapshot.pdb_symbols);
        pdb_types_ = std::move(snapshot.pdb_types);
        external_entries_ = std::move(snapshot.external_entries);
        potential_function_starts_ = std::move(snapshot.potential_function_starts);
        potential_function_properties_ = std::move(snapshot.potential_function_properties);
        function_candidate_proposals_ = std::move(snapshot.function_candidate_proposals);
        function_candidate_proposal_indices_by_entry_ =
            std::move(snapshot.function_candidate_proposal_indices_by_entry);
        retain_function_candidate_proposals_ = snapshot.retain_function_candidate_proposals;
        function_candidate_proposal_count_ = snapshot.function_candidate_proposal_count;
        transient_candidate_proposal_fingerprints_ =
            std::move(snapshot.transient_candidate_proposal_fingerprints);
        transient_candidate_entries_by_producer_ =
            std::move(snapshot.transient_candidate_entries_by_producer);
        mutation_counts_ = std::move(snapshot.mutation_counts);
        artifact_statistics_ = snapshot.artifact_statistics;
        next_event_sequence_ = snapshot.next_event_sequence;
        total_disassembled_ = snapshot.total_disassembled;

        // Pointer-free records are serialized; their lookup structures are cheap to rebuild and contain private tuple
        // keys that are intentionally kept out of the portable cache schema.
        if (rebuild_relation_indexes) {
            reference_identity_index_.clear();
            reference_source_index_.clear();
            pending_reference_indices_by_source_.clear();
            reference_target_indices_.clear();
            if (reference_target_index_built_) {
                reference_target_indices_.reserve(references_.size());
            }
            for (auto& [address, instruction] : instructions_) {
                static_cast<void>(address);
                instruction.reference_indices.clear();
            }
            for (std::size_t reference_index = 0; reference_index < references_.size(); ++reference_index) {
                const Reference& reference = references_[reference_index];
                reference_identity_index_.try_emplace(
                    ReferenceIdentity{reference.source, reference.target, reference.kind,
                                      reference.operand_index, reference.stack_offset},
                    reference_index);
                if (!reference.analysis_source) {
                    reference_source_index_.try_emplace(
                        ReferenceSourceKey{reference.source, reference.target, reference.operand_index}, reference_index);
                }
                if (reference_target_index_built_) {
                    reference_target_indices_[reference.target].push_back(reference_index);
                }
                if (auto instruction = instructions_.find(reference.source); instruction != instructions_.end()) {
                    instruction->second.reference_indices.push_back(reference_index);
                } else {
                    pending_reference_indices_by_source_[reference.source].push_back(reference_index);
                }
            }
            constant_fact_identity_index_.clear();
            const auto combine_hash = [](std::size_t seed, std::size_t value) noexcept {
                return seed ^ (value + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL) + (seed << 6U) + (seed >> 2U));
            };
            for (std::size_t fact_index = 0; fact_index < constant_facts_.size(); ++fact_index) {
                const ConstantFact& fact = constant_facts_[fact_index];
                std::size_t identity_hash = std::hash<Address>{}(fact.instruction);
                identity_hash = combine_hash(identity_hash, std::hash<std::string_view>{}(fact.location.space.name()));
                identity_hash = combine_hash(identity_hash, std::hash<std::uint64_t>{}(fact.location.offset));
                identity_hash = combine_hash(identity_hash, std::hash<std::uint32_t>{}(fact.location.size));
                identity_hash = combine_hash(identity_hash, std::hash<std::uint64_t>{}(fact.value));
                identity_hash = combine_hash(identity_hash, std::hash<bool>{}(fact.path_stable));
                identity_hash = combine_hash(identity_hash, std::hash<Address>{}(fact.function_entry));
                constant_fact_identity_index_.emplace(identity_hash, fact_index);
            }
        }

        // Function map nodes are stable, but their addresses change whenever a snapshot is decoded from disk.
        function_entry_index_.clear();
        function_body_page_owners_.clear();
        function_body_page_overlap_cache_.clear();
        shared_return_instruction_iterator_cache_.clear();
        function_creation_stack_.clear();
        for (auto& [entry, function] : functions_) {
            function_entry_index_.emplace(entry, &function);
            add_function_body_index(entry, function_body_index_pages(function));
        }
        for (auto& [address, record] : instructions_) {
            static_cast<void>(address);
            // Shared Return iterators point into the previous map allocation and must be reacquired lazily.
            record.shared_return_instruction_iterator_cached = false;
        }
        pending_events_.clear();
        pending_event_index_.clear();
        last_pending_event_key_.reset();
        pending_disassembly_commands_.clear();
        pending_function_creations_.clear();
        pending_event_priority_floor_ = 0;
        active_analyzer_name_.clear();
        active_analyzer_priority_ = 0;
    }

    /// Seeds synchronous diagnostics from a restored final-state checkpoint without rescheduling analyzer work.
    /// @return No value; the existing observer checks each final function and each string-backed data unit.
    /// @sideeffects Updates oracle and trace observers while leaving event sequence and manager queues unchanged.
    void notify_cache_checkpoint_observers() const {
        if (!event_observer_) {
            return;
        }
        for (const auto& [entry, function] : functions_) {
            static_cast<void>(function);
            event_observer_(*this, AnalysisMutation{EventKind::function_added, entry, 0U, false});
        }
        for_each_defined_string([&](const DataObject& data) {
            event_observer_(*this, AnalysisMutation{EventKind::data_added, data.address, 0U, false});
        });
    }

    friend class AutoAnalysisManager;

public:
    /// Scopes historical event-priority metadata without restricting the current scheduler's subscribed callbacks.
    /// The referenced context must outlive the guard; destruction restores the enclosing annotation.
    class ScopedEventPriorityFloor final {
    public:
        /// Temporarily annotates events for existing trace/cache consumers; dispatch always permits priority reentry.
        /// @param context Mutable context whose future events receive the annotation; it must outlive this guard.
        /// @param minimum_analyzer_priority Historical numeric annotation, not a callback eligibility threshold.
        explicit ScopedEventPriorityFloor(AnalysisContext& context, std::int32_t minimum_analyzer_priority) noexcept
            : context_(context), previous_priority_floor_(context.pending_event_priority_floor_) {
            context_.pending_event_priority_floor_ = minimum_analyzer_priority;
        }

        /// Prevents copying a restoration guard because two destructors must not restore one scope independently.
        /// @param other Guard whose scope ownership cannot be duplicated.
        ScopedEventPriorityFloor(const ScopedEventPriorityFloor& other) = delete;
        /// Prevents reassignment of restoration ownership while an annotation scope is active.
        /// @param other Guard whose context ownership cannot be reassigned.
        /// @return No value; assignment is forbidden.
        ScopedEventPriorityFloor& operator=(const ScopedEventPriorityFloor& other) = delete;

        /// Restores the enclosing event annotation; no scheduler eligibility state is changed.
        ~ScopedEventPriorityFloor() { context_.pending_event_priority_floor_ = previous_priority_floor_; }

    private:
        /// Context whose historical event annotation is temporarily owned by this guard.
        AnalysisContext& context_;
        /// Saved enclosing annotation restored when this scope exits.
        std::int32_t previous_priority_floor_{};
    };

    /// Queues one compound disassembly request for manager execution at a later priority boundary.
    /// @param targets Instruction addresses that should seed the deferred flow disassembly; an empty range is ignored.
    /// @param priority Manager priority that must be reached before the requested decode may mutate the Listing.
    /// @return No direct value; AutoAnalysisManager drains this request after the current analyzer callback returns.
    /// @sideeffects Adds an owning copy of the requested targets to a transient scheduler queue.
    void schedule_disassembly(std::span<const Address> targets, std::int32_t priority) {
        if (targets.empty()) {
            return;
        }
        if (active_analyzer_name_.empty()) {
            // Direct analyzer unit calls have no manager queue to honor the requested phase boundary, so preserve
            // their historical observable contract by decoding the accepted targets before returning to the caller.
            for (const Address target : targets) {
                static_cast<void>(disassemble_flow_at_priority(target, priority));
            }
            return;
        }
        pending_disassembly_commands_.push_back(
            AnalysisDeferredDisassembly{priority, std::vector<Address>{targets.begin(), targets.end()}});
    }

    /// Schedules Ghidra's ordinary disassembly command immediately ahead of the active analyzer task.
    /// @param targets Instruction addresses collected during the current analyzer callback.
    /// @return No direct value; the manager drains the compound request after the callback returns.
    /// @sideeffects Queues one ordered disassembly command, or executes it inline for direct analyzer calls.
    /// @remarks Ghidra's AutoAnalysisManager uses `active task priority - 2`; without an active task it uses the
    /// standard DISASSEMBLY priority 300. Function Start Search uses this overload to finish its pattern-action
    /// batch before any candidate bytes are committed to the Listing.
    void schedule_disassembly_for_active_analyzer(std::span<const Address> targets) {
        constexpr std::int32_t ghidra_disassembly_priority = 300;
        const std::int32_t priority = active_analyzer_name_.empty() ? ghidra_disassembly_priority
                                                                    : active_analyzer_priority_ - 2;
        schedule_disassembly(targets, priority);
    }

    /// Repairs an existing one-byte placeholder when an analyzer's queued CreateFunctionCmd accepts its entry.
    /// @param entry Existing function entry selected for repair.
    /// @return True only when the Listing has a one-byte body and decoded instructions can rebuild that body.
    /// @sideeffects May decode flow and update the existing function body before the next analyzer callback.
    [[nodiscard]] bool repair_function_placeholder(Address entry) {
        const Function* existing = function_at(entry);
        if (existing == nullptr || existing->body_ranges.size() != 1U ||
            existing->body_ranges.front().start != existing->body_ranges.front().end) {
            return false;
        }
        const auto target_instruction = instructions_.find(entry);
        if (target_instruction == instructions_.end() ||
            (target_instruction->second.instruction.length <= 1U &&
             target_instruction->second.instruction.flow.terminal)) {
            return false;
        }
        static_cast<void>(disassemble_flow(entry));
        return rebuild_function_body(entry);
    }

    /// Schedules one CreateFunctionCmd-equivalent command for an ordered set of entries.
    /// @param entries Function entries the analyzer has accepted for deferred creation.
    /// @param producer Analyzer name retained for candidate provenance and diagnostics; empty uses the active name.
    /// @param repair_placeholders True when one-byte existing entries should be repaired by this command.
    /// @return No direct value; the manager executes the complete entry set at the active task's priority minus one.
    /// @sideeffects Copies one bounded command batch into the transient scheduler queue; direct analyzer unit calls run it inline.
    void schedule_function_creations(std::span<const Address> entries, std::string producer = {},
                                     bool repair_placeholders = false) {
        if (entries.empty()) {
            return;
        }
        if (active_analyzer_name_.empty()) {
            // Direct analyzer unit calls have no manager queue to honor the requested phase boundary.
            for (const Address entry : entries) {
                if (repair_placeholders && repair_function_placeholder(entry)) {
                    continue;
                }
                static_cast<void>(create_function(entry, {}, producer));
            }
            return;
        }
        if (producer.empty()) {
            producer = active_analyzer_name_;
        }
        pending_function_creations_.push_back(AnalysisDeferredFunctionCreation{
            active_analyzer_priority_ - 1, std::vector<Address>{entries.begin(), entries.end()}, std::move(producer),
            repair_placeholders});
    }

    /// Schedules a single-entry function command while preserving the existing analyzer API.
    /// @param entry Function entry that the analyzer wants the manager to create.
    /// @return No direct value; a manager callback executes the command at the active task's priority minus one.
    /// @sideeffects Adds a single-entry command to the transient scheduler queue.
    void schedule_function_creation(Address entry) {
        schedule_function_creations(std::span<const Address>{&entry, 1U});
    }

    /// Requeues function analyzers for an existing function whose pattern action added a label.
    /// @param entry Existing function entry whose newly assigned label changes analyzer-visible function state.
    /// @sideeffects Queues the Ghidra `functionDefined(entry)` callback notification without changing the function body.
    void notify_function_defined(Address entry) {
        emit(EventKind::function_added, entry, false, std::nullopt, false, nullptr, std::nullopt, std::nullopt, true);
    }

    /// Requeues code analyzers for reference sources after no-return flow repair clears their destinations.
    /// @param source Address of a non-flow reference source inside Ghidra's repaired data-reference set.
    /// @sideeffects Queues the Ghidra `codeDefined(source)` scheduler notification without creating Listing code.
    void notify_code_defined(Address source) {
        emit(EventKind::code_added, source, false, std::nullopt, false, nullptr, std::nullopt, std::nullopt, true);
    }

    /// Starts a new discovered-no-return callback's clear/reanalysis notification scope.
    /// @sideeffects Clears only the bounded source-address set retained for duplicate suppression in this callback.
    void begin_no_return_flow_reanalysis() {
        no_return_flow_reanalysis_sources_.clear();
    }

    /// Publishes a cleared-flow DATA source once across pre-clear and post-clear repair passes in one NRD callback.
    /// @param source Reference source that should receive a Ghidra-equivalent `codeDefined` reanalysis notification.
    /// @sideeffects Emits a scheduler-only `code_added` event on first insertion; later duplicate requests are ignored.
    void notify_no_return_flow_reanalysis_source(Address source) {
        if (no_return_flow_reanalysis_sources_.insert(source).second) {
            notify_code_defined(source);
        }
    }

    /// Decodes one flow seed while retaining historical priority metadata for trace/cache consumers.
    /// @param seed Address at which flow disassembly begins.
    /// @param minimum_analyzer_priority Legacy annotation value; it does not suppress subscribed callbacks.
    /// @param cancellation Optional cooperative cancellation signal checked by the flow walk.
    /// @param progress_handler Optional bounded observer for long flow walks.
    /// @param instruction_handler Optional observer for each instruction committed by this seed.
    /// @return Number of instructions newly decoded by the flow walk.
    /// @sideeffects Commits Listing facts and emits scheduler events carrying the requested legacy annotation.
    /// @remarks All subscribed analyzers now receive newly decoded code unconditionally. The enclosing annotation
    /// is restored even when decoding throws, preserving trace/cache metadata without changing dispatch eligibility.
    [[nodiscard]] std::size_t disassemble_flow_at_priority(
        Address seed, std::int32_t minimum_analyzer_priority, CancellationToken* cancellation = nullptr,
        const DisassemblyFlowProgressHandler& progress_handler = {},
        const DisassemblyFlowInstructionHandler& instruction_handler = {}) {
        const std::int32_t previous_priority_floor = pending_event_priority_floor_;
        pending_event_priority_floor_ = minimum_analyzer_priority;
        try {
            const std::size_t decoded = disassemble_flow(seed, cancellation, progress_handler, instruction_handler);
            pending_event_priority_floor_ = previous_priority_floor;
            return decoded;
        } catch (...) {
            pending_event_priority_floor_ = previous_priority_floor;
            throw;
        }
    }

    /// Returns the sequence number assigned to the most recently committed context mutation.
    /// @return A monotonically increasing mutation revision, or zero before the first emitted mutation.
    /// @remarks Whole-context analyzers use this to recognize scheduler callbacks caused only by events they already
    /// consumed; it does not expose or reorder the manager's pending event batches.
    [[nodiscard]] std::uint64_t latest_mutation_sequence() const noexcept {
        return next_event_sequence_ - 1U;
    }

    /// Returns the number of existing bodies carved during exact function-body rebuilds.
    /// @return Monotonic count used by analyzer spans to expose the Ghidra overlap-repair path.
    [[nodiscard]] std::uint64_t rebuilt_body_overlap_owner_edit_count() const noexcept {
        return rebuilt_body_overlap_owner_edit_count_;
    }

    /// Creates a context from an already validated PE image and compiled SLA, including loader-owned Listing facts.
    /// Throws `std::runtime_error` when the decoder cannot load the SLA.
    /// @param image Validated executable contents and PE metadata transferred into shared ownership.
    /// @param sla_path Compiled decoder specification path; its content digest and PE machine form proposal provenance.
    /// @post PE headers/export CStrings, AMD64 `.pdata` structures and IBO32 DATA references precede callbacks.
    AnalysisContext(pe::LoadedPeImage image, std::filesystem::path sla_path)
        : AnalysisContext(std::make_shared<pe::LoadedPeImage>(std::move(image)), std::move(sla_path)) {}

    /// Creates a context that shares a session-cached metadata image without copying parser-owned tables.
    /// The caller may rebind its ProjectMemoryProvider before construction and must release that callback afterwards.
    /// @param image Validated image metadata shared with the owning project session.
    /// @param sla_path Compiled decoder specification path used to construct the read-only decoder.
    AnalysisContext(std::shared_ptr<pe::LoadedPeImage> image, std::filesystem::path sla_path)
        : image_(image ? std::move(image)
                       : throw std::invalid_argument("AnalysisContext requires a validated PE image")),
          decoder_specification_path_(sleigh_runtime::resolve_sla_path(sla_path)),
          decoder_(decoder_specification_path_),
          decoder_identity_(decoder_identity_for(decoder_, image_->coff_header().machine)), processor_context_({}) {
        // PE language defaults are part of processor context, not instruction bytes. The x86 pspec explicitly sets
        // addrsize/opsize for both modes; omitting its 32-bit defaults decodes PUSH imm32 as a 16-bit instruction and
        // corrupts every subsequent boundary until control flow happens to resynchronize.
        if (image_->coff_header().machine == pe::Machine::amd64) {
            processor_context_.values = {{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}};
        } else if (image_->coff_header().machine == pe::Machine::i386) {
            // x86.pspec context_data sets addrsize=1 and opsize=1; explicit zero mode flags match its 32-bit default.
            processor_context_.values = {{"addrsize", 1}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 0}};
        }
        for (const auto& descriptor : image_->imports()) {
            for (const auto& symbol : descriptor.symbols) {
                const std::string name =
                    symbol.name.empty() && symbol.ordinal ? "Ordinal_" + std::to_string(*symbol.ordinal) : symbol.name;
                ExternalSymbol imported{descriptor.dll_name, name, symbol.iat_slot_va, symbol.ordinal, false};
                imported.external_space_address = external_space_address_for_import(descriptor.dll_name, name);
                const std::size_t external_symbol_index = external_symbols_.size();
                external_symbols_.push_back(std::move(imported));
                external_iat_addresses_.insert(symbol.iat_slot_va);
                external_symbol_indices_by_iat_.try_emplace(symbol.iat_slot_va, external_symbol_index);
                emit(EventKind::external_added, symbol.iat_slot_va);
            }
        }
        for (const auto& descriptor : image_->delay_imports()) {
            for (const auto& symbol : descriptor.symbols) {
                const std::string name =
                    symbol.name.empty() && symbol.ordinal ? "Ordinal_" + std::to_string(*symbol.ordinal) : symbol.name;
                ExternalSymbol imported{descriptor.dll_name, name, symbol.iat_slot_va, symbol.ordinal, true};
                imported.external_space_address = external_space_address_for_import(descriptor.dll_name, name);
                const std::size_t external_symbol_index = external_symbols_.size();
                external_symbols_.push_back(std::move(imported));
                external_iat_addresses_.insert(symbol.iat_slot_va);
                external_symbol_indices_by_iat_.try_emplace(symbol.iat_slot_va, external_symbol_index);
                emit(EventKind::external_added, symbol.iat_slot_va);
            }
        }
        // PE exports are the native equivalent of Ghidra's external-entry
        // symbols: they are callable entry points outside the current local
        // call graph and are eligible for ExternalEntryFunctionAnalyzer.
        const auto& exported_symbols = image_->exported_symbols();
        exported_function_name_indices_.reserve(exported_symbols.size());
        for (std::size_t index = 0U; index < exported_symbols.size(); ++index) {
            const auto& symbol = exported_symbols[index];
            external_entries_.insert(symbol.address_va);
            if (!symbol.forwarded && (symbol.name.has_value() || symbol.ordinal != 0U)) {
                // CreateFunctionCmd adopts the primary imported PE export label at an otherwise unnamed entry.
                // Store positions into the already-owned export vector rather than duplicating all export strings.
                exported_function_name_indices_.try_emplace(symbol.address_va, index);
            }
        }
        import_pe_header_listing();
        import_pe_export_string_listing();
        import_amd64_runtime_function_listing();
        import_control_flow_guard_listing();
    }

    /// Prevents copying the owning provider-backed analysis state.
    AnalysisContext(const AnalysisContext&) = delete;

    /// Transfers ownership of the provider-backed analysis state.
    AnalysisContext(AnalysisContext&&) noexcept = default;

    /// Prevents copying assignment of the owning analysis state.
    AnalysisContext& operator=(const AnalysisContext&) = delete;

    /// Transfers provider and listing ownership by move assignment.
    AnalysisContext& operator=(AnalysisContext&&) noexcept = default;

    /// Returns immutable PE metadata and mapped memory.
    [[nodiscard]] const pe::LoadedPeImage& image() const noexcept {
        return *image_;
    }

    /// Installs bounded project-query readers for persisted facts consulted by repeated analyzer runs.
    /// @param source Listing, function, and reference callbacks captured from one analysis snapshot.
    /// @sideeffects Retains callback handles and bounded region metadata; it does not hydrate project entity rows.
    void set_project_model_read_source(std::shared_ptr<const ProjectModelReadSource> source) noexcept {
        project_model_read_source_ = std::move(source);
    }

    /// Returns the optional pinned project-query readers used by repeated analysis.
    [[nodiscard]] const std::shared_ptr<const ProjectModelReadSource>& project_model_read_source() const noexcept {
        return project_model_read_source_;
    }

    /// Returns the revision-pinned canonical project query available to compatibility analyzers.
    /// @return The read-only project view, or null when the context is used outside a project-backed run.
    /// @remarks Use its bounded pages and batch lookups instead of calling whole-project convenience collections.
    [[nodiscard]] const recode::core::contracts::IProjectQuery* project_query() const noexcept {
        return project_model_read_source_ ? project_model_read_source_->query.get() : nullptr;
    }

    /// Reports whether this context can stream the pinned Listing with its indexed outgoing-reference pages.
    [[nodiscard]] bool has_project_instruction_reference_batches() const noexcept {
        return project_query() != nullptr ||
               (project_model_read_source_ && project_model_read_source_->visit_instruction_reference_batches);
    }

    /// Reports whether complete Listing rows and pinned outgoing-reference pages are available together.
    [[nodiscard]] bool has_project_listing_instruction_reference_batches() const noexcept {
        return project_query() != nullptr ||
               (project_model_read_source_ && project_model_read_source_->visit_listing_record_batches &&
                project_model_read_source_->references_from_pages);
    }

    /// Streams the sorted union of full persisted Listing instructions and instructions decoded by this run.
    /// @param visitor Receives at most 512 short-lived views per callback; persisted pointers expire when it returns.
    /// @return Query, boundary-validation, or visitor failure; succeeds after the complete active Listing is visited.
    /// @remarks O(P + L) row visits for persisted Listing rows P and local rows L. It retains one bounded view batch;
    /// it does not copy instruction bytes, operands, p-code, or the project-wide Listing into RAM.
    [[nodiscard]] std::expected<void, std::string> visit_project_listing_instruction_view_batches(
        const ProjectListingInstructionViewBatchVisitor& visitor) const {
        if (!visitor)
            return std::unexpected(std::string{"Merged full Listing scan requires a batch visitor"});

        constexpr std::size_t page_limit =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        const recode::core::AddressSpaceId ram_space{"ram"};
        std::vector<ProjectListingInstructionView> batch;
        batch.reserve(page_limit);
        std::optional<Address> last_emitted;
        auto local = instructions_.begin();

        const auto flush = [&]() -> std::expected<void, std::string> {
            if (batch.empty())
                return {};
            const auto delivered = visitor(batch);
            if (!delivered)
                return std::unexpected(delivered.error());
            batch.clear();
            return {};
        };
        const auto append = [&](ProjectListingInstructionView view) -> std::expected<void, std::string> {
            if ((view.persisted == nullptr) == (view.local == nullptr))
                return std::unexpected(std::string{"Merged Listing view must identify exactly one instruction source"});
            const auto length = view.length();
            if (length == 0U || static_cast<Address>(length - 1U) >
                                    std::numeric_limits<Address>::max() - view.address)
                return std::unexpected(std::string{"Merged full Listing contains an invalid instruction boundary"});
            if (last_emitted && view.address <= *last_emitted)
                return std::unexpected(std::string{"Merged full Listing sources are not uniquely address ordered"});
            last_emitted = view.address;
            batch.push_back(view);
            if (batch.size() == page_limit)
                return flush();
            return {};
        };
        const auto append_local = [&]() -> std::expected<void, std::string> {
            if (local == instructions_.end())
                return {};
            const Address address = local->first;
            const InstructionRecord* record = std::addressof(local->second);
            ++local;
            return append(ProjectListingInstructionView{address, nullptr, record});
        };
        const auto merge_persisted = [&](std::span<const recode::core::contracts::ListingQueryRecord> rows)
            -> std::expected<void, std::string> {
            if (rows.size() > page_limit)
                return std::unexpected(std::string{"Pinned Listing exceeded its 512-row full-record bound"});
            for (const auto& row : rows) {
                const auto& address = row.instruction.key.address;
                if (address.space != ram_space)
                    continue;
                while (local != instructions_.end() && local->first < address.offset) {
                    if (const auto appended = append_local(); !appended)
                        return appended;
                }
                if (local != instructions_.end() && local->first == address.offset) {
                    // The same-run decoder is the candidate model and supersedes the pinned row at this start.
                    if (const auto appended = append_local(); !appended)
                        return appended;
                    continue;
                }
                if (const auto appended = append(ProjectListingInstructionView{
                        address.offset, std::addressof(row.instruction), nullptr});
                    !appended)
                    return appended;
            }
            return {};
        };

        const auto* query = project_query();
        if (query != nullptr) {
            const auto scanned = query->for_each_listing_instruction_batch(
                [&](std::span<const recode::core::contracts::ListingQueryRecord> rows)
                    -> recode::core::Result<void> {
                    const auto merged = merge_persisted(rows);
                    if (!merged)
                        return std::unexpected(recode::core::Error::make(
                            recode::core::DiagnosticCode::unknown, merged.error()));
                    return {};
                });
            if (!scanned)
                return std::unexpected(scanned.error().message);
        } else if (project_model_read_source_) {
            if (!project_model_read_source_->visit_listing_record_batches)
                return std::unexpected(std::string{"Project-backed context has no full Listing record reader"});
            const auto scanned = project_model_read_source_->visit_listing_record_batches(merge_persisted);
            if (!scanned)
                return std::unexpected(scanned.error());
        }

        while (local != instructions_.end()) {
            if (const auto appended = append_local(); !appended)
                return appended;
        }
        return flush();
    }

    /// Streams complete persisted instruction views with set-oriented outgoing-reference pages.
    /// @param visitor Receives one at-most-512 instruction batch, one bounded reference page, its offset, and whether
    /// another page follows for the same instruction batch.
    /// @return Query, page-validation, or visitor failure.
    /// @remarks The callback may run repeatedly for one instruction batch when a source has more than 16 outgoing
    /// references. The maximum reference payload is 8,192 rows per call. Current-run references stay in each local
    /// `InstructionRecord::reference_indices`; the joined page contains only references from the pinned snapshot.
    [[nodiscard]] std::expected<void, std::string> visit_project_listing_instruction_reference_batches(
        const ProjectListingInstructionReferenceBatchVisitor& visitor) const {
        if (!visitor)
            return std::unexpected(std::string{"Full Listing/reference scan requires a batch visitor"});
        const auto* query = project_query();
        const auto& source = project_model_read_source_;
        if (query == nullptr && (!source || !source->references_from_pages))
            return std::unexpected(std::string{"Project-backed context has no set-oriented reference page reader"});

        constexpr std::size_t reference_page_size{16U};
        return visit_project_listing_instruction_view_batches(
            [&](std::span<const ProjectListingInstructionView> instructions) -> std::expected<void, std::string> {
                if (instructions.size() > recode::core::contracts::maximum_project_model_enumeration_page_size)
                    return std::unexpected(std::string{"Project Listing exceeded its 512-instruction full-record bound"});
                std::vector<recode::core::Address> sources;
                sources.reserve(instructions.size());
                for (const auto& instruction : instructions)
                    sources.emplace_back(recode::core::AddressSpaceId{"ram"}, instruction.address);

                std::vector<std::size_t> stable_totals(instructions.size(), std::numeric_limits<std::size_t>::max());
                std::size_t offset{};
                for (;;) {
                    std::expected<std::vector<recode::core::ReferencePage>, std::string> pages;
                    if (query != nullptr) {
                        auto queried = query->references_from_pages(sources, offset, reference_page_size);
                        if (!queried)
                            return std::unexpected(queried.error().message);
                        pages = std::move(*queried);
                    } else {
                        pages = source->references_from_pages(sources, offset, reference_page_size);
                    }
                    if (!pages)
                        return std::unexpected(pages.error());
                    if (pages->size() != instructions.size())
                        return std::unexpected(std::string{"Project query returned misaligned outgoing-reference pages"});

                    std::vector<ProjectInstructionReference> joined;
                    joined.reserve(instructions.size() * reference_page_size);
                    bool has_more{};
                    for (std::size_t index{}; index < pages->size(); ++index) {
                        const auto& page = (*pages)[index];
                        if (page.offset != offset || page.references.size() > reference_page_size)
                            return std::unexpected(std::string{"Project query returned an invalid outgoing-reference page"});
                        if (stable_totals[index] == std::numeric_limits<std::size_t>::max())
                            stable_totals[index] = page.total_count;
                        else if ((page.total_count_is_exact && page.total_count != stable_totals[index]) ||
                                 page.total_count < stable_totals[index])
                            return std::unexpected(std::string{
                                "Project query changed an outgoing-reference total within a pinned snapshot"});
                        if (!page.total_count_is_exact && page.references.size() < reference_page_size)
                            return std::unexpected(std::string{"Project query returned an incomplete outgoing-reference page"});
                        for (const auto& reference : page.references) {
                            if (reference.source != sources[index])
                                return std::unexpected(std::string{
                                    "Project query returned an outgoing reference for the wrong instruction"});
                            joined.push_back(ProjectInstructionReference{index, reference});
                        }
                        if (page.offset > std::numeric_limits<std::size_t>::max() - page.references.size())
                            return std::unexpected(std::string{"Project reference page offset overflowed"});
                        has_more = has_more || page.total_count > offset + page.references.size() ||
                                   !page.total_count_is_exact;
                    }
                    if (const auto visited = visitor(instructions, joined, offset, has_more); !visited)
                        return std::unexpected(visited.error());
                    if (!has_more)
                        return {};
                    if (offset > std::numeric_limits<std::size_t>::max() - reference_page_size)
                        return std::unexpected(std::string{"Project reference page offset overflowed"});
                    offset += reference_page_size;
                }
            });
    }

    /// Visits persisted function snapshots from the pinned project view without copying them into `functions_`.
    /// @param visitor Receives a short-lived address-ordered page of at most 512 snapshots.
    /// @return Query, page-validation, or visitor failure; succeeds after the pinned function index is exhausted.
    /// @remarks Memory use is bounded by one query page plus caller-owned state; the mutable local function overlay
    /// remains available through `functions()` and is deliberately not mixed into these persisted snapshots.
    [[nodiscard]] std::expected<void, std::string> visit_project_function_snapshot_batches(
        const ProjectFunctionSnapshotBatchVisitor& visitor) const {
        if (!visitor)
            return std::unexpected(std::string{"Project function scan requires a batch visitor"});
        constexpr std::size_t page_limit =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        const auto* query = project_query();
        const auto& source = project_model_read_source_;
        if (query == nullptr && (!source || !source->function_page))
            return std::unexpected(std::string{"Analysis context has no pinned function page reader"});

        std::optional<recode::core::contracts::ProjectModelFunctionCursor> cursor;
        for (;;) {
            const recode::core::contracts::ProjectModelFunctionCursorPageRequest request{cursor, page_limit};
            std::expected<recode::core::contracts::ProjectModelFunctionCursorPage, std::string> page;
            if (query != nullptr) {
                auto queried = query->project_model_function_cursor_page(request);
                if (!queried)
                    return std::unexpected(queried.error().message);
                page = std::move(*queried);
            } else {
                page = source->function_page(request.cursor, request.limit);
            }
            if (!page)
                return std::unexpected(page.error());
            if (const auto valid = recode::core::contracts::validate_project_model_function_cursor_page(*page, request);
                !valid)
                return std::unexpected(valid.error().message);
            if (const auto visited = visitor(page->functions); !visited)
                return std::unexpected(visited.error());
            if (!page->has_more)
                return {};
            cursor = page->next_cursor;
        }
    }

    /// Streams selected persisted data objects from one address range without filling the local `data()` map.
    /// @param range Inclusive range in one address space; callers should keep each query scope as narrow as practical.
    /// @param visitor Receives a short-lived address-ordered page of at most 512 roots.
    /// @param page_limit Requested page size, restricted to the shared project-model bound.
    /// @return Query, cursor/page validation, or visitor failure.
    /// @remarks The reader uses the indexed selected-data start cursor and retains only one page at a time.
    [[nodiscard]] std::expected<void, std::string> visit_project_data_object_range_batches(
        recode::core::AddressRange range, const ProjectDataObjectBatchVisitor& visitor,
        std::size_t page_limit = recode::core::contracts::maximum_project_model_enumeration_page_size) const {
        if (!visitor)
            return std::unexpected(std::string{"Project data-object scan requires a batch visitor"});
        if (range.start.space.empty() || range.start.space != range.end.space ||
            range.start.offset > range.end.offset || page_limit == 0U ||
            page_limit > recode::core::contracts::maximum_project_model_enumeration_page_size)
            return std::unexpected(std::string{"Project data-object scan has an invalid range or page limit"});

        const auto* query = project_query();
        const auto& source = project_model_read_source_;
        if (query == nullptr && (!source || !source->data_object_range_page))
            return std::unexpected(std::string{"Analysis context has no pinned data-object range reader"});

        std::optional<recode::core::Address> cursor;
        std::optional<recode::core::Address> previous_start;
        for (;;) {
            std::expected<recode::core::contracts::ProjectModelDataObjectRangePage, std::string> page;
            if (query != nullptr) {
                auto queried = query->data_objects_in_range_page(range, cursor, page_limit);
                if (!queried)
                    return std::unexpected(queried.error().message);
                page = std::move(*queried);
            } else {
                page = source->data_object_range_page(range, cursor, page_limit);
            }
            if (!page)
                return std::unexpected(page.error());
            if (page->objects.size() > page_limit)
                return std::unexpected(std::string{"Project data-object page exceeds its requested limit"});
            for (const auto& object : page->objects) {
                if (!range.contains(object.range.start) || object.range.start.space != object.range.end.space ||
                    object.range.start.offset > object.range.end.offset ||
                    (previous_start && object.range.start <= *previous_start))
                    return std::unexpected(std::string{"Project data-object page is unordered or outside its range"});
                previous_start = object.range.start;
            }
            if (page->objects.empty()) {
                if (page->has_more || page->next_cursor)
                    return std::unexpected(std::string{"Empty project data-object page has an invalid cursor"});
                return {};
            }
            const auto& last_start = page->objects.back().range.start;
            if (!page->next_cursor || *page->next_cursor != last_start ||
                (cursor && page->next_cursor->offset <= cursor->offset))
                return std::unexpected(std::string{"Project data-object page returned an invalid continuation cursor"});
            if (const auto visited = visitor(page->objects); !visited)
                return std::unexpected(visited.error());
            if (!page->has_more)
                return {};
            cursor = page->next_cursor;
        }
    }

    /// Streams persisted references whose sources fall inside the pinned project's memory regions.
    /// @param visitor Receives one short-lived page of at most 512 references; callbacks must not retain the span.
    /// @return Query, bounded-region-catalog, cursor, or visitor failure.
    /// @remarks Memory-region ranges are sorted and merged before scanning, so overlapping descriptors do not
    /// duplicate references. The catalog uses the shared 65,535-row / 32 MiB bound; reference pages are O(512).
    /// Register-only or other non-memory source spaces are outside this memory-source scan.
    [[nodiscard]] std::expected<void, std::string> visit_project_memory_reference_batches(
        const ProjectMemoryReferenceBatchVisitor& visitor) const {
        if (!visitor)
            return std::unexpected(std::string{"Project reference scan requires a batch visitor"});

        constexpr std::size_t page_limit =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        const auto* query = project_query();
        const auto& source = project_model_read_source_;
        if (query == nullptr) {
            if (source && source->visit_memory_reference_batches)
                return source->visit_memory_reference_batches(visitor);
            return std::unexpected(std::string{"Analysis context has no pinned project reference query"});
        }

        auto catalog = recode::core::contracts::read_project_memory_region_catalog(*query);
        if (!catalog)
            return std::unexpected(catalog.error().message);
        auto& regions = *catalog;
        std::ranges::sort(regions, [](const recode::core::MemoryRegion& left,
                                     const recode::core::MemoryRegion& right) {
            if (left.range.start != right.range.start)
                return left.range.start < right.range.start;
            return left.range.end < right.range.end;
        });

        const auto scan_range = [&](const recode::core::AddressRange& range) -> std::expected<void, std::string> {
            std::optional<recode::core::ReferenceRangeCursor> cursor;
            for (;;) {
                const auto page = query->references_from_range_page_checked(range, cursor, page_limit);
                if (!page)
                    return std::unexpected(page.error().message);
                if (page->references.size() > page_limit)
                    return std::unexpected(std::string{"Project query returned an oversized reference page"});
                if (const auto visited = visitor(page->references); !visited)
                    return std::unexpected(visited.error());
                if (!page->next_cursor)
                    return {};
                if (page->references.empty())
                    return std::unexpected(std::string{"Project reference query advanced an empty page"});

                const auto& next = *page->next_cursor;
                if (next.source.space != range.start.space || next.source.offset < range.start.offset ||
                    next.source.offset > range.end.offset)
                    return std::unexpected(std::string{"Project reference cursor escaped its requested memory range"});
                if (cursor) {
                    const auto& previous = *cursor;
                    const bool advances =
                        previous.source < next.source ||
                        (previous.source == next.source &&
                         (previous.order_sequence < next.order_sequence ||
                          (previous.order_sequence == next.order_sequence &&
                           (previous.order_index < next.order_index ||
                            (previous.order_index == next.order_index && previous.entity_id < next.entity_id)))));
                    if (!advances)
                        return std::unexpected(std::string{"Project reference cursor did not advance"});
                }
                cursor = next;
            }
        };

        std::optional<recode::core::AddressRange> pending_range;
        for (const auto& region : regions) {
            const auto& next = region.range;
            if (pending_range && pending_range->start.space == next.start.space) {
                const auto pending_end = pending_range->end.offset;
                const bool overlaps = next.start.offset <= pending_end;
                const bool adjacent = pending_end != std::numeric_limits<std::uint64_t>::max() &&
                                      next.start.offset == pending_end + 1U;
                if (overlaps || adjacent) {
                    if (pending_range->end.offset < next.end.offset)
                        pending_range->end = next.end;
                    continue;
                }
            }
            if (pending_range) {
                if (const auto scanned = scan_range(*pending_range); !scanned)
                    return std::unexpected(scanned.error());
            }
            pending_range = next;
        }
        if (pending_range)
            return scan_range(*pending_range);
        return {};
    }

    /// Streams the current revision's Listing in bounded batches through the pinned project query.
    /// @param visitor Receives one short-lived batch of RAM instruction starts and lengths.
    /// @return Query or decoding failure, or success after the complete active Listing was visited.
    [[nodiscard]] std::expected<void, std::string> visit_project_instruction_batches(
        const ProjectCoverageInstructionBatchVisitor& visitor,
        const CancellationToken* cancellation = nullptr) const {
        if (!visitor)
            return std::unexpected(std::string{"Project Listing scan requires a batch visitor"});
        const auto is_cancelled = [cancellation] { return cancellation != nullptr && cancellation->is_cancelled(); };
        if (is_cancelled())
            return std::unexpected(std::string{"Project Listing scan was cancelled"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->visit_instruction_batches) {
                const auto guarded_visitor = [&](std::span<const ProjectCoverageInstruction> rows)
                    -> std::expected<void, std::string> {
                    if (is_cancelled())
                        return std::unexpected(std::string{"Project Listing scan was cancelled"});
                    const auto visited = visitor(rows);
                    if (!visited)
                        return visited;
                    if (is_cancelled())
                        return std::unexpected(std::string{"Project Listing scan was cancelled"});
                    return {};
                };
                const auto scanned = project_model_read_source_->visit_instruction_batches(guarded_visitor);
                if (!scanned)
                    return scanned;
                if (is_cancelled())
                    return std::unexpected(std::string{"Project Listing scan was cancelled"});
                return {};
            }
            return std::unexpected(std::string{"Analysis context has no pinned project query"});
        }
        const recode::core::AddressSpaceId ram_space{"ram"};
        std::vector<ProjectCoverageInstruction> batch;
        batch.reserve(recode::core::contracts::maximum_listing_query_page_size);
        const auto scanned = query->for_each_listing_instruction_flow_batch(
            ram_space,
            [&](std::span<const recode::core::contracts::ListingInstructionFlowFact> rows)
                -> recode::core::Result<void> {
                if (is_cancelled())
                    return std::unexpected(recode::core::Error::make(
                        recode::core::DiagnosticCode::cancelled, "Project Listing scan was cancelled"));
                if (rows.size() > recode::core::contracts::maximum_listing_query_page_size)
                    return std::unexpected(recode::core::Error::make(
                        recode::core::DiagnosticCode::event_corrupt, "Project Listing flow batch exceeded 512 rows"));
                batch.clear();
                for (const auto& row : rows) {
                    if (is_cancelled())
                        return std::unexpected(recode::core::Error::make(
                            recode::core::DiagnosticCode::cancelled, "Project Listing scan was cancelled"));
                    if (row.length == 0U)
                        return std::unexpected(recode::core::Error::make(
                            recode::core::DiagnosticCode::event_corrupt,
                            "Persisted Listing contains an invalid instruction length"));
                    const bool call_flow = row.kind == recode::core::FlowKind::conditional_call ||
                                           row.kind == recode::core::FlowKind::call ||
                                           row.kind == recode::core::FlowKind::indirect_call;
                    batch.push_back(project_coverage_instruction(row.address, row.length, call_flow,
                                                                 row.has_fallthrough));
                }
                if (batch.empty())
                    return {};
                const auto delivered = visitor(batch);
                if (!delivered)
                    return std::unexpected(recode::core::Error::make(recode::core::DiagnosticCode::unknown,
                                                                      delivered.error()));
                if (is_cancelled())
                    return std::unexpected(recode::core::Error::make(
                        recode::core::DiagnosticCode::cancelled, "Project Listing scan was cancelled"));
                return {};
            });
        if (!scanned)
            return std::unexpected(scanned.error().message);
        return {};
    }

    /// Streams the sorted union of the pinned Listing and instructions decoded by this run.
    ///
    /// The project query remains the persisted baseline; the mutable context is a bounded-in-time analysis overlay
    /// whose rows are not visible to that pinned snapshot until publication. Merging both ordered sources prevents
    /// final coverage and similar reconciliation passes from missing instructions emitted during this same task.
    /// Equal starts use the local decoded boundary, because it is the candidate state this run will publish.
    ///
    /// @param visitor Receives at most 512 short-lived instruction boundaries per callback.
    /// @return Query, validation, or visitor failure; succeeds after the full merged stream is visited.
    /// @remarks O(P + L) row visits for persisted Listing rows P and local rows L. It retains at most one 512-row
    /// batch in addition to the existing context map and the query provider's bounded row buffer; no second project-
    /// sized instruction collection is constructed.
    [[nodiscard]] std::expected<void, std::string> visit_project_instruction_batches_with_local_overlay(
        const ProjectCoverageInstructionBatchVisitor& visitor,
        const CancellationToken* cancellation = nullptr) const {
        if (!visitor)
            return std::unexpected(std::string{"Merged Listing scan requires a batch visitor"});
        const auto is_cancelled = [cancellation] { return cancellation != nullptr && cancellation->is_cancelled(); };
        if (is_cancelled())
            return std::unexpected(std::string{"Merged Listing scan was cancelled"});

        constexpr std::size_t page_limit =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        std::vector<ProjectCoverageInstruction> batch;
        batch.reserve(page_limit);
        std::optional<Address> last_emitted;
        auto local = instructions_.begin();

        const auto flush = [&]() -> std::expected<void, std::string> {
            if (batch.empty())
                return {};
            if (is_cancelled())
                return std::unexpected(std::string{"Merged Listing scan was cancelled"});
            const auto delivered = visitor(batch);
            if (!delivered)
                return std::unexpected(delivered.error());
            if (is_cancelled())
                return std::unexpected(std::string{"Merged Listing scan was cancelled"});
            batch.clear();
            return {};
        };
        const auto append = [&](ProjectCoverageInstruction instruction) -> std::expected<void, std::string> {
            if (is_cancelled())
                return std::unexpected(std::string{"Merged Listing scan was cancelled"});
            if (instruction.length == 0U ||
                static_cast<Address>(instruction.length - 1U) >
                    std::numeric_limits<Address>::max() - instruction.address)
                return std::unexpected(std::string{"Merged Listing contains an invalid instruction boundary"});
            if (last_emitted && instruction.address <= *last_emitted)
                return std::unexpected(std::string{"Merged Listing sources are not uniquely address ordered"});
            last_emitted = instruction.address;
            batch.push_back(instruction);
            if (batch.size() == page_limit)
                return flush();
            return {};
        };
        const auto append_local = [&]() -> std::expected<void, std::string> {
            if (local == instructions_.end())
                return {};
            const auto address = local->first;
            const auto length = local->second.instruction.length;
            const auto flow = local->second.instruction.flow.kind;
            const bool call_flow = flow == sleigh_runtime::FlowKind::conditional_call ||
                                   flow == sleigh_runtime::FlowKind::call ||
                                   flow == sleigh_runtime::FlowKind::indirect_call;
            const bool has_fallthrough = local->second.instruction.flow.has_fallthrough;
            ++local;
            if (length > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(std::string{"Current-run instruction length exceeds the coverage boundary type"});
            return append(project_coverage_instruction(address, static_cast<std::uint32_t>(length), call_flow,
                                                       has_fallthrough));
        };

        const auto merge_persisted_batch = [&](std::span<const ProjectCoverageInstruction> persisted)
            -> std::expected<void, std::string> {
            if (is_cancelled())
                return std::unexpected(std::string{"Merged Listing scan was cancelled"});
            if (persisted.size() > page_limit)
                return std::unexpected(std::string{"Pinned Listing exceeded its 512-row batch bound"});
            for (const auto& row : persisted) {
                if (row.length == 0U ||
                    static_cast<Address>(row.length - 1U) > std::numeric_limits<Address>::max() - row.address)
                    return std::unexpected(std::string{"Pinned Listing contains an invalid instruction boundary"});
                while (local != instructions_.end() && local->first < row.address) {
                    if (auto appended = append_local(); !appended)
                        return appended;
                }
                if (local != instructions_.end() && local->first == row.address) {
                    // The local decoder's same-run instruction supersedes the pinned boundary at this start.
                    if (auto appended = append_local(); !appended)
                        return appended;
                    continue;
                }
                if (auto appended = append(row); !appended)
                    return appended;
            }
            return {};
        };

        if (project_query() != nullptr ||
            (project_model_read_source_ && project_model_read_source_->visit_instruction_batches)) {
            const auto streamed = visit_project_instruction_batches(merge_persisted_batch, cancellation);
            if (!streamed)
                return streamed;
        } else if (project_model_read_source_ && project_model_read_source_->instruction_page) {
            std::optional<Address> cursor;
            for (;;) {
                const auto page = project_model_read_source_->instruction_page(cursor, page_limit);
                if (!page)
                    return std::unexpected(page.error());
                if (page->instructions.size() > page_limit)
                    return std::unexpected(std::string{"Pinned Listing exceeded its 512-row page bound"});
                if (page->instructions.empty()) {
                    if (page->next_cursor)
                        return std::unexpected(std::string{"Pinned Listing returned an empty page with a cursor"});
                    break;
                }
                if (auto merged = merge_persisted_batch(page->instructions); !merged)
                    return merged;
                if (!page->next_cursor)
                    break;
                if (cursor && *page->next_cursor <= *cursor)
                    return std::unexpected(std::string{"Pinned Listing cursor did not advance"});
                cursor = page->next_cursor;
            }
        } else {
            return std::unexpected(std::string{"Analysis context has no pinned Listing reader"});
        }

        while (local != instructions_.end()) {
            if (auto appended = append_local(); !appended)
                return appended;
        }
        return flush();
    }

    /// Streams instruction batches with bounded, persisted outgoing-reference pages joined by source address.
    /// @param visitor Receives up to 512 Listing instructions and at most 16 outgoing references per source per call.
    /// @return Pinned query, page, validation, or visitor failure.
    /// @remarks The SQLite provider answers each Listing batch with one set-oriented `references_from_pages` query;
    /// no project-wide reference vector is built. Current-run local references remain in `references()` and are not
    /// silently mixed into the pinned persisted page.
    [[nodiscard]] std::expected<void, std::string> visit_project_instruction_reference_batches(
        const ProjectInstructionReferenceBatchVisitor& visitor) const {
        if (!visitor)
            return std::unexpected(std::string{"Instruction/reference scan requires a batch visitor"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->visit_instruction_reference_batches)
                return project_model_read_source_->visit_instruction_reference_batches(visitor);
            return std::unexpected(std::string{"Analysis context has no pinned instruction/reference reader"});
        }

        constexpr std::size_t reference_page_size{16U};
        const auto scanned = visit_project_instruction_batches_with_local_overlay(
            [&](std::span<const ProjectCoverageInstruction> instructions) -> std::expected<void, std::string> {
                if (instructions.size() > recode::core::contracts::maximum_project_model_enumeration_page_size)
                    return std::unexpected(std::string{"Project Listing exceeded its 512-instruction batch bound"});
                std::vector<recode::core::Address> sources;
                sources.reserve(instructions.size());
                for (const auto& instruction : instructions)
                    sources.emplace_back(recode::core::AddressSpaceId{"ram"}, instruction.address);

                std::vector<std::size_t> stable_totals(instructions.size(), std::numeric_limits<std::size_t>::max());
                std::size_t offset{};
                for (;;) {
                    const auto pages = query->references_from_pages(sources, offset, reference_page_size);
                    if (!pages)
                        return std::unexpected(pages.error().message);
                    if (pages->size() != instructions.size())
                        return std::unexpected(std::string{
                            "Project query returned misaligned outgoing-reference pages"});
                    std::vector<ProjectInstructionReference> joined;
                    joined.reserve(instructions.size() * reference_page_size);
                    bool has_more{};
                    for (std::size_t index{}; index < pages->size(); ++index) {
                        const auto& page = (*pages)[index];
                        if (page.references.size() > reference_page_size)
                            return std::unexpected(std::string{
                                "Project query returned an oversized outgoing-reference page"});
                        if (stable_totals[index] == std::numeric_limits<std::size_t>::max())
                            stable_totals[index] = page.total_count;
                        else if ((page.total_count_is_exact && page.total_count != stable_totals[index]) ||
                                 page.total_count < stable_totals[index])
                            return std::unexpected(std::string{
                                "Project query changed an outgoing-reference total within a pinned snapshot"});
                        if (!page.total_count_is_exact && page.references.size() < reference_page_size)
                            return std::unexpected(std::string{
                                "Project query returned an incomplete outgoing-reference page"});
                        for (const auto& reference : page.references) {
                            if (reference.source != sources[index])
                                return std::unexpected(std::string{
                                    "Project query returned an outgoing reference for the wrong instruction"});
                            joined.push_back(ProjectInstructionReference{index, reference});
                        }
                        if (offset > std::numeric_limits<std::size_t>::max() - page.references.size())
                            return std::unexpected(std::string{"Project reference page offset overflowed"});
                        has_more = has_more || page.total_count > offset + page.references.size() ||
                                   !page.total_count_is_exact;
                    }
                    if (const auto visited = visitor(instructions, joined); !visited)
                        return std::unexpected(visited.error());
                    if (!has_more)
                        return {};
                    if (offset > std::numeric_limits<std::size_t>::max() - reference_page_size)
                        return std::unexpected(std::string{"Project reference page offset overflowed"});
                    offset += reference_page_size;
                }
            });
        return scanned;
    }

    /// Checks exact persisted Listing instruction starts for up to 512 RAM addresses.
    /// @param addresses Candidate RAM instruction starts.
    /// @return Aligned exact-boundary flags; query errors are propagated rather than treated as missing code.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_listing_instruction_flags(std::span<const Address> addresses) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        if (addresses.size() > maximum_batch)
            return std::unexpected(std::string{"Project Listing instruction lookup exceeds 512 addresses"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->has_listing_instruction)
                return project_model_read_source_->has_listing_instruction(addresses);
            return std::vector<std::uint8_t>(addresses.size(), 0U);
        }
        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(addresses.size());
        for (const Address address : addresses)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);
        const auto flags = query->listing_instruction_flags_batch(project_addresses);
        if (!flags)
            return std::unexpected(flags.error().message);
        if (flags->size() != addresses.size())
            return std::unexpected(std::string{"Project query returned misaligned Listing instruction flags"});
        return *flags;
    }

    /// Checks function-body ownership for a bounded batch of RAM addresses in the current project revision.
    /// @param addresses At most 512 instruction addresses.
    /// @return Aligned owner flags; contexts without a project query return zero flags.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_function_owner_flags(std::span<const Address> addresses) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        if (addresses.size() > maximum_batch)
            return std::unexpected(std::string{"Project function-owner lookup exceeds 512 addresses"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->has_function_owner)
                return project_model_read_source_->has_function_owner(addresses);
            return std::vector<std::uint8_t>(addresses.size(), 0U);
        }
        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(addresses.size());
        for (const Address address : addresses)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);
        const auto flags = query->function_owner_flags_batch(project_addresses);
        if (!flags)
            return std::unexpected(flags.error().message);
        if (flags->size() != addresses.size())
            return std::unexpected(std::string{"Project query returned misaligned function-owner flags"});
        return *flags;
    }

    /// Checks whether persisted body ownership includes a non-undefined function for a bounded address batch.
    /// @param addresses At most 512 addresses in the RAM space.
    /// @return Aligned flags; providers without an ownership-classification query conservatively treat every owner as
    ///         non-undefined so inferred bodies cannot cross a concrete-function boundary.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_function_non_undefined_owner_flags(std::span<const Address> addresses) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        if (addresses.size() > maximum_batch)
            return std::unexpected(std::string{"Project non-undefined owner lookup exceeds 512 addresses"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->has_function_owner)
                return project_model_read_source_->has_function_owner(addresses);
            return std::vector<std::uint8_t>(addresses.size(), 0U);
        }
        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(addresses.size());
        for (const Address address : addresses)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);
        const auto flags = query->function_non_undefined_owner_flags_batch(project_addresses);
        if (!flags)
            return std::unexpected(flags.error().message);
        if (flags->size() != addresses.size())
            return std::unexpected(std::string{"Project query returned misaligned non-undefined owner flags"});
        return *flags;
    }

    /// Checks exact persisted function entries for a bounded batch of RAM addresses.
    /// @param entries At most 512 candidate function entries.
    /// @return Aligned exact-entry flags; contexts without a project query return zero flags.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_function_entry_flags(std::span<const Address> entries) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_function_entry_flags_batch_size;
        if (entries.size() > maximum_batch)
            return std::unexpected(std::string{"Project function-entry lookup exceeds 512 addresses"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->has_function_entry)
                return project_model_read_source_->has_function_entry(entries);
            return std::vector<std::uint8_t>(entries.size(), 0U);
        }
        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(entries.size());
        for (const Address address : entries)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);
        const auto flags = query->function_entry_flags_batch(project_addresses);
        if (!flags)
            return std::unexpected(flags.error().message);
        if (flags->size() != entries.size())
            return std::unexpected(std::string{"Project query returned misaligned function-entry flags"});
        return *flags;
    }

    /// Tests whether each address has an incoming indirect-flow or code-pointer reference in the project model.
    /// @param targets At most 512 candidate executable instruction addresses.
    /// @return One aligned evidence flag per target; query errors are propagated instead of treated as absence.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_inferred_reference_flags(std::span<const Address> targets) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        constexpr std::size_t reference_page_size{64U};
        if (targets.size() > maximum_batch)
            return std::unexpected(std::string{"Project inferred-reference lookup exceeds 512 addresses"});
        const auto* query = project_query();
        if (query == nullptr) {
            if (project_model_read_source_ && project_model_read_source_->has_inferred_reference)
                return project_model_read_source_->has_inferred_reference(targets);
            return std::vector<std::uint8_t>(targets.size(), 0U);
        }
        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(targets.size());
        for (const Address address : targets)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);

        std::vector<std::uint8_t> flags(targets.size(), 0U);
        std::size_t offset{};
        for (;;) {
            const auto pages = query->references_to_pages(project_addresses, offset, reference_page_size);
            if (!pages)
                return std::unexpected(pages.error().message);
            if (pages->size() != targets.size())
                return std::unexpected(std::string{"Project query returned misaligned incoming-reference pages"});
            bool has_more{};
            for (std::size_t index{}; index < pages->size(); ++index) {
                const auto& page = (*pages)[index];
                if (flags[index] == 0U) {
                    for (const auto& reference : page.references) {
                        switch (reference.kind) {
                            case recode::core::ReferenceKind::computed_call:
                            case recode::core::ReferenceKind::conditional_computed_call:
                            case recode::core::ReferenceKind::computed_jump:
                            case recode::core::ReferenceKind::conditional_computed_jump:
                                flags[index] = 1U;
                                break;
                            case recode::core::ReferenceKind::data:
                                // Executable code can materialize its next PC as data (for example, call-next
                                // position discovery). It does not independently prove a function entry. Pointer
                                // data from non-executable loaded memory remains valid candidate evidence.
                                if (reference.source.space.name() == "ram" &&
                                    !image_->is_executable(reference.source.offset))
                                    flags[index] = 1U;
                                break;
                            default:
                                break;
                        }
                        if (flags[index] != 0U)
                            break;
                    }
                }
                if (flags[index] == 0U && !page.total_count_is_exact &&
                    page.references.size() < reference_page_size)
                    return std::unexpected(std::string{"Project query returned an incomplete reference page"});
                has_more = has_more ||
                           (flags[index] == 0U &&
                            (page.total_count > offset + page.references.size() || !page.total_count_is_exact));
            }
            if (!has_more)
                return flags;
            if (offset > std::numeric_limits<std::size_t>::max() - reference_page_size)
                return std::unexpected(std::string{"Project reference page offset overflowed"});
            offset += reference_page_size;
        }
    }

    /// Checks whether each exact Listing target has any persisted incoming reference.
    /// @param targets At most 512 candidate addresses from a bounded Listing range.
    /// @return One aligned presence flag per target; query errors and malformed pages are propagated.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string>
    project_incoming_reference_flags(std::span<const Address> targets) const {
        constexpr std::size_t maximum_batch =
            recode::core::contracts::maximum_project_model_enumeration_page_size;
        constexpr std::size_t reference_page_size{1U};
        if (targets.size() > maximum_batch)
            return std::unexpected(std::string{"Project incoming-reference lookup exceeds 512 addresses"});

        std::vector<recode::core::Address> project_addresses;
        project_addresses.reserve(targets.size());
        for (const Address address : targets)
            project_addresses.emplace_back(recode::core::AddressSpaceId{"ram"}, address);

        const auto* query = project_query();
        if (query == nullptr) {
            if (!project_model_read_source_ || !project_model_read_source_->references_to_pages)
                return std::vector<std::uint8_t>(targets.size(), 0U);
            const auto pages = project_model_read_source_->references_to_pages(project_addresses, 0U,
                                                                               reference_page_size);
            if (!pages)
                return std::unexpected(pages.error());
            if (pages->size() != targets.size())
                return std::unexpected(std::string{"Project model returned misaligned incoming-reference pages"});
            std::vector<std::uint8_t> flags(targets.size(), 0U);
            for (std::size_t index{}; index < pages->size(); ++index) {
                const auto& page = (*pages)[index];
                if (page.offset != 0U || page.references.size() > reference_page_size ||
                    (page.references.empty() && (page.total_count != 0U || !page.total_count_is_exact)) ||
                    (!page.references.empty() && page.total_count == 0U))
                    return std::unexpected(std::string{"Project model returned an inconsistent incoming-reference page"});
                for (const auto& reference : page.references) {
                    if (reference.target != project_addresses[index])
                        return std::unexpected(std::string{"Project model returned a reference for the wrong target"});
                }
                flags[index] = page.references.empty() ? 0U : 1U;
            }
            return flags;
        }

        const auto pages = query->references_to_pages(project_addresses, 0U, reference_page_size);
        if (!pages)
            return std::unexpected(pages.error().message);
        if (pages->size() != targets.size())
            return std::unexpected(std::string{"Project query returned misaligned incoming-reference pages"});
        std::vector<std::uint8_t> flags(targets.size(), 0U);
        for (std::size_t index{}; index < pages->size(); ++index) {
            const auto& page = (*pages)[index];
            if (page.offset != 0U || page.references.size() > reference_page_size ||
                (page.references.empty() && (page.total_count != 0U || !page.total_count_is_exact)) ||
                (!page.references.empty() && page.total_count == 0U))
                return std::unexpected(std::string{"Project query returned an inconsistent incoming-reference page"});
            for (const auto& reference : page.references) {
                if (reference.target != project_addresses[index])
                    return std::unexpected(std::string{"Project query returned a reference for the wrong target"});
            }
            flags[index] = page.references.empty() ? 0U : 1U;
        }
        return flags;
    }

    /// Returns the current analyzer options.
    [[nodiscard]] const AnalysisOptions& options() const noexcept {
        return options_;
    }

    /// Installs the resolved profile identity that joins the executable and code fingerprints in a cache key.
    /// @param identity Stable digest of the selected JSON profile and its effective analyzer settings.
    /// @sideeffects Replaces only cache-key metadata; analysis state and the legacy scheduler remain untouched.
    void set_analyzer_cache_configuration_identity(std::string identity) {
        analyzer_cache_configuration_identity_ = std::move(identity);
    }

    /// Installs a synchronous observer for committed analysis-context mutations.
    /// @param observer Callback receiving read-only context state and each committed mutation; an empty callback
    /// disables observation.
    /// @remarks The callback runs on the analysis thread before queued work is dispatched. It should inspect state
    /// only; throwing aborts the current analyzer invocation and is reported by AutoAnalysisManager.
    void set_event_observer(AnalysisMutationObserver observer) {
        event_observer_ = std::move(observer);
    }

    /// Runs queued analyzer callbacks with numerically lower priority than the currently active callback.
    /// @remarks Ghidra commands such as ClearFlowAndRepairCmd call AutoAnalysisManager.startAnalysis() while an
    /// analyzer is active. The manager installs a temporary handler which yields to those higher-priority tasks.
    /// Calls outside an active manager run are safe no-ops.
    void yield_to_higher_priority_analyzers() {
        if (analysis_priority_yield_handler_ && active_analyzer_priority_ > 0) {
            analysis_priority_yield_handler_(active_analyzer_priority_);
        }
    }

    /// Exchanges the manager-owned priority-yield handler for one analysis run.
    /// @param handler Callback that drains ready analyzer work above the supplied priority.
    /// @return The previously installed handler so an outer manager scope can restore it.
    [[nodiscard]] AnalysisPriorityYieldHandler exchange_analysis_priority_yield_handler(
        AnalysisPriorityYieldHandler handler) {
        AnalysisPriorityYieldHandler previous = std::move(analysis_priority_yield_handler_);
        analysis_priority_yield_handler_ = std::move(handler);
        return previous;
    }

    /// Toggles compact CodeUnit-length capture for JSONL callback-input reconstruction.
    /// @param enabled True only while analyzer execution tracing needs historical code ranges.
    /// @return The previous setting, which the tracing scope restores on destruction.
    [[nodiscard]] bool exchange_trace_callback_ranges_enabled(bool enabled) noexcept {
        const bool previous = trace_callback_ranges_enabled_;
        trace_callback_ranges_enabled_ = enabled;
        return previous;
    }

    /// Temporarily replaces the synchronous observer for committed context mutations.
    /// @param observer New observer to receive mutations before scheduler dispatch.
    /// @return The observer that was previously installed.
    [[nodiscard]] AnalysisMutationObserver exchange_event_observer(AnalysisMutationObserver observer) {
        AnalysisMutationObserver previous = std::move(event_observer_);
        event_observer_ = std::move(observer);
        return previous;
    }

    /// Returns the analyzer whose callback currently owns synchronous context mutations.
    /// @return Stable analyzer display name during a manager callback, or an empty view outside analyzer execution.
    /// @sideeffects None; the returned view remains valid until the manager changes or clears the active analyzer.
    [[nodiscard]] std::string_view active_analyzer_name() const noexcept {
        return active_analyzer_name_;
    }

    /// Writes canonical analysis state as a compact BEVE checkpoint without copying the live artifact collections.
    /// @param path Destination file selected by the opt-in analyzer cache.
    /// @return No value; the file is complete when this call returns normally.
    /// @throws std::runtime_error When pending context events exist or Glaze cannot encode or open the destination.
    /// @sideeffects Temporarily transfers large collections into the snapshot, writes them, then restores the live
    /// context before returning so ordinary phase callbacks continue against the same state.
    void write_cache_checkpoint(const std::filesystem::path& path);

    /// Loads a compatible BEVE state checkpoint and reseeds live verification observers from final entities.
    /// @param path Existing cache checkpoint file whose key was validated by the manager.
    /// @return No value; canonical facts, statistics, and derived indexes are ready before ordinary work resumes.
    /// @throws std::runtime_error When context events are pending, the file is corrupt, or its schema is unsupported.
    /// @sideeffects Replaces mutable analysis facts and calls the installed mutation observer once per final function
    /// and string data row; no analyzer-manager event is queued by these diagnostic notifications.
    void read_cache_checkpoint(const std::filesystem::path& path);

    /// Installs a best-effort observer for function candidate acceptance and rejection decisions.
    /// @param handler Callback receiving the entry, producer, outcome, reason, and conflicting owner when known.
    /// @sideeffects Replaces the context's current diagnostic callback; an empty handler disables decision tracing.
    void set_function_candidate_decision_handler(FunctionCandidateDecisionHandler handler) {
        function_candidate_decision_handler_ = std::move(handler);
    }

    /// Temporarily replaces the observer for function-candidate decisions.
    /// @param handler New decision observer.
    /// @return The observer that was previously installed.
    [[nodiscard]] FunctionCandidateDecisionHandler
    exchange_function_candidate_decision_handler(FunctionCandidateDecisionHandler handler) {
        FunctionCandidateDecisionHandler previous = std::move(function_candidate_decision_handler_);
        function_candidate_decision_handler_ = std::move(handler);
        return previous;
    }

    /// Temporarily installs an observer for candidate decisions with causal facts.
    /// @param handler Detailed observer, or empty to disable detailed decision tracing.
    /// @return The observer that was previously installed.
    [[nodiscard]] FunctionCandidateDecisionFactsHandler
    exchange_function_candidate_decision_facts_handler(FunctionCandidateDecisionFactsHandler handler) {
        FunctionCandidateDecisionFactsHandler previous = std::move(function_candidate_decision_facts_handler_);
        function_candidate_decision_facts_handler_ = std::move(handler);
        return previous;
    }

    /// Temporarily installs an observer for analyzer-specific differential diagnostics.
    /// @param handler Diagnostic observer, or empty to disable diagnostic tracing.
    /// @return The observer that was previously installed.
    [[nodiscard]] AnalyzerDiagnosticHandler exchange_analyzer_diagnostic_handler(AnalyzerDiagnosticHandler handler) {
        AnalyzerDiagnosticHandler previous = std::move(analyzer_diagnostic_handler_);
        analyzer_diagnostic_handler_ = std::move(handler);
        return previous;
    }

    /// Emits one bounded analyzer-specific diagnostic without affecting scheduling or analysis state.
    /// @param name Stable diagnostic name shared with the corresponding oracle trace.
    /// @param facts Diagnostic addresses, ranges, and decision facts encoded as strings.
    void report_analyzer_diagnostic(std::string_view name,
                                    const FunctionCandidateDecisionFacts& facts) const noexcept {
        if (!analyzer_diagnostic_handler_) {
            return;
        }
        try {
            analyzer_diagnostic_handler_(name, facts);
        } catch (...) {
            // Diagnostic observers must not change analyzer behavior.
        }
    }

    /// Returns whether an opt-in diagnostic observer is currently installed.
    [[nodiscard]] bool has_analyzer_diagnostic_handler() const noexcept {
        return static_cast<bool>(analyzer_diagnostic_handler_);
    }

    /// Temporarily installs an observer for EntryPointAnalyzer seed discovery and validation decisions.
    /// @param handler Receives the affected address, stage, outcome, reason, and bounded causal facts.
    /// @return The seed-decision observer that was previously installed.
    [[nodiscard]] EntryPointSeedDecisionHandler
    exchange_entry_point_seed_decision_handler(EntryPointSeedDecisionHandler handler) {
        EntryPointSeedDecisionHandler previous = std::move(entry_point_seed_decision_handler_);
        entry_point_seed_decision_handler_ = std::move(handler);
        return previous;
    }

    /// Reports one seed-set discovery or validation decision without changing analyzer behavior.
    /// @param entry Candidate address considered by the entry-point analyzer.
    /// @param stage Stable phase name such as discovery, validation, or do_later_validation.
    /// @param outcome Stable result such as added_to_do_now, accepted, skipped, deferred, or rejected.
    /// @param reason Machine-readable explanation for the decision.
    /// @param facts Optional bounded symbol and pseudo-disassembly facts.
    void report_entry_point_seed_decision(Address entry, std::string_view stage, std::string_view outcome,
                                          std::string_view reason,
                                          const FunctionCandidateDecisionFacts& facts = {}) const noexcept {
        if (!entry_point_seed_decision_handler_) {
            return;
        }
        try {
            entry_point_seed_decision_handler_(entry, stage, outcome, reason, facts);
        } catch (...) {
            // Differential tracing is observational and must never alter candidate flow or acceptance.
        }
    }

    /// Returns whether analyzer-specific decision facts are currently being observed.
    [[nodiscard]] bool has_function_candidate_decision_facts_handler() const noexcept {
        return static_cast<bool>(function_candidate_decision_facts_handler_);
    }

    /// Reports one function candidate decision while keeping diagnostic failures outside analysis semantics.
    /// @param entry Candidate entry address evaluated by CreateFunctionCmd-compatible logic.
    /// @param producer Analyzer identity responsible for the candidate, or a direct-creation label.
    /// @param outcome Stable decision category such as observed, rejected, or accepted.
    /// @param reason Concise machine-readable explanation of the decision.
    /// @param conflicting_owner Existing function entry that blocked the candidate, when known.
    void report_function_candidate_decision(Address entry, std::string_view producer, std::string_view outcome,
                                            std::string_view reason,
                                            std::optional<Address> conflicting_owner = std::nullopt) const noexcept {
        static const FunctionCandidateDecisionFacts no_facts;
        report_function_candidate_decision_with_facts(entry, producer, outcome, reason, no_facts, conflicting_owner);
    }

    /// Reports one candidate decision and carries optional causal facts to detailed trace observers.
    /// @param entry Candidate entry address evaluated by CreateFunctionCmd-compatible logic.
    /// @param producer Analyzer identity responsible for the candidate.
    /// @param outcome Stable decision category such as observed, rejected, or accepted.
    /// @param reason Concise machine-readable explanation of the decision.
    /// @param facts Analyzer-specific causal facts, such as the call instruction that produced this entry.
    /// @param conflicting_owner Existing function entry that blocked the candidate, when known.
    void report_function_candidate_decision_with_facts(
        Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
        const FunctionCandidateDecisionFacts& facts,
        std::optional<Address> conflicting_owner = std::nullopt) const noexcept {
        if (function_candidate_decision_handler_) {
            try {
                function_candidate_decision_handler_(entry, producer, outcome, reason, conflicting_owner);
            } catch (...) {
                // Differential tracing is observational and must never alter a candidate's acceptance result.
            }
        }
        if (function_candidate_decision_facts_handler_) {
            try {
                function_candidate_decision_facts_handler_(entry, producer, outcome, reason, conflicting_owner, facts);
            } catch (...) {
                // Detailed diagnostic observers must never alter a candidate's acceptance result.
            }
        }
    }

    /// Temporarily replaces the function-body observer and returns the callback that was previously installed.
    /// @param observer Callback to receive function entry, body-change, or removal events; empty disables tracking.
    /// @return Previous observer that the caller can restore when its temporary index is no longer active.
    [[nodiscard]] FunctionBodyMutationObserver
    exchange_function_body_observer(FunctionBodyMutationObserver observer) {
        FunctionBodyMutationObserver previous = std::move(function_body_observer_);
        function_body_observer_ = std::move(observer);
        return previous;
    }

    /// Installs a best-effort observer for coarse entry-point disassembly progress.
    /// @param handler Callback receiving seed and worklist counts; an empty handler disables progress reporting.
    void set_disassembly_progress_handler(DisassemblyProgressHandler handler) {
        disassembly_progress_handler_ = std::move(handler);
    }

    /// Installs a best-effort observer for long-running analyzer-internal loops.
    /// @param handler Callback receiving phase and bounded work counts; an empty callback disables reporting.
    void set_analyzer_work_progress_handler(AnalyzerWorkProgressHandler handler) {
        analyzer_work_progress_handler_ = std::move(handler);
    }

    /// Temporarily replaces the observer for bounded analyzer-internal progress checkpoints.
    /// @param handler New progress observer.
    /// @return The observer that was previously installed.
    [[nodiscard]] AnalyzerWorkProgressHandler
    exchange_analyzer_work_progress_handler(AnalyzerWorkProgressHandler handler) {
        AnalyzerWorkProgressHandler previous = std::move(analyzer_work_progress_handler_);
        analyzer_work_progress_handler_ = std::move(handler);
        return previous;
    }

    /// Temporarily replaces the observer for instructions committed by a disassembly flow walk.
    /// @param handler Callback receiving the decoded instruction start and length, or empty to disable tracing.
    /// @return The observer that was previously installed.
    [[nodiscard]] DisassemblyFlowInstructionHandler
    exchange_disassembly_instruction_trace_handler(DisassemblyFlowInstructionHandler handler) {
        DisassemblyFlowInstructionHandler previous = std::move(disassembly_instruction_trace_handler_);
        disassembly_instruction_trace_handler_ = std::move(handler);
        return previous;
    }

    /// Publishes one successful instruction decode to the opt-in analyzer trace observer.
    /// @param address Newly decoded instruction start address.
    /// @param length Instruction length committed to the listing.
    /// @sideeffects Invokes the diagnostic observer when one is installed; observer failures are ignored.
    void report_disassembly_instruction_trace(Address address, std::uint32_t length) const noexcept {
        if (!disassembly_instruction_trace_handler_) {
            return;
        }
        try {
            disassembly_instruction_trace_handler_(address, length);
        } catch (...) {
            // Differential trace failures must never change instruction decoding or listing state.
        }
    }

    /// Replaces the optional address filter used by analyzers to publish targeted decision diagnostics.
    /// @param addresses CLI-selected code or function addresses; an empty span disables address-level diagnostics.
    /// @sideeffects Retains only the supplied addresses until replaced or this analysis context is destroyed.
    void set_diagnostic_trace_addresses(std::span<const Address> addresses) {
        diagnostic_trace_addresses_.clear();
        diagnostic_trace_addresses_.reserve(addresses.size());
        diagnostic_trace_addresses_.insert(addresses.begin(), addresses.end());
    }

    /// Tests whether one address was selected for analyzer-level diagnostic checkpoints.
    /// @param address Code or function address being inspected by an analyzer.
    /// @return True only when the current diagnostic CLI run selected this address.
    [[nodiscard]] bool is_diagnostic_trace_address(Address address) const noexcept {
        return diagnostic_trace_addresses_.contains(address);
    }

    /// Returns the addresses selected for analyzer-level diagnostic checkpoints.
    /// @return A read-only set bounded by the CLI's configured trace-address list.
    [[nodiscard]] const std::unordered_set<Address>& diagnostic_trace_addresses() const noexcept {
        return diagnostic_trace_addresses_;
    }

    /// Publishes an analyzer-internal work checkpoint without allowing reporting failures to change analysis output.
    /// @param progress Snapshot containing the active analyzer phase and aggregate work counters.
    void report_analyzer_work_progress(const AnalyzerWorkProgressSnapshot& progress) noexcept {
        if (!analyzer_work_progress_handler_) {
            return;
        }
        try {
            analyzer_work_progress_handler_(progress);
        } catch (...) {
            // A diagnostic adapter is optional; once it fails, analysis continues without further callbacks.
            analyzer_work_progress_handler_ = {};
        }
    }

    /// Returns how many address pages are represented by the lazily built instruction-overlap index.
    /// @return Number of occupied 4 KiB page buckets; zero means no indexed fallback was needed.
    [[nodiscard]] std::size_t instruction_overlap_index_page_count() const noexcept {
        return instruction_ranges_by_page_.size();
    }

    /// Returns how many page-clipped exact instruction intervals are retained by the overlap index.
    /// @return Interval count, including one entry per page for instructions that cross page boundaries.
    [[nodiscard]] std::size_t instruction_overlap_indexed_interval_count() const noexcept {
        return instruction_overlap_indexed_interval_count_;
    }

    /// Returns how many data overlap queries have used the exact page-index fallback.
    /// @return Cumulative fallback query count for this analysis context.
    [[nodiscard]] std::size_t instruction_overlap_query_count() const noexcept {
        return instruction_overlap_query_count_;
    }

    /// Returns the time spent constructing the lazy instruction-overlap index.
    /// @return Index build duration in microseconds, or zero when no index was required.
    [[nodiscard]] std::uint64_t instruction_overlap_index_build_microseconds() const noexcept {
        return instruction_overlap_index_build_microseconds_;
    }

    /// Tests an inclusive byte range against the current decoded instruction listing.
    /// @param start First byte of the candidate data range.
    /// @param end Inclusive final byte of the candidate data range; reversed ranges are treated as empty.
    /// @return True when any decoded instruction occupies at least one byte in the requested range.
    /// @remarks Ordinary listings use their ordered neighbors. Permissive overlapping listings lazily build the
    /// exact page index; this may allocate derived lookup state but never changes listing contents.
    [[nodiscard]] bool instruction_range_overlaps(Address start, Address end) {
        if (end < start) {
            return false;
        }
        if (!instruction_code_units_non_overlapping_) {
            return instruction_ranges_overlap(start, end);
        }
        const auto next = instructions_.lower_bound(start);
        if (next != instructions_.end() && next->first <= end) {
            return true;
        }
        if (next != instructions_.begin()) {
            const auto previous = std::prev(next);
            const auto previous_end = instruction_end(previous->first, previous->second.instruction.length);
            return previous_end && *previous_end >= start;
        }
        return false;
    }

    /// Returns the ordinary function name Ghidra compares against a thunk symbol before it creates the thunk record.
    /// @param target_entry Local function entry or imported IAT slot resolved from the thunk instruction.
    /// @return The referenced function's current name when the target is known.
    [[nodiscard]] std::optional<std::string_view> thunk_target_function_name(Address target_entry) const {
        if (const auto local_target = functions_.find(target_entry); local_target != functions_.end()) {
            return local_target->second.name;
        }
        const auto imported_target = std::find_if(
            external_symbols_.begin(), external_symbols_.end(), [target_entry](const ExternalSymbol& symbol) {
                return symbol.iat_address == target_entry;
            });
        if (imported_target != external_symbols_.end()) {
            return imported_target->name;
        }
        return std::nullopt;
    }

    /// Publishes one analyzer-level progress update without allowing reporting failures to change analysis results.
    /// @param progress Snapshot containing only bounded seed and work counts, never instruction payloads.
    void report_disassembly_progress(const DisassemblyProgressSnapshot& progress) noexcept {
        if (!disassembly_progress_handler_) {
            return;
        }
        try {
            disassembly_progress_handler_(progress);
        } catch (...) {
            // A diagnostic adapter is optional; once it fails, analysis continues without further callbacks.
            disassembly_progress_handler_ = {};
        }
    }

    /// Returns mutable options used before a manager run.
    [[nodiscard]] AnalysisOptions& options() noexcept {
        return options_;
    }

    /// Selects compact range-only storage or the legacy expanded byte-address set for future body commits.
    /// @param materialize True to retain every exact byte address; false to retain only exact ranges and instruction
    /// starts for memory-bounded benchmark passes.
    /// @return No direct value; body membership and range-based queries remain exact in either storage mode.
    /// @remarks The default remains expanded for direct and oracle contexts. The project adapter and analyzer CLI opt
    /// into compact storage because durable project functions keep ranges and instruction starts, not this byte set.
    void set_materialize_function_body_bytes(bool materialize) noexcept {
        materialize_function_body_bytes_ = materialize;
    }

    /// Selects whether complete candidate bodies are retained for replay or differential inspection.
    /// @param retain True for replayable proposal payloads; false to keep only compact identities and counts.
    /// @remarks Configure before analyzer execution. The project adapter disables retention because it publishes
    /// normalized functions directly and does not consume replay payloads; direct/oracle contexts keep the default.
    void set_retain_function_candidate_proposals(bool retain) noexcept {
        retain_function_candidate_proposals_ = retain;
    }

    /// Decodes one instruction through the owned Sleigh provider without allocating a temporary byte vector.
    /// @param address Preferred VA that must belong to a mapped region permitted by the program Disassembler policy.
    /// @return Portable instruction facts from Sleigh or a checked decode/memory error.
    /// @remarks The borrowed input window is capped at the current region boundary and cannot outlive this call.
    [[nodiscard]] std::expected<sleigh_runtime::Instruction, sleigh_runtime::DecodeError>
    decode(Address address) const {
        const auto bytes = image_->read_memory_window(address, 16U, options_.restrict_disassembly_to_execute_memory);
        if (!bytes) {
            return std::unexpected(sleigh_runtime::DecodeError{bytes.error().message});
        }
        return decoder_.decode(address, *bytes, processor_context_);
    }

    /// Decodes only instruction length and flow for temporary proofs that do not consume operands or p-code.
    [[nodiscard]] std::expected<sleigh_runtime::InstructionFlow, sleigh_runtime::DecodeError>
    decode_flow(Address address) const {
        auto& cache = *instruction_flow_cache_;
        {
            std::scoped_lock cache_lock(cache.mutex);
            ++cache.lookups;
            if (const auto cached = cache.facts.find(address); cached != cache.facts.end()) {
                ++cache.hits;
                return cached->second;
            }
            ++cache.misses;
        }
        const auto bytes = image_->read_memory_window(address, 16U, options_.restrict_disassembly_to_execute_memory);
        if (!bytes) {
            return std::unexpected(sleigh_runtime::DecodeError{bytes.error().message});
        }
        auto decoded = decoder_.decode_flow(address, *bytes, processor_context_);
        if (!decoded) {
            return decoded;
        }
        {
            std::scoped_lock cache_lock(cache.mutex);
            if (const auto raced = cache.facts.find(address); raced != cache.facts.end()) {
                return raced->second;
            }
            if (cache.facts.size() >= maximum_instruction_flow_cache_entries) {
                const Address oldest = cache.insertion_order.front();
                cache.insertion_order.pop_front();
                cache.facts.erase(oldest);
                ++cache.evictions;
            }
            cache.insertion_order.push_back(address);
            try {
                cache.facts.emplace(address, *decoded);
            } catch (...) {
                cache.insertion_order.pop_back();
                throw;
            }
        }
        return decoded;
    }

    /// Returns exact cache counters to attribute repeated proof work in analyzer diagnostics.
    [[nodiscard]] InstructionFlowCacheStatistics instruction_flow_cache_statistics() const {
        auto& cache = *instruction_flow_cache_;
        std::scoped_lock cache_lock(cache.mutex);
        return InstructionFlowCacheStatistics{cache.lookups, cache.hits, cache.misses, cache.evictions,
                                              cache.facts.size()};
    }

    /// Decodes only the byte signature needed by hash scans through the same image and processor context.
    /// @param address Preferred VA that must belong to a mapped region permitted by the Program Disassembler policy.
    /// @return Instruction shape and fixed-bit mask, or a checked memory/decode error.
    /// @remarks The borrowed input window is capped at the current region boundary and cannot outlive this call.
    [[nodiscard]] std::expected<sleigh_runtime::InstructionShape, sleigh_runtime::DecodeError>
    decode_shape(Address address) const {
        const auto bytes = image_->read_memory_window(address, 16U, options_.restrict_disassembly_to_execute_memory);
        if (!bytes) {
            return std::unexpected(sleigh_runtime::DecodeError{bytes.error().message});
        }
        return decoder_.decode_shape(address, *bytes, processor_context_);
    }

    /// Creates a private Sleigh decoder for a worker that scans immutable program bytes concurrently.
    /// @return A move-only decoder with an independent legacy translator and the same SLA configuration as this context.
    /// @throws std::runtime_error When the configured SLA cannot be loaded or its content changes during setup.
    /// @sideeffects Loads one compiled SLA runtime; the returned decoder must be used by only one worker at a time.
    [[nodiscard]] sleigh_runtime::Decoder make_isolated_decoder() const {
        return sleigh_runtime::Decoder{decoder_specification_path_, sleigh_runtime::RuntimeSharingPolicy::isolated};
    }

    /// Decodes one instruction shape through a worker-owned decoder and this context's immutable image/settings.
    /// @param address Preferred VA that must be mapped and permitted by the program Disassembler policy.
    /// @param worker_decoder Isolated decoder exclusively owned by the calling worker for this operation.
    /// @return Instruction shape and fixed-bit mask, or a checked memory/decode error.
    /// @remarks The PE memory window is borrowed only until the decode returns; no Listing state is read or mutated.
    [[nodiscard]] std::expected<sleigh_runtime::InstructionShape, sleigh_runtime::DecodeError>
    decode_shape(Address address, sleigh_runtime::Decoder& worker_decoder) const {
        const auto bytes = image_->read_memory_window(address, 16U, options_.restrict_disassembly_to_execute_memory);
        if (!bytes) {
            return std::unexpected(sleigh_runtime::DecodeError{bytes.error().message});
        }
        return worker_decoder.decode_shape(address, *bytes, processor_context_);
    }

    /// Reports whether the program-level Disassembler permits decoding an address using the PE loader's region index.
    /// @param address Preferred VA to test without copying memory-region metadata.
    /// @return True when the address is mapped and either execution restriction is disabled or the region is executable.
    [[nodiscard]] bool can_disassemble(Address address) const noexcept {
        return options_.restrict_disassembly_to_execute_memory ? image_->is_executable(address) : image_->is_mapped(address);
    }

    /// Applies EntryPointAnalyzer's separate Respect Execute Flag rule to a newly supplied entry seed.
    /// @param address Candidate entry seed supplied by the block-added event.
    /// @return True when the analyzer option permits the seed; downstream direct flow still follows the Disassembler policy.
    [[nodiscard]] bool can_disassemble_entry_seed(Address address) const noexcept {
        return options_.respect_execute_flag ? image_->is_executable(address) : image_->is_mapped(address);
    }

    /// Decodes and records one instruction only when its full extent fits the current Listing.
    /// @param address Preferred virtual address that must satisfy the program Disassembler policy.
    /// @return True when a new non-overlapping instruction and its references are committed; false for an invalid,
    /// duplicate, offcut, or overlapping candidate.
    /// @remarks Normal listings reuse one ordered-map lookup to reject both predecessor offcuts and a later code unit
    /// inside the decoded extent. Permissive test insertions use the exact overlap index fallback.
    [[nodiscard]] bool disassemble(Address address) {
        const auto next_instruction = instructions_.lower_bound(address);
        if (instruction_code_units_non_overlapping_) {
            if (next_instruction != instructions_.end() && next_instruction->first == address) {
                return false;
            }
            if (next_instruction != instructions_.begin()) {
                const auto previous_instruction = std::prev(next_instruction);
                const auto previous_end = instruction_end(previous_instruction->first,
                                                          previous_instruction->second.instruction.length);
                if (previous_end && address <= *previous_end) {
                    return false;
                }
            }
        } else if (instruction_range_overlaps(address, address)) {
            // Direct test insertion may create nested overlaps, so the nearest predecessor is not enough to reject
            // every offcut in that deliberately permissive context.
            return false;
        }
        const auto decoded = decode(address);
        if (!decoded) {
            return false;
        }
        const auto decoded_end = instruction_end(decoded->address, decoded->length);
        if (!decoded_end) {
            return false;
        }
        if (instruction_code_units_non_overlapping_) {
            if (next_instruction != instructions_.end() && next_instruction->first <= *decoded_end) {
                // Ghidra's Listing rejects a decoded instruction that would consume bytes starting in another unit.
                return false;
            }
        } else if (instruction_range_overlaps(address, *decoded_end)) {
            return false;
        }
        return define_instruction(*decoded);
    }

    /// Follows local branches and fall-through before visiting deferred call targets, reusing completed expansions.
    /// Ghidra's entry-point disassembler can reach concrete call destinations; the resulting function bodies still
    /// apply their own call-boundary rules when ranges are constructed. Imported IAT slots remain external data even
    /// when a malformed or packed PE maps them inside an executable section.
    /// @param seed Address at which the flow worklist begins.
    /// @param cancellation Optional cooperative stop signal checked at bounded intervals inside large flows.
    /// @param progress_handler Optional per-seed observer called periodically and once when a traversal stops.
    /// @param instruction_handler Optional observer called once for each newly inserted instruction in this traversal.
    /// @param reparse_existing_instructions Re-decode existing code reached inside a new flow block without
    /// repeating its Listing or reference mutations, matching Ghidra's parse-before-commit disassembly phases.
    /// @return Number of instructions newly decoded by this seed before completion, cancellation, or the work limit.
    /// @remarks Decode observers run in queue order before each bounded InstructionSet is committed. The native
    /// commit walk follows the tested fall-through-first and address-sorted branch ordering from Ghidra's
    /// `InstructionSet.BlockIterator`; sets are limited to Ghidra's 2048-instruction batch size. It does not yet
    /// recreate every Java block-start, parse-conflict, or flow-context rule. Observer exceptions propagate; already
    /// committed code remains in the context while incomplete flow-expansion marks stay unset.
    /// Starts a fresh visit epoch for one Ghidra `Disassembler.disassemble(startAddr)` queue.
    [[nodiscard]] std::uint64_t begin_flow_visit_generation() {
        std::uint64_t generation = ++flow_visit_generation_;
        if (generation == 0U) {
            // Epoch wrap is practically unreachable, but clearing marks keeps the visited invariant exact.
            for (auto& [address, instruction] : instructions_) {
                static_cast<void>(address);
                instruction.last_flow_visit_generation = 0U;
            }
            generation = ++flow_visit_generation_;
        }
        return generation;
    }

    [[nodiscard]] std::size_t disassemble_flow(Address seed, CancellationToken* cancellation = nullptr,
                                               const DisassemblyFlowProgressHandler& progress_handler = {},
                                               const DisassemblyFlowInstructionHandler& instruction_handler = {},
                                               bool reparse_existing_instructions = false) {
        if (total_disassembled_ >= options_.maximum_disassembly_instructions) {
            // The shared cap makes further work impossible; avoid allocating a queue for every remaining seed.
            return 0U;
        }
        const auto seed_instruction = instructions_.find(seed);
        if (reparse_existing_instructions && seed_instruction != instructions_.end()) {
            // EntryPointAnalyzer passes an AddressSet to Disassembler.disassemble(). Its outer loop starts a queue
            // only when getUndefinedDataAt(seed) succeeds, so an existing Listing instruction is skipped as a root.
            // Existing instructions can still be parsed again when another queue reaches them inside a new block.
            repair_pending_function_bodies();
            return 0U;
        }
        if (seed_instruction != instructions_.end() && seed_instruction->second.flow_expanded &&
            !reparse_existing_instructions) {
            // A prior completed walk already explored every outgoing edge from this seed and its reachable nodes.
            repair_pending_function_bodies();
            return 0U;
        }
        struct PendingInstruction final {
            sleigh_runtime::Instruction instruction;
            bool has_indirect_control_transfer_pcode{};
            std::uint64_t last_flow_visit_generation{};
        };
        struct FlowWorkItem final {
            Address address{};
            bool starts_block{};
        };
        constexpr std::size_t ghidra_instruction_set_size_limit = 2048U;
        const std::size_t remaining_instruction_budget = options_.maximum_disassembly_instructions - total_disassembled_;

        // Ghidra parses an InstructionSet before CodeManager commits its blocks. Keep only one bounded set of
        // decoded prototypes provisional so decode callbacks retain queue order, then commit references and code in
        // the separate fall-through-first InstructionSet.BlockIterator order below.
        std::map<Address, PendingInstruction> pending_instructions;
        std::deque<FlowWorkItem> work{{seed, true}};
        // Ghidra's DisassemblerQueue keeps flows carried from prior InstructionSets in priorityQueue and flows
        // discovered inside the active set in currentBranchQueue. It sorts by flow type and then destination within
        // each queue, while the active block's ordinary fall-through continues immediately ahead of both queues.
        std::set<Address> priority_branch_targets;
        std::set<Address> current_branch_targets;
        std::set<Address> priority_call_fallthroughs;
        std::set<Address> current_call_fallthroughs;
        std::set<Address> deferred_call_targets;
        std::unordered_set<Address> rejected_addresses;
        std::vector<Address> expanded_addresses;
        std::vector<Address> instruction_set_expanded_addresses;
        std::optional<Address> instruction_set_seed;
        std::size_t decoded_count = 0;
        std::size_t committed_count = 0;
        std::uint64_t addresses_examined = 0U;
        bool cancellation_requested = false;
        bool work_limit_reached = false;
        bool progress_handler_available = static_cast<bool>(progress_handler);
        auto last_progress_report = std::chrono::steady_clock::now();
        // Ghidra creates a DisassemblerQueue for each undefined start address handled by its outer AddressSet
        // loop. Sharing a visited epoch across analyzer seeds suppresses valid reparses by later seed queues.
        const std::uint64_t visit_generation = begin_flow_visit_generation();

        /// Keeps progress checkpoints coarse and contains adapter exceptions inside the diagnostic boundary.
        const auto publish_progress = [&](bool finished, bool cancelled) {
            if (!progress_handler_available) {
                return;
            }
            try {
                progress_handler(DisassemblyFlowProgress{addresses_examined, decoded_count,
                                                          work.size() + priority_branch_targets.size() +
                                                              current_branch_targets.size() +
                                                              priority_call_fallthroughs.size() +
                                                              current_call_fallthroughs.size() +
                                                             deferred_call_targets.size(),
                                                         finished, cancelled});
                last_progress_report = std::chrono::steady_clock::now();
            } catch (...) {
                progress_handler_available = false;
            }
        };

        const auto pending_overlaps = [&pending_instructions](Address start, Address end) {
            const auto next = pending_instructions.lower_bound(start);
            if (next != pending_instructions.end() && next->first <= end) {
                return true;
            }
            if (next != pending_instructions.begin()) {
                const auto previous = std::prev(next);
                const auto previous_end = instruction_end(previous->first, previous->second.instruction.length);
                if (previous_end && *previous_end >= start) {
                    return true;
                }
            }
            return false;
        };
        const auto overlaps_defined_data = [this](Address start, Address end) {
            auto candidate = data_.lower_bound(start);
            if (candidate != data_.begin()) {
                const auto previous = std::prev(candidate);
                const auto previous_end = checked_add(previous->first,
                                                      static_cast<std::uint64_t>(previous->second.size - 1U));
                if (previous_end && *previous_end >= start) {
                    return true;
                }
            }
            candidate = data_.lower_bound(start);
            return candidate != data_.end() && candidate->first <= end;
        };

        const auto flush_instruction_set = [&]() {
            if (pending_instructions.empty()) {
                instruction_set_expanded_addresses.clear();
                instruction_set_seed.reset();
                return;
            }
            if (!instruction_set_seed) {
                instruction_set_seed = instruction_set_expanded_addresses.empty()
                                           ? pending_instructions.begin()->first
                                           : instruction_set_expanded_addresses.front();
            }

            // Within a set, CodeManager visits the InstructionSet.BlockIterator graph: continue through a block's
            // fall-through first, then visit its address-sorted branch flows. A CALL target is deliberately excluded
            // here because Ghidra queues it for a later InstructionSet; its return site is a branch flow in this set.
            std::deque<Address> commit_work{*instruction_set_seed};
            std::set<Address> commit_branch_targets;
            std::unordered_set<Address> committed_addresses;
            committed_addresses.reserve(pending_instructions.size());
            while (!commit_work.empty() || !commit_branch_targets.empty() ||
                   committed_addresses.size() < pending_instructions.size()) {
                if (commit_work.empty()) {
                    if (!commit_branch_targets.empty()) {
                        commit_work.push_back(*commit_branch_targets.begin());
                        commit_branch_targets.erase(commit_branch_targets.begin());
                    } else {
                        const auto next_uncommitted = std::find_if(
                            instruction_set_expanded_addresses.begin(), instruction_set_expanded_addresses.end(),
                            [&committed_addresses](Address address) { return !committed_addresses.contains(address); });
                        const Address fallback = next_uncommitted != instruction_set_expanded_addresses.end()
                                                     ? *next_uncommitted
                                                     : pending_instructions.begin()->first;
                        commit_work.push_back(fallback);
                    }
                }
                const Address address = commit_work.front();
                commit_work.pop_front();
                if (!pending_instructions.contains(address) || !committed_addresses.insert(address).second) {
                    continue;
                }

                auto pending_instruction = pending_instructions.find(address);
                const std::uint32_t instruction_length =
                    static_cast<std::uint32_t>(pending_instruction->second.instruction.length);
                if (!define_instruction(std::move(pending_instruction->second.instruction))) {
                    // A late Listing conflict invalidates this node; do not publish any of its outgoing edges.
                    continue;
                }
                ++committed_count;
                ++total_disassembled_;
                const auto inserted_instruction = instructions_.find(address);
                if (inserted_instruction == instructions_.end()) {
                    continue;
                }
                if (instruction_handler) {
                    instruction_handler(address, instruction_length);
                }

                const auto& flow = inserted_instruction->second.instruction.flow;
                const auto outgoing_kind = reference_kind(flow.kind);
                const bool is_call_flow = outgoing_kind && is_call_reference(*outgoing_kind);
                if (!is_call_flow && has_concrete_decoded_flow_target(inserted_instruction->second)) {
                    const auto target = concrete_target(*this, flow.target);
                    if (target && pending_instructions.contains(*target) && !is_external_iat_address(*target)) {
                        commit_branch_targets.insert(*target);
                    }
                }
                if (flow.has_fallthrough || flow.kind == sleigh_runtime::FlowKind::none) {
                    if (const auto next = checked_add(address, inserted_instruction->second.instruction.length);
                        next && pending_instructions.contains(*next)) {
                        if (is_call_flow) {
                            // Ghidra records call return sites among the set's address-sorted branch flows.
                            commit_branch_targets.insert(*next);
                        } else {
                            // Ordinary block fall-through is placed at the front of InstructionSet.BlockIterator.
                            commit_work.push_front(*next);
                        }
                    }
                }
            }

            // Parsing can visit pre-existing code between newly decoded nodes. Restore the parse epoch after the
            // commit walk so later queue entries still recognize those nodes as already visited in this traversal.
            for (const Address address : instruction_set_expanded_addresses) {
                if (const auto instruction = instructions_.find(address); instruction != instructions_.end()) {
                    instruction->second.last_flow_visit_generation = visit_generation;
                }
            }
            pending_instructions.clear();
            instruction_set_expanded_addresses.clear();
            instruction_set_seed.reset();
        };

        // Ghidra's instructionSetAddedToProgram() moves every unprocessed non-call flow from the current set into the
        // priority queue. Keep branch and call-return flow categories separate because the queue comparator orders
        // BRANCH before CALL_FALLTHROUGH, and the entire prior-set queue outranks current-set flows.
        const auto promote_current_set_flows = [&]() {
            priority_branch_targets.insert(current_branch_targets.begin(), current_branch_targets.end());
            current_branch_targets.clear();
            priority_call_fallthroughs.insert(current_call_fallthroughs.begin(), current_call_fallthroughs.end());
            current_call_fallthroughs.clear();
        };

        while ((!work.empty() || !priority_branch_targets.empty() || !current_branch_targets.empty() ||
                !priority_call_fallthroughs.empty() || !current_call_fallthroughs.empty() ||
                !deferred_call_targets.empty()) &&
               decoded_count < remaining_instruction_budget) {
                const bool ordered_call_set_starts = work.empty() && priority_branch_targets.empty() &&
                                                     current_branch_targets.empty() &&
                                                     priority_call_fallthroughs.empty() &&
                                                     current_call_fallthroughs.empty() &&
                                                     !deferred_call_targets.empty();
                if (!pending_instructions.empty() &&
                    (pending_instructions.size() >= ghidra_instruction_set_size_limit || ordered_call_set_starts)) {
                    if (pending_instructions.size() >= ghidra_instruction_set_size_limit && !work.empty()) {
                        // Ghidra terminates the current InstructionBlock at the set limit and queues its fallthrough
                        // as a new PRIORITY block start in the next InstructionSet.
                        work.front().starts_block = true;
                    }
                    flush_instruction_set();
                    promote_current_set_flows();
                }
                if (cancellation != nullptr && (addresses_examined % 256U) == 0U && cancellation->is_cancelled()) {
                    cancellation_requested = true;
                    break;
                }
                if (work.empty()) {
                    // Ghidra drains the entire prior-set priorityQueue before currentBranchQueue. Within each queue,
                    // BRANCH destinations precede CALL_FALLTHROUGH destinations and are address ordered.
                    if (!priority_branch_targets.empty()) {
                        work.push_back(FlowWorkItem{*priority_branch_targets.begin(), true});
                        priority_branch_targets.erase(priority_branch_targets.begin());
                    } else if (!priority_call_fallthroughs.empty()) {
                        work.push_back(FlowWorkItem{*priority_call_fallthroughs.begin(), true});
                        priority_call_fallthroughs.erase(priority_call_fallthroughs.begin());
                    } else if (!current_branch_targets.empty()) {
                        work.push_back(FlowWorkItem{*current_branch_targets.begin(), true});
                        current_branch_targets.erase(current_branch_targets.begin());
                    } else if (!current_call_fallthroughs.empty()) {
                        work.push_back(FlowWorkItem{*current_call_fallthroughs.begin(), true});
                        current_call_fallthroughs.erase(current_call_fallthroughs.begin());
                    } else {
                        work.push_back(FlowWorkItem{*deferred_call_targets.begin(), true});
                        deferred_call_targets.erase(deferred_call_targets.begin());
                    }
                }
                const FlowWorkItem work_item = work.front();
                work.pop_front();
                const Address address = work_item.address;
                ++addresses_examined;
                const auto progress_now = std::chrono::steady_clock::now();
                if (progress_handler_available &&
                    ((addresses_examined % 4096U) == 0U ||
                     progress_now - last_progress_report >= std::chrono::seconds{1})) {
                    publish_progress(false, false);
                }
                auto existing_instruction = instructions_.find(address);
                auto pending_instruction = pending_instructions.find(address);
                std::optional<sleigh_runtime::Instruction> existing_block_start_decode;
                if (existing_instruction != instructions_.end()) {
                    const bool reparses_existing_fallthrough = reparse_existing_instructions &&
                                                               !work_item.starts_block &&
                                                               pending_instruction == pending_instructions.end();
                    if (existing_instruction->second.last_flow_visit_generation == visit_generation &&
                        !reparses_existing_fallthrough) {
                        continue;
                    }
                    existing_instruction->second.last_flow_visit_generation = visit_generation;
                    if (reparse_existing_instructions && work_item.starts_block) {
                        // Ghidra parses a prototype to compare a new block start with the existing Listing unit, then
                        // silently terminates the block when it matches. Only a fall-through continuation inside a
                        // non-empty new block reaches the later parse callback for an existing instruction.
                        auto parsed_block_start = decode(address);
                        const auto& prior = existing_instruction->second.instruction;
                        if (parsed_block_start && parsed_block_start->address == address &&
                            parsed_block_start->length == prior.length && parsed_block_start->bytes == prior.bytes &&
                            parsed_block_start->flow.kind == prior.flow.kind &&
                            parsed_block_start->flow.target == prior.flow.target &&
                            parsed_block_start->flow.has_fallthrough == prior.flow.has_fallthrough &&
                            parsed_block_start->flow.terminal == prior.flow.terminal &&
                            parsed_block_start->pcode == prior.pcode) {
                            continue;
                        }
                        if (parsed_block_start) {
                            existing_block_start_decode = std::move(*parsed_block_start);
                        }
                    }
                    if (existing_instruction->second.flow_expanded && !reparse_existing_instructions) {
                        continue;
                    }
                } else if (pending_instruction != pending_instructions.end()) {
                    if (pending_instruction->second.last_flow_visit_generation == visit_generation) {
                        continue;
                    }
                    pending_instruction->second.last_flow_visit_generation = visit_generation;
                } else if (rejected_addresses.contains(address)) {
                    // Invalid or non-executable targets can recur through many branch edges in the same flow.
                    continue;
                }
                const bool was_present = existing_instruction != instructions_.end() ||
                                         pending_instruction != pending_instructions.end();
                if (!can_disassemble(address)) {
                    // Validate each queued address once here; edge creation omits the duplicate enqueue-time region
                    // lookup, while decode still reports its own checked memory failure for accepted regions.
                    rejected_addresses.insert(address);
                    continue;
                }
                if (decoded_count >= remaining_instruction_budget) {
                    work_limit_reached = true;
                    break;
                }
                if (!was_present) {
                    if (instruction_range_overlaps(address, address) || pending_overlaps(address, address)) {
                        rejected_addresses.insert(address);
                        continue;
                    }
                    auto decoded_instruction = decode(address);
                    if (!decoded_instruction || decoded_instruction->address != address) {
                        // A failed decode is stable during this flow and should not be retried for duplicate edges.
                        rejected_addresses.insert(address);
                        continue;
                    }
                    const auto decoded_end = instruction_end(decoded_instruction->address, decoded_instruction->length);
                    if (!decoded_end || instruction_range_overlaps(address, *decoded_end) ||
                        pending_overlaps(address, *decoded_end) || overlaps_defined_data(address, *decoded_end)) {
                        rejected_addresses.insert(address);
                        continue;
                    }
                    const bool has_indirect_control_transfer_pcode = std::ranges::any_of(
                        decoded_instruction->pcode, [](const sleigh_runtime::PcodeOp& operation) {
                            return operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                                   operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
                        });
                    auto [inserted, was_inserted] = pending_instructions.emplace(
                        address, PendingInstruction{std::move(*decoded_instruction),
                                                    has_indirect_control_transfer_pcode, visit_generation});
                    if (!was_inserted) {
                        rejected_addresses.insert(address);
                        continue;
                    }
                    pending_instruction = inserted;
                    ++decoded_count;
                    if (!instruction_set_seed) {
                        instruction_set_seed = address;
                    }
                    instruction_set_expanded_addresses.push_back(address);
                    // Ghidra reports parse progress before the InstructionSet is added to the program Listing.
                    report_disassembly_instruction_trace(
                        address, static_cast<std::uint32_t>(pending_instruction->second.instruction.length));
                }
                else if (existing_instruction != instructions_.end() && reparse_existing_instructions &&
                         pending_instruction == pending_instructions.end()) {
                    // Ghidra reports a parse callback for an existing instruction only when a new non-empty
                    // InstructionBlock reaches it as a fall-through continuation. A matching block start was
                    // handled silently above. Stage the continuation decode provisionally so its flow can be
                    // followed, then let define_instruction reject the duplicate during commit without mutations.
                    std::optional<sleigh_runtime::Instruction> reparsed_instruction;
                    if (existing_block_start_decode) {
                        reparsed_instruction = std::move(existing_block_start_decode);
                    } else if (auto decoded_existing = decode(address)) {
                        reparsed_instruction = std::move(*decoded_existing);
                    }
                    if (reparsed_instruction && reparsed_instruction->address == address &&
                        reparsed_instruction->length == existing_instruction->second.instruction.length &&
                        !pending_overlaps(address, address)) {
                        const bool has_indirect_control_transfer_pcode = std::ranges::any_of(
                            reparsed_instruction->pcode, [](const sleigh_runtime::PcodeOp& operation) {
                                return operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                                       operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
                            });
                        auto [inserted, was_inserted] = pending_instructions.emplace(
                            address, PendingInstruction{std::move(*reparsed_instruction),
                                                        has_indirect_control_transfer_pcode, visit_generation});
                        if (was_inserted) {
                            pending_instruction = inserted;
                            if (!instruction_set_seed) {
                                instruction_set_seed = address;
                            }
                            instruction_set_expanded_addresses.push_back(address);
                            report_disassembly_instruction_trace(
                                address, static_cast<std::uint32_t>(pending_instruction->second.instruction.length));
                        }
                    }
                }
                expanded_addresses.push_back(address);
                const sleigh_runtime::Instruction* instruction = nullptr;
                bool has_concrete_flow_target = false;
                if (pending_instruction != pending_instructions.end()) {
                    instruction = &pending_instruction->second.instruction;
                    has_concrete_flow_target = instruction->flow.target.has_value() &&
                                               !pending_instruction->second.has_indirect_control_transfer_pcode;
                } else if (existing_instruction != instructions_.end()) {
                    instruction = &existing_instruction->second.instruction;
                    has_concrete_flow_target = has_concrete_decoded_flow_target(existing_instruction->second);
                }
                if (instruction == nullptr) {
                    continue;
                }
                const auto& flow = instruction->flow;
                const auto outgoing_kind = reference_kind(flow.kind);
                const bool is_call_flow = outgoing_kind && is_call_reference(*outgoing_kind);
                if (has_concrete_flow_target) {
                    const auto target = concrete_target(*this, flow.target);
                    if (target && !is_external_iat_address(*target)) {
                        if (is_call_flow) {
                            // Ghidra places direct calls in the final ordered-seed tier.
                            deferred_call_targets.insert(*target);
                        } else {
                            current_branch_targets.insert(*target);
                        }
                    }
                }
                if (flow.has_fallthrough || flow.kind == sleigh_runtime::FlowKind::none) {
                    if (const auto next = checked_add(address, instruction->length); next) {
                        if (is_call_flow) {
                            // Ghidra defers the return site behind all non-call branch flows.
                            current_call_fallthroughs.insert(*next);
                        } else {
                            work.push_back(FlowWorkItem{*next, false});
                        }
                    }
                }
            }

        const bool incomplete = cancellation_requested || work_limit_reached || !work.empty() ||
                                !priority_branch_targets.empty() || !current_branch_targets.empty() ||
                                !priority_call_fallthroughs.empty() || !current_call_fallthroughs.empty() ||
                                !deferred_call_targets.empty();
        flush_instruction_set();
        std::sort(expanded_addresses.begin(), expanded_addresses.end());
        expanded_addresses.erase(std::unique(expanded_addresses.begin(), expanded_addresses.end()),
                                 expanded_addresses.end());
        if (!incomplete) {
            for (const Address address : expanded_addresses) {
                if (const auto instruction = instructions_.find(address); instruction != instructions_.end()) {
                    instruction->second.flow_expanded = true;
                }
            }
        }
        if (addresses_examined != 0U || cancellation_requested || work_limit_reached) {
            publish_progress(true, cancellation_requested);
        }
        if (!incomplete) {
            // Bodies are refreshed only after this seed's reachable instructions are all committed, avoiding partial
            // function-change events while the worklist can still discover additional fall-through successors.
            repair_pending_function_bodies();
        }
        return committed_count;
    }

    /// Commits one decoded instruction when its bytes are free of data and duplicate code starts.
    /// @param instruction Decoded instruction facts whose inclusive address range must fit the address space.
    /// @return True when the instruction is inserted; false when it is invalid, overlaps data, or duplicates a start.
    /// @sideeffects Updates instruction and reference indexes and emits a `code_added` event on insertion.
    /// @remarks The data map is non-overlapping, so ordered neighbors preserve exact overlap rejection without a full
    /// map scan for every instruction decoded from address-table targets. Normal flow disassembly rejects instruction
    /// offcuts, while direct insertion remains permissive for overlapping code units. Compact benchmark mode records
    /// the p-code predicates required by flow and Reference before releasing p-code storage.
    [[nodiscard]] bool define_instruction(sleigh_runtime::Instruction instruction) {
        MutationScope mutation{*this, "instruction"};
        if (instruction.length == 0 || !instruction_end(instruction.address, instruction.length)) {
            return false;
        }
        const Address instruction_end_address = *instruction_end(instruction.address, instruction.length);
        const auto first_at_or_after_start = data_.lower_bound(instruction.address);
        if (first_at_or_after_start != data_.begin()) {
            const auto previous = std::prev(first_at_or_after_start);
            const auto previous_end = checked_add(previous->first,
                                                 static_cast<std::uint64_t>(previous->second.size - 1U));
            if (previous_end && *previous_end >= instruction.address) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }
        for (auto candidate = first_at_or_after_start;
             candidate != data_.end() && candidate->first <= instruction_end_address; ++candidate) {
            const auto data_end = checked_add(candidate->first, static_cast<std::uint64_t>(candidate->second.size - 1U));
            if (data_end && candidate->first <= instruction_end_address && instruction.address <= *data_end) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }
        if (instructions_.contains(instruction.address)) {
            mutation.finish("duplicate_noop");
            return false;
        }
        // Keep the two listing predicates required by downstream flow and Reference logic before optionally dropping
        // the expensive p-code vector. This is benchmark-only compaction; production defaults retain full p-code.
        const bool has_load_store_pcode = std::ranges::any_of(
            instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
                return operation.opcode == sleigh_runtime::PcodeOpcode::load ||
                       operation.opcode == sleigh_runtime::PcodeOpcode::store;
            });
        const bool has_indirect_control_transfer_pcode = std::ranges::any_of(
            instruction.pcode, [](const sleigh_runtime::PcodeOp& operation) {
                return operation.opcode == sleigh_runtime::PcodeOpcode::branch_ind ||
                       operation.opcode == sleigh_runtime::PcodeOpcode::call_ind;
            });
        const Address address = instruction.address;
        const auto kind = reference_kind(instruction.flow.kind);
        auto [inserted_instruction, inserted] =
            instructions_.emplace(address, InstructionRecord{std::move(instruction), {}});
        if (!inserted) {
            mutation.finish("duplicate_noop");
            return false;
        }
        inserted_instruction->second.has_load_store_pcode = has_load_store_pcode;
        inserted_instruction->second.has_indirect_control_transfer_pcode = has_indirect_control_transfer_pcode;
        if (inserted_instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_branch) {
            try {
                if (indirect_branch_addresses_.size() < maximum_indirect_branch_index_entries) {
                    indirect_branch_addresses_.insert(address);
                } else if (!indirect_branch_addresses_.contains(address)) {
                    // Preserve exact results when the sparse address budget is reached rather than truncating targets.
                    indirect_branch_index_complete_ = false;
                }
            } catch (...) {
                // The derived lookup must not turn a valid canonical code insertion into an allocation failure.
                indirect_branch_index_complete_ = false;
            }
        }
        queue_function_body_repairs(address);
        if (instruction_code_units_non_overlapping_) {
            // The insertion iterator exposes both neighbors without another tree search. Direct insertion remains
            // permissive, so mark malformed overlaps and let later data checks build the exact page index.
            const auto next = std::next(inserted_instruction);
            bool overlaps_existing_code = next != instructions_.end() && next->first <= instruction_end_address;
            if (!overlaps_existing_code && inserted_instruction != instructions_.begin()) {
                const auto previous = std::prev(inserted_instruction);
                const auto previous_end = instruction_end(previous->first, previous->second.instruction.length);
                overlaps_existing_code = previous_end && *previous_end >= address;
            }
            instruction_code_units_non_overlapping_ = !overlaps_existing_code;
        }
        // The index is normally absent; if a caller inserts direct code after the first overlap query, keep later
        // exact checks synchronized with this append-only listing.
        if (instruction_overlap_index_built_) {
            add_instruction_range_to_overlap_index(address, instruction_end_address);
        }
        // Shared Return callbacks can be queued behind a later synchronous Reference decode. Retaining the code
        // mutation sequence lets event-scoped scans reconstruct the Listing that existed when their callback fired.
        inserted_instruction->second.code_added_sequence = next_event_sequence_;
        // Reference can discover an unowned code target and defer its disassembly; retain that provenance so a later
        // analyzer DATA edge can receive its source follow-up without replaying old code from other producers.
        inserted_instruction->second.code_added_by_reference = active_analyzer_name_ == "Reference";
        // Instructions are never erased from the listing, so this counter remains exact without rescanning the map.
        instruction_byte_count_ += inserted_instruction->second.instruction.bytes.size();
        if (const auto pending = pending_reference_indices_by_source_.find(address);
            pending != pending_reference_indices_by_source_.end()) {
            // Relations can arrive from provider metadata before code decoding; preserve them in the same outgoing
            // index used by flow repair so later overrides never need to scan the global reference vector.
            inserted_instruction->second.reference_indices = std::move(pending->second);
            pending_reference_indices_by_source_.erase(pending);
        }
        emit(EventKind::code_added, address, false, std::nullopt, false, nullptr, instruction_end_address);
        // CodeManager.addReferencesForInstruction creates default memory operand references as part of Listing
        // disassembly, before the separately scheduled OperandReferenceAnalyzer runs. Preserve that write/read
        // evidence here so entry-point disassembly has the same immediate side effects on a cold analysis.
        if (inserted_instruction->second.instruction.mnemonic != "LEA") {
            const auto& decoded = inserted_instruction->second.instruction;
            const auto flow_target = has_concrete_decoded_flow_target(inserted_instruction->second)
                                         ? concrete_target(*this, decoded.flow.target)
                                         : std::nullopt;
            for (std::size_t operand_index = 0; operand_index < decoded.operands.size(); ++operand_index) {
                const auto target = operand_memory_target(decoded, operand_index);
                if (!target || (flow_target && *target == *flow_target)) {
                    continue;
                }
                // Ghidra's operand-reference resolver preserves RefType.INDIRECTION for a pointer cell used by
                // BRANCHIND, even when the indirect destination itself is unresolved. CALLIND memory operands are
                // ordinary reads in this listing model, so keep their access and category unchanged.
                const bool indirect_branch_operand = decoded.flow.kind == sleigh_runtime::FlowKind::indirect_branch;
                const bool indirect_call_operand = decoded.flow.kind == sleigh_runtime::FlowKind::indirect_call;
                Reference operand_reference{address, *target,
                                            indirect_branch_operand ? ReferenceKind::indirection : ReferenceKind::data,
                                            operand_index, std::nullopt, FlowOverride::none, false};
                if (!indirect_branch_operand) {
                    // CALLIND consumes the pointer cell to obtain its destination. Ghidra's CodeManager records
                    // this as RefType.READ; unrelated p-code uses of the same address must not upgrade it to
                    // read_write.
                    operand_reference.access = indirect_call_operand
                                                   ? ReferenceAccess::read
                                                   : operand_reference_access(decoded, operand_index, *target);
                }
                static_cast<void>(add_reference(std::move(operand_reference)));
            }
        }
        if (kind) {
            const auto target = has_concrete_decoded_flow_target(inserted_instruction->second)
                                    ? concrete_target(*this, inserted_instruction->second.instruction.flow.target)
                                    : std::nullopt;
            if (target && is_external_iat_address(*target)) {
                // Ghidra resolves import operands through external symbols rather than local memory flow. The
                // Reference analyzer records imported calls with operand identity; retaining no computed flow here
                // avoids both decoding IAT bytes and duplicating that richer external relation.
            } else if (target && can_disassemble(*target)) {
                const auto next = checked_add(address, inserted_instruction->second.instruction.length);
                Reference reference{address, *target, *kind, std::nullopt, std::nullopt, FlowOverride::none, false};
                if (is_call_reference(*kind)) {
                    reference.fallthrough = next;
                }
                // Ghidra records the explicit conditional flow edge even when its target is also the sequential
                // fall-through address; the separate native FALL_THROUGH relation remains available for body logic.
                static_cast<void>(add_reference(std::move(reference)));
            }
            const auto next = checked_add(address, inserted_instruction->second.instruction.length);
            if (inserted_instruction->second.instruction.flow.has_fallthrough && next && can_disassemble(*next)) {
                Reference fallthrough{
                    address, *next, ReferenceKind::fallthrough, std::nullopt, std::nullopt, FlowOverride::none, false};
                static_cast<void>(add_reference(std::move(fallthrough)));
            }
        }
        if (!options_.retain_decoded_pcode) {
            std::vector<sleigh_runtime::PcodeOp>{}.swap(inserted_instruction->second.instruction.pcode);
        }
        mutation.finish("applied");
        return true;
    }

    /// Creates a one-byte function boundary without inventing Listing instruction evidence.
    /// @param entry Mapped executable procedure entry that has not already been claimed by a function.
    /// @param name Optional imported or pattern-provided spelling used as the initial primary function name.
    /// @param analysis_provenance Stable source label persisted with the created function.
    /// @param undefined Whether the function is inferred rather than established by a stronger source.
    /// @return True when a placeholder was inserted; false for an existing function or an invalid/conflicting entry.
    /// @sideeffects Adds a one-byte body to the function indexes and emits one function-added event without decoding.
    /// @remarks PDB import and Function Start Search use placeholders when later callbacks own code discovery or a
    /// candidate instruction would overlap an existing Listing code unit.
    [[nodiscard]] bool create_function_placeholder(Address entry, std::string name = {},
                                                   std::string analysis_provenance = {}, bool undefined = false) {
        MutationScope mutation{*this, "function"};
        if (functions_.contains(entry)) {
            mutation.finish("duplicate_noop");
            return false;
        }
        // Native PE addresses are already normalized, but invalid executable entries and instruction offcuts must
        // retain CreateFunctionCmd's rejection behavior before an address-set placeholder can claim them.
        if (!image_->is_executable(entry) || is_instruction_offcut(*this, entry)) {
            mutation.finish("overlap_rejected");
            return false;
        }
        if (!options_.allow_shared_function_body && function_containing(entry) != nullptr) {
            mutation.finish("overlap_rejected");
            return false;
        }
        // The ordered predecessor detects interior bytes of a data unit without scanning the data map per PDB record.
        auto data = data_.upper_bound(entry);
        if (data != data_.begin()) {
            --data;
            if (data->second.size != 0U) {
                const auto data_end = checked_add(data->first, static_cast<std::uint64_t>(data->second.size - 1U));
                if (data_end && entry <= *data_end) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
        }

        Function function{entry, name.empty() ? address_name(entry) : std::move(name), {entry}, {}, {}, false, false};
        function.undefined = undefined;
        function.analysis_provenance = std::move(analysis_provenance);
        function.body_ranges = {AddressRange{entry, entry}};
        // The body is a listing boundary, not decoded code; leave instruction_starts empty until an analyzer decodes it.
        const auto inserted = functions_.emplace(entry, std::move(function)).first;
        function_entry_index_.emplace(entry, std::addressof(inserted->second));
        add_function_body_index(entry, function_body_index_pages(inserted->second));
        emit(EventKind::function_added, entry);
        mutation.finish("applied");
        return true;
    }

    /// Creates a compact low-confidence function body directly from persisted Listing boundaries without decoding PE bytes.
    /// @param entry First instruction address in the body.
    /// @param body_end Inclusive end of the final instruction in a contiguous persisted instruction run.
    /// @param analysis_provenance Stable source label such as `inferred` or `coverage-fallback`.
    /// @param rejection_reason Optional bounded diagnostic string populated when the candidate is rejected.
    /// @param undefined Whether the owner is classified as an undefined function. The Undefined Function Coverage
    ///        analyzer sets this for both inferred and residual fallback owners; callers may pass false for other
    ///        coverage-only bookkeeping owners.
    /// @return True when a new body owner is indexed; false when a duplicate, existing owner, non-executable boundary,
    ///         or instruction offcut blocks it.
    /// @sideeffects Adds one function and its exact range to the context's body index and emits a function-added event.
    /// @remarks `body` retains only the entry byte. The exact address-set remains in `body_ranges`, so a large
    /// contiguous uncovered run does not allocate one tree node per byte. Pinned project ownership answers may lag
    /// current-run mutations, so this method always checks the live context and rejects any overlapping body range.
    [[nodiscard]] bool create_project_coverage_function(Address entry, Address body_end,
                                                        std::string analysis_provenance,
                                                        std::string* rejection_reason,
                                                        bool undefined) {
        if (entry > body_end) {
            MutationScope mutation{*this, "function"};
            if (rejection_reason != nullptr)
                *rejection_reason = "invalid_range";
            mutation.finish("invalid_range");
            return false;
        }
        return create_project_coverage_function(entry, std::vector<AddressRange>{{entry, body_end}}, {},
                                                std::move(analysis_provenance), rejection_reason, undefined);
    }

    /// Creates a low-confidence function from exact discontiguous instruction ranges without decoding PE bytes.
    /// @param entry Function entry instruction address.
    /// @param body_ranges Exact inclusive instruction ranges reachable from the selected entry.
    /// @param instruction_starts Exact starts used to verify persisted and current-run body ownership in batches.
    /// @param analysis_provenance Stable source label such as `inferred` or `coverage-fallback`.
    /// @param rejection_reason Optional bounded diagnostic populated when the candidate is rejected.
    /// @param undefined Whether this owner is classified as an undefined function.
    /// @return True when a new function body owner is indexed; false when invalid, duplicated, or overlapping.
    /// @sideeffects Adds one function owner and its exact ranges to the context body index and emits one event.
    /// @remarks Persisted owner checks are batched to 512 instruction starts. The caller retains only one bounded
    /// candidate CFG at a time; current-run function ownership is checked against the live range index.
    [[nodiscard]] bool create_project_coverage_function(Address entry, std::vector<AddressRange> body_ranges,
                                                        std::span<const Address> instruction_starts,
                                                        std::string analysis_provenance,
                                                        std::string* rejection_reason,
                                                        bool undefined,
                                                        bool allow_shared_undefined_body = false) {
        MutationScope mutation{*this, "function"};
        const auto reject = [&](std::string_view reason) {
            if (rejection_reason != nullptr)
                *rejection_reason = reason;
            mutation.finish(reason);
            return false;
        };
        if (body_ranges.empty())
            return reject("empty_body");
        if (functions_.contains(entry))
            return reject("duplicate_entry");
        if (is_instruction_offcut(*this, entry))
            return reject("instruction_offcut");
        std::ranges::sort(body_ranges, {}, &AddressRange::start);
        std::vector<AddressRange> normalized;
        normalized.reserve(body_ranges.size());
        for (const AddressRange range : body_ranges) {
            if (range.start > range.end)
                return reject("invalid_range");
            if (!image_->is_executable(range.start) || !image_->is_executable(range.end))
                return reject("non_executable_boundary");
            if (!normalized.empty() && range.start <= normalized.back().end)
                return reject("overlapping_body_ranges");
            if (!normalized.empty() && normalized.back().end != std::numeric_limits<Address>::max() &&
                range.start == normalized.back().end + 1U) {
                normalized.back().end = range.end;
            } else {
                normalized.push_back(range);
            }
            if (allow_shared_undefined_body ? function_body_range_has_non_undefined_owner(range.start, range.end)
                                            : function_body_overlaps_range(range.start, range.end))
                return reject("existing_function_owner");
        }
        if (!std::ranges::any_of(normalized, [entry](const AddressRange& range) { return range.contains(entry); }))
            return reject("entry_outside_body");
        if (function_containing(entry) != nullptr) {
            return reject("existing_function_owner");
        }

        std::vector<Address> checked_starts{instruction_starts.begin(), instruction_starts.end()};
        std::ranges::sort(checked_starts);
        checked_starts.erase(std::unique(checked_starts.begin(), checked_starts.end()), checked_starts.end());
        for (std::size_t base{}; base < checked_starts.size(); base += 512U) {
            const std::size_t count = std::min<std::size_t>(512U, checked_starts.size() - base);
            const std::span<const Address> batch{checked_starts.data() + base, count};
            const auto owners = project_function_owner_flags(batch);
            if (!owners)
                return reject("persisted_owner_query_failed");
            if (owners->size() != count)
                return reject("persisted_owner_query_misaligned");
            if (!allow_shared_undefined_body) {
                if (std::ranges::any_of(*owners, [](std::uint8_t owner) { return owner != 0U; }))
                    return reject("existing_function_owner");
                if (std::ranges::any_of(batch,
                                        [this](Address address) { return function_containing(address) != nullptr; }))
                    return reject("existing_function_owner");
                continue;
            }
            const auto concrete_owners = project_function_non_undefined_owner_flags(batch);
            if (!concrete_owners)
                return reject("persisted_owner_classification_query_failed");
            if (concrete_owners->size() != count)
                return reject("persisted_owner_classification_query_misaligned");
            for (std::size_t index{}; index < count; ++index) {
                const Address address = batch[index];
                if (((*owners)[index] != 0U &&
                     ((*concrete_owners)[index] != 0U || address == entry)) ||
                    function_body_has_non_undefined_owner(address) ||
                    (address == entry && function_containing(address) != nullptr))
                    return reject("existing_function_owner");
            }
        }

        // Persisted decoded Listing evidence takes precedence for function ownership. Earlier legacy callbacks can
        // create a local data annotation at one of these bytes because their fresh PE context is not hydrated with
        // the project's Listing rows. Keep that annotation intact, but do not let it block the required owner.

        Function function{entry, address_name(entry), {entry}, {}, {}, false, false};
        function.undefined = undefined;
        function.analysis_provenance = std::move(analysis_provenance);
        function.body_ranges = std::move(normalized);
        const auto inserted = functions_.emplace(entry, std::move(function)).first;
        function_entry_index_.emplace(entry, std::addressof(inserted->second));
        add_function_body_index(entry, function_body_index_pages(inserted->second));
        emit(EventKind::function_added, entry);
        mutation.finish("applied");
        return true;
    }

    /// Creates a local function using the current Listing-like instruction, flow, and body-ownership state.
    /// @param entry Proposed function entry, which must be an instruction boundary or a decodable executable address.
    /// @param name Optional preferred function name; an empty value uses the current default naming policy.
    /// @param producer Optional analyzer name recorded for the candidate decision; an empty value uses the active
    /// analyzer name or the direct-call fallback.
    /// @param work_item_index Zero-based flow-work position forwarded to bounded progress reporting.
    /// @param work_item_total Total flow-work items forwarded to bounded progress reporting; zero means unavailable.
    /// @param referring_thunk_addresses Wrapper entries already traversed during recursive thunk resolution; the
    /// collection prevents cycles and prevents a target body from reclaiming its referring wrapper.
    /// @param analysis_provenance Optional stable provenance persisted with the created function.
    /// @param undefined Whether the function is inferred rather than established by a stronger source.
    /// @return True when the function is accepted and committed; false when the candidate is duplicate, undecodable,
    /// cyclic, or rejected by body ownership.
    /// @remarks May decode the proposed entry, create a target from an already-decoded local instruction, carve an
    /// overlapping function body, and synchronously emit mutation/candidate callbacks. Observer exceptions propagate
    /// to the analyzer that invoked this operation.
    [[nodiscard]] bool create_function(Address entry, std::string name = {}, std::string producer = {},
                                       std::size_t work_item_index = 0U, std::size_t work_item_total = 0U,
                                       std::vector<Address> referring_thunk_addresses = {},
                                       SymbolSource name_source = SymbolSource::default_source,
                                       std::string analysis_provenance = {}, bool undefined = false) {
        MutationScope mutation{*this, "function"};
        if (name.empty()) {
            if (const auto exported = exported_function_name_indices_.find(entry);
                exported != exported_function_name_indices_.end()) {
                const auto& symbol = image_->exported_symbols()[exported->second];
                name = symbol.name.value_or("Ordinal_" + std::to_string(symbol.ordinal));
                name_source = SymbolSource::imported;
            }
        }
        const auto candidate_started = std::chrono::steady_clock::now();
        const std::string_view decision_producer =
            !producer.empty() ? std::string_view{producer}
                              : active_analyzer_name_.empty() ? std::string_view{"direct-create-function"}
                                                              : std::string_view{active_analyzer_name_};
        report_function_candidate_decision(entry, decision_producer, "observed", "function_creation_requested");
        // Ghidra retries thunk/function creation around overlapping-function
        // exceptions.  This guard supplies the equivalent circular-thunk
        // protection for the native recursive target-creation path.
        if (!function_creation_stack_.insert(entry).second) {
            report_function_candidate_decision(entry, decision_producer, "rejected", "recursive_creation_guard");
            mutation.finish("duplicate_noop");
            return false;
        }
        const auto cleanup_function = [this, entry](void*) { function_creation_stack_.erase(entry); };
        // unique_ptr skips a null pointer's deleter; a borrowed non-null context token guarantees stack cleanup on
        // every return path without taking ownership of the AnalysisContext itself.
        const std::unique_ptr<void, decltype(cleanup_function)> cleanup(this, cleanup_function);

        const bool entry_already_selected = functions_.contains(entry);
        // CreateFunctionCmd refuses an entry in the middle of an existing
        // instruction; accepting it would create an invalid offcut function body.
        if (is_instruction_offcut(*this, entry)) {
            report_function_candidate_decision(entry, decision_producer, "rejected", "entry_is_instruction_offcut");
            mutation.finish("overlap_rejected");
            return false;
        }
        // CreateFunctionCmd requires a code unit at the requested entry.  The
        // native disassembler may materialize it when this command is used by
        // an entry-point analyzer, but an unresolved call target must not be
        // guessed into a function by this command.
        if (!instructions_.contains(entry) && !can_disassemble(entry)) {
            report_function_candidate_decision(entry, decision_producer, "rejected",
                                               "entry_not_decodable_in_executable_memory");
            return false;
        }
        if (!instructions_.contains(entry)) {
            static_cast<void>(disassemble_flow(entry));
        }
        if (!instructions_.contains(entry)) {
            const auto candidate_instruction = decode(entry);
            std::optional<Address> candidate_end;
            if (candidate_instruction && candidate_instruction->length != 0U) {
                const Address trailing_bytes = candidate_instruction->length - 1U;
                if (trailing_bytes <= std::numeric_limits<Address>::max() - entry) {
                    candidate_end = entry + trailing_bytes;
                }
            }
            if (candidate_instruction && candidate_end && instruction_range_overlaps(entry, *candidate_end) &&
                create_function_placeholder(entry, name, analysis_provenance, undefined)) {
                // Ghidra can create the requested function boundary after its scheduled disassembly is rejected by
                // an existing code unit. Keep the boundary, but do not leave an impossible overlapping instruction.
                report_function_candidate_decision(
                    entry, decision_producer, "accepted",
                    "instruction_overlap_preserved_one_byte_function_placeholder");
                mutation.finish("applied");
                return true;
            }
            report_function_candidate_decision(entry, decision_producer, "rejected", "entry_disassembly_failed");
            return false;
        }

        const auto thunk_target = simple_thunk_target(entry);
        // An import-address-table slot names an external function but contains no local instruction stream. Ghidra
        // keeps IAT jump wrappers as ordinary local functions, so their creation must not recurse into the slot.
        const bool thunk_target_is_import = thunk_target && is_external_iat_address(*thunk_target);
        if (thunk_target && *thunk_target != entry) {
            // CreateFunctionCmd.applyTo() first follows the candidate body and subtracts overlapping owners. Only
            // after those body changes does its createFunction() path call resolveThunk(), which may recursively
            // create the referenced function. Prepare and publish that same ownership transition before recursing;
            // otherwise a nested thunk can see its leaf target still owned and silently become an ordinary function.
            const bool target_instruction_was_decoded = instructions_.contains(*thunk_target);
            const Function* target_owner_before_carve = function_containing(*thunk_target);
            std::vector<FunctionBodyInstructionIterator> candidate_body =
                follow_function_body(*this, entry, work_item_index, work_item_total,
                                     producer == "Shared Return Calls");
            std::optional<Address> candidate_carve_end;
            bool candidate_body_committed_before_thunk = false;
            if (!candidate_body.empty()) {
                std::vector<Address> candidate_starts;
                candidate_starts.reserve(candidate_body.size());
                for (const FunctionBodyInstructionIterator instruction : candidate_body) {
                    candidate_starts.push_back(instruction->first);
                }
                auto candidate_ranges = build_body_ranges(*this, candidate_starts);
                auto owner_edits = plan_rebuilt_function_body_overlap_edits(entry, candidate_ranges);
                if (body_ranges_contain_instruction(*this, candidate_ranges, entry)) {
                    for (auto& edit : owner_edits) {
                        auto& owner = functions_.at(edit.entry);
                        remove_function_body_extension_targets(owner);
                        assign_body_from_starts(*this, owner, std::move(edit.instruction_starts));
                        add_function_body_extension_targets(owner);
                        if (edit.old_pages != edit.new_pages) {
                            remove_function_body_index(edit.entry, edit.old_pages);
                            add_function_body_index(edit.entry, edit.new_pages);
                        } else {
                            update_function_body_page_overlap_cache(std::addressof(functions_.at(edit.entry)),
                                                                    edit.new_pages, true);
                        }
                    }
                    // Java's ProgramChangeRecord for the displaced owner precedes the recursively-created target's
                    // symbols/functions. Publish the same callback boundary before entering the nested command.
                    for (const auto& edit : owner_edits) {
                        emit(EventKind::function_body_changed, edit.entry);
                    }
                    candidate_body_committed_before_thunk = true;
                }
            }
            if (target_owner_before_carve != nullptr && !candidate_body.empty() &&
                std::ranges::any_of(candidate_body, [thunk_target](FunctionBodyInstructionIterator instruction) {
                    return instruction->first == *thunk_target;
                })) {
                const auto last_instruction = candidate_body.back();
                const auto candidate_end = instruction_end(last_instruction->first,
                                                           last_instruction->second.instruction.length);
                candidate_carve_end = target_owner_before_carve->entry < entry
                                          ? candidate_end
                                          : target_owner_before_carve->entry == 0U
                                                ? std::nullopt
                                                : std::optional<Address>{target_owner_before_carve->entry - 1U};
            }

            // A local target is recursively created only when its instruction was already decoded and the outer
            // CreateFunctionCmd body carve has actually released it from any prior owner.
            const Function* target_owner = function_containing(*thunk_target);
            const bool candidate_releases_owned_target = target_owner == nullptr;
            if (!functions_.contains(*thunk_target) && target_instruction_was_decoded &&
                candidate_body_committed_before_thunk && candidate_releases_owned_target && !thunk_target_is_import) {
                if (!referring_thunk_addresses.empty() &&
                    std::ranges::find(referring_thunk_addresses, entry) == referring_thunk_addresses.end()) {
                    referring_thunk_addresses.push_back(entry);
                }
                if (!create_function(*thunk_target, {}, {}, work_item_index, work_item_total,
                                     referring_thunk_addresses, SymbolSource::default_source,
                                     undefined ? analysis_provenance : std::string{}, undefined)) {
                    report_function_candidate_decision(entry, decision_producer, "rejected",
                                                       "thunk_target_function_creation_failed", *thunk_target);
                    return false;
                }
            } else if (!functions_.contains(*thunk_target) && !thunk_target_is_import) {
                const std::string_view deferred_reason =
                    !target_instruction_was_decoded
                        ? "thunk_target_instruction_not_decoded_at_creation"
                        : target_owner == nullptr ? "thunk_target_creation_not_attempted"
                                                  : "thunk_target_owned_outside_candidate_carve_interval";
                if (has_function_candidate_decision_facts_handler()) {
                    FunctionCandidateDecisionFacts facts;
                    const auto trace_address = [](Address address) { return std::format("0x{:X}", address); };
                    facts.emplace("thunk_target", trace_address(*thunk_target));
                    facts.emplace("target_instruction_decoded", target_instruction_was_decoded ? "true" : "false");
                    facts.emplace("target_owner_present", target_owner != nullptr ? "true" : "false");
                    facts.emplace("candidate_body_instruction_count", std::format("{}", candidate_body.size()));
                    facts.emplace("candidate_body_contains_target",
                                  std::ranges::any_of(candidate_body, [thunk_target](FunctionBodyInstructionIterator item) {
                                      return item->first == *thunk_target;
                                  })
                                      ? "true"
                                      : "false");
                    if (!candidate_body.empty()) {
                        facts.emplace("candidate_body_first_instruction",
                                      trace_address(candidate_body.front()->first));
                        facts.emplace("candidate_body_last_instruction",
                                      trace_address(candidate_body.back()->first));
                    }
                    if (candidate_carve_end) {
                        facts.emplace("candidate_carve_start", trace_address(entry));
                        facts.emplace("candidate_carve_end", trace_address(*candidate_carve_end));
                    }
                    facts.emplace("candidate_releases_owned_target",
                                  candidate_releases_owned_target ? "true" : "false");
                    if (target_owner != nullptr) {
                        facts.emplace("target_owner_entry", trace_address(target_owner->entry));
                        facts.emplace("target_owner_body_range_count",
                                      std::format("{}", target_owner->body_ranges.size()));
                        facts.emplace("target_owner_instruction_count",
                                      std::format("{}", target_owner->instruction_starts.size()));
                        const auto containing_range = std::ranges::find_if(
                            target_owner->body_ranges,
                            [thunk_target](const AddressRange& range) { return range.contains(*thunk_target); });
                        if (containing_range != target_owner->body_ranges.end()) {
                            facts.emplace("target_owner_range_start", trace_address(containing_range->start));
                            facts.emplace("target_owner_range_end", trace_address(containing_range->end));
                        }
                    }
                    report_function_candidate_decision_with_facts(
                        entry, decision_producer, "deferred", deferred_reason, facts,
                        target_owner == nullptr ? std::nullopt : std::optional<Address>{target_owner->entry});
                } else {
                    report_function_candidate_decision(
                        entry, decision_producer, "deferred", deferred_reason,
                        target_owner == nullptr ? std::nullopt : std::optional<Address>{target_owner->entry});
                }
            }
        }
        const bool has_resolved_local_thunk_target =
            thunk_target && *thunk_target != entry && !thunk_target_is_import && functions_.contains(*thunk_target);

        // CreateFunctionCmd passes the complete followed body to CreateThunkFunctionCmd. Keep the wrapper's
        // fall-through instructions and terminal jump even when the thunk target is already decoded; the target
        // function entry is the flow-walk barrier that prevents its body from being absorbed.
        std::vector<FunctionBodyInstructionIterator> discovered =
            follow_function_body(*this, entry, work_item_index, work_item_total,
                                 producer == "Shared Return Calls");
        if (discovered.empty()) {
            discovered.push_back(instructions_.find(entry));
        }
        if (!has_resolved_local_thunk_target &&
            std::ranges::any_of(referring_thunk_addresses, [&discovered](Address referring_entry) {
                return std::ranges::any_of(discovered, [referring_entry](FunctionBodyInstructionIterator item) {
                    return item->first == referring_entry;
                });
            })) {
            // CreateFunctionCmd refuses a new target function whose computed body reclaims a wrapper that led here.
            // A successfully resolved thunk returns through CreateThunkFunctionCmd before this generic function-body
            // check, so its own referring wrapper address is not grounds to reject the thunk candidate.
            report_function_candidate_decision(entry, decision_producer, "rejected",
                                               "candidate_body_contains_referring_thunk");
            mutation.finish("rejected");
            return false;
        }
        // Only very large Shared Return bodies emit per-stage timings; this keeps short candidates out of the live
        // history while still exposing the work that can dominate a GTA5-scale tail.
        const bool report_candidate_stages =
            (active_analyzer_name_ == "Shared Return Calls" || decision_producer == "Shared Return Calls") &&
            discovered.size() >= 4096U;
        const auto report_candidate_stage = [&](std::string_view stage, std::chrono::steady_clock::time_point started,
                                                std::string details = {}) {
            if (!report_candidate_stages) {
                return;
            }
            const auto now = std::chrono::steady_clock::now();
            const auto stage_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(now - started).count();
            const auto total_microseconds =
                std::chrono::duration_cast<std::chrono::microseconds>(now - candidate_started).count();
            report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = std::format("candidate {}: {} in {:.2f} ms; total {:.2f} ms{}", address_name(entry), stage,
                                     static_cast<double>(stage_microseconds) / 1000.0,
                                     static_cast<double>(total_microseconds) / 1000.0,
                                     details.empty() ? std::string{} : "; " + details),
                .completed = discovered.size(),
                .instructions_examined = discovered.size(),
                .functions_examined = functions_.size(),
            });
        };
        std::vector<Address> proposed_starts;
        proposed_starts.reserve(discovered.size());
        std::vector<FunctionBodyInstructionIterator> proposed_instructions;
        proposed_instructions.reserve(discovered.size());
        std::vector<AddressRange> new_body_ranges;
        new_body_ranges.reserve(discovered.size() / 4U);
        const auto proposal_producer =
            producer.empty() ? (active_analyzer_name_.empty() ? "direct-create-function" : active_analyzer_name_)
                             : std::move(producer);
        const auto proposal_name = name.empty() ? address_name(entry) : name;
        const bool count_only_proposals = !retain_function_candidate_proposals_;
        CandidateProposalFingerprint proposal_fingerprint{
            entry, 14695981039346656037ULL, 0x9e3779b97f4a7c15ULL};
        const auto mix_fingerprint_value = [&proposal_fingerprint](std::uint64_t value) {
            proposal_fingerprint.first = (proposal_fingerprint.first ^ value) * 1099511628211ULL;
            proposal_fingerprint.second =
                std::rotl(proposal_fingerprint.second ^ (value + 0x517cc1b727220a95ULL), 23) * 0x94d049bb133111ebULL;
        };
        const auto mix_fingerprint_text = [&mix_fingerprint_value](std::string_view text) {
            mix_fingerprint_value(text.size());
            for (const unsigned char character : text) {
                mix_fingerprint_value(character);
            }
        };
        const auto normalization_started = std::chrono::steady_clock::now();
        bool complete_instruction_evidence = true;
        if (count_only_proposals) {
            // Count-only mode hashes evidence identity during the same map lookup used to validate each start. The
            // context never changes decoded bytes, so a start uniquely identifies the bytes compared by production.
            mix_fingerprint_text(proposal_name);
            mix_fingerprint_text(proposal_producer);
            mix_fingerprint_text(decoder_identity_);
        }
        // The traversal already owns stable decoded nodes; reuse them instead of hashing or tree-looking up each start.
        for (const FunctionBodyInstructionIterator instruction : discovered) {
            const Address start = instruction->first;
            const auto& decoded = instruction->second.instruction;
            const auto body_end = instruction_end(start, decoded.length);
            if (!body_end) {
                continue;
            }
            proposed_starts.push_back(start);
            proposed_instructions.push_back(instruction);

            // The starts are already ascending from follow_function_body; coalesce their byte ranges here instead of
            // searching the instruction map a second time in build_body_ranges for every candidate instruction.
            const auto adjacent = new_body_ranges.empty() ? std::optional<Address>{}
                                                          : checked_add(new_body_ranges.back().end, 1U);
            if (!new_body_ranges.empty() && adjacent && start <= *adjacent) {
                new_body_ranges.back().end = std::max(new_body_ranges.back().end, *body_end);
            } else {
                new_body_ranges.push_back(AddressRange{start, *body_end});
            }

            if (count_only_proposals) {
                mix_fingerprint_value(start);
                mix_fingerprint_value(decoded.length);
                if (decoded.bytes.size() != decoded.length) {
                    complete_instruction_evidence = false;
                }
            }
        }
        report_candidate_stage("body normalization and fingerprint", normalization_started,
                               std::format("{} starts, {} ranges", proposed_starts.size(), new_body_ranges.size()));
        if (new_body_ranges.empty() || !body_ranges_contain_address(new_body_ranges, entry)) {
            report_function_candidate_decision(entry, decision_producer, "rejected",
                                               new_body_ranges.empty() ? "candidate_body_is_empty"
                                                                       : "candidate_body_excludes_entry");
            mutation.finish("rejected");
            return false;
        }
        if (count_only_proposals) {
            mix_fingerprint_value(new_body_ranges.size());
            for (const auto& range : new_body_ranges) {
                mix_fingerprint_value(range.start);
                mix_fingerprint_value(range.end);
            }
        }
        // Preserve the uncarved discovery claim first; selected-map overlap reconciliation below is intentionally
        // lossy and cannot be used as a source for candidate-aware migration.
        const auto& proposal_ranges = new_body_ranges;
        const std::vector<Address>& proposal_instruction_starts = proposed_starts;
        const auto proposal_started = std::chrono::steady_clock::now();
        if (retain_function_candidate_proposals_) {
            std::vector<recode::core::FunctionInstructionEvidence> proposal_instruction_evidence;
            proposal_instruction_evidence.reserve(proposal_instruction_starts.size());
            for (const FunctionBodyInstructionIterator instruction : proposed_instructions) {
                const auto& decoded = instruction->second.instruction;
                if (decoded.length == 0U || decoded.bytes.size() != decoded.length) {
                    complete_instruction_evidence = false;
                    break;
                }
                proposal_instruction_evidence.push_back(
                    recode::core::FunctionInstructionEvidence{instruction->first, decoded.bytes});
            }
            const auto same_entry_proposals = function_candidate_proposal_indices_by_entry_.find(entry);
            const bool duplicate_proposal =
                same_entry_proposals != function_candidate_proposal_indices_by_entry_.end() &&
                std::ranges::any_of(same_entry_proposals->second, [&](std::size_t proposal_index) {
                    const auto& proposal = function_candidate_proposals_[proposal_index];
                    return proposal.name == proposal_name && proposal.body_ranges == proposal_ranges &&
                           proposal.instruction_starts == proposal_instruction_starts &&
                           proposal.producer == proposal_producer && proposal.decoder_identity == decoder_identity_ &&
                           proposal.instruction_evidence == proposal_instruction_evidence;
                });
            if (complete_instruction_evidence && !duplicate_proposal) {
                // Full replay evidence remains available to direct/oracle contexts that retain proposal payloads.
                const std::size_t proposal_index = function_candidate_proposals_.size();
                function_candidate_proposals_.push_back(FunctionCandidateProposal{
                    entry, proposal_name, proposal_ranges, proposal_instruction_starts, proposal_producer,
                    decoder_identity_, std::move(proposal_instruction_evidence)});
                function_candidate_proposal_indices_by_entry_[entry].push_back(proposal_index);
                ++function_candidate_proposal_count_;
                record_mutation("function_candidate_proposal", "applied");
            }
        } else {
            if (complete_instruction_evidence &&
                transient_candidate_proposal_fingerprints_.insert(proposal_fingerprint).second) {
                ++function_candidate_proposal_count_;
                // Keep only entry-to-producer attribution for oracle diagnosis; complete ranges and instruction bytes
                // remain discarded so the benchmark's memory-saving contract is preserved.
                transient_candidate_entries_by_producer_[proposal_producer].insert(entry);
                record_mutation("function_candidate_proposal", "applied");
            }
        }
        report_candidate_stage("proposal evidence bookkeeping", proposal_started,
                               std::format("{} total proposals", function_candidate_proposal_count_));
        // The second proposal at an occupied entry remains evidence, but changing the legacy selected row here would
        // violate existing clients' one-function-per-entry contract.
        if (entry_already_selected) {
            report_function_candidate_decision(entry, decision_producer, "rejected", "entry_already_has_function");
            mutation.finish("duplicate_noop");
            return false;
        }

        // Ghidra's subtractBodyFromExisting() is transactional here: compute the new candidate body and every owner's
        // retained starts first, then mutate existing functions only after the candidate itself is accepted. This
        // preserves rollback semantics without deep-copying each owner's byte sets, instruction sets, and CFG blocks.
        // The candidate itself stays as normalized ranges so temporary per-byte tree nodes are never allocated.
        std::vector<PlannedFunctionBodyEdit> planned_body_edits;
        const Address new_end = new_body_ranges.back().end;
        const auto overlap_query_started = std::chrono::steady_clock::now();
        std::size_t overlap_pages_examined{};
        std::size_t owner_page_records_examined{};
        std::size_t cached_overlap_pages{};
        std::size_t uncached_overlap_pages{};
        // The page-local query returns exact initial overlaps in entry order; later carving still rechecks the
        // shrinking candidate body before planning each owner edit, preserving the original transactional sequence.
        const auto overlap_candidates = options_.allow_shared_function_body
                                            ? std::vector<Function*>{}
                                            : function_body_page_intersections(new_body_ranges, overlap_pages_examined,
                                                                                owner_page_records_examined,
                                                                                cached_overlap_pages,
                                                                                uncached_overlap_pages,
                                                                                decision_producer == "Shared Return Calls");
        report_candidate_stage("page-local exact overlap query", overlap_query_started,
                               std::format("{} pages, {} cached, {} recomputed, {} owner-page records, "
                                           "{} exact candidate overlaps",
                                           overlap_pages_examined, cached_overlap_pages, uncached_overlap_pages,
                                           owner_page_records_examined, overlap_candidates.size()));
        const auto overlap_planning_started = std::chrono::steady_clock::now();
        // A vector is faster for ordinary one-owner overlaps; broad Shared Return candidates need an editable index
        // so hundreds of ordered owner carves do not each scan and rebuild the entire candidate range vector.
        const bool use_mutable_candidate_index =
            overlap_candidates.size() >= 64U && new_body_ranges.size() >= 64U &&
            overlap_candidates.size() * new_body_ranges.size() >= 4096U;
        MutableBodyRangeIndex mutable_candidate_ranges;
        std::uint64_t mutable_candidate_index_build_microseconds{};
        if (use_mutable_candidate_index) {
            const auto index_build_started = std::chrono::steady_clock::now();
            for (const auto& range : new_body_ranges) {
                static_cast<void>(mutable_candidate_ranges.emplace_hint(mutable_candidate_ranges.end(), range.start,
                                                                       range.end));
            }
            mutable_candidate_index_build_microseconds = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      index_build_started)
                    .count());
        }
        std::size_t overlap_owners_examined{};
        std::size_t intersecting_owners{};
        std::size_t candidate_carves_skipped{};
        std::size_t owner_specific_carves_skipped{};
        std::size_t unchanged_owner_bodies_skipped{};
        std::uint64_t overlap_recheck_microseconds{};
        std::uint64_t candidate_carve_microseconds{};
        std::uint64_t retained_start_filter_microseconds{};
        std::uint64_t owner_range_rebuild_microseconds{};
        for (Function* const existing_owner : overlap_candidates) {
            if (existing_owner == nullptr || existing_owner->entry == entry) {
                continue;
            }
            ++overlap_owners_examined;
            const Address existing_entry = existing_owner->entry;
            auto& existing = *existing_owner;
            const auto overlap_recheck_started = std::chrono::steady_clock::now();
            const bool still_intersects = use_mutable_candidate_index
                                              ? body_intersects_candidate(existing, mutable_candidate_ranges)
                                              : body_intersects_candidate(existing, new_body_ranges);
            overlap_recheck_microseconds += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                      overlap_recheck_started)
                    .count());
            if (!still_intersects) {
                continue;
            }
            ++intersecting_owners;

            // A one-byte provider seed is only a placeholder. Follow it into a temporary exact body before calculating
            // which candidate bytes and old instruction starts survive, while leaving the selected function untouched.
            std::vector<Address> placeholder_body_starts;
            std::set<Address> placeholder_starts;
            std::vector<AddressRange> placeholder_ranges;
            std::vector<AddressRange> legacy_body_ranges;
            const std::vector<AddressRange>* body_before_carving = std::addressof(existing.body_ranges);
            const bool was_placeholder = has_single_byte_body(existing);
            if (was_placeholder) {
                const auto placeholder_body_instructions = follow_function_body(*this, existing_entry);
                placeholder_body_starts.reserve(placeholder_body_instructions.size());
                for (const FunctionBodyInstructionIterator instruction : placeholder_body_instructions) {
                    placeholder_body_starts.push_back(instruction->first);
                }
                if (std::ranges::binary_search(placeholder_body_starts, entry)) {
                    // This is the special placeholder case in
                    // CreateFunctionCmd.subtractBodyFromExisting().
                    continue;
                }
                placeholder_starts.insert(placeholder_body_starts.begin(), placeholder_body_starts.end());
                placeholder_ranges = build_body_ranges(*this, placeholder_body_starts);
                body_before_carving = std::addressof(placeholder_ranges);
            } else if (existing.body_ranges.empty()) {
                // Range-less records are rare legacy inputs; normalize only that owner's bytes for exact carving.
                legacy_body_ranges = body_ranges_from_bytes(existing.body);
                body_before_carving = std::addressof(legacy_body_ranges);
            }
            const Address carve_start = entry;
            const auto carve_end =
                existing_entry < entry
                    ? std::optional<Address>{new_end}
                    : (existing_entry == 0U ? std::nullopt : std::optional<Address>{existing_entry - 1U});
            if (carve_end && carve_start <= *carve_end) {
                // Most large Shared Return candidates lie wholly inside the preserved interval. In that common case,
                // scanning every candidate range and rebuilding the unchanged vector for each overlapping owner is
                // unnecessary; the owner-side retention check below still runs in its original order.
                const bool candidate_body_is_within_keep_interval = use_mutable_candidate_index
                    ? (mutable_candidate_ranges.empty() ||
                       (mutable_candidate_ranges.begin()->first >= carve_start &&
                        mutable_candidate_ranges.rbegin()->second <= *carve_end))
                    : (new_body_ranges.empty() ||
                       (new_body_ranges.front().start >= carve_start && new_body_ranges.back().end <= *carve_end));
                if (candidate_body_is_within_keep_interval) {
                    ++candidate_carves_skipped;
                } else {
                    const auto candidate_carve_started = std::chrono::steady_clock::now();
                    // Shared Return candidates can overlap hundreds of owners only inside the preserved window. Probe
                    // each owner's compact body first so those no-op carves do not rescan the large candidate vector.
                    const bool owner_removes_candidate_bytes = use_mutable_candidate_index
                        ? body_intersects_candidate_outside_keep(*body_before_carving, mutable_candidate_ranges,
                                                                 carve_start, *carve_end)
                        : body_intersects_candidate_outside_keep(*body_before_carving, new_body_ranges, carve_start,
                                                                 *carve_end);
                    if (owner_removes_candidate_bytes) {
                        // Only overlap outside Ghidra's preserved carve interval is removed from the candidate body.
                        if (use_mutable_candidate_index) {
                            carve_owner_overlap(mutable_candidate_ranges, *body_before_carving, carve_start,
                                                *carve_end);
                        } else {
                            carve_owner_overlap(new_body_ranges, *body_before_carving, carve_start, *carve_end);
                        }
                    } else {
                        ++candidate_carves_skipped;
                        ++owner_specific_carves_skipped;
                    }
                    candidate_carve_microseconds += static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                              candidate_carve_started)
                            .count());
                }
                std::set<Address> retained_starts;
                const auto retained_start_filter_started = std::chrono::steady_clock::now();
                if (!was_placeholder && !existing.body_ranges.empty()) {
                    // Exact function bodies are built from their ordered instruction-start set. Restrict retention
                    // work to starts outside the inclusive carve window; starts inside it cannot survive even if
                    // their encoded instruction bytes otherwise fit within the old body.
                    const auto first_removed_start = existing.instruction_starts.lower_bound(carve_start);
                    const auto first_suffix_start = existing.instruction_starts.upper_bound(*carve_end);
                    const bool has_removed_starts = first_removed_start != first_suffix_start;
                    const bool body_crosses_carve_start =
                        body_ranges_contain_address(*body_before_carving, carve_start);
                    if (!has_removed_starts && !body_crosses_carve_start) {
                        // Without starts in the carve interval or an instruction spanning its first byte, the
                        // existing exact body is unchanged. Avoid materializing an identical set and normalizing it.
                        ++unchanged_owner_bodies_skipped;
                        retained_start_filter_microseconds += static_cast<std::uint64_t>(
                            std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                                  retained_start_filter_started)
                                .count());
                        continue;
                    }
                    const auto append_retained_starts = [&](auto first, auto last) {
                        for (auto current = first; current != last; ++current) {
                            const Address start = *current;
                            if (contains_instruction_after_carving(*this, *body_before_carving, start, carve_start,
                                                                   *carve_end)) {
                                // Iterators arrive in address order, so the end hint keeps set construction linear.
                                static_cast<void>(retained_starts.insert(retained_starts.end(), start));
                            }
                        }
                    };
                    append_retained_starts(existing.instruction_starts.begin(), first_removed_start);
                    append_retained_starts(first_suffix_start, existing.instruction_starts.end());
                } else {
                    // Placeholder and legacy records may not have a one-to-one start/range invariant, so retain the
                    // original full predicate for those exceptional representations.
                    for (const Address start : existing.instruction_starts) {
                        if (contains_instruction_after_carving(*this, *body_before_carving, start, carve_start,
                                                               *carve_end)) {
                            static_cast<void>(retained_starts.insert(retained_starts.end(), start));
                        }
                    }
                }
                retained_start_filter_microseconds += static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                          retained_start_filter_started)
                        .count());
                const auto owner_range_rebuild_started = std::chrono::steady_clock::now();
                const auto next_ranges = build_body_ranges(*this, retained_starts);
                owner_range_rebuild_microseconds += static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() -
                                                                          owner_range_rebuild_started)
                        .count());
                const bool changed = existing.body_ranges != next_ranges ||
                                     existing.instruction_starts != retained_starts ||
                                     (next_ranges.empty() &&
                                      (!existing.body_ranges.empty() || !existing.body.empty()));
                if (changed) {
                    planned_body_edits.push_back(PlannedFunctionBodyEdit{
                        existing_entry, std::move(retained_starts), function_body_index_pages(existing),
                        function_body_index_pages(next_ranges, {})});
                }
            } else if (was_placeholder) {
                // The original command materializes a placeholder even when there is no valid carve interval.
                // Preserve that edge case by planning the followed starts as the resulting body.
                const auto next_ranges = build_body_ranges(*this, placeholder_starts);
                const bool changed = existing.body_ranges != next_ranges ||
                                     existing.instruction_starts != placeholder_starts ||
                                     (next_ranges.empty() &&
                                      (!existing.body_ranges.empty() || !existing.body.empty()));
                if (changed) {
                    planned_body_edits.push_back(PlannedFunctionBodyEdit{
                        existing_entry, std::move(placeholder_starts), function_body_index_pages(existing),
                        function_body_index_pages(next_ranges, {})});
                }
            }
        }
        if (use_mutable_candidate_index) {
            new_body_ranges = body_range_vector_from_index(mutable_candidate_ranges);
        }
        report_candidate_stage("overlap owner planning", overlap_planning_started,
                               std::format("{} exact candidates checked, {} still intersecting, {} body edits; "
                                           "{} no-op candidate carves skipped ({} owner-only), "
                                           "mutable range index {}, setup {:.2f} ms, "
                                           "overlap rechecks {:.2f} ms, "
                                           "candidate carves {:.2f} ms, retained-start filtering {:.2f} ms, "
                                           "{} unchanged owner bodies skipped, owner range rebuilds {:.2f} ms",
                                           overlap_owners_examined, intersecting_owners,
                                           planned_body_edits.size(), candidate_carves_skipped,
                                           owner_specific_carves_skipped,
                                           use_mutable_candidate_index ? "enabled" : "disabled",
                                           static_cast<double>(mutable_candidate_index_build_microseconds) / 1000.0,
                                           static_cast<double>(overlap_recheck_microseconds) / 1000.0,
                                           static_cast<double>(candidate_carve_microseconds) / 1000.0,
                                           static_cast<double>(retained_start_filter_microseconds) / 1000.0,
                                           unchanged_owner_bodies_skipped,
                                           static_cast<double>(owner_range_rebuild_microseconds) / 1000.0));
        if (!body_ranges_contain_address(new_body_ranges, entry)) {
            const Function* owner = function_containing(entry);
            report_function_candidate_decision(entry, decision_producer, "rejected",
                                               "overlap_carving_removed_candidate_entry",
                                               owner == nullptr ? std::nullopt : std::optional<Address>{owner->entry});
            mutation.finish("overlap_rejected");
            return false;
        }

        const auto commit_started = std::chrono::steady_clock::now();
        std::set<Address> new_starts;
        std::size_t retained_range_index{};
        for (const FunctionBodyInstructionIterator instruction : proposed_instructions) {
            const Address start = instruction->first;
            const auto end = instruction_end(start, instruction->second.instruction.length);
            if (!end) {
                continue;
            }
            while (retained_range_index < new_body_ranges.size() &&
                   new_body_ranges[retained_range_index].end < start) {
                ++retained_range_index;
            }
            if (retained_range_index < new_body_ranges.size() &&
                new_body_ranges[retained_range_index].start <= start &&
                new_body_ranges[retained_range_index].end >= *end) {
                // Starts and ranges are both ordered, so a moving range cursor and end hint preserve exact membership
                // while avoiding a tree lookup plus binary range search for every accepted candidate instruction.
                static_cast<void>(new_starts.insert(new_starts.end(), start));
            }
        }
        const bool is_one_byte_overlap_placeholder =
            new_starts.empty() && new_body_ranges.size() == 1U && new_body_ranges.front().start == entry &&
            new_body_ranges.front().end == entry;
        if (new_starts.empty() && !is_one_byte_overlap_placeholder) {
            const Function* owner = function_containing(entry);
            report_function_candidate_decision(entry, decision_producer, "rejected",
                                               "overlap_carving_removed_all_instruction_starts",
                                               owner == nullptr ? std::nullopt : std::optional<Address>{owner->entry});
            mutation.finish("overlap_rejected");
            return false;
        }

        // Candidate acceptance is now known, so publish planned owner bodies and their page-index changes together.
        for (auto& edit : planned_body_edits) {
            auto& owner = functions_.at(edit.entry);
            remove_function_body_extension_targets(owner);
            assign_body_from_starts(*this, owner, std::move(edit.instruction_starts));
            add_function_body_extension_targets(owner);
            if (edit.old_pages != edit.new_pages) {
                remove_function_body_index(edit.entry, edit.old_pages);
                add_function_body_index(edit.entry, edit.new_pages);
            } else {
                // The page set stayed broad-phase identical, but exact ranges changed; refresh cached intersections
                // for the same stable node instead of invalidating otherwise reusable owner results.
                update_function_body_page_overlap_cache(std::addressof(functions_.at(edit.entry)), edit.new_pages,
                                                        true);
            }
        }
        // Ghidra's CreateFunctionCmd.subtractBodyFromExisting() calls Function.setBody() before
        // Listing.createFunction(). Publish the same owner-body callbacks before the candidate's symbol/function
        // events so downstream analyzers observe the same mutation order.
        for (const auto& edit : planned_body_edits) {
            emit(EventKind::function_body_changed, edit.entry);
        }

        Function function{entry, proposal_name, {}, {}, {}, false, false};
        function.undefined = undefined;
        function.analysis_provenance = std::move(analysis_provenance);
        if (!name.empty()) {
            function.name_source = name_source;
            if (name_source != SymbolSource::default_source) {
                ++artifact_statistics_.named_functions;
            }
        }
        if (is_one_byte_overlap_placeholder) {
            // Ghidra can retain a one-byte function entry when an existing function starts inside the candidate's
            // first decoded instruction. The entry remains a valid body byte even though no complete instruction
            // survives carving, so preserve that placeholder without claiming the overlapping code unit.
            function.body_ranges = new_body_ranges;
            if (materialize_function_body_bytes_) {
                function.body.insert(entry);
            }
        } else {
            assign_body_from_starts(*this, function, std::move(new_starts));
        }
        bool thunk_record_created{};
        if (thunk_target && *thunk_target != entry &&
            (thunk_target_is_import || functions_.contains(*thunk_target))) {
            function.thunk = true;
            function.thunk_target = thunk_target;
            thunk_record_created = true;
            if (thunk_target_is_import) {
                static_cast<void>(materialize_external_function_for_iat(*thunk_target));
            }
            // FunctionManagerDB.createFunction() drops the supplied source/name when the new thunk label matches its
            // referenced function. The new symbol then starts at FUN_<entry>, and creating the thunk record changes
            // its dynamic display name to the target name; preserve both the source transition and rename event.
            const auto referenced_function_name = thunk_target_function_name(*thunk_target);
            if (referenced_function_name && function.name == *referenced_function_name) {
                if (function.name_source != SymbolSource::default_source) {
                    --artifact_statistics_.named_functions;
                }
                function.name_source = SymbolSource::default_source;
                function.name = address_name(entry);
            }
            static_cast<void>(refresh_default_thunk_name(function));
        }
        // Function creation checks the exact entry before planning owner edits; std::map nodes then remain stable as
        // more functions are inserted, allowing the side index to return this exact node directly.
        const auto inserted_function = functions_.emplace(entry, std::move(function)).first;
        if (inserted_function->second.thunk) {
            ++artifact_statistics_.thunk_functions;
        }
        function_entry_index_.emplace(entry, &inserted_function->second);
        add_function_body_index(entry, function_body_index_pages(functions_.at(entry)));
        add_function_body_extension_targets(inserted_function->second);
        // FunctionManagerDB.createFunction() only publishes SYMBOL_REMOVED when createMemoryFunctionSymbol() finds a
        // primary label to promote/delete (or a dynamic primary created by incoming references). Do not fabricate a
        // removal event for an unreferenced address with no primary label; this distinction is visible in Ghidra's
        // ProgramChangeRecord stream even though the final Function symbol is present in either case.
        const auto primary_symbol = std::ranges::find_if(symbols_, [entry](const SymbolRecord& symbol) {
            return symbol.address == entry && symbol.primary;
        });
        const auto matching_symbol = std::ranges::find_if(symbols_, [entry, &name](const SymbolRecord& symbol) {
            return symbol.address == entry && symbol.demangled_name == name;
        });
        bool matching_export_symbol = false;
        if (const auto exported = exported_function_name_indices_.find(entry);
            exported != exported_function_name_indices_.end()) {
            const auto& export_symbol = image_->exported_symbols()[exported->second];
            const std::string export_name =
                export_symbol.name.value_or("Ordinal_" + std::to_string(export_symbol.ordinal));
            matching_export_symbol = export_name == name;
        }
        const auto* incoming_symbols = reference_indices_to(entry);
        const bool dynamic_primary_symbol = incoming_symbols != nullptr && !incoming_symbols->empty();
        const bool symbol_will_be_removed = name_source == SymbolSource::default_source
                                                ? primary_symbol != symbols_.end() || dynamic_primary_symbol
                                                : matching_symbol != symbols_.end() || matching_export_symbol ||
                                                      dynamic_primary_symbol;
        if (symbol_will_be_removed) {
            emit(EventKind::symbol_added, entry, true);
        }
        // The new function symbol is published after any old-primary removal and before FUNCTION_ADDED.
        emit(EventKind::symbol_added, entry);
        if (thunk_record_created) {
            emit(EventKind::function_name_changed, entry);
        }
        emit(EventKind::function_added, entry);
        // `discovered` already supplied the flow walk, while `new_starts` survived exact overlap carving. Build only
        // the two CFG views here; following flow again would repeat the expensive scan and could reclaim carved bytes.
        if (!is_one_byte_overlap_placeholder) {
            static_cast<void>(build_function_control_flow_graph_for_new_function(entry));
        }
        report_candidate_stage("body commit and CFG build", commit_started,
                               std::format("{} retained instruction starts", functions_.at(entry).instruction_starts.size()));
        report_function_candidate_decision(entry, decision_producer, "accepted",
                                           is_one_byte_overlap_placeholder ? "one_byte_overlap_placeholder_created"
                                                                          : "function_body_committed");
        mutation.finish(is_one_byte_overlap_placeholder ? "placeholder_applied" : "applied");
        return true;
    }

    /// Plans Ghidra-style owner edits for an already selected function's rebuilt flow body.
    /// @param entry Exact entry whose new flow body is being planned.
    /// @param candidate_ranges Candidate body ranges that are narrowed in place as existing owners are reconciled.
    /// @return Existing body edits that can be committed after the rebuilt function retains its own entry.
    /// @remarks CreateFunctionCmd subtracts overlap from existing owners before assigning a rebuilt body. Provider
    /// placeholders bypass create_function(), so this shared planning path preserves the same direction-sensitive
    /// ownership when a cold block is reachable from multiple provider entries.
    [[nodiscard]] std::vector<PlannedFunctionBodyEdit> plan_rebuilt_function_body_overlap_edits(
        Address entry, std::vector<AddressRange>& candidate_ranges) {
        std::vector<PlannedFunctionBodyEdit> planned_edits;
        if (options_.allow_shared_function_body || candidate_ranges.empty()) {
            return planned_edits;
        }

        std::size_t pages_examined{};
        std::size_t owner_page_records_examined{};
        std::size_t cached_pages{};
        std::size_t uncached_pages{};
        const auto overlap_owners = function_body_page_intersections(candidate_ranges, pages_examined,
                                                                      owner_page_records_examined, cached_pages,
                                                                      uncached_pages);
        for (Function* const existing_owner : overlap_owners) {
            if (existing_owner == nullptr || existing_owner->entry == entry ||
                !body_intersects_candidate(*existing_owner, candidate_ranges)) {
                // Previous lower-entry edits may have removed a later owner from the shrinking candidate body.
                continue;
            }

            const Address existing_entry = existing_owner->entry;
            std::vector<AddressRange> placeholder_ranges;
            std::vector<AddressRange> legacy_ranges;
            std::set<Address> placeholder_starts;
            const std::vector<AddressRange>* owner_body = std::addressof(existing_owner->body_ranges);
            const std::set<Address>* owner_starts = std::addressof(existing_owner->instruction_starts);
            if (has_single_byte_body(*existing_owner)) {
                // Ghidra resolves a placeholder's temporary flow body only after the candidate proves an overlap.
                const auto placeholder_instructions = follow_function_body(*this, existing_entry);
                for (const FunctionBodyInstructionIterator instruction : placeholder_instructions) {
                    placeholder_starts.insert(instruction->first);
                }
                if (placeholder_starts.contains(entry)) {
                    // CreateFunctionCmd preserves a placeholder whose eventual body contains the new entry.
                    continue;
                }
                placeholder_ranges = build_body_ranges(*this, placeholder_starts);
                owner_body = std::addressof(placeholder_ranges);
                owner_starts = std::addressof(placeholder_starts);
            } else if (existing_owner->body_ranges.empty()) {
                // Legacy range-less records need exact bytes for the same compact interval carving.
                legacy_ranges = body_ranges_from_bytes(existing_owner->body);
                owner_body = std::addressof(legacy_ranges);
            }

            if (owner_body->empty()) {
                continue;
            }
            const Address carve_start = entry;
            const Address carve_end = existing_entry < entry
                                          ? candidate_ranges.back().end
                                          : existing_entry - 1U;
            // Candidate bytes remain available inside this interval; the previous owner loses only complete
            // instructions it had in the same interval, matching CreateFunctionCmd.subtractBodyFromExisting().
            carve_owner_overlap(candidate_ranges, *owner_body, carve_start, carve_end);

            std::set<Address> retained_starts;
            for (const Address start : *owner_starts) {
                if (contains_instruction_after_carving(*this, *owner_body, start, carve_start, carve_end)) {
                    static_cast<void>(retained_starts.insert(retained_starts.end(), start));
                }
            }
            const auto retained_ranges = build_body_ranges(*this, retained_starts);
            const bool owner_changed = existing_owner->body_ranges != retained_ranges ||
                                       existing_owner->instruction_starts != retained_starts ||
                                       (retained_ranges.empty() && !existing_owner->body.empty());
            if (owner_changed) {
                planned_edits.push_back(PlannedFunctionBodyEdit{
                    existing_entry, std::move(retained_starts),
                    function_body_index_pages(existing_owner->body_ranges, existing_owner->body),
                    function_body_index_pages(retained_ranges, {})});
            }
        }
        return planned_edits;
    }

    /// Recomputes an existing function's exact flow body and CFG using SimpleBlockModel rules.
    /// @param entry Existing function entry whose flow-reachable instruction body is refreshed.
    /// @return True when exact body membership or either CFG representation changes; false for an unchanged or absent
    /// function.
    /// @sideeffects Publishes a function-change event and synchronously notifies active body-owner observers when the
    /// resulting body changes.
    [[nodiscard]] bool rebuild_function_body(Address entry) {
        MutationScope mutation{*this, "function_body"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        const auto old_body = function->second.body;
        const auto old_ranges = function->second.body_ranges;
        const auto old_instruction_starts = function->second.instruction_starts;
        const auto old_blocks = function->second.blocks;
        const auto old_simple_blocks = function->second.simple_blocks;
        const bool old_thunk = function->second.thunk;
        const auto old_thunk_target = function->second.thunk_target;
        remove_function_body_extension_targets(function->second);
        // Snapshot the body before resolving a newly recognized thunk. Ghidra's fixupFunctionBody follows flow before
        // resolveThunk can add the referenced function; subsequent overlap carving uses that earlier candidate body
        // to preserve lower-address shared returns on the wrapper instead of letting the new target claim them first.
        const auto body = follow_function_body(*this, entry);
        if (function->second.signature_source == SymbolSource::default_source && !function->second.thunk) {
            const auto target = simple_thunk_target(entry);
            if (target && *target != entry && !is_external_iat_address(*target) &&
                !functions_.contains(*target) && function_containing(*target) == nullptr &&
                instructions_.contains(*target)) {
                static_cast<void>(create_function(*target, {}, {}, 0U, 0U, std::vector<Address>{entry}));
                function = functions_.find(entry);
            }
        }
        std::vector<PlannedFunctionBodyEdit> planned_owner_edits;
        if (!body.empty()) {
            std::set<Address> rebuilt_starts;
            for (const FunctionBodyInstructionIterator instruction : body) {
                // Body iterators already arrive in ascending map order, so end insertion preserves linear set build.
                static_cast<void>(rebuilt_starts.insert(rebuilt_starts.end(), instruction->first));
            }
            auto rebuilt_ranges = build_body_ranges(*this, rebuilt_starts);
            planned_owner_edits = plan_rebuilt_function_body_overlap_edits(entry, rebuilt_ranges);
            std::set<Address> ownership_safe_starts;
            for (const Address start : rebuilt_starts) {
                // A carved range may cut an instruction, so retain only complete instructions still owned by the
                // candidate body; build_body_ranges then restores exact code-unit boundaries.
                if (body_ranges_contain_instruction(*this, rebuilt_ranges, start)) {
                    static_cast<void>(ownership_safe_starts.insert(ownership_safe_starts.end(), start));
                }
            }
            if (!ownership_safe_starts.contains(entry)) {
                add_function_body_extension_targets(function->second);
                mutation.finish("overlap_rejected");
                return false;
            }
            rebuilt_starts = std::move(ownership_safe_starts);
            function->second.instruction_starts = std::move(rebuilt_starts);
        }
        if (function->second.instruction_starts.empty()) {
            add_function_body_extension_targets(function->second);
            return false;
        }
        for (auto& edit : planned_owner_edits) {
            auto& owner = functions_.at(edit.entry);
            remove_function_body_extension_targets(owner);
            assign_body_from_starts(*this, owner, std::move(edit.instruction_starts));
            rebuild_function_control_flow_graph(*this, owner);
            add_function_body_extension_targets(owner);
            if (edit.old_pages != edit.new_pages) {
                remove_function_body_index(edit.entry, edit.old_pages);
                add_function_body_index(edit.entry, edit.new_pages);
            } else {
                // Exact ownership changed inside an unchanged set of broad pages.
                update_function_body_page_overlap_cache(std::addressof(owner), edit.new_pages, true);
            }
            ++rebuilt_body_overlap_owner_edit_count_;
        }
        function->second.body_ranges = build_body_ranges(*this, function->second.instruction_starts);
        function->second.body.clear();
        if (materialize_function_body_bytes_) {
            // Standalone contexts can preserve the expanded-address representation; range-only project and benchmark
            // contexts keep the same exact membership in body_ranges without a tree node for every byte.
            for (const auto& range : function->second.body_ranges) {
                insert_address_range(function->second.body, range);
            }
        }
        if (function->second.instruction_starts.empty()) {
            add_function_body_extension_targets(function->second);
            return false;
        }
        rebuild_function_control_flow_graph(*this, function->second);
        add_function_body_extension_targets(function->second);
        // A provider placeholder can be created while only a leading NOP is decoded. Recheck default-source
        // functions after a later terminal JMP joins the completed body; an imported PDB signature is authoritative
        // and Ghidra does not retroactively reinterpret that ordinary symbol as an automatic thunk.
        if (function->second.signature_source == SymbolSource::default_source) {
            if (const auto target = simple_thunk_target(entry);
                target && *target != entry &&
                (is_external_iat_address(*target) || functions_.contains(*target))) {
                function->second.thunk = true;
                function->second.thunk_target = target;
                if (is_external_iat_address(*target)) {
                    static_cast<void>(materialize_external_function_for_iat(*target));
                }
                if (!old_thunk) {
                    ++artifact_statistics_.thunk_functions;
                }
            }
        }
        const bool thunk_name_changed = refresh_default_thunk_name(function->second);
        const bool thunk_state_changed = old_thunk != function->second.thunk ||
                                         old_thunk_target != function->second.thunk_target;
        const bool changed = !planned_owner_edits.empty() || old_body != function->second.body ||
                             old_ranges != function->second.body_ranges ||
                             old_instruction_starts != function->second.instruction_starts ||
                             old_blocks != function->second.blocks || old_simple_blocks != function->second.simple_blocks ||
                             thunk_state_changed || thunk_name_changed;
        if (changed) {
            // Ghidra's FUNCTION_BODY_CHANGED describes the function address set, not the native byte-set materialization
            // or decoded-instruction index. Range-only contexts intentionally clear the expanded byte set when a
            // placeholder is rebuilt, so the canonical exact body membership is the range vector alone.
            const bool body_changed = old_ranges != function->second.body_ranges;
            if (old_ranges != function->second.body_ranges ||
                (old_ranges.empty() && old_body != function->second.body)) {
                const auto old_pages = function_body_index_pages(old_ranges, old_body);
                const auto new_pages = function_body_index_pages(function->second);
                if (old_pages != new_pages) {
                    remove_function_body_index(entry, old_pages);
                    add_function_body_index(entry, new_pages);
                } else {
                    // The exact ranges may move inside existing pages; preserve the coarse index and update retained
                    // exact-overlap evidence against the new body before the change event is observed.
                    update_function_body_page_overlap_cache(std::addressof(function->second), new_pages, true);
                }
            }
            if (thunk_name_changed) {
                emit(EventKind::function_name_changed, entry);
            }
            if (thunk_state_changed || thunk_name_changed) {
                emit(EventKind::function_changed, entry);
            }
            for (const auto& edit : planned_owner_edits) {
                // Ghidra's fixupFunctionBody() handles an overlapping setBody() by calling subtractBodyFromExisting()
                // first; those displaced-owner FUNCTION_BODY_CHANGED records precede the candidate's setBody record.
                emit(EventKind::function_body_changed, edit.entry);
            }
            if (body_changed) {
                // Ghidra's AutoAnalysisManager routes FUNCTION_BODY_CHANGED to function analyzers separately from
                // signature and modifier notifications; keep that scheduler scope explicit in the native model.
                emit(EventKind::function_body_changed, entry);
            }
            mutation.finish("applied");
        } else {
            mutation.finish("duplicate_noop");
        }
        return changed;
    }

    /// Rebuilds CFG edges for an existing function without following its already-stable instruction body again.
    /// @param entry Entry address of the function whose flow edges changed but whose body membership is invariant.
    /// @return True when either CFG view changed and a function-change event was published.
    /// @remarks Shared Return's unconditional jump-to-call conversion preserves body traversal; conditional jumps use
    /// rebuild_function_body() because their new fall-through semantics can change the actual body.
    [[nodiscard]] bool rebuild_function_control_flow_graph_only(Address entry) {
        MutationScope mutation{*this, "function_body"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.instruction_starts.empty()) {
            mutation.finish("rejected");
            return false;
        }
        const auto old_blocks = function->second.blocks;
        const auto old_simple_blocks = function->second.simple_blocks;
        rebuild_function_control_flow_graph(*this, function->second);
        const bool changed = old_blocks != function->second.blocks || old_simple_blocks != function->second.simple_blocks;
        if (changed) {
            // Body ranges and page ownership are invariant here, so only the CFG observer event is necessary.
            emit(EventKind::function_changed, entry);
            mutation.finish("applied");
        } else {
            mutation.finish("duplicate_noop");
        }
        return changed;
    }

    /// Builds CFG metadata for a newly inserted function without walking flow or re-materializing its byte body.
    /// @param entry Entry of the new function whose exact carved instruction starts are already stored in the context.
    /// @return True when a non-empty graph was created.
    /// @remarks Creation already did the flow walk and byte-body construction; only CFG splitting and edges remain.
    /// The caller has already emitted FUNCTION_ADDED, so CFG bookkeeping does not publish a redundant generic
    /// FUNCTION_CHANGED notification.
    [[nodiscard]] bool build_function_control_flow_graph_for_new_function(Address entry) {
        MutationScope mutation{*this, "function_body"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.instruction_starts.empty()) {
            return false;
        }
        rebuild_function_control_flow_graph(*this, function->second);
        if (function->second.blocks.empty() && function->second.simple_blocks.empty()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        // Newly created functions already published FUNCTION_ADDED, which exposes the completed initial body and CFG.
        mutation.finish("applied");
        return true;
    }

    /// Adds one relation, merging access evidence into a stronger or identical existing record when needed.
    /// @param reference Candidate relation; duplicate identity includes endpoints, kind, operand, and stack offset.
    /// @return True when a relation is inserted or its access evidence is refined; otherwise false.
    /// @remarks Address indexes preserve the original first-match and duplicate semantics without scanning the full
    /// relation vector for every decoded instruction.
    [[nodiscard]] bool add_reference(Reference reference) {
        MutationScope mutation{*this, "reference"};
        reference.x86_constant_reference_source =
            reference.x86_constant_reference_source || active_analyzer_name_ == "x86 Constant Reference Analyzer";
        const ReferenceIdentity identity{reference.source, reference.target, reference.kind, reference.operand_index,
                                         reference.stack_offset};
        const ReferenceSourceKey source_key{reference.source, reference.target, reference.operand_index};
        // Ghidra's ReferenceManager keeps a stronger code or symbol reference
        // from being shadowed by a speculative operand result for the same source.
        if (reference.analysis_source) {
            if (const auto stronger = reference_source_index_.find(source_key);
                stronger != reference_source_index_.end()) {
                auto& existing = references_[stronger->second];
                // Keep the stronger disassembler/user relation, but retain access-direction evidence that its producer
                // did not expose.
                const auto merged_access = merge_reference_access(existing.access, reference.access);
                const bool x86_provenance_added = reference.x86_constant_reference_source &&
                                                   !existing.x86_constant_reference_source;
                if (merged_access != existing.access || x86_provenance_added) {
                    existing.access = merged_access;
                    existing.x86_constant_reference_source =
                        existing.x86_constant_reference_source || reference.x86_constant_reference_source;
                    emit(EventKind::reference_added, existing.source, false, std::nullopt, false, &existing);
                    mutation.finish("merged");
                    return true;
                }
                mutation.finish("superseded_by_priority");
                return false;
            }
        }
        if (const auto duplicate = reference_identity_index_.find(identity);
            duplicate != reference_identity_index_.end()) {
            auto& existing = references_[duplicate->second];
            const auto merged_access = merge_reference_access(existing.access, reference.access);
            const bool x86_provenance_added = reference.x86_constant_reference_source &&
                                               !existing.x86_constant_reference_source;
            if (merged_access != existing.access || x86_provenance_added) {
                // A repeated p-code pass can refine the direction of an operand-only reference without duplicating it.
                existing.access = merged_access;
                existing.x86_constant_reference_source =
                    existing.x86_constant_reference_source || reference.x86_constant_reference_source;
                emit(EventKind::reference_added, existing.source, false, std::nullopt, false, &existing);
                mutation.finish("merged");
                return true;
            }
            mutation.finish("duplicate_noop");
            return false;
        }
        const Address source = reference.source;
        // A decoded source can receive a new reference in a later analyzer callback, so preserve edge visibility
        // separately from the source instruction's code-added sequence for historical callback queries.
        reference.reference_added_sequence = next_event_sequence_;
        const auto index = references_.size();
        const bool is_stronger_source = !reference.analysis_source;
        references_.push_back(std::move(reference));
        // Public callers may insert a reference whose flow override was set before it entered the context.
        if (references_.back().flow_override != FlowOverride::none) {
            ++artifact_statistics_.flow_overrides;
        }
        reference_identity_index_.try_emplace(identity, index);
        if (reference_target_index_built_) {
            reference_target_indices_[references_.back().target].push_back(index);
        }
        if (is_stronger_source) {
            // try_emplace preserves the earliest strong relation, matching the old first-match scan.
            reference_source_index_.try_emplace(source_key, index);
        }
        if (auto instruction = instructions_.find(source); instruction != instructions_.end()) {
            instruction->second.reference_indices.push_back(index);
        } else {
            // A small deferred index preserves references emitted before their source instruction exists.
            pending_reference_indices_by_source_[source].push_back(index);
        }
        emit(EventKind::reference_added, source, false, std::nullopt, false, &references_.back());
        mutation.finish("applied");
        return true;
    }

    /// Adds one fully mapped data object unless code or another data range overlaps it.
    /// @param data Candidate data object whose full byte range must fit mapped memory and avoid code/data conflicts.
    /// @return True when a new object is stored or an existing object at the same start is enlarged; false for an
    /// invalid, duplicate, code-overlapping, or data-overlapping range.
    /// @sideeffects Updates the ordered data map and emits `data_added` only when retained state changes.
    /// @remarks The ordered data map remains non-overlapping, so its neighbors bound data conflicts. Normal code
    /// listings use neighboring instruction entries; permissive overlapping code builds an exact page-clipped index.
    [[nodiscard]] bool add_data(DataObject data) {
        MutationScope mutation{*this, "data"};
        // Preserve the producer at insertion time so a later partial profile can reconcile this output without
        // treating data omitted by other analyzers as deleted.
        if (data.producer.empty())
            data.producer = active_analyzer_name_.empty() ? "legacy-context" : active_analyzer_name_;
        if (data.size == 0) {
            return false;
        }
        const auto end = checked_add(data.address, static_cast<std::uint64_t>(data.size - 1U));
        if (!end || !image_->find_memory_region(data.address, data.size)) {
            return false;
        }
        // All data producers share the same exact code guard so strings and pointer cells cannot disagree about
        // instruction ownership or fall back to a per-candidate full-listing scan.
        if (instruction_range_overlaps(data.address, *end)) {
            mutation.finish("overlap_rejected");
            return false;
        }
        // The data map is kept non-overlapping by this method and address-table replacement, so a range can only
        // conflict with the nearest preceding object or objects whose starts fall inside the candidate. Restricting
        // the check to those ordered neighbors keeps repeated pointer-cell insertion logarithmic as tables grow.
        const auto first_at_or_after_start = data_.lower_bound(data.address);
        if (first_at_or_after_start != data_.begin()) {
            const auto previous = std::prev(first_at_or_after_start);
            if (previous->first != data.address) {
                const auto previous_end = checked_add(previous->first,
                                                      static_cast<std::uint64_t>(previous->second.size - 1U));
                if (!previous_end || *previous_end >= data.address) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
        }
        for (auto candidate = first_at_or_after_start;
             candidate != data_.end() && candidate->first <= end.value(); ++candidate) {
            if (candidate->first == data.address) {
                continue;
            }
            // Every non-empty object beginning before the inclusive candidate end overlaps this range.
            mutation.finish("overlap_rejected");
            return false;
        }
        if (auto existing = data_.find(data.address); existing != data_.end()) {
            if (existing->second.size >= data.size) {
                mutation.finish("duplicate_noop");
                return false;
            }
            // Same-start enlargement can replace the datatype; fields from the old layout must not survive.
            discard_string_components(existing->first);
            existing->second = std::move(data);
            emit(EventKind::data_added, existing->first);
            mutation.finish("applied");
            return true;
        }
        const Address address = data.address;
        data_.emplace(address, std::move(data));
        emit(EventKind::data_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Replaces only undefined Listing units with alignment while preserving neighboring interpretations.
    /// @param alignment Nonempty `alignment` DataObject in one mapped region; its supplied metadata is retained.
    /// @return True after insertion, or false for overflow, missing memory, code overlap, or defined-data conflict.
    /// @remarks Mirrors CondenseFillerBytesAnalyzer's Listing.createData replacement of undefined units. Missing
    /// records are virtual undefined memory. Validation completes before mutation; unrelated objects, references,
    /// and functions are untouched. Work is O(log(data count) + intersecting units), with at most three prepared
    /// replacement nodes and no project-wide scan. The ordinary add_data rejection contract is unchanged.
    /// @sideeffects Emits data events and aggregate mutation telemetry for the affected units only.
    [[nodiscard]] bool add_alignment_data(DataObject alignment) {
        MutationScope mutation{*this, "data"};
        if (alignment.size == 0U || alignment.type != "alignment") {
            return false;
        }
        const auto end = checked_add(alignment.address, alignment.size - 1U);
        if (!end || !image_->find_memory_region(alignment.address, alignment.size) ||
            instruction_range_overlaps(alignment.address, *end)) {
            return false;
        }

        auto first = data_.lower_bound(alignment.address);
        if (first != data_.begin()) {
            const auto previous = std::prev(first);
            if (previous->second.size == 0U) {
                return false;
            }
            const auto previous_end = checked_add(previous->first, previous->second.size - 1U);
            if (!previous_end) {
                return false;
            }
            if (*previous_end >= alignment.address) {
                first = previous;
            }
        }
        const auto after = data_.upper_bound(*end);
        for (auto candidate = first; candidate != after; ++candidate) {
            // Reject the entire request before erasing even its undefined prefix when a later defined unit overlaps.
            if (candidate->second.size == 0U || !is_undefined_data_type(candidate->second.type) ||
                !checked_add(candidate->first, candidate->second.size - 1U)) {
                return false;
            }
        }

        // Allocate at most the alignment and two retained fragments before publishing Listing changes.
        std::map<Address, DataObject> replacements;
        if (first != after) {
            if (first->first < alignment.address) {
                DataObject prefix = first->second;
                prefix.size = static_cast<std::uint32_t>(alignment.address - prefix.address);
                prefix.type = "undefined";
                prefix.value.clear();
                replacements.emplace(prefix.address, std::move(prefix));
            }
            const auto& tail = std::prev(after)->second;
            const Address tail_end = *checked_add(tail.address, tail.size - 1U);
            if (tail_end > *end) {
                DataObject suffix = tail;
                suffix.address = *end + 1U;
                suffix.size = static_cast<std::uint32_t>(tail_end - *end);
                suffix.type = "undefined";
                suffix.value.clear();
                replacements.emplace(suffix.address, std::move(suffix));
            }
        }
        alignment.alignment = true;
        replacements.emplace(alignment.address, std::move(alignment));
        std::array<Address, 3> added_addresses{};
        std::size_t added_count{};
        for (const auto& [address, object] : replacements) {
            static_cast<void>(object);
            added_addresses[added_count++] = address;
        }
        while (first != after) {
            const Address removed_address = first->first;
            first = data_.erase(first);
            emit(EventKind::data_added, removed_address, true);
        }
        data_.merge(replacements);
        for (std::size_t index = 0U; index < added_count; ++index) {
            emit(EventKind::data_added, added_addresses[index]);
        }
        mutation.finish("applied");
        return true;
    }

    /// Defines one pointer CodeUnit and its automatic DATA relation after validating the complete pointer extent.
    /// @param address Start of the pointer cell in mapped image memory.
    /// @param size Pointer width in bytes; callers must use the image's default address width.
    /// @param target Resolved pointer destination already accepted by the calling analyzer's target policy.
    /// @return True when pointer data, its resolved value, or the corresponding DATA relation changes.
    /// @sideeffects Replaces only undefined placeholders, emits data/reference mutations, and preserves unaffected
    /// undefined prefix and suffix ranges. Existing defined non-pointer data and code are never overwritten.
    [[nodiscard]] bool add_pointer_data(Address address, std::uint32_t size, Address target) {
        MutationScope mutation{*this, "pointer_data"};
        if (size == 0U) {
            mutation.finish("empty_extent_rejected");
            return false;
        }
        const auto end = checked_add(address, static_cast<std::uint64_t>(size - 1U));
        if (!end || !image_->find_memory_region(address, size) || instruction_range_overlaps(address, *end)) {
            mutation.finish("invalid_or_code_overlapping_extent");
            return false;
        }

        const auto exact = data_.find(address);
        const bool exact_pointer = exact != data_.end() && exact->second.type == "pointer" &&
                                   exact->second.size == size;
        const auto overlaps = [&](Address data_address, const DataObject& data) {
            const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
            return data_end && !(address > *data_end || *end < data_address);
        };
        const auto replaceable_overlap = [&](Address data_address, const DataObject& data) {
            if (!overlaps(data_address, data)) {
                return true;
            }
            return is_undefined_data_type(data.type) ||
                   (data_address == address && data.type == "pointer" && data.size == size);
        };

        // Preflight all ordered neighbors before clearing anything so a rejected pointer cannot partially erase
        // undefined Listing placeholders.
        const auto first_at_or_after_start = data_.lower_bound(address);
        if (first_at_or_after_start != data_.begin() &&
            !replaceable_overlap(std::prev(first_at_or_after_start)->first,
                                 std::prev(first_at_or_after_start)->second)) {
            mutation.finish("defined_data_overlap_rejected");
            return false;
        }
        for (auto candidate = first_at_or_after_start;
             candidate != data_.end() && candidate->first <= *end; ++candidate) {
            if (!replaceable_overlap(candidate->first, candidate->second)) {
                mutation.finish("defined_data_overlap_rejected");
                return false;
            }
        }

        bool data_changed{};
        if (exact_pointer) {
            if (exact->second.referenced_address != target) {
                exact->second.referenced_address = target;
                emit(EventKind::data_added, address);
                data_changed = true;
            }
        } else {
            std::vector<DataObject> preserved_undefined;
            std::vector<Address> removed_undefined;
            const auto preserve_undefined_overlap = [&](Address data_address, const DataObject& data) {
                if (!is_undefined_data_type(data.type)) {
                    return;
                }
                const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
                if (!data_end || *data_end < address || data_address > *end) {
                    return;
                }
                removed_undefined.push_back(data_address);
                if (data_address < address) {
                    DataObject prefix = data;
                    prefix.size = static_cast<std::uint32_t>(address - data_address);
                    prefix.type = "undefined";
                    prefix.value.clear();
                    prefix.referenced_address.reset();
                    preserved_undefined.push_back(std::move(prefix));
                }
                if (*data_end > *end) {
                    DataObject suffix = data;
                    suffix.address = *end + 1U;
                    suffix.size = static_cast<std::uint32_t>(*data_end - *end);
                    suffix.type = "undefined";
                    suffix.value.clear();
                    suffix.referenced_address.reset();
                    preserved_undefined.push_back(std::move(suffix));
                }
            };
            if (first_at_or_after_start != data_.begin()) {
                const auto previous = std::prev(first_at_or_after_start);
                preserve_undefined_overlap(previous->first, previous->second);
            }
            for (auto candidate = first_at_or_after_start;
                 candidate != data_.end() && candidate->first <= *end; ++candidate) {
                preserve_undefined_overlap(candidate->first, candidate->second);
            }
            for (const Address removed_address : removed_undefined) {
                data_.erase(removed_address);
                emit(EventKind::data_added, removed_address, true);
            }
            for (auto& preserved : preserved_undefined) {
                const Address preserved_address = preserved.address;
                data_.emplace(preserved_address, std::move(preserved));
                emit(EventKind::data_added, preserved_address);
            }

            DataObject pointer{address, size, "pointer"};
            pointer.referenced_address = target;
            if (!add_data(std::move(pointer))) {
                mutation.finish("pointer_data_creation_rejected");
                return false;
            }
            data_changed = true;
        }

        // Ghidra's CreateDataCmd materializes an automatic DEFAULT DATA reference for a pointer CodeUnit.
        const bool reference_changed = add_reference(
            Reference{address, target, ReferenceKind::data, std::nullopt, std::nullopt, FlowOverride::none, false});
        mutation.finish(data_changed || reference_changed ? "applied" : "duplicate_noop");
        return data_changed || reference_changed;
    }

    /// Adds one recovered string after replacing undefined Listing placeholders in its byte range.
    /// @param string Candidate bytes, encoding, terminator state, and exact inclusive Listing extent.
    /// @param replaceable_contained_string_end Optional inclusive end of the unpadded candidate. When present, permits
    /// exactly one existing same-type string strictly inside the candidate whose end equals this address, matching
    /// Ghidra StringsAnalyzer's opt-in contained-string replacement rule; Reference callers omit this value.
    /// @return True when a new string and corresponding DataObject are retained; false for invalid input, code or
    /// defined-data conflicts, an existing string at the same start address, or an ineligible contained string.
    /// @sideeffects Splits intersected undefined units around the new string, updates ordered Listing indexes, and
    /// emits removal and addition events for every committed Listing mutation.
    [[nodiscard]] bool add_string(StringRecord string,
                                  std::optional<Address> replaceable_contained_string_end = std::nullopt) {
        MutationScope mutation{*this, "string"};
        if (string.producer.empty())
            string.producer = active_analyzer_name_.empty() ? "legacy-context" : active_analyzer_name_;
        if (string.size == 0 || string.value.empty() || string.character_width == 0) {
            return false;
        }
        const auto encoded_size = string.value.size() * static_cast<std::size_t>(string.character_width);
        if (encoded_size > string.size) {
            return false;
        }
        const auto duplicate = std::find_if(strings_.begin(), strings_.end(), [&](const StringRecord& existing) {
            return existing.address == string.address;
        });
        if (duplicate != strings_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const auto end = checked_add(string.address, static_cast<std::uint64_t>(string.size - 1U));
        if (!end || !image_->find_memory_region(string.address, string.size) ||
            instruction_range_overlaps(string.address, *end)) {
            mutation.finish("overlap_rejected");
            return false;
        }
        if (replaceable_contained_string_end &&
            (*replaceable_contained_string_end < string.address || *replaceable_contained_string_end > *end)) {
            mutation.finish("invalid_replacement_extent");
            return false;
        }

        // Ghidra's clearAllUndefined permits a string command to replace undefined code units, but any interpreted
        // data in the target extent blocks Reference. The standalone Strings analyzer opts into one narrower
        // exception: an existing same-type suffix string may be replaced when its end equals the raw candidate end.
        // Preserve only unaffected edges of larger undefined placeholders in either case.
        std::vector<DataObject> preserved_undefined;
        std::vector<Address> removed_undefined;
        std::optional<Address> contained_string_to_replace;
        const auto consider_data_overlap = [&](Address data_address, const DataObject& data) {
            const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
            if (!data_end || *data_end < string.address || data_address > *end) {
                return true;
            }
            if (!is_undefined_data_type(data.type)) {
                if (!replaceable_contained_string_end || contained_string_to_replace ||
                    data_address <= string.address || data_address > *replaceable_contained_string_end ||
                    *data_end != *replaceable_contained_string_end || data.type != string.type ||
                    data.character_width != string.character_width) {
                    return false;
                }
                const auto existing_string =
                    std::ranges::find_if(strings_, [data_address](const StringRecord& candidate) {
                        return candidate.address == data_address;
                    });
                if (existing_string == strings_.end() || existing_string->size != data.size ||
                    existing_string->type != string.type ||
                    existing_string->character_width != string.character_width) {
                    return false;
                }
                contained_string_to_replace = data_address;
                return true;
            }
            removed_undefined.push_back(data_address);
            if (data_address < string.address) {
                DataObject prefix = data;
                prefix.size = static_cast<std::uint32_t>(string.address - data_address);
                prefix.type = "undefined";
                prefix.value.clear();
                prefix.referenced_address.reset();
                preserved_undefined.push_back(std::move(prefix));
            }
            if (*data_end > *end) {
                DataObject suffix = data;
                suffix.address = *end + 1U;
                suffix.size = static_cast<std::uint32_t>(*data_end - *end);
                suffix.type = "undefined";
                suffix.value.clear();
                suffix.referenced_address.reset();
                preserved_undefined.push_back(std::move(suffix));
            }
            return true;
        };
        const auto first_at_or_after_start = data_.lower_bound(string.address);
        if (first_at_or_after_start != data_.begin() &&
            !consider_data_overlap(std::prev(first_at_or_after_start)->first,
                                   std::prev(first_at_or_after_start)->second)) {
            mutation.finish("overlap_rejected");
            return false;
        }
        for (auto candidate = first_at_or_after_start;
             candidate != data_.end() && candidate->first <= *end; ++candidate) {
            if (!consider_data_overlap(candidate->first, candidate->second)) {
                mutation.finish("overlap_rejected");
                return false;
            }
        }

        // Remove old placeholders only after every conflicting data unit has been rejected, so the update is atomic.
        for (const Address address : removed_undefined) {
            data_.erase(address);
            emit(EventKind::data_added, address, true);
        }
        if (contained_string_to_replace) {
            // The opt-in path mirrors DataUtilities.CLEAR_ALL_CONFLICT_DATA after StringsAnalyzer validates the
            // contained datatype and shared raw end; Reference keeps the default strict defined-data conflict rule.
            data_.erase(*contained_string_to_replace);
            std::erase_if(strings_, [address = *contained_string_to_replace](const StringRecord& existing) {
                return existing.address == address;
            });
            emit(EventKind::data_added, *contained_string_to_replace, true);
        }
        for (auto& data : preserved_undefined) {
            const Address address = data.address;
            data_.emplace(address, std::move(data));
            emit(EventKind::data_added, address);
        }
        const Address address = string.address;
        const auto size = string.size;
        const auto type = string.type;
        if (!add_data(
                DataObject{address, size, type, string.value, false, string.aligned, true, string.character_width})) {
            return false;
        }
        strings_.push_back(std::move(string));
        mutation.finish("applied");
        return true;
    }

    /// Adds one symbol while preserving source priority and at most one primary symbol per address.
    /// @param symbol Symbol name, namespace, kind, primary intent, and provenance to retain.
    /// @return True when a new symbol record is stored; false for a duplicate identity.
    [[nodiscard]] bool add_symbol(SymbolRecord symbol) {
        MutationScope mutation{*this, "symbol"};
        if (symbol.producer.empty())
            symbol.producer = active_analyzer_name_.empty() ? "legacy-context" : active_analyzer_name_;
        const auto duplicate = std::find_if(symbols_.begin(), symbols_.end(), [&](const SymbolRecord& existing) {
            return existing.address == symbol.address && existing.demangled_name == symbol.demangled_name &&
                   existing.kind == symbol.kind;
        });
        if (duplicate != symbols_.end()) {
            if (symbol_source_priority(symbol.source) <= symbol_source_priority(duplicate->source)) {
                mutation.finish("superseded_by_priority");
                return false;
            }
            // A later reliable import can strengthen an existing record without creating a duplicate label.
            duplicate->source = symbol.source;
            duplicate->producer = std::move(symbol.producer);
            if (symbol.primary) {
                for (auto& existing : symbols_) {
                    if (existing.address == symbol.address && existing.primary &&
                        symbol_source_priority(existing.source) <= symbol_source_priority(symbol.source)) {
                        existing.primary = false;
                    }
                }
                duplicate->primary = true;
            }
            emit(EventKind::symbol_added, duplicate->address);
            mutation.finish("applied");
            return true;
        }
        if (symbol.primary) {
            const auto current_primary = std::find_if(symbols_.begin(), symbols_.end(), [&](const SymbolRecord& item) {
                return item.address == symbol.address && item.primary;
            });
            if (current_primary != symbols_.end() &&
                symbol_source_priority(symbol.source) < symbol_source_priority(current_primary->source)) {
                // Ghidra source priority keeps imported or user names primary over later analysis labels.
                symbol.primary = false;
            } else {
                for (auto& existing : symbols_) {
                    if (existing.address == symbol.address && existing.primary) {
                        existing.primary = false;
                    }
                }
            }
        }
        symbols_.push_back(std::move(symbol));
        emit(EventKind::symbol_added, symbols_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records one discovered address table and materializes its pointer cells and references.
    /// @param table Candidate primary pointer entries and optional secondary switch-index bytes.
    /// @return True when the table is retained; false when its ranges are invalid, conflicting, or duplicate.
    /// @sideeffects May split replaceable undefined data, add pointer data and references, append the table, and emit
    /// corresponding mutation events.
    /// @remarks Preflight preserves defined listing data and instructions while allowing the exact pointer units and
    /// undefined placeholders that Ghidra's `AddressTable.makeTable()` replaces.
    [[nodiscard]] bool add_address_table(AddressTableRecord table) {
        MutationScope mutation{*this, "address_table"};
        if (table.targets.empty() || table.entry_size == 0) {
            return false;
        }
        if (table.targets.size() > std::numeric_limits<std::uint32_t>::max() / table.entry_size) {
            return false;
        }
        const auto byte_size = static_cast<std::uint64_t>(table.entry_size) * table.targets.size();
        if (byte_size > std::numeric_limits<std::uint32_t>::max()) {
            return false;
        }
        // Secondary indexes are switch metadata, so retain them only when the original byte-array contract is intact.
        if (table.secondary_index_address.has_value() != !table.secondary_index_values.empty()) {
            return false;
        }
        if (table.secondary_index_address) {
            const auto expected_index_address = checked_add(table.address, byte_size);
            const auto index_size = table.secondary_index_values.size();
            const auto zero_count = static_cast<std::size_t>(
                std::count(table.secondary_index_values.begin(), table.secondary_index_values.end(), std::uint8_t{0}));
            if (!expected_index_address || *table.secondary_index_address != *expected_index_address ||
                table.targets.size() >= 128U || index_size < table.targets.size() || zero_count >= index_size ||
                zero_count >= 100U ||
                !std::all_of(
                    table.secondary_index_values.begin(), table.secondary_index_values.end(),
                    [&](std::uint8_t value) { return value < table.targets.size(); }) ||
                !image_->find_memory_region(*table.secondary_index_address, index_size)) {
                return false;
            }
        }
        const auto duplicate = std::find_if(address_tables_.begin(), address_tables_.end(),
                                            [&](const auto& existing) { return existing.address == table.address; });
        if (duplicate != address_tables_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        // AddressTable.makeTable clears conflicting undefined code units, but
        // it must preserve any defined data or instructions that overlap the
        // candidate. Preflight the entire table before replacing placeholders.
        const auto table_end = checked_add(table.address, byte_size - 1U);
        if (!table_end) {
            return false;
        }
        for (std::size_t index = 0; index < table.targets.size(); ++index) {
            const auto offset = static_cast<std::uint64_t>(index) * table.entry_size;
            const auto cell = checked_add(table.address, offset);
            if (!cell || !image_->find_memory_region(*cell, table.entry_size)) {
                return false;
            }
            const auto cell_end = checked_add(*cell, table.entry_size - 1U);
            if (!cell_end) {
                return false;
            }
            const auto conflicts_with_defined_data = [&](Address data_address, const DataObject& data) {
                const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
                return data_end && !(*cell_end < data_address || *cell > *data_end) &&
                       !(data_address == *cell && data.size == table.entry_size &&
                         (data.type == "pointer" || data.type == "relocated pointer")) &&
                       !is_undefined_data_type(data.type);
            };
            // The shared range query uses ordered neighbors for normal listings and its exact page index when
            // permissive direct insertions created overlapping code units; scanning millions of instructions for
            // every pointer cell made large address tables quadratic in listing size.
            if (instruction_range_overlaps(*cell, *cell_end)) {
                mutation.finish("overlap_rejected");
                return false;
            }
            // Data objects never overlap each other, so inspect only a predecessor spanning this cell and records
            // whose starts lie within it. This is equivalent to scanning the complete map under that invariant.
            const auto first_at_or_after_cell = data_.lower_bound(*cell);
            if (first_at_or_after_cell != data_.begin()) {
                const auto previous = std::prev(first_at_or_after_cell);
                const auto previous_end = checked_add(previous->first,
                                                      static_cast<std::uint64_t>(previous->second.size - 1U));
                if (previous_end && *previous_end >= *cell && conflicts_with_defined_data(previous->first,
                                                                                           previous->second)) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
            for (auto candidate = first_at_or_after_cell;
                 candidate != data_.end() && candidate->first <= *cell_end; ++candidate) {
                if (conflicts_with_defined_data(candidate->first, candidate->second)) {
                    mutation.finish("overlap_rejected");
                    return false;
                }
            }
        }

        // DataObject can represent a larger undefined code unit, including an
        // undefined pointer array. Split any unaffected prefix or suffix so
        // pointer creation replaces only the bytes owned by the table.
        std::vector<DataObject> preserved_undefined;
        std::vector<Address> removed_undefined;
        const auto preserve_undefined_overlap = [&](Address data_address, const DataObject& data) {
            if (!is_undefined_data_type(data.type)) {
                return;
            }
            const auto data_end = checked_add(data_address, static_cast<std::uint64_t>(data.size - 1U));
            if (!data_end || *data_end < table.address || data_address > *table_end) {
                return;
            }
            removed_undefined.push_back(data_address);
            if (data_address < table.address) {
                DataObject prefix = data;
                prefix.size = static_cast<std::uint32_t>(table.address - data_address);
                prefix.type = "undefined";
                prefix.value.clear();
                prefix.referenced_address.reset();
                preserved_undefined.push_back(std::move(prefix));
            }
            if (*data_end > *table_end) {
                DataObject suffix = data;
                suffix.address = *table_end + 1U;
                suffix.size = static_cast<std::uint32_t>(*data_end - *table_end);
                suffix.type = "undefined";
                suffix.value.clear();
                suffix.referenced_address.reset();
                preserved_undefined.push_back(std::move(suffix));
            }
        };
        // Undefined placeholders are split only where they intersect the new table; unrelated data nodes are not
        // revisited for each accepted table.
        const auto first_at_or_after_table = data_.lower_bound(table.address);
        if (first_at_or_after_table != data_.begin()) {
            const auto previous = std::prev(first_at_or_after_table);
            preserve_undefined_overlap(previous->first, previous->second);
        }
        for (auto candidate = first_at_or_after_table;
             candidate != data_.end() && candidate->first <= *table_end; ++candidate) {
            preserve_undefined_overlap(candidate->first, candidate->second);
        }
        for (const Address address : removed_undefined) {
            data_.erase(address);
            emit(EventKind::data_added, address, true);
        }
        for (auto& data : preserved_undefined) {
            const Address address = data.address;
            data_.emplace(address, std::move(data));
            emit(EventKind::data_added, address);
        }

        for (std::size_t index = 0; index < table.targets.size(); ++index) {
            const auto cell = checked_add(table.address, static_cast<std::uint64_t>(index) * table.entry_size);
            if (!cell) {
                return false;
            }
            const Address target = table.targets[index];
            if (auto existing = data_.find(*cell); existing != data_.end()) {
                // AddressTable.makeTable accepts existing pointers, including relocation-backed pointer data, and still binds its resolved value.
                existing->second.referenced_address = target;
            } else {
                DataObject pointer{*cell, table.entry_size, "pointer"};
                pointer.referenced_address = target;
                if (!add_data(std::move(pointer))) {
                    return false;
                }
            }
            // Pointer data creates the same cell-to-target data edge in Ghidra's ReferenceManager.
            static_cast<void>(add_reference(
                Reference{*cell, target, ReferenceKind::data, std::nullopt, std::nullopt, FlowOverride::none, false}));
        }
        address_tables_.push_back(std::move(table));
        emit(EventKind::address_table_added, address_tables_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records one validated embedded media object and exposes it as listing data.
    [[nodiscard]] bool add_embedded_media(EmbeddedMediaRecord media) {
        MutationScope mutation{*this, "embedded_media"};
        if (!media.validated || media.size == 0) {
            return false;
        }
        const auto duplicate = std::find_if(embedded_media_.begin(), embedded_media_.end(),
                                            [&](const auto& existing) { return existing.address == media.address; });
        if (duplicate != embedded_media_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (!add_data(DataObject{media.address, media.size, media.type})) {
            return false;
        }
        embedded_media_.push_back(std::move(media));
        emit(EventKind::embedded_media_added, embedded_media_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Records a selected datatype archive and whether its application succeeded.
    [[nodiscard]] bool add_data_archive(DataArchiveRecord archive) {
        MutationScope mutation{*this, "data_archive"};
        const auto duplicate = std::find_if(data_archives_.begin(), data_archives_.end(),
                                            [&](const auto& existing) { return existing.path == archive.path; });
        if (duplicate != data_archives_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        data_archives_.push_back(std::move(archive));
        emit(EventKind::data_archive_added, 0);
        mutation.finish("applied");
        return true;
    }

    /// Stores one PDB symbol and merges supported metadata when providers repeat the same record.
    /// @param symbol Imported PDB record with a mapped address, type identity, and procedure attributes.
    /// @return True when a record is inserted or gains a previously missing type index or no-return attribute.
    [[nodiscard]] bool add_pdb_symbol(PdbSymbolRecord symbol) {
        MutationScope mutation{*this, "pdb_symbol"};
        const auto duplicate = std::find_if(pdb_symbols_.begin(), pdb_symbols_.end(), [&](const auto& existing) {
            return existing.address == symbol.address && existing.name == symbol.name;
        });
        if (duplicate != pdb_symbols_.end()) {
            // Universal and DIA providers can discover one address independently; keep whichever source contributes
            // the richer signature/data type while never replacing already accepted positive metadata.
            bool enriched{};
            if (!duplicate->no_return && symbol.no_return) {
                duplicate->no_return = true;
                enriched = true;
            }
            if (duplicate->type_index == 0U && symbol.type_index != 0U) {
                duplicate->type_index = symbol.type_index;
                enriched = true;
            }
            if (enriched) {
                emit(EventKind::pdb_symbol_added, duplicate->address);
                mutation.finish("metadata_upgraded");
                return true;
            }
            mutation.finish("duplicate_noop");
            return false;
        }
        pdb_symbols_.push_back(std::move(symbol));
        emit(EventKind::pdb_symbol_added, pdb_symbols_.back().address);
        mutation.finish("applied");
        return true;
    }

    /// Stores one PDB type-graph node without replacing a declaration at the same TPI identity.
    [[nodiscard]] bool add_pdb_type(PdbTypeRecord type) {
        MutationScope mutation{*this, "pdb_type"};
        const auto duplicate = std::find_if(pdb_types_.begin(), pdb_types_.end(), [&](const auto& existing) {
            return existing.type_index == type.type_index;
        });
        if (duplicate != pdb_types_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        pdb_types_.push_back(std::move(type));
        emit(EventKind::pdb_type_added, 0);
        mutation.finish("applied");
        return true;
    }

    /// Marks a local address as an external entry point.
    [[nodiscard]] bool add_external_entry(Address address) {
        MutationScope mutation{*this, "external_entry"};
        if (!external_entries_.insert(address).second) {
            mutation.finish("duplicate_noop");
            return false;
        }
        emit(EventKind::external_entry_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Updates a function signature only when the recovered contract changes and its source has sufficient priority.
    /// @param entry Entry address of the function whose signature is updated.
    /// @param calling_convention ABI calling-convention name to retain.
    /// @param return_type Rendered return type retained with the signature.
    /// @param parameters Ordered parameter types and storage descriptions.
    /// @param variadic Whether the signature accepts additional arguments.
    /// @param committed Whether the signature is committed rather than speculative.
    /// @param source Provenance whose priority is compared with the stored signature.
    /// @param complete_parameter_id Whether this same mutation also completes recovered parameter analysis.
    /// @param pdb_signature_type_index Exact CodeView LF_PROCEDURE/LF_MFUNCTION index when the source is PDB.
    /// @return True when signature facts or completion state change; all mutations emit at most one function event.
    [[nodiscard]] bool set_function_signature(Address entry, std::string calling_convention, std::string return_type,
                                              std::vector<FunctionParameter> parameters, bool variadic,
                                              bool committed = true, SymbolSource source = SymbolSource::analysis,
                                              bool complete_parameter_id = false,
                                              std::optional<std::uint32_t> pdb_signature_type_index = std::nullopt) {
        MutationScope mutation{*this, "function_signature"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        if (symbol_source_priority(source) < symbol_source_priority(function->second.signature_source)) {
            mutation.finish("superseded_by_priority");
            return false;
        }
        const bool signature_changed =
            function->second.calling_convention != calling_convention || function->second.return_type != return_type ||
            function->second.parameters != parameters || function->second.variadic != variadic ||
            function->second.signature_committed != committed || function->second.signature_source != source ||
            function->second.pdb_signature_type_index != pdb_signature_type_index;
        const bool completion_changed = complete_parameter_id && !function->second.parameter_id_complete;
        const bool attempt_changed = complete_parameter_id && !function->second.parameter_id_attempted;
        if (!signature_changed && !completion_changed && !attempt_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (signature_changed) {
            // Parameter analysis describes a particular prototype, so a signature update invalidates old cached state.
            function->second.parameter_id_complete = false;
            function->second.parameter_id_attempted = false;
            function->second.calling_convention = std::move(calling_convention);
            function->second.return_type = std::move(return_type);
            function->second.parameters = std::move(parameters);
            function->second.variadic = variadic;
            if (function->second.signature_committed != committed) {
                if (committed) {
                    ++artifact_statistics_.committed_signatures;
                } else {
                    --artifact_statistics_.committed_signatures;
                }
            }
            function->second.signature_committed = committed;
            function->second.signature_source = source;
            function->second.pdb_signature_type_index = pdb_signature_type_index;
        }
        if (complete_parameter_id) {
            // Commit the recovered signature and its completion fact atomically to avoid event-driven re-analysis.
            function->second.parameter_id_complete = true;
            function->second.parameter_id_attempted = true;
        }
        if (signature_changed || completion_changed) {
            emit(EventKind::function_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Changes a primary function label and its optional namespace while retaining its body and source priority.
    /// @param entry Entry address of the function to rename.
    /// @param name New nonempty primary name to apply.
    /// @param source Provenance whose priority is compared with the existing name.
    /// @param namespace_name Optional namespace path to store with the name; omitted preserves the current path.
    /// @param emit_function_changed Whether to also emit a broad function-state event; false models a primary-symbol
    /// rename that Ghidra reports only as SYMBOL_RENAMED.
    /// @return True when the name, namespace, or source priority changes.
    [[nodiscard]] bool set_function_name(Address entry, std::string name,
                                         SymbolSource source = SymbolSource::analysis,
                                         std::optional<std::string> namespace_name = std::nullopt,
                                         bool emit_function_changed = true) {
        MutationScope mutation{*this, "function_name"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || name.empty()) {
            return false;
        }
        if (symbol_source_priority(source) < symbol_source_priority(function->second.name_source)) {
            mutation.finish("superseded_by_priority");
            return false;
        }
        const bool name_changed = function->second.name != name || function->second.name_source != source;
        const bool namespace_changed = namespace_name && function->second.namespace_name != *namespace_name;
        if (!name_changed && !namespace_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        if (name_changed) {
            const bool previously_named = function->second.name_source != SymbolSource::default_source;
            const bool newly_named = source != SymbolSource::default_source;
            if (previously_named != newly_named) {
                if (newly_named) {
                    ++artifact_statistics_.named_functions;
                } else {
                    --artifact_statistics_.named_functions;
                }
            }
            function->second.name = std::move(name);
            function->second.name_source = source;
        }
        if (namespace_name)
            function->second.namespace_name = std::move(*namespace_name);
        if (emit_function_changed || !name_changed) {
            emit(EventKind::function_changed, entry);
        }
        if (name_changed) {
            // Keep name-dependent analyzers off the much noisier generic function_changed stream, which also carries
            // body, signature, calling-convention, and no-return updates for every analyzed function.
            emit(EventKind::function_name_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Applies a demangled name to an imported symbol and emits a symbol event.
    [[nodiscard]] bool set_external_demangled_name(Address iat_address, std::string name) {
        MutationScope mutation{*this, "external_symbol_name"};
        auto symbol = std::find_if(external_symbols_.begin(), external_symbols_.end(),
                                   [&](const ExternalSymbol& item) { return item.iat_address == iat_address; });
        if (symbol == external_symbols_.end() || name.empty() || symbol->demangled_name == name) {
            mutation.finish(symbol != external_symbols_.end() && symbol->demangled_name == name ? "duplicate_noop"
                                                                                               : "rejected");
            return false;
        }
        symbol->demangled_name = std::move(name);
        emit(EventKind::external_changed, iat_address);
        mutation.finish("applied");
        return true;
    }

    /// Marks a function's recovered parameter analysis as complete or clears its retry guard.
    /// @param entry Entry address of the function whose parameter-analysis state changes.
    /// @param complete Whether structured recovery committed successfully; false clears completion and retry state.
    /// @return True when either cached state changed; only a completion change emits a function event.
    [[nodiscard]] bool set_parameter_id_complete(Address entry, bool complete = true) {
        MutationScope mutation{*this, "parameter_id_state"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        const bool completion_changed = function->second.parameter_id_complete != complete;
        const bool attempt_changed = function->second.parameter_id_attempted != complete;
        if (!completion_changed && !attempt_changed) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.parameter_id_complete = complete;
        function->second.parameter_id_attempted = complete;
        if (completion_changed) {
            emit(EventKind::function_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Caches one successful decompilation pass that produced no structured parameter commit.
    /// @param entry Entry address of the function whose analysis attempt completed without a signature update.
    /// @return True when the transient retry guard changed; no program fact or event is emitted.
    [[nodiscard]] bool set_parameter_id_attempted(Address entry) {
        MutationScope mutation{*this, "parameter_id_state"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.parameter_id_complete ||
            function->second.parameter_id_attempted) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        // This cache prevents function_changed feedback from repeating an expensive no-op pass in the same analysis.
        function->second.parameter_id_attempted = true;
        mutation.finish("applied");
        return true;
    }

    /// Marks a function as having an applied decompiler switch model.
    [[nodiscard]] bool set_switch_recovered(Address entry, bool recovered = true) {
        MutationScope mutation{*this, "switch_recovery"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.switch_recovered == recovered) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        function->second.switch_recovered = recovered;
        emit(EventKind::function_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Adds a stack variable, merging intersecting storage ranges as Ghidra does.
    [[nodiscard]] bool add_stack_variable(Address function_entry, StackVariable variable) {
        MutationScope mutation{*this, "stack_variable"};
        auto function = functions_.find(function_entry);
        if (function == functions_.end()) {
            return false;
        }
        if (variable.size == 0U) {
            variable.size = 1U;
        }
        const auto last_byte = [](const StackVariable& item) -> std::optional<std::int64_t> {
            if (item.size == 0U) {
                return std::nullopt;
            }
            const auto span = static_cast<std::int64_t>(item.size - 1U);
            if (item.offset > std::numeric_limits<std::int64_t>::max() - span) {
                return std::nullopt;
            }
            return item.offset + span;
        };
        auto merged_last = last_byte(variable);
        if (!merged_last) {
            mutation.finish("invalid_range");
            return false;
        }

        // NewFunctionStackAnalysisCmd.getVariablesIntersecting() returns the
        // first existing variable touched by the new access. Its caller keeps
        // that variable unchanged when its length already equals the access
        // width, even if the access starts at another byte within the range.
        // Preserve that behavior before the native fixed-point range merge.
        const StackVariable* first_direct_overlap{};
        for (const auto& existing : function->second.stack_variables) {
            const auto existing_last = last_byte(existing);
            if (!existing_last || existing.offset > *merged_last || *existing_last < variable.offset) {
                continue;
            }
            if (first_direct_overlap == nullptr || existing.offset < first_direct_overlap->offset) {
                first_direct_overlap = &existing;
            }
        }
        if (first_direct_overlap != nullptr && first_direct_overlap->size == variable.size) {
            mutation.finish("same_width_overlap_noop");
            return false;
        }

        // Ghidra's NewFunctionStackAnalysisCmd.accumulateVariable() merges every
        // existing variable touched by a new stack reference into one undefined
        // storage range. Expand to a fixed point so a new range that bridges two
        // prior ranges also merges both of them.
        auto merged_first = variable.offset;
        std::vector<std::size_t> overlapping_indices;
        std::vector<bool> included(function->second.stack_variables.size(), false);
        bool expanded = true;
        while (expanded) {
            expanded = false;
            for (std::size_t index = 0; index < function->second.stack_variables.size(); ++index) {
                if (included[index]) {
                    continue;
                }
                const auto& existing = function->second.stack_variables[index];
                const auto existing_last = last_byte(existing);
                if (!existing_last || existing.offset > *merged_last || *existing_last < merged_first) {
                    continue;
                }
                included[index] = true;
                overlapping_indices.push_back(index);
                if (existing.offset < merged_first) {
                    merged_first = existing.offset;
                    variable.name = existing.name;
                    variable.parameter = existing.parameter;
                }
                *merged_last = std::max(*merged_last, *existing_last);
                expanded = true;
            }
        }

        const auto merged_span = static_cast<std::uint64_t>(*merged_last) -
                                 static_cast<std::uint64_t>(merged_first);
        if (merged_span >= std::numeric_limits<std::uint32_t>::max()) {
            mutation.finish("invalid_range");
            return false;
        }
        const auto merged_width = merged_span + 1U;
        variable.offset = merged_first;
        variable.size = static_cast<std::uint32_t>(merged_width);

        if (overlapping_indices.size() == 1U) {
            const auto& existing = function->second.stack_variables[overlapping_indices.front()];
            if (existing.offset == variable.offset && existing.size == variable.size) {
                mutation.finish("duplicate_noop");
                return false;
            }
        }

        const bool had_frame_metadata = has_stack_frame_metadata(function->second);
        std::ranges::sort(overlapping_indices, std::greater<>{});
        for (const auto index : overlapping_indices) {
            function->second.stack_variables.erase(function->second.stack_variables.begin() +
                                                   static_cast<std::ptrdiff_t>(index));
            if (artifact_statistics_.stack_variables != 0U) {
                --artifact_statistics_.stack_variables;
            }
        }
        function->second.stack_variables.push_back(std::move(variable));
        ++artifact_statistics_.stack_variables;
        if (!had_frame_metadata) {
            ++artifact_statistics_.functions_with_stack_frames;
        }
        emit(EventKind::function_changed, function_entry);
        mutation.finish("applied");
        return true;
    }

    /// Adds or changes a flow override on matching references and keeps their duplicate-lookup keys synchronized.
    /// @param source Instruction address whose outgoing flow is being overridden.
    /// @param override_kind Desired override, or `none` to restore preserved original flow kinds.
    /// @param target Optional destination that narrows the update to one outgoing reference.
    /// @return True when at least one matching reference changes; otherwise false.
    [[nodiscard]] bool set_flow_override(Address source, FlowOverride override_kind,
                                         std::optional<Address> target = std::nullopt) {
        MutationScope mutation{*this, "flow_override"};
        bool changed = false;
        /// Reuses the existing map node so kind repair cannot allocate a second index entry for one relation.
        const auto replace_reference_kind = [&](std::size_t reference_index, ReferenceKind replacement) {
            auto& reference = references_[reference_index];
            auto identity = reference_identity_index_.extract(
                ReferenceIdentity{reference.source, reference.target, reference.kind, reference.operand_index,
                                  reference.stack_offset});
            reference.kind = replacement;
            if (!identity.empty()) {
                identity.key() = ReferenceIdentity{reference.source, reference.target, reference.kind,
                                                   reference.operand_index, reference.stack_offset};
                reference_identity_index_.insert(std::move(identity));
            }
        };
        const std::vector<std::size_t>* source_reference_indices{};
        if (const auto instruction = instructions_.find(source); instruction != instructions_.end()) {
            source_reference_indices = &instruction->second.reference_indices;
        } else if (const auto pending = pending_reference_indices_by_source_.find(source);
                   pending != pending_reference_indices_by_source_.end()) {
            source_reference_indices = &pending->second;
        }
        if (source_reference_indices == nullptr) {
            mutation.finish("duplicate_noop");
            return false;
        }
        for (const std::size_t reference_index : *source_reference_indices) {
            auto& reference = references_[reference_index];
            if ((!target || reference.target == *target) &&
                (is_call_reference(reference.kind) || reference.kind == ReferenceKind::unconditional_jump ||
                 reference.kind == ReferenceKind::conditional_jump || reference.kind == ReferenceKind::computed_jump ||
                 reference.flow_original_kind) &&
                reference.flow_override != override_kind) {
                if (override_kind == FlowOverride::none && reference.flow_original_kind) {
                    const Reference previous_reference = reference;
                    emit(EventKind::reference_added, previous_reference.source, true, std::nullopt, false,
                         &previous_reference);
                    replace_reference_kind(reference_index, *reference.flow_original_kind);
                    reference.fallthrough = reference.flow_original_fallthrough;
                    reference.flow_original_kind.reset();
                    reference.flow_original_fallthrough.reset();
                    reference.flow_override = FlowOverride::none;
                    emit(EventKind::reference_added, reference.source, false, std::nullopt, false, &reference);
                    --artifact_statistics_.flow_overrides;
                    changed = true;
                    continue;
                }
                if (override_kind == FlowOverride::call_return &&
                    (reference.kind == ReferenceKind::unconditional_jump ||
                     reference.kind == ReferenceKind::conditional_jump ||
                     reference.kind == ReferenceKind::computed_jump)) {
                    // SharedReturnJumpAnalyzer accepts every unconditional jump type, including COMPUTED_JUMP, and
                    // the call-like reference kind keeps CFG and flow-override consumers synchronized.
                    reference.flow_original_kind = reference.kind;
                    reference.flow_original_fallthrough = reference.fallthrough;
                    const Reference previous_reference = reference;
                    emit(EventKind::reference_added, previous_reference.source, true, std::nullopt, false,
                         &previous_reference);
                    const ReferenceKind call_kind = reference.kind == ReferenceKind::conditional_jump
                                                         ? ReferenceKind::conditional_call
                                                     : reference.kind == ReferenceKind::computed_jump
                                                         ? ReferenceKind::computed_call
                                                         : ReferenceKind::unconditional_call;
                    replace_reference_kind(reference_index, call_kind);
                    if (const auto instruction = instructions_.find(source); instruction != instructions_.end()) {
                        // Match Ghidra's effective Instruction.getFallThrough(): an unconditional JMP converted to
                        // CALL_RETURN remains a CALL_TERMINATOR and has no fallthrough. Only instructions whose
                        // decoded flow supports fallthrough acquire the next-instruction address. The old code
                        // invented one for every override, causing Subroutine References to reject a valid call
                        // candidate when its destination happened to equal the JMP's end address.
                        reference.fallthrough = instruction->second.instruction.flow.has_fallthrough
                                                    ? checked_add(source, instruction->second.instruction.length)
                                                    : std::nullopt;
                    }
                    emit(EventKind::reference_added, reference.source, false, std::nullopt, false, &reference);
                }
                if (reference.flow_override == FlowOverride::none && override_kind != FlowOverride::none) {
                    ++artifact_statistics_.flow_overrides;
                } else if (reference.flow_override != FlowOverride::none && override_kind == FlowOverride::none) {
                    --artifact_statistics_.flow_overrides;
                }
                reference.flow_override = override_kind;
                changed = true;
            }
        }
        if (changed) {
            emit(EventKind::flow_changed, source);
            mutation.finish("applied");
        } else {
            mutation.finish("duplicate_noop");
        }
        return changed;
    }

    /// Clears Listing flow reachable from unreferenced fall-throughs after calls whose target is known not to return.
    /// @param repaired_call_fallthroughs Pairs of call source and its no-return fall-through address.
    /// @return Number of removed instruction starts; zero when every candidate remains reachable or protected.
    /// @sideeffects Removes each accepted instruction and its outgoing Listing relations, emits removal events, then
    /// rebuilds the affected function bodies and stable reference indexes once for the complete callback batch.
    /// @remarks This follows decoded jump and fall-through edges like ClearFlowAndRepairCmd's SimpleBlockModel walk.
    /// The flow working set is capped at 65,536 instructions and causal pairs plus 262,144 edges; an over-budget batch
    /// is left intact so malformed or unusually broad flow cannot retain an unbounded graph or rollback snapshot.
    [[nodiscard]] std::size_t clear_unreferenced_call_fallthrough_instructions(
        std::span<const std::pair<Address, Address>> repaired_call_fallthroughs,
        std::vector<Address>* removed_instruction_addresses = nullptr,
        std::vector<Reference>* removed_references = nullptr,
        std::map<Address, sleigh_runtime::Instruction>* removed_instruction_snapshots = nullptr,
        std::map<Address, std::set<Address>>* removed_instruction_no_return_targets = nullptr,
        std::map<Address, std::optional<Address>>* removed_instruction_owners = nullptr) {
        if (removed_instruction_addresses != nullptr) {
            removed_instruction_addresses->clear();
        }
        if (removed_references != nullptr) {
            removed_references->clear();
        }
        if (removed_instruction_snapshots != nullptr) {
            removed_instruction_snapshots->clear();
        }
        if (removed_instruction_no_return_targets != nullptr) {
            removed_instruction_no_return_targets->clear();
        }
        if (removed_instruction_owners != nullptr) {
            removed_instruction_owners->clear();
        }
        MutationScope mutation{*this, "no_return_flow_repair"};
        std::map<Address, std::set<Address>> call_sources_by_fallthrough;
        std::map<Address, std::set<Address>> no_return_targets_by_fallthrough;
        for (const auto& [call_source, fallthrough] : repaired_call_fallthroughs) {
            if (const auto* outgoing = reference_indices_from(call_source)) {
                for (const std::size_t reference_index : *outgoing) {
                    const Reference& reference = references_[reference_index];
                    if (is_call_reference(reference.kind) &&
                        reference.flow_override == FlowOverride::call_return &&
                        reference.fallthrough == fallthrough) {
                        call_sources_by_fallthrough[fallthrough].insert(call_source);
                        no_return_targets_by_fallthrough[fallthrough].insert(reference.target);
                    }
                }
            }
        }
        if (call_sources_by_fallthrough.empty()) {
            mutation.finish("duplicate_noop");
            return 0U;
        }

        const auto skip_nops = [&](Address start) {
            Address cursor = start;
            for (std::size_t count = 0U; count < 16U; ++count) {
                const auto instruction = instructions_.find(cursor);
                if (instruction == instructions_.end() ||
                    instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::none ||
                    !instruction->second.instruction.flow.has_fallthrough) {
                    return cursor;
                }
                const auto& decoded = instruction->second.instruction;
                bool is_nop = true;
                if (decoded.pcode.empty()) {
                    // Benchmark compaction can discard p-code; keep this fallback conservative and mnemonic-based.
                    is_nop = decoded.mnemonic == "NOP" || decoded.mnemonic == "nop";
                } else {
                    for (const auto& operation : decoded.pcode) {
                        if (operation.opcode == sleigh_runtime::PcodeOpcode::load ||
                            operation.opcode == sleigh_runtime::PcodeOpcode::store ||
                            operation.opcode == sleigh_runtime::PcodeOpcode::call_other ||
                            operation.opcode == sleigh_runtime::PcodeOpcode::segment_op ||
                            (operation.output && operation.output->space.name() != "unique")) {
                            is_nop = false;
                            break;
                        }
                    }
                }
                if (!is_nop) {
                    return cursor;
                }
                const auto next = checked_add(cursor, decoded.length);
                if (!next) {
                    return cursor;
                }
                cursor = *next;
            }
            return cursor;
        };
        const auto has_flow_reference_into = [&](Address target, const std::set<Address>& suppressed_sources) {
            const auto* incoming = reference_indices_to(target);
            if (incoming == nullptr) {
                return false;
            }
            return std::any_of(incoming->begin(), incoming->end(), [&](std::size_t reference_index) {
                const Reference& reference = references_[reference_index];
                const bool flow = is_call_reference(reference.kind) || is_flow_reference(reference.kind) ||
                                  reference.kind == ReferenceKind::fallthrough;
                if (!flow) {
                    return false;
                }
                // Ghidra no longer has a fall-through relation after assigning CALL_RETURN; this model stores that
                // relation separately, so ignore only the call edges that this batch just made terminal.
                return !(reference.kind == ReferenceKind::fallthrough && suppressed_sources.contains(reference.source));
            });
        };

        std::set<Address> repair_roots;
        for (const auto& [fallthrough, call_sources] : call_sources_by_fallthrough) {
            if (external_entries_.contains(fallthrough) || functions_.contains(fallthrough) ||
                !instructions_.contains(fallthrough)) {
                continue;
            }
            const Address after_nops = skip_nops(fallthrough);
            if (external_entries_.contains(after_nops) || has_flow_reference_into(fallthrough, call_sources) ||
                has_flow_reference_into(after_nops, call_sources)) {
                continue;
            }
            repair_roots.insert(fallthrough);
        }
        if (repair_roots.empty()) {
            mutation.finish("duplicate_noop");
            return 0U;
        }

        constexpr std::size_t maximum_repair_flow_work_items = 65'536U;
        constexpr std::size_t maximum_repair_flow_edges = 262'144U;
        std::set<Address> reachable_instructions;
        std::map<Address, std::vector<Address>> flow_successors;
        std::deque<Address> pending_flow{repair_roots.begin(), repair_roots.end()};
        bool exceeded_flow_budget = false;
        std::size_t flow_edge_work_items{};
        while (!pending_flow.empty()) {
            const Address address = pending_flow.front();
            pending_flow.pop_front();
            if (reachable_instructions.contains(address)) {
                continue;
            }
            const auto instruction = instructions_.find(address);
            if (instruction == instructions_.end() || data_.contains(address) || external_entries_.contains(address)) {
                continue;
            }
            if (const auto function = functions_.find(address); function != functions_.end()) {
                const bool protected_function = function->second.no_return ||
                    symbol_source_priority(function->second.name_source) >= symbol_source_priority(SymbolSource::imported);
                if (protected_function) {
                    continue;
                }
            }
            if (reachable_instructions.size() >= maximum_repair_flow_work_items) {
                exceeded_flow_budget = true;
                break;
            }
            reachable_instructions.insert(address);

            const auto& decoded = instruction->second.instruction;
            std::vector<Address>& successors = flow_successors[address];
            bool stops_at_nonreturning_call = false;
            for (const std::size_t reference_index : instruction->second.reference_indices) {
                if (reference_index >= references_.size()) {
                    continue;
                }
                const Reference& reference = references_[reference_index];
                if (is_call_reference(reference.kind)) {
                    if (reference.flow_override == FlowOverride::call_return) {
                        // This call is terminal in the current Listing; its dead fall-through is repaired from the
                        // separately grouped call-site root, and the no-return callee itself must not become part of
                        // the caller's clear graph.
                        stops_at_nonreturning_call = true;
                        continue;
                    }
                    if (flow_edge_work_items >= maximum_repair_flow_edges) {
                        exceeded_flow_budget = true;
                        break;
                    }
                    // SimpleBlockModel.getDestinations() includes ordinary call destinations along with jumps.
                    // The separate fall-through edge below models the call's return path; including the target here
                    // is needed to clear callees reached only through an already-unreachable tail.
                    successors.push_back(reference.target);
                    ++flow_edge_work_items;
                } else if (is_flow_reference(reference.kind)) {
                    if (flow_edge_work_items >= maximum_repair_flow_edges) {
                        exceeded_flow_budget = true;
                        break;
                    }
                    successors.push_back(reference.target);
                    ++flow_edge_work_items;
                }
            }
            if (exceeded_flow_budget) {
                break;
            }
            if (!decoded.flow.terminal && !stops_at_nonreturning_call && decoded.flow.has_fallthrough) {
                if (const auto next = checked_add(address, decoded.length)) {
                    if (flow_edge_work_items >= maximum_repair_flow_edges) {
                        exceeded_flow_budget = true;
                        break;
                    }
                    successors.push_back(*next);
                    ++flow_edge_work_items;
                }
            }
            std::ranges::sort(successors);
            successors.erase(std::unique(successors.begin(), successors.end()), successors.end());
            for (const Address successor : successors) {
                if (instructions_.contains(successor)) {
                    pending_flow.push_back(successor);
                }
            }
        }
        if (exceeded_flow_budget) {
            mutation.finish("flow_repair_work_budget_exceeded");
            return 0U;
        }

        // ClearFlowAndRepairCmd prunes a block and its descendants when a flow reference enters from outside the
        // candidate graph. Keep those Listing nodes and follow any alternate path that reaches other candidates.
        std::set<Address> blocked_instructions;
        for (const Address address : reachable_instructions) {
            if (const auto function = functions_.find(address); function != functions_.end()) {
                const auto* incoming = reference_indices_to(address);
                if (incoming == nullptr || incoming->empty()) {
                    blocked_instructions.insert(address);
                    continue;
                }
            }
            const auto* incoming = reference_indices_to(address);
            if (incoming == nullptr) {
                continue;
            }
            for (const std::size_t reference_index : *incoming) {
                const Reference& reference = references_[reference_index];
                const bool flow = is_call_reference(reference.kind) || is_flow_reference(reference.kind) ||
                                  reference.kind == ReferenceKind::fallthrough;
                if (!flow || (reference.kind == ReferenceKind::fallthrough &&
                              call_sources_by_fallthrough.contains(address) &&
                              call_sources_by_fallthrough.at(address).contains(reference.source))) {
                    continue;
                }
                if (!reachable_instructions.contains(reference.source)) {
                    blocked_instructions.insert(address);
                    break;
                }
            }
        }

        std::set<Address> removable_instructions;
        std::deque<Address> pending_removal{repair_roots.begin(), repair_roots.end()};
        while (!pending_removal.empty()) {
            const Address address = pending_removal.front();
            pending_removal.pop_front();
            if (blocked_instructions.contains(address) ||
                !reachable_instructions.contains(address) ||
                !removable_instructions.insert(address).second) {
                continue;
            }
            if (const auto successors = flow_successors.find(address); successors != flow_successors.end()) {
                for (const Address successor : successors->second) {
                    pending_removal.push_back(successor);
                }
            }
        }
        if (removable_instructions.empty()) {
            mutation.finish("duplicate_noop");
            return 0U;
        }

        std::map<Address, std::set<Address>> no_return_causes_by_instruction;
        std::deque<std::pair<Address, Address>> pending_causes;
        std::set<std::pair<Address, Address>> scheduled_cause_work;
        bool exceeded_cause_budget = false;
        const auto schedule_cause = [&](Address address, Address target) {
            if (!removable_instructions.contains(address)) {
                return;
            }
            const auto cause = std::pair{address, target};
            if (scheduled_cause_work.contains(cause)) {
                return;
            }
            if (scheduled_cause_work.size() >= maximum_repair_flow_work_items) {
                exceeded_cause_budget = true;
                return;
            }
            scheduled_cause_work.insert(cause);
            pending_causes.push_back(cause);
        };
        for (const Address root : repair_roots) {
            if (!removable_instructions.contains(root)) {
                continue;
            }
            const auto targets = no_return_targets_by_fallthrough.find(root);
            if (targets == no_return_targets_by_fallthrough.end()) {
                continue;
            }
            for (const Address target : targets->second) {
                schedule_cause(root, target);
            }
        }
        while (!pending_causes.empty() && !exceeded_cause_budget) {
            const auto [address, target] = pending_causes.front();
            pending_causes.pop_front();
            if (!no_return_causes_by_instruction[address].insert(target).second) {
                continue;
            }
            if (const auto successors = flow_successors.find(address); successors != flow_successors.end()) {
                for (const Address successor : successors->second) {
                    schedule_cause(successor, target);
                }
            }
        }
        if (exceeded_cause_budget) {
            mutation.finish("flow_repair_cause_budget_exceeded");
            return 0U;
        }

        std::set<Address> affected_functions;
        for (const Address address : removable_instructions) {
            if (const Function* owner = function_containing(address)) {
                affected_functions.insert(owner->entry);
            }
        }

        std::set<Address> suppressed_fallthrough_sources;
        for (const Address fallthrough : repair_roots) {
            if (const auto call_sources = call_sources_by_fallthrough.find(fallthrough);
                call_sources != call_sources_by_fallthrough.end()) {
                suppressed_fallthrough_sources.insert(call_sources->second.begin(), call_sources->second.end());
            }
        }
        std::vector<Address> removed_reference_sources;
        std::vector<Reference> retained_references;
        retained_references.reserve(references_.size());
        std::size_t removed_flow_override_count{};
        for (const Reference& reference : references_) {
            const bool source_removed = removable_instructions.contains(reference.source);
            const bool disabled_call_fallthrough = reference.kind == ReferenceKind::fallthrough &&
                                                   removable_instructions.contains(reference.target) &&
                                                   suppressed_fallthrough_sources.contains(reference.source);
            if (!source_removed && !disabled_call_fallthrough) {
                retained_references.push_back(reference);
                continue;
            }
            removed_reference_sources.push_back(reference.source);
            if (removed_references != nullptr) {
                removed_references->push_back(reference);
            }
            removed_flow_override_count += reference.flow_override != FlowOverride::none ? 1U : 0U;
        }

        std::vector<std::pair<Address, Address>> removed_code_ranges;
        removed_code_ranges.reserve(removable_instructions.size());
        for (const Address address : removable_instructions) {
            const auto instruction = instructions_.find(address);
            if (instruction == instructions_.end()) {
                continue;
            }
            const Address end = instruction_end(address, instruction->second.instruction.length).value_or(address);
            removed_code_ranges.emplace_back(address, end);
            if (removed_instruction_snapshots != nullptr) {
                removed_instruction_snapshots->try_emplace(address, instruction->second.instruction);
            }
            if (removed_instruction_no_return_targets != nullptr) {
                auto& targets = (*removed_instruction_no_return_targets)[address];
                if (const auto causes = no_return_causes_by_instruction.find(address);
                    causes != no_return_causes_by_instruction.end()) {
                    targets.insert(causes->second.begin(), causes->second.end());
                }
            }
            if (removed_instruction_owners != nullptr) {
                const Function* owner = function_containing(address);
                (*removed_instruction_owners)[address] = owner != nullptr ? std::optional<Address>{owner->entry}
                                                                         : std::nullopt;
            }
            instruction_byte_count_ -= instruction->second.instruction.bytes.size();
            shared_return_instruction_iterator_cache_.erase(address);
            indirect_branch_addresses_.erase(address);
            instructions_.erase(instruction);
        }
        if (removed_instruction_addresses != nullptr) {
            removed_instruction_addresses->assign(removable_instructions.begin(), removable_instructions.end());
        }
        references_ = std::move(retained_references);
        if (removed_flow_override_count > artifact_statistics_.flow_overrides) {
            artifact_statistics_.flow_overrides = 0U;
        } else {
            artifact_statistics_.flow_overrides -= removed_flow_override_count;
        }

        // Compaction changes relation positions; rebuild each stable lookup once for this whole repair batch.
        reference_identity_index_.clear();
        reference_source_index_.clear();
        pending_reference_indices_by_source_.clear();
        reference_target_indices_.clear();
        if (reference_target_index_built_) {
            reference_target_indices_.reserve(references_.size());
        }
        for (auto& [address, instruction] : instructions_) {
            static_cast<void>(address);
            instruction.reference_indices.clear();
        }
        for (std::size_t reference_index = 0; reference_index < references_.size(); ++reference_index) {
            const Reference& reference = references_[reference_index];
            reference_identity_index_.try_emplace(
                ReferenceIdentity{reference.source, reference.target, reference.kind,
                                  reference.operand_index, reference.stack_offset},
                reference_index);
            if (!reference.analysis_source) {
                reference_source_index_.try_emplace(
                    ReferenceSourceKey{reference.source, reference.target, reference.operand_index}, reference_index);
            }
            if (reference_target_index_built_) {
                reference_target_indices_[reference.target].push_back(reference_index);
            }
            if (auto source = instructions_.find(reference.source); source != instructions_.end()) {
                source->second.reference_indices.push_back(reference_index);
            } else {
                pending_reference_indices_by_source_[reference.source].push_back(reference_index);
            }
        }
        // ClearFlowAndRepairCmd invokes repairFlowsInto() only after ClearCmd has removed outgoing references from
        // the cleared code. Inspect the actual removed CodeUnit byte ranges against that post-clear reference state;
        // the earlier forward-flow walk alone can omit a DATA source when a code unit is cleared through a different
        // block path (for example, a `.pdata` BeginAddress reference into a callee entry).
        std::set<Address> data_reference_sources_to_reanalyze;
        for (const auto& [range_start, range_end] : removed_code_ranges) {
            for (Address destination = range_start;; ++destination) {
                if (const auto* incoming = reference_indices_to(destination); incoming != nullptr) {
                    const Reference* first_data_reference{};
                    bool has_flow_reference{};
                    std::string traced_incoming_references;
                    const bool trace_incoming_references = is_diagnostic_trace_address(destination);
                    for (const std::size_t reference_index : *incoming) {
                        const Reference& reference = references_[reference_index];
                        const bool flow_reference = is_call_reference(reference.kind) ||
                                                    is_flow_reference(reference.kind) ||
                                                    reference.kind == ReferenceKind::fallthrough;
                        if (trace_incoming_references) {
                            if (!traced_incoming_references.empty()) {
                                traced_incoming_references.push_back(';');
                            }
                            const std::string_view reference_kind = [&]() -> std::string_view {
                                switch (reference.kind) {
                                case ReferenceKind::fallthrough: return "FALLTHROUGH";
                                case ReferenceKind::conditional_jump: return "CONDITIONAL_JUMP";
                                case ReferenceKind::unconditional_jump: return "UNCONDITIONAL_JUMP";
                                case ReferenceKind::conditional_call: return "CONDITIONAL_CALL";
                                case ReferenceKind::unconditional_call: return "UNCONDITIONAL_CALL";
                                case ReferenceKind::computed_jump: return "COMPUTED_JUMP";
                                case ReferenceKind::computed_call: return "COMPUTED_CALL";
                                case ReferenceKind::data: return "DATA";
                                case ReferenceKind::scalar: return "SCALAR";
                                case ReferenceKind::stack: return "STACK";
                                case ReferenceKind::external: return "EXTERNAL";
                                case ReferenceKind::parameter: return "PARAMETER";
                                case ReferenceKind::indirection: return "INDIRECTION";
                                }
                                return "UNKNOWN";
                            }();
                            traced_incoming_references +=
                                std::format("0x{:X}->0x{:X}:{}:flow={}", reference.source,
                                            reference.target, reference_kind,
                                            flow_reference ? "true" : "false");
                        }
                        if (flow_reference) {
                            // A surviving flow edge makes Ghidra redisassemble this destination instead of replaying
                            // its data-reference source. Outgoing edges from removed code are already absent here.
                            has_flow_reference = true;
                            break;
                        }
                        if (first_data_reference == nullptr) {
                            first_data_reference = &reference;
                        }
                    }
                    if (trace_incoming_references) {
                        const FunctionCandidateDecisionFacts facts{
                            {"destination", std::format("0x{:X}", destination)},
                            {"incoming_reference_count", std::to_string(incoming->size())},
                            {"incoming_references", std::move(traced_incoming_references)},
                            {"flow_reference_suppressed_data", has_flow_reference ? "true" : "false"},
                            {"selected_data_source", first_data_reference == nullptr
                                                          ? std::string{}
                                                          : std::format("0x{:X}", first_data_reference->source)},
                        };
                        report_analyzer_diagnostic("no_return_flow_repair_cleared_references", facts);
                    }
                    if (!has_flow_reference && first_data_reference != nullptr) {
                        data_reference_sources_to_reanalyze.insert(first_data_reference->source);
                    }
                }
                if (destination == range_end) {
                    break;
                }
            }
        }
        if (instruction_overlap_index_built_) {
            instruction_ranges_by_page_.clear();
            instruction_overlap_index_built_ = false;
            instruction_overlap_indexed_interval_count_ = 0U;
        }

        if (removed_references != nullptr) {
            // Preserve the removed edge endpoints in synchronous trace observers. The discovered no-return
            // analyzer already requests these snapshots for rollback, so emitting from them adds no second copy.
            for (const Reference& reference : *removed_references) {
                emit(EventKind::reference_added, reference.source, true, std::nullopt, false, &reference);
            }
        } else {
            for (const Address source : removed_reference_sources) {
                emit(EventKind::reference_added, source, true);
            }
        }
        for (const auto& [address, end] : removed_code_ranges) {
            emit(EventKind::code_added, address, true, std::nullopt, false, nullptr, end);
        }
        for (const Address source : data_reference_sources_to_reanalyze) {
            // Match ClearFlowAndRepairCmd.codeDefined(dataRefSet) after the cleared Listing ranges are committed.
            notify_no_return_flow_reanalysis_source(source);
        }
        for (const Address entry : affected_functions) {
            if (removable_instructions.contains(entry)) {
                // Ghidra's ClearFlowAndRepairCmd removes a function whose entry code unit was cleared and is no
                // longer a code-block start. Keeping an empty native function here makes flow repair appear complete
                // in the Listing while leaving the analyzer-visible function inventory out of sync.
                static_cast<void>(remove_function(entry));
                continue;
            }
            static_cast<void>(rebuild_function_body(entry));
        }

        mutation.finish("applied");
        return removable_instructions.size();
    }

    /// Sets the no-return modifier and emits generic plus FUNCTION_MODIFIERS notifications when it changes.
    [[nodiscard]] bool set_function_no_return(Address entry, bool no_return) {
        MutationScope mutation{*this, "function_no_return"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.no_return == no_return) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        if (no_return) {
            ++artifact_statistics_.no_return_functions;
        } else {
            --artifact_statistics_.no_return_functions;
        }
        function->second.no_return = no_return;
        emit(EventKind::function_changed, entry);
        emit(EventKind::function_modifier_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Stores the resolved compiler call-fixup behavior consumed by flow and no-return analysis.
    /// @param entry Entry address of the function whose call-fixup was resolved.
    /// @param fixup_name Compiler-spec payload name; empty names are rejected because they cannot identify a payload.
    /// @param falls_through True when the payload resumes caller flow after replacing the call.
    /// @return True when the stored identity or fall-through behavior changed.
    /// @sideeffects Emits `function_changed` and `function_modifier_changed` so both scheduler phases can observe it.
    /// @invariant A function without a resolved fixup has no call-fixup metadata; this operation requires an existing
    /// function and a non-empty payload name.
    [[nodiscard]] bool set_function_call_fixup(Address entry, std::string fixup_name, bool falls_through) {
        MutationScope mutation{*this, "function_call_fixup"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || fixup_name.empty()) {
            return false;
        }
        if (function->second.call_fixup_name == fixup_name &&
            function->second.call_fixup_fallthrough == falls_through) {
            mutation.finish("duplicate_noop");
            return false;
        }
        function->second.call_fixup_name = std::move(fixup_name);
        function->second.call_fixup_fallthrough = falls_through;
        emit(EventKind::function_changed, entry);
        emit(EventKind::function_modifier_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Sets the thunk modifier and emits generic plus FUNCTION_MODIFIERS notifications when it changes.
    [[nodiscard]] bool set_function_thunk(Address entry, bool thunk) {
        MutationScope mutation{*this, "function_thunk"};
        auto function = functions_.find(entry);
        if (function == functions_.end() || function->second.thunk == thunk) {
            mutation.finish(function != functions_.end() ? "duplicate_noop" : "rejected");
            return false;
        }
        if (thunk) {
            ++artifact_statistics_.thunk_functions;
        } else {
            --artifact_statistics_.thunk_functions;
        }
        function->second.thunk = thunk;
        emit(EventKind::function_changed, entry);
        emit(EventKind::function_modifier_changed, entry);
        mutation.finish("applied");
        return true;
    }

    /// Stores recovered stack-frame metadata on a function.
    [[nodiscard]] bool set_function_stack_frame(Address entry, std::uint32_t frame_size,
                                                std::int64_t stack_pointer_delta,
                                                std::optional<std::string> frame_pointer) {
        MutationScope mutation{*this, "stack_frame"};
        auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        if (function->second.stack_frame_size == frame_size &&
            function->second.stack_pointer_delta == stack_pointer_delta &&
            function->second.frame_pointer == frame_pointer) {
            mutation.finish("duplicate_noop");
            return false;
        }
        const bool purge_changed = function->second.stack_pointer_delta != stack_pointer_delta;
        const bool had_frame_metadata = has_stack_frame_metadata(function->second);
        function->second.stack_frame_size = frame_size;
        function->second.stack_pointer_delta = stack_pointer_delta;
        function->second.frame_pointer = std::move(frame_pointer);
        const bool has_frame_metadata = has_stack_frame_metadata(function->second);
        if (had_frame_metadata != has_frame_metadata) {
            if (has_frame_metadata) {
                ++artifact_statistics_.functions_with_stack_frames;
            } else {
                --artifact_statistics_.functions_with_stack_frames;
            }
        }
        emit(EventKind::function_changed, entry);
        if (purge_changed) {
            // Purge changes share Ghidra's FUNCTION_MODIFIERS channel; frame-pointer/size-only edits do not.
            emit(EventKind::function_modifier_changed, entry);
        }
        mutation.finish("applied");
        return true;
    }

    /// Sets the no-return property of an imported/external symbol.
    [[nodiscard]] bool set_external_no_return(Address iat_address, bool no_return) {
        MutationScope mutation{*this, "external_symbol_no_return"};
        auto symbol = std::find_if(external_symbols_.begin(), external_symbols_.end(),
                                   [&](const ExternalSymbol& item) { return item.iat_address == iat_address; });
        if (symbol == external_symbols_.end()) {
            mutation.finish("rejected");
            return false;
        }
        const bool create_external_function = no_return && !symbol->function;
        const bool no_return_changed = symbol->no_return != no_return;
        if (!create_external_function && !no_return_changed) {
            mutation.finish(symbol != external_symbols_.end() ? "duplicate_noop" : "rejected");
            return false;
        }

        const Address external_address = symbol->external_space_address;
        if (external_address == 0U) {
            mutation.finish("external_location_missing");
            return false;
        }

        if (no_return_changed) {
            if (no_return) {
                ++artifact_statistics_.external_no_return_symbols;
            } else {
                --artifact_statistics_.external_no_return_symbols;
            }
            symbol->no_return = no_return;
        }
        if (create_external_function) {
            // ExternalManagerDB replaces the external label with a function at the same external-space location.
            static_cast<void>(materialize_external_function_for_iat(iat_address));
        }
        if (no_return_changed) {
            emit(EventKind::function_changed, external_address, false, std::nullopt, true, nullptr, std::nullopt,
                 symbol->name);
            emit(EventKind::function_modifier_changed, external_address, false, std::nullopt, true, nullptr,
                 std::nullopt, symbol->name);
        }
        mutation.finish("applied");
        return true;
    }

    /// Removes a function entry while preserving a removal event for analyzers.
    [[nodiscard]] bool remove_function(Address entry) {
        MutationScope mutation{*this, "function_removal"};
        const auto function = functions_.find(entry);
        if (function == functions_.end()) {
            return false;
        }
        const auto& removed = function->second;
        artifact_statistics_.stack_variables -= removed.stack_variables.size();
        artifact_statistics_.named_functions -=
            removed.name_source != SymbolSource::default_source ? 1U : 0U;
        artifact_statistics_.committed_signatures -= removed.signature_committed ? 1U : 0U;
        artifact_statistics_.no_return_functions -= removed.no_return ? 1U : 0U;
        artifact_statistics_.thunk_functions -= removed.thunk ? 1U : 0U;
        artifact_statistics_.functions_with_stack_frames -= has_stack_frame_metadata(removed) ? 1U : 0U;
        remove_function_body_extension_targets(removed);
        remove_function_body_index(entry, function_body_index_pages(function->second));
        functions_.erase(function);
        function_entry_index_.erase(entry);
        queue_function_body_repairs(entry);
        // Ghidra dispatches FunctionAnalyzer.removed() through FUNCTION_REMOVED, which is
        // represented by the native scheduler's function_added event kind plus removed=true.
        // FUNCTION_CHANGED is reserved for changes to an existing function's attributes.
        emit(EventKind::function_added, entry, true);
        if (removed.name_source == SymbolSource::default_source) {
            // FunctionDB deletes the autogenerated primary symbol along with a default function.
            emit(EventKind::symbol_added, entry, true);
        }
        repair_pending_function_bodies();
        mutation.finish("applied");
        return true;
    }

    /// Adds one bookmark unless the same address/category/comment exists.
    [[nodiscard]] bool add_bookmark(Bookmark bookmark) {
        MutationScope mutation{*this, "bookmark"};
        const auto duplicate = std::find_if(bookmarks_.begin(), bookmarks_.end(), [&](const Bookmark& existing) {
            return existing.address == bookmark.address && existing.category == bookmark.category &&
                   existing.comment == bookmark.comment;
        });
        if (duplicate != bookmarks_.end()) {
            mutation.finish("duplicate_noop");
            return false;
        }
        bookmarks_.push_back(std::move(bookmark));
        mutation.finish("applied");
        return true;
    }

    /// Adds one constant fact unless an exact duplicate is already retained.
    /// @param fact Instruction, storage, value, path precision, and owning function that identify the observation.
    /// @return True when the fact was appended; false when the complete identity already exists.
    /// @remarks Hash collisions are checked against retained facts, so the index changes lookup cost without weakening
    /// the previous equality contract or the deterministic insertion order exposed by constant_facts().
    [[nodiscard]] bool add_constant_fact(ConstantFact fact) {
        MutationScope mutation{*this, "constant_fact"};
        const auto combine_hash = [](std::size_t seed, std::size_t value) noexcept {
            // A mixed hash spreads nearby addresses and offsets across buckets; exact identity remains checked below.
            return seed ^ (value + static_cast<std::size_t>(0x9e3779b97f4a7c15ULL) + (seed << 6U) + (seed >> 2U));
        };
        std::size_t identity_hash = std::hash<Address>{}(fact.instruction);
        identity_hash = combine_hash(identity_hash, std::hash<std::string_view>{}(fact.location.space.name()));
        identity_hash = combine_hash(identity_hash, std::hash<std::uint64_t>{}(fact.location.offset));
        identity_hash = combine_hash(identity_hash, std::hash<std::uint32_t>{}(fact.location.size));
        identity_hash = combine_hash(identity_hash, std::hash<std::uint64_t>{}(fact.value));
        identity_hash = combine_hash(identity_hash, std::hash<bool>{}(fact.path_stable));
        identity_hash = combine_hash(identity_hash, std::hash<Address>{}(fact.function_entry));

        // The multimap stores only indexes for equal hashes, keeping hash-table memory lower than copied string keys.
        const auto [duplicate_begin, duplicate_end] = constant_fact_identity_index_.equal_range(identity_hash);
        for (auto candidate = duplicate_begin; candidate != duplicate_end; ++candidate) {
            const ConstantFact& old = constant_facts_[candidate->second];
            if (old.instruction == fact.instruction && old.location == fact.location && old.value == fact.value &&
                old.path_stable == fact.path_stable && old.function_entry == fact.function_entry) {
                mutation.finish("duplicate_noop");
                return false;
            }
        }

        const Address address = fact.instruction;
        const std::size_t fact_index = constant_facts_.size();
        const auto index_position = constant_fact_identity_index_.emplace(identity_hash, fact_index);
        try {
            constant_facts_.push_back(std::move(fact));
        } catch (...) {
            // Keep the side index consistent if vector growth fails before the fact becomes observable.
            constant_fact_identity_index_.erase(index_position);
            throw;
        }
        emit(EventKind::constant_added, address);
        mutation.finish("applied");
        return true;
    }

    /// Retains a candidate and its source pattern index for delayed analysis.
    [[nodiscard]] bool mark_potential_function_start(Address address, std::size_t pattern_index,
                                                     FunctionStartProperties properties = {}) {
        MutationScope mutation{*this, "function_start_candidate"};
        if (potential_function_starts_.contains(address)) {
            mutation.finish("duplicate_noop");
            return false;
        }
        potential_function_starts_.emplace(address, pattern_index);
        potential_function_properties_.emplace(address, std::move(properties));
        mutation.finish("applied");
        return true;
    }

    /// Tracks Ghidra's pre-function-match breadcrumb for a candidate awaiting an exact function entry.
    /// @param address Retained pattern candidate whose validcode="function" prerequisite may be rechecked later.
    /// @param pending True only when the earlier pattern action failed because no function entry existed.
    void set_potential_function_start_pending_existing_function_match(Address address, bool pending) {
        const auto properties = potential_function_properties_.find(address);
        if (properties != potential_function_properties_.end()) {
            properties->second.pending_existing_function_match = pending;
        }
    }

    /// Returns decoded instructions in deterministic address order.
    [[nodiscard]] const std::map<Address, InstructionRecord>& instructions() const noexcept {
        return instructions_;
    }

    /// Returns exact indirect-branch starts in a bounded set of inclusive body ranges.
    /// @param ranges Body intervals to query; invalid/empty intervals are ignored.
    /// @return Sorted unique branch addresses, or an empty vector when the index is incomplete.
    /// @remarks Complete lookup costs O(R log B + K), where R is range count, B indexed branches, and K matches.
    /// Index memory is O(min(B, 2,000,000)); after saturation the canonical Listing fallback preserves exact results.
    [[nodiscard]] std::vector<Address> indirect_branch_addresses_in_ranges(
        std::span<const AddressRange> ranges) const {
        std::vector<Address> result;
        if (!indirect_branch_index_complete_) {
            return result;
        }
        for (const auto& range : ranges) {
            if (range.start > range.end) {
                continue;
            }
            for (auto branch = indirect_branch_addresses_.lower_bound(range.start);
                 branch != indirect_branch_addresses_.end() && *branch <= range.end; ++branch) {
                result.push_back(*branch);
            }
        }
        std::ranges::sort(result);
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    /// Reports whether the sparse branch index contains every indirect transfer in the Listing.
    /// @return False after its two-million-entry cap or an allocation failure; callers then scan exact instructions.
    [[nodiscard]] bool indirect_branch_index_complete() const noexcept {
        return indirect_branch_index_complete_;
    }

    /// Marks one decoded source after Reference has consumed its ordered code callback.
    /// @param address Exact instruction start whose first Reference code-source callback is complete.
    /// @return True when the instruction exists and its callback state was recorded; false for an absent address.
    /// @sideeffects Updates only callback provenance persisted with the instruction; it emits no Listing event.
    [[nodiscard]] bool mark_reference_code_callback_processed(Address address, std::uint8_t generation) noexcept {
        const auto instruction = instructions_.find(address);
        if (instruction == instructions_.end()) {
            return false;
        }
        instruction->second.reference_code_callback_generation = generation;
        return true;
    }

    /// Advances the context tag used to distinguish one manager analysis run from a later phase.
    /// @return The new nonzero generation shared by callbacks scheduled by the next manager invocation.
    /// @sideeffects Increments a compact epoch; on byte wrap, clears per-instruction epochs before reusing generation 1.
    std::uint8_t begin_analysis_run() noexcept {
        if (analysis_run_generation_ == std::numeric_limits<std::uint8_t>::max()) {
            for (auto& [address, record] : instructions_) {
                static_cast<void>(address);
                record.reference_code_callback_generation = 0U;
            }
            analysis_run_generation_ = 1U;
        } else {
            ++analysis_run_generation_;
            if (analysis_run_generation_ == 0U) {
                analysis_run_generation_ = 1U;
            }
        }
        return analysis_run_generation_;
    }

    /// Returns the tag currently assigned to callbacks in the active manager run.
    /// @return Zero before the first manager run, otherwise a nonzero compact epoch.
    [[nodiscard]] std::uint8_t analysis_run_generation() const noexcept {
        return analysis_run_generation_;
    }

    /// Returns the retained byte count for decoded instructions without traversing the ordered listing.
    /// @return Exact sum of the byte payloads for all instruction records accepted by this context.
    [[nodiscard]] std::size_t instruction_byte_count() const noexcept {
        return instruction_byte_count_;
    }

    /// Returns references in insertion order, which is also event order.
    [[nodiscard]] const std::vector<Reference>& references() const noexcept {
        return references_;
    }

    /// Transfers references out after analysis has finished so a caller can publish them without copying the full set.
    /// @return All references in their original insertion/event order.
    /// @remarks This is rvalue-only because the context's instruction reference indices refer to the moved records.
    [[nodiscard]] std::vector<Reference> take_references() && noexcept {
        std::vector<Reference> result;
        result.swap(references_);
        return result;
    }

    /// Returns stable relation indices whose destination is one address, building the index on first use.
    /// @param target Reference destination whose incoming relations are requested.
    /// @return A pointer to the indexed relation positions, or null when no reference targets this address.
    [[nodiscard]] const std::vector<std::size_t>* reference_indices_to(Address target) const {
        ensure_reference_target_index();
        const auto found = reference_target_indices_.find(target);
        return found == reference_target_indices_.end() ? nullptr : &found->second;
    }

    /// Returns outgoing reference indices attached to one instruction or unowned data CodeUnit source.
    /// @param source Exact source address whose relations are queried; data pointer references normally start at the
    ///               first address of their pointer CodeUnit.
    /// @return A stable index vector, or null when no references have been committed from this source.
    /// @remarks References emitted before their source instruction is decoded remain available through the pending
    ///          source index, which lets Data Reference inspect pointer CodeUnits without scanning the full edge set.
    [[nodiscard]] const std::vector<std::size_t>* reference_indices_from(Address source) const {
        if (const auto instruction = instructions_.find(source); instruction != instructions_.end()) {
            return &instruction->second.reference_indices;
        }
        const auto pending = pending_reference_indices_by_source_.find(source);
        return pending == pending_reference_indices_by_source_.end() ? nullptr : &pending->second;
    }

    /// Returns data objects in deterministic address order.
    [[nodiscard]] const std::map<Address, DataObject>& data() const noexcept {
        return data_;
    }

    /// Looks up one exact top-level/component string without materializing a complete inventory.
    /// @param address String start; interior bytes do not identify additional strings.
    /// @return Borrowed record or null; owner/field mutation and checkpoint restore can invalidate the pointer.
    /// @remarks O(log(data count) + log(owner count) + log(local fields)); each owner has at most 64 fields.
    [[nodiscard]] const DataObject* defined_string_at(Address address) const noexcept {
        const auto next = data_.upper_bound(address);
        if (next == data_.begin()) {
            return nullptr;
        }
        const auto parent = std::prev(next);
        if (parent->second.size == 0U || address - parent->first >= parent->second.size) {
            return nullptr;
        }
        if (parent->first == address && parent->second.string_data) {
            return &parent->second;
        }
        const auto owned = string_components_by_owner_.find(parent->first);
        if (owned == string_components_by_owner_.end()) {
            return nullptr;
        }
        const auto field = std::lower_bound(owned->second.begin(), owned->second.end(), address,
                                           [](const DataObject& value, Address key) { return value.address < key; });
        return field != owned->second.end() && field->address == address ? &*field : nullptr;
    }

    /// Returns only the bounded virtual fields owned by one exact top-level unit.
    /// @param owner Top-level start; an absent metadata owner yields an empty span.
    /// @return Borrowed sorted fields, valid until owner/metadata mutation or checkpoint restore.
    /// @remarks O(log(component owners)), at most 64 records; suitable for bounded mismatch/viewport annotations.
    [[nodiscard]] std::span<const DataObject> string_components_of(Address owner) const noexcept {
        const auto found = string_components_by_owner_.find(owner);
        return found == string_components_by_owner_.end() ? std::span<const DataObject>{}
                                                         : std::span<const DataObject>{found->second};
    }

    /// Streams complete defined strings in address order without an extra merged index.
    /// @param visitor Read-only synchronous callback; it must not mutate this context or retain borrowed records.
    /// @remarks O(top-level data + fields), only for explicit full reports/cache reseeding. Point/viewport queries
    /// must use defined_string_at or another bounded range lookup rather than enumerating this collection.
    void for_each_defined_string(const std::function<void(const DataObject&)>& visitor) const {
        auto owned = string_components_by_owner_.begin();
        for (const auto& [address, data] : data_) {
            if (data.string_data) {
                visitor(data);
            }
            if (owned != string_components_by_owner_.end() && owned->first == address) {
                for (const auto& field : owned->second) {
                    visitor(field);
                }
                ++owned;
            }
        }
    }

    /// Atomically replaces the virtual string fields of one provider-declared composite after full validation.
    /// @param owner Existing non-string/non-pointer/non-alignment unit whose datatype interpretation the provider owns.
    /// @param fields Sorted, disjoint fields contained in owner; empty clears that owner's fields.
    /// @return True for valid replacement/clear; false leaves the prior fields unchanged on shape or budget failure.
    /// @remarks Fields do not enter data_ or strings_. At most 65,537 fields, 64 per owner and 32 MiB charged metadata
    /// are retained, released on owner replacement/context destruction. Copying compacts caller capacities before
    /// charging retained memory. The caller provides datatype interpretation; bytes alone do not imply components.
    /// @sideeffects Diagnostic notifications only; virtual fields do not schedule additional CODE_ADDED callbacks.
    [[nodiscard]] bool set_string_components(Address owner, const std::vector<DataObject>& fields) {
        const auto parent = data_.find(owner);
        if (parent == data_.end() || !valid_string_components(parent->second, fields)) {
            return false;
        }
        const auto old = string_components_by_owner_.find(owner);
        const auto old_count = old == string_components_by_owner_.end() ? 0U : old->second.size();
        const auto old_charge = old == string_components_by_owner_.end() ? 0U : string_component_charge(old->second);
        if (fields.size() > maximum_string_components - (string_component_count_ - old_count)) {
            return false;
        }
        std::vector<DataObject> compact{fields};
        const auto charge = string_component_charge(compact);
        if (charge > maximum_string_component_memory - (string_component_memory_charge_ - old_charge)) {
            return false;
        }
        if (compact.empty()) {
            discard_string_components(owner);
            return true;
        }
        auto previous = old == string_components_by_owner_.end() ? std::vector<DataObject>{} : std::move(old->second);
        string_components_by_owner_.insert_or_assign(owner, std::move(compact));
        string_component_count_ = string_component_count_ - old_count + fields.size();
        string_component_memory_charge_ = string_component_memory_charge_ - old_charge + charge;
        if (event_observer_) {
            for (const auto& field : previous) {
                event_observer_(*this, AnalysisMutation{EventKind::data_added, field.address, 0U, true});
            }
            for (const auto& field : string_components_by_owner_.at(owner)) {
                event_observer_(*this, AnalysisMutation{EventKind::data_added, field.address, 0U, false});
            }
        }
        return true;
    }

    /// Returns functions in deterministic entry-address order.
    [[nodiscard]] const std::map<Address, Function>& functions() const noexcept {
        return functions_;
    }

    /// Returns exact function/reference-derived counts without traversing their growing backing collections.
    /// @return A stable read-only summary updated alongside the canonical context mutations.
    [[nodiscard]] const AnalysisContextArtifactStatistics& artifact_statistics() const noexcept {
        return artifact_statistics_;
    }

    /// Returns retained function proposals before legacy selected-map normalization.
    /// @return Stable insertion-order proposals with independent producer attribution, or an empty vector when a
    /// transient caller selected count-only proposal tracking.
    [[nodiscard]] const std::vector<FunctionCandidateProposal>& function_candidate_proposals() const noexcept {
        return function_candidate_proposals_;
    }

    /// Returns the number of distinct complete function proposals observed by this context.
    /// @return Exact duplicate-aware count; count-only callers de-duplicate using compact 128-bit proposal fingerprints.
    [[nodiscard]] std::size_t function_candidate_proposal_count() const noexcept {
        return function_candidate_proposal_count_;
    }

    /// Returns compact entry provenance for transient callers that discard complete proposal bodies.
    /// @return Producer-indexed unique entry addresses; empty when full proposal payload retention is enabled.
    /// @remarks This bounded diagnostic index identifies candidate producers while avoiding instruction and range
    /// payload retention in benchmark contexts.
    [[nodiscard]] const std::map<std::string, std::unordered_set<Address>, std::less<>>&
    transient_function_candidate_entries_by_producer() const noexcept {
        return transient_candidate_entries_by_producer_;
    }

    /// Returns the SLA filename used to produce decoder evidence without retaining its machine-local parent path.
    /// @return Stable filename identity associated with decoded instruction bytes in this context.
    [[nodiscard]] const std::string& decoder_identity() const noexcept {
        return decoder_identity_;
    }

    /// Returns the versioned compiled-SLA identity of the translator that produced this context's instructions.
    /// @return Exact loaded-byte fingerprint independent of later changes at the original specification path.
    [[nodiscard]] std::string decoder_specification_fingerprint() const {
        return decoder_.specification_fingerprint();
    }

    /// Resolves a named processor register through the exact SLA loaded for this analysis context.
    /// @param name Register name as declared by the active language, such as `RSP` or `ESP`.
    /// @return Exact byte-addressed storage for the register, or no value when this language has no such register.
    /// @remarks Analyzer data-flow models use this to seed architecture-specific symbolic state without hard-coding
    /// register offsets that change between compiled Sleigh specifications.
    [[nodiscard]] std::optional<sleigh_runtime::Varnode> register_storage(std::string_view name) const {
        return decoder_.register_storage(name);
    }

    /// Returns retained bookmarks in deterministic insertion order.
    [[nodiscard]] const std::vector<Bookmark>& bookmarks() const noexcept {
        return bookmarks_;
    }

    /// Returns retained constant facts in deterministic insertion order.
    [[nodiscard]] const std::vector<ConstantFact>& constant_facts() const noexcept {
        return constant_facts_;
    }

    /// Returns parsed PE imports represented as external symbols.
    [[nodiscard]] const std::vector<ExternalSymbol>& external_symbols() const noexcept {
        return external_symbols_;
    }

    /// Reports whether an address is an imported function's IAT slot rather than local code.
    /// @param address Preferred VA to test against ordinary and delay-loaded import slots.
    /// @return True when the address names a parsed external symbol slot.
    /// @remarks The index is built once with the import model so hot flow traversal does not scan the symbol vector.
    [[nodiscard]] bool is_external_iat_address(Address address) const noexcept {
        return external_iat_addresses_.contains(address);
    }

    /// Returns all strings created by the string model.
    [[nodiscard]] const std::vector<StringRecord>& strings() const noexcept {
        return strings_;
    }

    /// Returns local, external, and demangled symbols.
    [[nodiscard]] const std::vector<SymbolRecord>& symbols() const noexcept {
        return symbols_;
    }

    /// Returns archives selected or rejected by the datatype archive analyzer.
    [[nodiscard]] const std::vector<DataArchiveRecord>& data_archives() const noexcept {
        return data_archives_;
    }

    /// Returns validated address tables.
    [[nodiscard]] const std::vector<AddressTableRecord>& address_tables() const noexcept {
        return address_tables_;
    }

    /// Returns validated embedded media records.
    [[nodiscard]] const std::vector<EmbeddedMediaRecord>& embedded_media() const noexcept {
        return embedded_media_;
    }

    /// Returns symbols applied from a PDB provider.
    [[nodiscard]] const std::vector<PdbSymbolRecord>& pdb_symbols() const noexcept {
        return pdb_symbols_;
    }

    /// Returns datatype declarations applied from a PDB provider.
    [[nodiscard]] const std::vector<PdbTypeRecord>& pdb_types() const noexcept {
        return pdb_types_;
    }

    /// Returns all local addresses marked as external entry points.
    [[nodiscard]] const std::set<Address>& external_entries() const noexcept {
        return external_entries_;
    }

    /// Returns all delayed function candidates and their pattern indexes.
    [[nodiscard]] const std::map<Address, std::size_t>& potential_function_starts() const noexcept {
        return potential_function_starts_;
    }

    /// Returns delayed action attributes by candidate address.
    [[nodiscard]] const std::map<Address, FunctionStartProperties>& potential_function_properties() const noexcept {
        return potential_function_properties_;
    }

    /// Returns the lowest-entry function whose body contains an address, if any.
    /// The nearest preceding entry handles the common exclusive-body case; a page bucket handles gaps and shared
    /// bodies without scanning the complete 85k-function map for each call site.
    /// @param address Address whose function owner is requested.
    /// @return The lowest-entry containing function, or null when no function body covers the address.
    [[nodiscard]] const Function* function_containing(Address address) const noexcept {
        if (!options_.allow_shared_function_body) {
            auto candidate = functions_.upper_bound(address);
            if (candidate != functions_.begin()) {
                --candidate;
                if (std::any_of(candidate->second.body_ranges.begin(), candidate->second.body_ranges.end(),
                                [&](const AddressRange& range) { return range.contains(address); })) {
                    return &candidate->second;
                }
            }
        }
        const auto page_owners = function_body_page_owners_.find(address >> 12U);
        if (page_owners != function_body_page_owners_.end()) {
            // The bucket is entry-sorted, so the first exact owner preserves the map's lowest-entry semantics.
            for (const Function* function : page_owners->second) {
                if (function != nullptr && function_body_contains_address(*function, address)) {
                    return function;
                }
            }
        }
        return nullptr;
    }

    /// Returns whether any live function body intersects one inclusive address range.
    /// @param start First address in the proposed range.
    /// @param end Inclusive final address in the proposed range.
    /// @return True if a body range already claims any byte in the proposed range.
    /// @remarks The body-page index limits inspection to pages touched by the new function, not all project functions.
    [[nodiscard]] bool function_body_overlaps_range(Address start, Address end) const noexcept {
        if (start > end)
            return false;
        const std::uint64_t first_page = start >> 12U;
        const std::uint64_t last_page = end >> 12U;
        for (std::uint64_t page = first_page;; ++page) {
            const auto owners = function_body_page_owners_.find(page);
            if (owners != function_body_page_owners_.end()) {
                for (const Function* function : owners->second) {
                    if (function == nullptr)
                        continue;
                    if (std::ranges::any_of(function->body_ranges, [start, end](const AddressRange& range) {
                            return range.start <= end && start <= range.end;
                        }))
                        return true;
                }
            }
            if (page == last_page)
                break;
        }
        return false;
    }

    /// Returns whether a live concrete (non-undefined) function body contains one address.
    /// @param address Address to inspect in the bounded body-page index.
    /// @return True when any live non-undefined body owns the address.
    [[nodiscard]] bool function_body_has_non_undefined_owner(Address address) const noexcept {
        const auto owners = function_body_page_owners_.find(address >> 12U);
        if (owners == function_body_page_owners_.end())
            return false;
        return std::ranges::any_of(owners->second, [address](const Function* function) {
            return function != nullptr && !function->undefined && function_body_contains_address(*function, address);
        });
    }

    /// Returns whether a live concrete function body intersects one inclusive range.
    /// @param start First proposed body byte.
    /// @param end Inclusive final proposed body byte.
    /// @return True when an existing non-undefined body overlaps any byte in the range.
    /// @remarks This is the ownership guard used by UndefinedFunctionCoverage's Ghidra-compatible shared-tail
    ///          mode; undefined owners may share code, while concrete functions remain exclusive.
    [[nodiscard]] bool function_body_range_has_non_undefined_owner(Address start, Address end) const noexcept {
        if (start > end)
            return false;
        const std::uint64_t first_page = start >> 12U;
        const std::uint64_t last_page = end >> 12U;
        for (std::uint64_t page = first_page;; ++page) {
            const auto owners = function_body_page_owners_.find(page);
            if (owners != function_body_page_owners_.end()) {
                for (const Function* function : owners->second) {
                    if (function == nullptr || function->undefined)
                        continue;
                    if (std::ranges::any_of(function->body_ranges, [start, end](const AddressRange& range) {
                            return range.start <= end && start <= range.end;
                        }))
                        return true;
                }
            }
            if (page == last_page)
                break;
        }
        return false;
    }

    /// Returns the function at an exact entry address, if any.
    [[nodiscard]] const Function* function_at(Address address) const noexcept {
        // std::map node addresses survive insertions, so the side index returns the authoritative object without a
        // second logarithmic lookup. Removal erases this pointer before callers can observe a stale entry.
        const auto function = function_entry_index_.find(address);
        return function == function_entry_index_.end() ? nullptr : function->second;
    }

    /// Returns the effective call-fixup name visible through a function's thunk chain.
    /// @param function Function whose own fixup or thunk target chain is queried.
    /// @return The nearest call-fixup name on the function or its resolved thunk targets; no value when none exists.
    /// @remarks Ghidra's `FunctionDB.getCallFixup()` delegates through thunked functions. A visited-entry set keeps
    /// malformed cyclic thunk metadata from looping while preserving the nearest target's authoritative fixup.
    [[nodiscard]] std::optional<std::string> effective_call_fixup_name(const Function& function) const {
        const Function* current = std::addressof(function);
        std::set<Address> visited;
        while (current != nullptr && visited.insert(current->entry).second) {
            if (current->call_fixup_name) {
                return current->call_fixup_name;
            }
            current = current->thunk_target ? function_at(*current->thunk_target) : nullptr;
        }
        return std::nullopt;
    }

    /// Returns a mapped executable region containing an address.
    [[nodiscard]] std::optional<pe::MemoryRegion> executable_region(Address address) const noexcept {
        const auto region = image_->find_memory_region(address);
        if (!region || !region->executable) {
            return std::nullopt;
        }
        return region;
    }

    /// Returns the resolved simple thunk destination used by
    /// FunctionAnalyzer's optional createOnlyThunks mode.
    [[nodiscard]] std::optional<Address> thunk_target(Address entry) const {
        return simple_thunk_target(entry);
    }

    /// Returns whether Ghidra's early thunk-only pass would schedule this entry, including unknown register-indirect jumps.
    /// @param entry Function candidate whose first few decoded instructions are checked for a thunk-shaped flow.
    /// @return True when the flow resolves to a target or is a side-effect-free register-indirect terminal flow whose
    /// target is unknown; the latter is created as an ordinary function, matching Ghidra's `Address.NO_ADDRESS` path.
    [[nodiscard]] bool is_thunk_candidate(Address entry) const {
        bool unresolved_indirect_candidate = false;
        return simple_thunk_target(entry, &unresolved_indirect_candidate).has_value() ||
               unresolved_indirect_candidate;
    }
};

} // namespace recode::analyzer
