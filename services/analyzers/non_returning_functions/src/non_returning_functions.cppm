// Module purpose: Resolves configured no-return names, infers no-return behavior from call-site evidence, and repairs
// affected call flows. The module owns its detection rules while sharing symbols, call-fixup metadata, instructions,
// references, functions, and body mutations through AnalysisContext.

export module analyzer_non_returning_functions;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns both no-return analysis phases provided by this feature module.
export namespace recode::analyzer {
/// Applies configured catalog names to local and imported symbols before discovered analysis runs.
class KnownNoReturnFunctionsAnalyzer final : public Analyzer {
public:
    /// Returns the early no-return priority and metadata event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Marks known local and imported no-return symbols before flow discovery.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override;
};

/// Infers discovered no-return functions, owns its heuristic marks, and reconciles caller flow as later code is decoded.
class NonReturningFunctionsAnalyzer final : public Analyzer {
public:
    /// Returns the FindNoReturnFunctionsAnalyzer-compatible contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Evaluates whether every reachable path is explained by a known no-return call.
    /// @param context Analysis state containing the function's instruction and reference records.
    /// @param function Candidate function whose `simple_blocks` define the reachable code-block graph.
    /// @param no_return_external_targets Imported targets already classified as non-returning.
    /// @param cancellation Cooperative stop signal polled while indexing and traversing the candidate body.
    /// @return True when traversal reaches a known no-return destination and no reachable returning exit.
    [[nodiscard]] static bool target_only_calls_no_return(
        const AnalysisContext& context, const Function& function,
        const std::unordered_set<Address>& no_return_external_targets, CancellationToken& cancellation);

    /// Applies known-name and repeated post-call evidence rules to the accumulated analysis state.
    /// @param context Analysis state whose function flags, references, and caller flows may be updated.
    /// @param events Newly delivered events; accumulated state is scanned because no-return chains cross batches.
    /// @param cancellation Token checked during scans and caller-body repairs; cancellation stops further mutations.
    /// @return No direct value; discovered facts and telemetry are written through the supplied context.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events, CancellationToken& cancellation) override;

    /// Clears the completed-pass marker after the manager closes one analysis lifecycle.
    /// @param context Analysis context whose mutations were consumed by the completed or cancelled run.
    /// @param cancelled True when the manager stopped before all queued analyzer work completed.
    /// @remarks Inferred evidence remains attached to this analyzer instance; only the within-run duplicate-work
    /// checkpoint is reset so a later independent pipeline invocation performs a fresh consistency pass.
    void analysis_ended(AnalysisContext& context, bool cancelled) override;

private:
    /// Captures the exact context and settings whose accumulated state was completely checked by a prior invocation.
    /// The context pointer prevents a reused analyzer from applying one binary's revision to another binary.
    struct CompletedAnalysisCheckpoint {
        /// Context whose global no-return state was consumed.
        const AnalysisContext* context{};
        /// Highest context mutation already included in the completed global scan.
        std::uint64_t mutation_sequence{};
        /// Whether catalog-backed local and external symbols participated in the scan.
        bool known_non_returning_enabled{};
        /// Whether heuristic no-return discovery participated in the scan.
        bool discovered_non_returning_enabled{};
        /// Whether successful discoveries generated user-visible bookmarks.
        bool create_analysis_bookmarks{};
        /// Minimum distinct callers required to promote post-call evidence.
        std::uint32_t non_return_threshold{};
        /// Configured catalog file whose contents supply authoritative names.
        std::filesystem::path no_return_names_file;

        /// Reports whether the same context revision and options are represented by another checkpoint.
        /// @param other Candidate checkpoint captured at a later analyzer boundary.
        /// @return True when both checkpoints describe the same context and analysis settings.
        [[nodiscard]] bool matches(const CompletedAnalysisCheckpoint& other) const {
            return context == other.context && mutation_sequence == other.mutation_sequence &&
                   known_non_returning_enabled == other.known_non_returning_enabled &&
                   discovered_non_returning_enabled == other.discovered_non_returning_enabled &&
                   create_analysis_bookmarks == other.create_analysis_bookmarks &&
                   non_return_threshold == other.non_return_threshold && no_return_names_file == other.no_return_names_file;
        }
    };

    /// Reconciles this analyzer's earlier heuristic marks with later-decoded function CFGs.
    /// @param context Analysis state whose function flags and caller flows may need to be restored.
    /// @param known_names Catalog names that remain authoritative even when a body appears to return.
    /// @param reference_indices_by_target Stable target index used to validate saved call-site witnesses.
    /// @param no_return_external_targets Imported addresses that remain authoritative during reconciliation.
    /// @param cancellation Token checked between candidate functions and caller-body rebuilds.
    /// @return Number of previously inferred no-return flags revoked after stronger return evidence appeared.
    [[nodiscard]] std::size_t reconcile_inferred_no_return(AnalysisContext& context,
                                                           const std::set<std::string>& known_names,
                                                           const std::unordered_map<Address, std::vector<std::size_t>>&
                                                               reference_indices_by_target,
                                                           const std::unordered_set<Address>&
                                                               no_return_external_targets,
                                                           CancellationToken& cancellation);

    /// Tracks heuristic decisions this analyzer owns so later decode events can revoke stale partial-body results.
    std::set<Address> inferred_no_return_entries_;

    /// Preserves each post-call evidence walk so newly terminal calls can invalidate only the paths they cut off.
    std::map<Address, std::map<Address, std::vector<Address>>> inferred_postcall_evidence_paths_;

    /// Context whose append-only reference vector is represented by the persistent target index below.
    const AnalysisContext* indexed_reference_context_{};

    /// Number of reference records already copied into the target index and call-site list.
    std::size_t indexed_reference_count_{};

    /// Target-to-reference positions reused across callbacks; appended references extend the index in place.
    std::unordered_map<Address, std::vector<std::size_t>> reference_indices_by_target_;

    /// Call-only positions preserve the source vector order without rescanning non-call relations on each pass.
    std::vector<std::size_t> call_reference_indices_;

    /// Prevents the scheduler from repeating a global scan for mutation events emitted by the completed scan itself.
    std::optional<CompletedAnalysisCheckpoint> completed_analysis_checkpoint_;

    /// Remembers the last output revision so a retraction follow-up can be distinguished from new analyzer input.
    std::optional<CompletedAnalysisCheckpoint> last_analysis_output_checkpoint_;

    /// Counts consecutive scans triggered only by this analyzer's prior retraction repairs.
    std::size_t consecutive_self_feedback_passes_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Groups stable reference-vector indices by target so repeated caller repairs avoid full-vector scans.
using ReferenceIndicesByTarget = std::unordered_map<Address, std::vector<std::size_t>>;

/// Stores imported addresses already classified as external no-return functions for constant-time probes.
using NoReturnExternalTargets = std::unordered_set<Address>;

/// Provides page-local point lookup over function bodies while one evidence pass keeps bodies stable.
/// Repeated fall-through walks query millions of adjacent addresses, so page buckets avoid traversing a global interval
/// tree for each instruction while exact body-range checks preserve overlapping-owner behavior.
class FunctionBodyRangeLookup final {
private:
    /// Number of low address bits used to group body ranges into 4 KiB lookup pages.
    static constexpr unsigned int body_page_shift = 12U;

    /// One exact inclusive body segment clipped to a page and labeled with its function entry.
    struct PageInterval final {
        /// First address covered by this segment within the owning page.
        Address start{};
        /// Last address covered by this segment within the owning page.
        Address end{};
        /// Function entry returned when this segment owns a queried address.
        Address entry{};
    };

    /// Stores exact segments plus prefix maximum ends for logarithmic page-local point lookup.
    struct PageIntervalBucket final {
        /// Segments sorted by start, then entry, then end for deterministic overlap resolution.
        std::vector<PageInterval> intervals;
        /// Greatest segment end at each interval index, allowing backwards overlap scans to stop early.
        std::vector<Address> prefix_maximum_ends;
    };

    /// Maps an address page to exact body segments instead of testing every function that touches that page.
    std::unordered_map<Address, PageIntervalBucket> intervals_by_page_;

    /// Counts page-to-function memberships retained by the broad-phase index.
    std::size_t indexed_page_owners_{};

    /// Appends an inclusive body range as page-clipped intervals and records unique page memberships.
    /// @param pages Destination list of unique page identifiers for one function body.
    /// @param start First byte included in the inclusive range.
    /// @param end Last byte included in the inclusive range.
    /// @param entry Function entry that owns the body range.
    void append_page_range(std::vector<Address>& pages, Address start, Address end, Address entry) {
        if (end < start) {
            return;
        }
        const Address first_page = start >> body_page_shift;
        const Address final_page = end >> body_page_shift;
        Address page = first_page;
        for (;;) {
            if (pages.empty() || pages.back() != page) {
                pages.push_back(page);
            }
            const Address page_start = page << body_page_shift;
            const Address page_end = page_start | ((Address{1U} << body_page_shift) - 1U);
            intervals_by_page_[page].intervals.push_back(
                PageInterval{std::max(start, page_start), std::min(end, page_end), entry});
            if (page == final_page) {
                return;
            }
            ++page;
        }
    }

public:
    /// Builds page buckets from the current body snapshot before any evidence-driven body mutation occurs.
    /// @param context Analysis state whose bodies remain unchanged for the duration of the evidence walk.
    /// @remarks Exact intervals accelerate repeated forward walks; overlaps still select the lowest entry.
    explicit FunctionBodyRangeLookup(const AnalysisContext& context) {
        intervals_by_page_.reserve(context.functions().size());
        for (const auto& [entry, function] : context.functions()) {
            std::vector<Address> pages;
            for (const auto& range : function.body_ranges) {
                append_page_range(pages, range.start, range.end, entry);
            }
            indexed_page_owners_ += pages.size();
        }
        for (auto& [page, bucket] : intervals_by_page_) {
            static_cast<void>(page);
            std::ranges::sort(bucket.intervals, [](const PageInterval& left, const PageInterval& right) {
                return std::tie(left.start, left.entry, left.end) < std::tie(right.start, right.entry, right.end);
            });
            bucket.prefix_maximum_ends.reserve(bucket.intervals.size());
            Address maximum_end{};
            for (const auto& interval : bucket.intervals) {
                maximum_end = std::max(maximum_end, interval.end);
                bucket.prefix_maximum_ends.push_back(maximum_end);
            }
        }
    }

    /// Returns the lowest-entry function whose body contains an address.
    /// @param context Function storage used to resolve candidate owner entries retained by the page index.
    /// @param address Address whose containing function is requested.
    /// @return A pointer into `context`, or null when no body range covers the address.
    /// @remarks Page membership is only a broad phase; exact ranges preserve overlaps and the lowest-entry result.
    /// The lookup must not outlive the context or be reused after any function body changes.
    [[nodiscard]] const Function* find(const AnalysisContext& context, Address address) const {
        const auto page = intervals_by_page_.find(address >> body_page_shift);
        if (page == intervals_by_page_.end()) {
            return nullptr;
        }

        const auto& bucket = page->second;
        const auto after = std::upper_bound(
            bucket.intervals.begin(), bucket.intervals.end(), address,
            [](Address query, const PageInterval& interval) { return query < interval.start; });
        std::size_t index = static_cast<std::size_t>(after - bucket.intervals.begin());
        std::optional<Address> lowest_owner;
        while (index > 0U) {
            --index;
            if (bucket.prefix_maximum_ends[index] < address) {
                break;
            }
            const auto& interval = bucket.intervals[index];
            if (interval.end >= address && (!lowest_owner || interval.entry < *lowest_owner)) {
                lowest_owner = interval.entry;
            }
        }
        return lowest_owner ? context.function_at(*lowest_owner) : nullptr;
    }

    /// Returns the number of address pages represented by this immutable body snapshot.
    /// @return Page bucket count for bounded telemetry attributes.
    [[nodiscard]] std::size_t page_count() const noexcept {
        return intervals_by_page_.size();
    }

    /// Returns the count of page-to-function memberships used by the broad-phase map.
    /// @return Number of owner entries across all page buckets.
    [[nodiscard]] std::size_t indexed_page_owner_count() const noexcept {
        return indexed_page_owners_;
    }
};

/// Returns whether a reference carries a direct or computed call flow.
/// @param kind Reference kind being classified.
/// @return True for direct, conditional, computed, and external call edges.
[[nodiscard]] bool is_call_reference(ReferenceKind kind) {
    return kind == ReferenceKind::unconditional_call || kind == ReferenceKind::conditional_call ||
           kind == ReferenceKind::computed_call || kind == ReferenceKind::external;
}

/// Returns whether a relation can change no-return evidence or reachable block traversal.
/// @param kind Reference kind added to the accumulated listing.
/// @return True for calls, data, fallthroughs, and jumps; scalar and stack facts cannot affect this analyzer.
[[nodiscard]] bool is_no_return_relevant_reference(ReferenceKind kind) {
    return is_call_reference(kind) || kind == ReferenceKind::fallthrough ||
           kind == ReferenceKind::conditional_jump || kind == ReferenceKind::unconditional_jump ||
           kind == ReferenceKind::computed_jump || kind == ReferenceKind::data;
}

/// Appends call and data-reference positions to the evidence index and call positions to the call-site index.
/// @param context Analysis state whose append-only reference vector is being indexed.
/// @param cancellation Cooperative stop token checked during the incremental scan.
/// @param analyzer_name Analyzer name attached to bounded progress reports.
/// @param indices Relevant-reference target-to-position index extended in place.
/// @param indexed_count In/out count of the contiguous reference prefix already examined for call relations.
/// @param call_indices Optional ordered list of call-reference positions maintained alongside the target index.
/// @remarks Caller repair and evidence reconciliation filter this broader index to call edges, while inconsistent
/// post-call evidence also needs incoming data edges. Scalar/stack relations never allocate target buckets. A reduced
/// vector resets the cache.
void append_reference_indexes(AnalysisContext& context, CancellationToken& cancellation,
                              std::string_view analyzer_name, ReferenceIndicesByTarget& indices,
                              std::size_t& indexed_count, std::vector<std::size_t>* call_indices) {
    const std::size_t reference_count = context.references().size();
    if (indexed_count > reference_count) {
        // A fresh context or a future reference-removal feature invalidates every stored vector position.
        indices.clear();
        if (call_indices != nullptr) {
            call_indices->clear();
        }
        indexed_count = 0U;
    }
    if (indexed_count == reference_count) {
        if (reference_count != 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = std::string{analyzer_name},
                .phase = "reusing cached reference targets",
                .completed = reference_count,
                .total = reference_count,
                .references_examined = reference_count,
            });
        }
        return;
    }
    const std::size_t first_new_index = indexed_count;
    if (indexed_count == 0U) {
        indices.reserve(reference_count / 2U + 1U);
    }
    for (std::size_t index = first_new_index; index < reference_count; ++index) {
        if ((index % 1024U) == 0U && cancellation.is_cancelled()) {
            break;
        }
        if (index == first_new_index || (index % 65536U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = std::string{analyzer_name},
                .phase = "indexing reference targets",
                .completed = index,
                .total = reference_count,
                .references_examined = index,
            });
        }
        const auto& reference = context.references()[index];
        const bool call_reference = is_call_reference(reference.kind);
        if (!call_reference && reference.kind != ReferenceKind::data) {
            indexed_count = index + 1U;
            continue;
        }
        indices[reference.target].push_back(index);
        if (call_reference && call_indices != nullptr) {
            call_indices->push_back(index);
        }
        indexed_count = index + 1U;
    }
}

/// Builds the destination lookup used by a one-shot known-name pass.
/// @param context Analysis state whose reference targets are indexed.
/// @param cancellation Cooperative stop token checked during the full-vector scan.
/// @param analyzer_name Analyzer name attached to bounded progress reports.
/// @return Call-target-to-reference-index map valid until a reference is appended or reordered.
[[nodiscard]] ReferenceIndicesByTarget index_references_by_target(AnalysisContext& context,
                                                                  CancellationToken& cancellation,
                                                                  std::string_view analyzer_name) {
    ReferenceIndicesByTarget indices;
    std::size_t indexed_count{};
    append_reference_indexes(context, cancellation, analyzer_name, indices, indexed_count, nullptr);
    return indices;
}

/// Creates a constant-time membership set for imported external functions marked no-return.
/// @param context Analysis state containing imported symbols and their current no-return flags.
/// @return Addresses whose call fall-through must be suppressed by the current analyzer state.
[[nodiscard]] NoReturnExternalTargets index_no_return_external_targets(const AnalysisContext& context) {
    NoReturnExternalTargets targets;
    targets.reserve(context.external_symbols().size());
    for (const auto& symbol : context.external_symbols()) {
        if (symbol.no_return) {
            targets.insert(symbol.iat_address);
        }
    }
    return targets;
}

/// Returns whether an x86 instruction is Ghidra's concrete INT3 post-call indicator.
/// @param record Decoded instruction checked at a call's return address.
/// @param is_x86 True when the active PE language uses the x86 processor family.
/// @return True only for an x86 INT3 instruction; other traps are not this heuristic's evidence.
[[nodiscard]] bool is_non_return_indicator(const InstructionRecord& record, bool is_x86) {
    if (!is_x86) {
        return false;
    }
    std::string mnemonic = record.instruction.mnemonic;
    std::transform(mnemonic.begin(), mnemonic.end(), mnemonic.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return mnemonic == "int3";
}

/// Reports whether a call edge targets a function whose fall-through is suppressed.
/// @param context Analysis state containing function, external-symbol, and reference no-return facts.
/// @param reference Call edge whose target and explicit flow override are being checked.
/// @param no_return_external_targets Imported no-return addresses indexed once for constant-time membership checks.
/// @return True when the edge is already a `CALL_RETURN` or targets a no-return function without a returning fixup.
[[nodiscard]] bool suppresses_call_fallthrough(const AnalysisContext& context, const Reference& reference,
                                               const NoReturnExternalTargets& no_return_external_targets) {
    if (!is_call_reference(reference.kind)) {
        return false;
    }
    const auto* target_function = context.function_at(reference.target);
    if (target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough) {
        // An explicit returning call-fixup is stronger than a stale generic flow override for this call.
        return false;
    }
    if (reference.flow_override == FlowOverride::call_return || (target_function && target_function->no_return)) {
        return true;
    }
    return no_return_external_targets.contains(reference.target);
}

/// Reports whether an instruction has an outgoing call edge that suppresses sequential flow.
/// @param context Analysis state containing instruction references and no-return target facts.
/// @param record Instruction whose outgoing call edges determine whether sequential execution is suppressed.
/// @param no_return_external_targets Imported no-return addresses indexed once for constant-time membership checks.
/// @param ignored_target Optional function entry whose own provisional no-return decision is being reevaluated.
/// @return True when at least one outgoing call edge is already known not to return.
[[nodiscard]] bool has_suppressed_call_fallthrough(const AnalysisContext& context, const InstructionRecord& record,
                                                  const NoReturnExternalTargets& no_return_external_targets,
                                                  std::optional<Address> ignored_target = std::nullopt) {
    return std::any_of(record.reference_indices.begin(), record.reference_indices.end(), [&](std::size_t index) {
        if (index >= context.references().size()) {
            // Ignore a malformed or stale relation instead of inventing terminal flow from a missing edge.
            return false;
        }
        const auto& reference = context.references()[index];
        return (!ignored_target || reference.target != *ignored_target) &&
               suppresses_call_fallthrough(context, reference, no_return_external_targets);
    });
}

/// Removes no-return call overrides after all current evidence paths have been invalidated.
/// @param context Analysis state whose call edges and caller bodies must be restored.
/// @param target Entry address of the function whose no-return inference was revoked.
/// @param reference_indices_by_target Stable reference index used to visit only calls into this target.
/// @param cancellation Cooperative stop signal checked while restoring call sites and caller bodies.
/// @return Number of caller bodies rebuilt after flow overrides were removed.
[[nodiscard]] std::size_t restore_returning_callers(AnalysisContext& context, Address target,
                                                    const ReferenceIndicesByTarget& reference_indices_by_target,
                                                    CancellationToken& cancellation) {
    std::set<Address> affected_callers;
    const auto incoming = reference_indices_by_target.find(target);
    if (incoming == reference_indices_by_target.end()) {
        return 0U;
    }
    for (const std::size_t reference_index : incoming->second) {
        if (cancellation.is_cancelled()) {
            break;
        }
        const auto& reference = context.references()[reference_index];
        if (reference.target != target || !is_call_reference(reference.kind) ||
            reference.flow_override != FlowOverride::call_return) {
            continue;
        }
        if (context.set_flow_override(reference.source, FlowOverride::none, target)) {
            if (const auto caller = context.function_containing(reference.source)) {
                affected_callers.insert(caller->entry);
            }
        }
    }
    for (const Address caller : affected_callers) {
        if (cancellation.is_cancelled()) {
            break;
        }
        // Rebuild only callers whose flow actually changed so restored fallthrough can re-enter their body ranges.
        static_cast<void>(context.rebuild_function_body(caller));
    }
    return affected_callers.size();
}

/// Reports Java's inconsistent read/write or call references into a post-call instruction address.
/// @param context Analysis state containing reference and current function ownership.
/// @param function_body_lookup Interval index built before the evidence walk while function bodies are stable.
/// @param address Fall-through instruction address whose incoming references are being checked.
/// @param incoming_reference_indices Reference-vector indices grouped by their exact target address; the indices stay
/// valid for this pass because the evidence walk does not append or reorder references.
/// @param calling_function Entry of the function containing the original call, or absent for an unowned call.
/// @return True for any call reference, or a qualifying data reference from the same preceding function.
[[nodiscard]] bool has_inconsistent_references_to(const AnalysisContext& context,
                                                  const FunctionBodyRangeLookup& function_body_lookup, Address address,
                                                  const std::unordered_map<Address, std::vector<std::size_t>>&
                                                      incoming_reference_indices,
                                                  std::optional<Address> calling_function) {
    const auto incoming = incoming_reference_indices.find(address);
    if (incoming == incoming_reference_indices.end()) {
        return false;
    }
    for (const std::size_t reference_index : incoming->second) {
        const auto& reference = context.references()[reference_index];
        if (is_call_reference(reference.kind)) {
            return true;
        }
        if (reference.kind != ReferenceKind::data || reference.access == ReferenceAccess::unspecified) {
            continue;
        }
        if (!calling_function) {
            // Without an owning function, Ghidra treats any read/write reference to the following code as suspicious.
            return true;
        }
        if (reference.source >= address) {
            continue;
        }
        const auto* source_function = function_body_lookup.find(context, reference.source);
        if (source_function != nullptr && source_function->entry == *calling_function) {
            return true;
        }
    }
    return false;
}

/// Loads the architecture-specific no-return database used by Ghidra's
/// NonReturningFunctionNames helper. Repository-relative fallbacks keep the
/// native port autonomous while installed callers can provide a file path.
[[nodiscard]] std::set<std::string> load_no_return_names(const AnalysisContext& context) {
    std::vector<std::filesystem::path> candidates;
    if (!context.options().no_return_names_file.empty()) {
        candidates.push_back(context.options().no_return_names_file);
    }
    constexpr std::string_view relative = "Ghidra/Features/Base/data/PEFunctionsThatDoNotReturn";
    candidates.emplace_back(relative);
    candidates.emplace_back(std::filesystem::path{".."} / relative);
    candidates.emplace_back(std::filesystem::path{".."} / ".." / relative);
    candidates.emplace_back(std::filesystem::path{".."} / ".." / ".." / relative);
    for (const auto& candidate : candidates) {
        std::ifstream input(candidate);
        if (!input) {
            continue;
        }
        std::set<std::string> names;
        for (std::string line; std::getline(input, line);) {
            if (const auto comment = line.find('#'); comment != std::string::npos) {
                line.erase(comment);
            }
            const auto first = line.find_first_not_of(" \t");
            if (first == std::string::npos) {
                continue;
            }
            line.erase(0, first);
            while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back())) != 0) {
                line.pop_back();
            }
            names.insert(line);
        }
        if (!names.empty()) {
            return names;
        }
    }
    return {"abort",
            "CxxThrowException",
            "CxxThrowException@8",
            "CxxFrameHandler3",
            "crtExitProcess",
            "ExitProcess",
            "ExitThread",
            "exit",
            "ExRaiseAccessViolation",
            "ExRaiseDatatypeMisalignment",
            "ExRaiseStatus",
            "FreeLibraryAndExitThread",
            "invalid_parameter_noinfo_noreturn",
            "invoke_watson",
            "KeBugCheck",
            "KeBugCheckEx",
            "longjmp",
            "quick_exit",
            "RpcRaiseException",
            "terminate",
            "___raise_securityfailure",
            "___report_rangecheckfailure",
            "?_Xregex_error@std@@YAXW4error_type@regex_constant@1@@Z",
            "?_Xbad_alloc@std@@YAXXZ",
            "?_Xlength_error@std@@YAXPBD@Z",
            "?_Xout_of_range@std@@YAXPBD@Z",
            "?_Xbad_function_call@std@@YAXXZ",
            "?terminate@@YAXXZ"};
}

/// Normalizes decorated import/export names and checks the supplied exact or
/// wildcard no-return set. Ghidra strips all leading underscores first.
[[nodiscard]] bool known_no_return_name(std::string_view name, const std::set<std::string>& names) {
    std::string normalized(name);
    if (const auto separator = normalized.rfind('!'); separator != std::string::npos) {
        normalized.erase(0, separator + 1);
    }
    for (const auto prefix : {std::string_view("__imp_"), std::string_view("_imp_")}) {
        if (normalized.starts_with(prefix)) {
            normalized.erase(0, prefix.size());
        }
    }
    while (normalized.starts_with('_')) {
        normalized.erase(normalized.begin());
    }
    return std::any_of(names.begin(), names.end(), [&](const std::string& candidate) {
        std::string comparable = candidate;
        while (comparable.starts_with('_')) {
            comparable.erase(comparable.begin());
        }
        return comparable.ends_with('*') ? normalized.starts_with(comparable.substr(0, comparable.size() - 1))
                                         : normalized == comparable;
    });
}

/// Repairs only indexed call sites that target one no-return function.
/// @param context Analysis state whose call overrides and caller CFGs are updated.
/// @param target Function or imported address whose calls must become terminal.
/// @param reference_indices_by_target Stable target index built before analyzer mutations.
/// @param cancellation Cooperative stop signal checked between call-site updates.
/// @return No direct result; flow overrides and rebuilt caller bodies are stored in `context`.
void repair_callers(AnalysisContext& context, Address target,
                    const ReferenceIndicesByTarget& reference_indices_by_target,
                    CancellationToken& cancellation) {
    const auto incoming = reference_indices_by_target.find(target);
    if (incoming == reference_indices_by_target.end()) {
        return;
    }
    for (const std::size_t reference_index : incoming->second) {
        if (cancellation.is_cancelled()) {
            break;
        }
        const auto& reference = context.references()[reference_index];
        if (reference.target == target && is_call_reference(reference.kind)) {
            if (context.set_flow_override(reference.source, FlowOverride::call_return, target)) {
                if (const auto caller = context.function_containing(reference.source)) {
                    // Rebuild immediately after each override to preserve the original mutation and oracle callback
                    // ordering; the per-target index avoids scanning unrelated references before reaching this site.
                    static_cast<void>(context.rebuild_function_body(caller->entry));
                }
            }
        }
    }
}

/// Applies the early runtime-name no-return database before call-driven discovery.
void mark_known_functions(AnalysisContext& context, std::span<const AnalysisEvent> events,
                          CancellationToken& cancellation) {
    const auto names = load_no_return_names(context);
    std::optional<ReferenceIndicesByTarget> reference_indices_by_target;
    const auto repair_target_callers = [&](Address target) {
        // Function-ID names can arrive in many small batches. Delay the full reference index until a name actually
        // changes a no-return fact so routine late symbol events remain constant-time when no catalog entry matches.
        if (!reference_indices_by_target) {
            reference_indices_by_target.emplace(
                index_references_by_target(context, cancellation, "Non-Returning Functions - Known"));
        }
        repair_callers(context, target, *reference_indices_by_target, cancellation);
    };
    // Preserve one mutation path for exported, COFF, and Function-ID names so duplicate facts never repeat repairs.
    const auto mark_function = [&](Address address, std::string_view name, bool create_if_missing) {
        if (cancellation.is_cancelled() || !known_no_return_name(name, names)) {
            return;
        }
        if (context.function_at(address) == nullptr) {
            if (!create_if_missing || !context.create_function(address, std::string{name})) {
                return;
            }
        }
        if (context.set_function_no_return(address, true)) {
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{address, "Non-Returning Function", "Known no-return function"}));
            }
            repair_target_callers(address);
        }
    };

    const bool has_memory_added = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::memory_added;
    });
    const bool has_external_added = std::ranges::any_of(events, [](const AnalysisEvent& event) {
        return event.kind == EventKind::external_added;
    });
    if (has_memory_added) {
        // Ghidra's byte analyzer receives memory ranges, not individual addresses. Scan complete PE providers when a
        // range is first added because known exports and COFF labels may sit inside the range rather than at its seed.
        for (const auto& symbol : context.image().exported_symbols()) {
            if (symbol.forwarded || !symbol.name) {
                continue;
            }
            if (!context.functions().contains(symbol.address_va) && known_no_return_name(*symbol.name, names)) {
                static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
            }
            mark_function(symbol.address_va, *symbol.name, false);
        }
        // COFF symbols are the PE equivalent of non-exported primary symbols in Ghidra's symbol table.
        for (const auto& symbol : context.image().coff_symbols()) {
            const auto address = context.image().rva_to_va(static_cast<pe::Rva>(symbol.value));
            if (address && symbol.section_number > 0) {
                mark_function(*address, symbol.name, true);
            }
        }
        // Initial-memory callers may already have imported or synthesized local functions before this manager starts.
        // Inspect that existing set once here; later name changes use the dedicated address-bearing event below.
        for (const auto& [entry, function] : context.functions()) {
            mark_function(entry, function.name, false);
        }
    }

    if (has_external_added) {
        for (const auto& symbol : context.external_symbols()) {
            if (cancellation.is_cancelled()) {
                return;
            }
            if (!known_no_return_name(symbol.name, names)) {
                continue;
            }
            if (context.set_external_no_return(symbol.iat_address, true)) {
                if (context.options().create_analysis_bookmarks) {
                    static_cast<void>(context.add_bookmark(
                        Bookmark{symbol.iat_address, "Non-Returning Function", "Known external no-return function"}));
                }
                repair_target_callers(symbol.iat_address);
            }
        }
    }

    // Function ID can assign a catalogued name after the initial memory event. Recheck only changed/new entries;
    // scanning all 100K+ functions on each naming batch would turn this compatibility path into a quadratic pass.
    for (const auto& event : events) {
        if (event.kind != EventKind::function_name_changed) {
            continue;
        }
        for (const Address address : event.addresses) {
            const Function* const function = context.function_at(address);
            if (function != nullptr) {
                mark_function(function->entry, function->name, false);
            }
        }
    }
}

} // namespace

/// Returns the early known no-return analyzer contract.
AnalyzerDescriptor KnownNoReturnFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Known", 97,
            {EventKind::memory_added, EventKind::external_added, EventKind::function_name_changed},
            {}};
}

/// Marks known names before disassembly/function discovery scheduling.
void KnownNoReturnFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                             CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java
    // Relevant methods: canAnalyze(), added(), loadFunctionNamesIfNeeded(), and known function application.
    telemetry::Span span{"analyzer.non_returning.known", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const bool enabled = context.options().non_returning_functions && context.options().known_non_returning_functions;
    const auto known_before = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    const auto external_before = static_cast<std::size_t>(std::count_if(
        context.external_symbols().begin(), context.external_symbols().end(),
        [](const auto& symbol) { return symbol.no_return; }));
    span.attribute("recode.analyzer.enabled", enabled);
    span.attribute("recode.analyzer.configured_catalog_path", !context.options().no_return_names_file.empty());
    span.attribute("recode.analyzer.export_count", static_cast<std::int64_t>(context.image().exported_symbols().size()));
    span.attribute("recode.analyzer.coff_symbol_count", static_cast<std::int64_t>(context.image().coff_symbols().size()));
    span.attribute("recode.analyzer.external_symbol_count", static_cast<std::int64_t>(context.external_symbols().size()));
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    if (enabled) {
        mark_known_functions(context, events, cancellation);
    }
    const auto known_after = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    const auto external_after = static_cast<std::size_t>(std::count_if(
        context.external_symbols().begin(), context.external_symbols().end(),
        [](const auto& symbol) { return symbol.no_return; }));
    span.attribute("recode.analyzer.known_function_count_before", static_cast<std::int64_t>(known_before));
    span.attribute("recode.analyzer.known_function_count_after", static_cast<std::int64_t>(known_after));
    span.attribute("recode.analyzer.external_no_return_count_before", static_cast<std::int64_t>(external_before));
    span.attribute("recode.analyzer.external_no_return_count_after", static_cast<std::int64_t>(external_after));
    span.attribute("recode.analyzer.cancelled", cancellation.is_cancelled());
    const auto outcome = !enabled ? "disabled" : cancellation.is_cancelled() ? "cancelled"
                                   : known_after != known_before || external_after != external_before ? "matched"
                                                                                                   : "no_match";
    span.result(outcome);
    telemetry::log(cancellation.is_cancelled() ? telemetry::Severity::warning
                                               : known_after != known_before || external_after != external_before
                                                     ? telemetry::Severity::info
                                                     : telemetry::Severity::debug,
                   "analyzer", "Known non-returning function analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.function_count_after",
                                               static_cast<std::int64_t>(known_after)},
                              telemetry::Field{"recode.analyzer.external_no_return_count_after",
                                               static_cast<std::int64_t>(external_after)}});
}

/// Returns the FindNoReturnFunctionsAnalyzer priority and code-event contract.
AnalyzerDescriptor NonReturningFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Discovered",
            302,
            {EventKind::code_added, EventKind::external_added, EventKind::external_changed, EventKind::reference_added,
             EventKind::function_added, EventKind::pdb_symbol_added, EventKind::flow_changed},
            {}};
}

/// Applies Ghidra's reachable SimpleBlockModel traversal to one candidate function.
/// @param context Analysis state containing current function bodies and decoded references.
/// @param function Candidate body whose reachable exits are being checked.
/// @param no_return_external_targets Imported targets already known not to return.
/// @param cancellation Cooperative stop signal polled while indexing and traversing large bodies.
/// @return True only when every reachable path terminates through a no-return destination.
bool NonReturningFunctionsAnalyzer::target_only_calls_no_return(const AnalysisContext& context,
                                                                const Function& function,
                                                                const NoReturnExternalTargets& no_return_external_targets,
                                                                CancellationToken& cancellation) {
    if (function.simple_blocks.empty()) {
        return false;
    }

    // Simple blocks are emitted in address order and contain sorted instruction starts. Index block starts rather
    // than every instruction. A binary search over the compact block vector avoids one hash-table allocation per
    // candidate function while retaining exact lookup for the rare target that lands inside a simple block.
    const auto find_block_for_instruction = [&](Address address) -> const BasicBlock* {
        const auto after = std::upper_bound(
            function.simple_blocks.begin(), function.simple_blocks.end(), address,
            [](Address candidate, const BasicBlock& block) { return candidate < block.start; });
        if (after == function.simple_blocks.begin()) {
            return nullptr;
        }
        const auto& block = *std::prev(after);
        if (address == block.start) {
            return &block;
        }
        if (address > block.end ||
            !std::binary_search(block.instructions.begin(), block.instructions.end(), address)) {
            return nullptr;
        }
        return &block;
    };
    const auto* entry_block = find_block_for_instruction(function.entry);
    if (entry_block == nullptr) {
        return false;
    }

    std::deque<Address> pending{entry_block->start};
    std::unordered_set<Address> visited_blocks;
    bool hit_no_return = false;
    while (!pending.empty()) {
        if (cancellation.is_cancelled()) {
            return false;
        }
        const Address block_address = pending.front();
        pending.pop_front();
        const auto* block = find_block_for_instruction(block_address);
        if (block == nullptr || !visited_blocks.insert(block->start).second) {
            continue;
        }
        if (block->instructions.empty()) {
            return false;
        }
        const Address last = block->instructions.back();
        const auto instruction = context.instructions().find(last);
        if (instruction == context.instructions().end()) {
            return false;
        }
        if (instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::return_op) {
            return false;
        }

        bool has_no_return_destination = false;
        std::unordered_set<Address> nontraversable_targets;
        for (const std::size_t reference_index : instruction->second.reference_indices) {
            if (cancellation.is_cancelled()) {
                return false;
            }
            if (reference_index >= context.references().size()) {
                continue;
            }
            const auto& reference = context.references()[reference_index];
            const bool call = is_call_reference(reference.kind);
            const bool jump = reference.kind == ReferenceKind::conditional_jump ||
                              reference.kind == ReferenceKind::unconditional_jump ||
                              reference.kind == ReferenceKind::computed_jump;
            if (!call && !jump) {
                continue;
            }

            const auto* target_function = context.function_at(reference.target);
            const bool has_fallthrough_fixup =
                target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough;
            const bool target_function_does_not_return =
                target_function && target_function->no_return && !has_fallthrough_fixup;
            const bool target_external_does_not_return = no_return_external_targets.contains(reference.target);
            if (target_function_does_not_return || target_external_does_not_return) {
                hit_no_return = true;
                has_no_return_destination = true;
                nontraversable_targets.insert(reference.target);
                continue;
            }

            // SimpleBlockModel stops at call targets and indirect flows while retaining ordinary direct jumps.
            if (call || reference.kind == ReferenceKind::computed_jump) {
                nontraversable_targets.insert(reference.target);
                continue;
            }
            if (instruction->second.instruction.flow.terminal && target_function != nullptr &&
                target_function->entry != function.entry) {
                return false;
            }
            if (const auto* target_block = find_block_for_instruction(reference.target)) {
                pending.push_back(target_block->start);
            }
        }

        bool has_reachable_successor = false;
        for (const Address successor : block->successors) {
            if (nontraversable_targets.contains(successor)) {
                continue;
            }
            const auto* successor_block = find_block_for_instruction(successor);
            if (successor_block == nullptr) {
                continue;
            }
            pending.push_back(successor_block->start);
            has_reachable_successor = true;
        }
        if (!has_no_return_destination && !has_reachable_successor) {
            // A returning call, unresolved jump, or ordinary block end leaves a path without no-return evidence.
            return false;
        }
    }
    return hit_no_return;
}

/// Revokes this analyzer's marks when later flow changes invalidate their recorded post-call evidence.
/// @param context Analysis state whose function flags and caller flows may need to be restored.
/// @param known_names Catalog names that remain authoritative regardless of heuristic evidence changes.
/// @param cancellation Token checked between candidate functions and caller-body rebuilds.
/// @return Number of previously inferred no-return flags revoked after their evidence became insufficient.
std::size_t NonReturningFunctionsAnalyzer::reconcile_inferred_no_return(
    AnalysisContext& context, const std::set<std::string>& known_names,
    const ReferenceIndicesByTarget& reference_indices_by_target,
    const NoReturnExternalTargets& no_return_external_targets, CancellationToken& cancellation) {
    std::size_t revoked{};
    std::size_t functions_examined{};
    for (std::size_t pass = 0; pass < context.functions().size() && !cancellation.is_cancelled(); ++pass) {
        std::vector<Address> candidates;
        for (auto entry = inferred_no_return_entries_.begin(); entry != inferred_no_return_entries_.end();) {
            if ((functions_examined++ % 512U) == 0U && cancellation.is_cancelled()) {
                break;
            }
            const auto* function = context.function_at(*entry);
            if (function == nullptr || !function->no_return) {
                entry = inferred_no_return_entries_.erase(entry);
                continue;
            }
            const bool known_name = known_no_return_name(function->name, known_names);
            const bool known_external = no_return_external_targets.contains(*entry);
            if (known_name || known_external || (function->call_fixup_name && !function->call_fixup_fallthrough)) {
                // A later authoritative source supersedes the historical heuristic ownership tracked here.
                inferred_postcall_evidence_paths_.erase(*entry);
                entry = inferred_no_return_entries_.erase(entry);
                continue;
            }

            std::size_t valid_evidence_sources{};
            if (const auto witnesses = inferred_postcall_evidence_paths_.find(*entry);
                witnesses != inferred_postcall_evidence_paths_.end()) {
                for (const auto& [source, path] : witnesses->second) {
                    if (cancellation.is_cancelled()) {
                        break;
                    }
                    const auto incoming = reference_indices_by_target.find(*entry);
                    const bool source_still_calls_target =
                        incoming != reference_indices_by_target.end() &&
                        std::any_of(incoming->second.begin(), incoming->second.end(), [&](std::size_t index) {
                            const auto& reference = context.references()[index];
                            return reference.source == source && is_call_reference(reference.kind);
                        });
                    if (!source_still_calls_target) {
                        continue;
                    }
                    bool interrupted_by_no_return_call = false;
                    for (std::size_t index = 0; index + 1U < path.size(); ++index) {
                        if ((index % 256U) == 0U && cancellation.is_cancelled()) {
                            break;
                        }
                        const auto instruction = context.instructions().find(path[index]);
                        if (instruction != context.instructions().end() &&
                            has_suppressed_call_fallthrough(context, instruction->second,
                                                            no_return_external_targets, *entry)) {
                            // The old witness passed through a call that is now terminal, so its later trap or
                            // boundary no longer describes what happens when the evidence source returns.
                            interrupted_by_no_return_call = true;
                            break;
                        }
                    }
                    valid_evidence_sources += interrupted_by_no_return_call ? 0U : 1U;
                }
            }
            const bool evidence_still_sufficient =
                valid_evidence_sources >= context.options().non_return_threshold;
            const bool target_only_still_supports_no_return = target_only_calls_no_return(
                context, *function, no_return_external_targets, cancellation);
            if (cancellation.is_cancelled()) {
                break;
            }
            if ((function->call_fixup_name && function->call_fixup_fallthrough) ||
                (!evidence_still_sufficient && !target_only_still_supports_no_return)) {
                candidates.push_back(*entry);
            }
            ++entry;
        }
        if (candidates.empty()) {
            break;
        }
        for (const Address entry : candidates) {
            if (cancellation.is_cancelled()) {
                break;
            }
            if (context.set_function_no_return(entry, false)) {
                ++revoked;
                static_cast<void>(restore_returning_callers(context, entry, reference_indices_by_target,
                                                            cancellation));
            }
            inferred_no_return_entries_.erase(entry);
            inferred_postcall_evidence_paths_.erase(entry);
        }
    }
    return revoked;
}

/// Applies known-name and repeated post-call evidence, then checks target-only fallback on suspicious targets only.
/// @param context Accumulated analysis state containing functions, references, decoded instructions, and options.
/// @param events Newly delivered events; global evidence is recomputed because no-return chains can cross batches.
/// @param cancellation Token checked while scanning shared analysis state; cancellation stops further mutations.
/// @return No value; discovered no-return facts and call-flow repairs are written into `context`.
void NonReturningFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                            CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java
    // Relevant methods: added(), detectNoReturn(), targetOnlyCallsNoReturn(), setNoFallThru(), and
    // fixCallingFunctionBody(). Target-only inference is limited to below-threshold targets with call-site evidence,
    // and post-call walks continue only through pure fall-through instructions.
    telemetry::Span span{"analyzer.non_returning.discovered", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    const bool enabled = context.options().non_returning_functions && context.options().discovered_non_returning_functions;
    span.attribute("recode.analyzer.enabled", enabled);
    span.attribute("recode.analyzer.known_catalog_enabled", context.options().known_non_returning_functions);
    span.attribute("recode.analyzer.event_count", static_cast<std::int64_t>(events.size()));
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    span.attribute("recode.analyzer.reference_count", static_cast<std::int64_t>(context.references().size()));
    span.attribute("recode.analyzer.non_return_threshold",
                   static_cast<std::int64_t>(context.options().non_return_threshold));
    std::size_t call_references{};
    std::size_t external_call_reference_exclusions{};
    std::size_t calls_with_fallthrough{};
    std::size_t call_fixup_exclusions{};
    std::size_t call_return_exclusions{};
    std::size_t fallthrough_addresses_visited{};
    std::size_t fallthrough_stopped_at_function_or_data{};
    // Keep exact function-entry stops separate from body/data boundaries for parity diagnosis.
    std::size_t fallthrough_stopped_at_function_entry{};
    std::size_t fallthrough_stopped_at_function_inside_instruction{};
    std::size_t fallthrough_stopped_at_missing_instruction{};
    std::size_t fallthrough_stopped_at_no_return_call{};
    std::size_t deferred_executable_fallthroughs{};
    std::size_t inconsistent_reference_indicators{};
    std::size_t instruction_indicators{};
    std::size_t flow_or_overflow_stops{};
    std::size_t evidence_targets{};
    std::size_t below_threshold_targets{};
    std::size_t threshold_met_targets{};
    std::size_t no_return_retractions{};
    std::size_t pdb_no_return_targets{};
    std::size_t target_only_fallback_checks{};
    std::size_t target_only_fallback_markings{};
    std::size_t caller_repair_targets{};
    bool cancelled = false;
    if (!enabled) {
        span.result("disabled");
        return;
    }
    const auto machine = context.image().coff_header().machine;
    const bool is_x86 = machine == pe::Machine::i386 || machine == pe::Machine::amd64;
    span.attribute("recode.analyzer.x86_int3_indicator_enabled", is_x86);
    if (indexed_reference_context_ != &context) {
        // Analyzer instances can outlive a manager, so all address- and index-based evidence belongs to one context.
        indexed_reference_context_ = &context;
        indexed_reference_count_ = 0U;
        reference_indices_by_target_.clear();
        call_reference_indices_.clear();
        inferred_no_return_entries_.clear();
        inferred_postcall_evidence_paths_.clear();
        completed_analysis_checkpoint_.reset();
        last_analysis_output_checkpoint_.reset();
        consecutive_self_feedback_passes_ = 0U;
    }
    if (indexed_reference_count_ > context.references().size()) {
        // Reference erasure is not part of the current model, but invalidating the prefix avoids stale call indices.
        reference_indices_by_target_.clear();
        call_reference_indices_.clear();
        indexed_reference_count_ = 0U;
    }
    CompletedAnalysisCheckpoint current_checkpoint{
        .context = &context,
        .mutation_sequence = context.latest_mutation_sequence(),
        .known_non_returning_enabled = context.options().known_non_returning_functions,
        .discovered_non_returning_enabled = context.options().discovered_non_returning_functions,
        .create_analysis_bookmarks = context.options().create_analysis_bookmarks,
        .non_return_threshold = context.options().non_return_threshold,
        .no_return_names_file = context.options().no_return_names_file,
    };
    bool consumed_input_events = false;
    if (completed_analysis_checkpoint_) {
        // Keep the options check so an old checkpoint cannot suppress work after configuration edits. A coalesced
        // event may contain multiple source mutations, but its last sequence proves the whole batch predates the scan.
        auto checkpoint_settings = current_checkpoint;
        checkpoint_settings.mutation_sequence = completed_analysis_checkpoint_->mutation_sequence;
        if (completed_analysis_checkpoint_->matches(checkpoint_settings) && !events.empty()) {
            const auto scanned_mutation_sequence = completed_analysis_checkpoint_->mutation_sequence;
            consumed_input_events = std::ranges::all_of(events, [scanned_mutation_sequence](const AnalysisEvent& event) {
                const std::uint64_t latest_sequence =
                    event.last_sequence != 0U ? event.last_sequence
                    : event.source_event_count == 1U ? event.sequence
                                                     : 0U;
                return latest_sequence != 0U && latest_sequence <= scanned_mutation_sequence;
            });
        }
    }
    if (completed_analysis_checkpoint_ &&
        (completed_analysis_checkpoint_->matches(current_checkpoint) || consumed_input_events)) {
        // A manager can dispatch a delayed flow_changed event after unrelated mutations advance the context revision.
        // Its source sequence still proves the completed scan already consumed that event, avoiding another full pass.
        span.attribute("recode.analyzer.skipped_unchanged_context", true);
        span.attribute("recode.analyzer.skipped_consumed_events", consumed_input_events);
        span.result(consumed_input_events ? "skipped_consumed_events" : "skipped_unchanged_context");
        return;
    }
    const bool only_added_reference_events =
        !events.empty() && std::ranges::all_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::reference_added && !event.removed;
        });
    if (only_added_reference_events) {
        bool new_reference_changes_control_flow = false;
        for (std::size_t index = indexed_reference_count_; index < context.references().size(); ++index) {
            if (is_no_return_relevant_reference(context.references()[index].kind)) {
                new_reference_changes_control_flow = true;
                break;
            }
        }
        if (!new_reference_changes_control_flow) {
            // Scalar/stack operand facts cannot change call evidence or CFG paths; data references remain relevant.
            indexed_reference_count_ = context.references().size();
            completed_analysis_checkpoint_ = current_checkpoint;
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Non-Returning Functions - Discovered",
                .phase = "skipped reference additions without call or flow relations",
                .completed = indexed_reference_count_,
                .total = indexed_reference_count_,
                .references_examined = indexed_reference_count_,
                .functions_examined = context.functions().size(),
            });
            span.attribute("recode.analyzer.skipped_non_flow_reference_batch", true);
            span.result("non_flow_reference_batch");
            return;
        }
    }
    const bool self_feedback_retry =
        last_analysis_output_checkpoint_ && last_analysis_output_checkpoint_->matches(current_checkpoint);
    if (self_feedback_retry) {
        ++consecutive_self_feedback_passes_;
    } else {
        // Any intervening context mutation can contain new facts, so it starts a fresh retry allowance.
        consecutive_self_feedback_passes_ = 0U;
    }
    span.attribute("recode.analyzer.skipped_unchanged_context", false);
    const auto no_return_before = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    // The evidence pass below intentionally uses accumulated context rather than only this triggering batch.
    static_cast<void>(events);
    append_reference_indexes(context, cancellation, "Non-Returning Functions - Discovered",
                             reference_indices_by_target_, indexed_reference_count_, &call_reference_indices_);
    cancelled = cancellation.is_cancelled();
    if (!cancelled) {
        // A callback-start checkpoint remains visible even when the reference cache is already warm and no index work
        // is necessary; long-running callers therefore report that the global evidence pass is still advancing.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Non-Returning Functions - Discovered",
            .phase = "scanning accumulated no-return evidence",
            .completed = 0U,
            .total = context.functions().size(),
            .instructions_examined = 0U,
            .references_examined = call_reference_indices_.size(),
            .functions_examined = 0U,
        });
    }
    const auto& reference_indices_by_target = reference_indices_by_target_;
    std::set<std::string> known_names;
    if (!cancelled && context.options().known_non_returning_functions) {
        known_names = load_no_return_names(context);
        span.attribute("recode.analyzer.loaded_catalog_name_count", static_cast<std::int64_t>(known_names.size()));
        for (const auto& symbol : context.image().exported_symbols()) {
            if (symbol.forwarded || !symbol.name || !known_no_return_name(*symbol.name, known_names)) {
                continue;
            }
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!context.functions().contains(symbol.address_va)) {
                static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
            }
            if (context.set_function_no_return(symbol.address_va, true) &&
                context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{symbol.address_va, "Non-Returning Function", "Non-Returning Function Identified"}));
            }
            repair_callers(context, symbol.address_va, reference_indices_by_target, cancellation);
            ++caller_repair_targets;
        }
        for (const auto& symbol : context.external_symbols()) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if (!known_no_return_name(symbol.name, known_names))
                continue;
            if (context.set_external_no_return(symbol.iat_address, true) &&
                context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{symbol.iat_address, "Non-Returning Function", "External no-return function"}));
            }
            repair_callers(context, symbol.iat_address, reference_indices_by_target, cancellation);
            ++caller_repair_targets;
        }
    }
    // CodeView procedure records can carry an explicit non-returning flag even when no catalog name is available.
    // Apply these facts after PDB symbol events and repair callers before heuristic propagation consumes their flow.
    for (const auto& symbol : context.pdb_symbols()) {
        if (cancellation.is_cancelled()) {
            cancelled = cancellation.is_cancelled();
            break;
        }
        if (!symbol.function || !symbol.no_return)
            continue;
        if (context.function_at(symbol.address) == nullptr) {
            continue;
        }
        static_cast<void>(context.set_function_no_return(symbol.address, true));
        repair_callers(context, symbol.address, reference_indices_by_target, cancellation);
        ++pdb_no_return_targets;
        ++caller_repair_targets;
    }
    // Earlier event batches may infer no-return from a partial walk; recheck saved witnesses against current call flow.
    const auto no_return_external_targets = index_no_return_external_targets(context);
    no_return_retractions += reconcile_inferred_no_return(context, known_names, reference_indices_by_target,
                                                          no_return_external_targets, cancellation);
    cancelled = cancellation.is_cancelled();
    std::map<Address, std::set<Address>> evidence;
    std::map<Address, std::map<Address, std::vector<Address>>> evidence_paths;
    // Most calls have no post-call indicator or boundary, so retain one scratch path buffer instead of allocating a
    // fresh vector for every call reference in every event-driven pass. Positive witness paths are copied only when
    // they become evidence and the scratch capacity remains available for the next call.
    std::vector<Address> evidence_path;
    evidence_path.reserve(64U);
    // Bodies do not change until this reference scan finishes, so one index removes the repeated global function scan.
    const FunctionBodyRangeLookup function_body_lookup{context};
    span.attribute("recode.analyzer.function_body_owner_page_count",
                   static_cast<std::int64_t>(function_body_lookup.page_count()));
    span.attribute("recode.analyzer.function_body_owner_page_memberships",
                   static_cast<std::int64_t>(function_body_lookup.indexed_page_owner_count()));
    /// Captures one call site's positive witness so chunks can be merged in original reference order.
    struct PostCallEvidence final {
        /// Call target whose return behavior the witness challenges.
        Address target{};
        /// Caller address used for the distinct-caller threshold.
        Address caller{};
        /// Fall-through addresses needed to invalidate this witness after later no-return changes.
        std::vector<Address> path;
    };
    /// Holds the counters produced by one independent read-only range of call references.
    struct PostCallScanMetrics final {
        /// Number of call-reference slots entered, including slots excluded from evidence.
        std::size_t reference_items_examined{};
        /// Number of non-external call relations considered by the Ghidra-compatible heuristic.
        std::size_t call_references{};
        /// Number of indirect external-call relations excluded from discovered evidence.
        std::size_t external_call_reference_exclusions{};
        /// Number of call relations carrying a stored fall-through address.
        std::size_t calls_with_fallthrough{};
        /// Number of fall-throughs suppressed by existing no-return facts.
        std::size_t call_return_exclusions{};
        /// Number of calls excluded by a fall-through call-fixup.
        std::size_t call_fixup_exclusions{};
        /// Number of addresses visited by post-call linear walks.
        std::size_t fallthrough_addresses_visited{};
        /// Number of walks stopped by a function, data, or non-executable boundary.
        std::size_t fallthrough_stopped_at_function_or_data{};
        /// Number of walks stopped at an exact function entry.
        std::size_t fallthrough_stopped_at_function_entry{};
        /// Number of walks stopped because a function begins inside the current instruction.
        std::size_t fallthrough_stopped_at_function_inside_instruction{};
        /// Number of walks that reached an address without a decoded instruction.
        std::size_t fallthrough_stopped_at_missing_instruction{};
        /// Number of walks terminated by a call already known not to return.
        std::size_t fallthrough_stopped_at_no_return_call{};
        /// Number of executable decode gaps deferred for later analysis events.
        std::size_t deferred_executable_fallthroughs{};
        /// Number of walks stopped by references into another function body.
        std::size_t inconsistent_reference_indicators{};
        /// Number of walks stopped by a trap or other no-return instruction indicator.
        std::size_t instruction_indicators{};
        /// Number of walks stopped by non-fall-through flow or address overflow.
        std::size_t flow_or_overflow_stops{};
        /// Whether cancellation interrupted this reference range before it was exhausted.
        bool cancelled{};
    };
    /// Retains one worker's ordered findings and counters until the coordinator merges them serially.
    struct PostCallScanChunk final {
        /// Positive witnesses discovered in this range, kept in reference order.
        std::vector<PostCallEvidence> findings;
        /// Aggregate work counters for this range, reduced after worker completion.
        PostCallScanMetrics metrics;
        /// True when every reference assigned to this range was checked without cancellation.
        bool complete{};
    };
    std::size_t reference_index{};
    const auto requested_workers = std::clamp<std::size_t>(context.options().non_returning_evidence_workers, 1U, 64U);
    const auto available_workers = std::max(1U, std::thread::hardware_concurrency());
    const auto worker_limit = std::min<std::size_t>(requested_workers, available_workers);
    constexpr std::size_t minimum_parallel_references = 512U;
    constexpr std::size_t parallel_chunk_size = 256U;
    const bool use_parallel_scan = worker_limit > 1U && call_reference_indices_.size() >= minimum_parallel_references;
    const auto parallel_chunk_count = use_parallel_scan
                                          ? (call_reference_indices_.size() + parallel_chunk_size - 1U) /
                                                parallel_chunk_size
                                          : 1U;
    const auto effective_worker_count = std::min(worker_limit, parallel_chunk_count);
    std::atomic_size_t live_reference_count{};
    std::atomic_size_t live_instruction_count{};
    std::atomic_size_t progress_epoch{};
    std::atomic_size_t active_workers{};
    std::mutex progress_mutex;
    std::mutex progress_wait_mutex;
    std::condition_variable progress_condition;
    std::size_t last_reported_reference_count{};
    std::size_t last_reported_instruction_count{};
    const auto publish_evidence_progress = [&](bool force) {
        const auto references_examined = live_reference_count.load(std::memory_order_relaxed);
        const auto instructions_examined = live_instruction_count.load(std::memory_order_relaxed);
        std::scoped_lock lock{progress_mutex};
        if (!force && references_examined - last_reported_reference_count < 4096U &&
            instructions_examined - last_reported_instruction_count < 4096U) {
            return;
        }
        // Worker threads serialize this callback because AnalysisContext exposes its observer as analysis-thread-only.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Non-Returning Functions - Discovered",
            .phase = "checking post-call reference evidence",
            .completed = references_examined,
            .total = call_reference_indices_.size(),
            .instructions_examined = instructions_examined,
            .references_examined = references_examined,
            .functions_examined = context.functions().size(),
        });
        last_reported_reference_count = references_examined;
        last_reported_instruction_count = instructions_examined;
    };
    const auto notify_progress_coordinator = [&] {
        progress_epoch.fetch_add(1U, std::memory_order_relaxed);
        progress_condition.notify_one();
    };
    const auto scan_reference_range = [&](std::size_t first_index, std::size_t last_index) {
        PostCallScanChunk scan;
        std::vector<Address> evidence_path;
        evidence_path.reserve(64U);
        std::size_t progress_instructions_reported{};
        const auto& function_entries = context.functions();
        const auto& instruction_records = context.instructions();
        const auto& data_records = context.data();
        for (std::size_t scan_index = first_index; scan_index < last_index; ++scan_index) {
            if (cancellation.is_cancelled()) {
                scan.metrics.cancelled = true;
                break;
            }
            ++scan.metrics.reference_items_examined;
            const auto live_references = live_reference_count.fetch_add(1U, std::memory_order_relaxed) + 1U;
            if ((live_references & 0xFFFU) == 0U) {
                if (use_parallel_scan) {
                    notify_progress_coordinator();
                } else {
                    publish_evidence_progress(false);
                }
            }
            const auto& reference = context.references()[call_reference_indices_[scan_index]];
            if (reference.kind == ReferenceKind::external) {
                // Operand analysis models an indirect IAT load as an external call edge so known-name facts can
                // repair its callers. Ghidra's discovered analyzer instead requires a direct flow target (or a
                // resolved function at a read-reference target); an IAT slot by itself is not heuristic evidence.
                ++scan.metrics.external_call_reference_exclusions;
                continue;
            }
            ++scan.metrics.call_references;
            if (!reference.fallthrough) {
                continue;
            }
            ++scan.metrics.calls_with_fallthrough;
            // A no-return target suppresses its stored fallthrough even if the corresponding override is pending.
            if (suppresses_call_fallthrough(context, reference, no_return_external_targets)) {
                ++scan.metrics.call_return_exclusions;
                continue;
            }
            // Ghidra skips heuristic no-return evidence when the target's resolved call-fixup explicitly falls through.
            const auto* target_function = context.function_at(reference.target);
            if (target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough) {
                ++scan.metrics.call_fixup_exclusions;
                continue;
            }
            const auto caller = function_body_lookup.find(context, reference.source);
            bool indicator = false;
            bool boundary = false;
            Address cursor = *reference.fallthrough;
            // One lower_bound finds Java's next-function candidate; the linear walk stops before it or inside its
            // containing instruction, so later tree lookups are unnecessary.
            auto next_function_entry = function_entries.lower_bound(cursor);
            const std::optional<Address> caller_entry = caller ? std::optional<Address>{caller->entry} : std::nullopt;
            evidence_path.clear();
            // Fall-through walks advance monotonically through address-ordered maps. Resolve each path's starting
            // position once, then advance stable iterators instead of repeating logarithmic tree searches per step.
            auto instruction_record = instruction_records.lower_bound(cursor);
            auto data_record = data_records.lower_bound(cursor);
            while (true) {
                if ((scan.metrics.fallthrough_addresses_visited % 256U) == 0U && cancellation.is_cancelled()) {
                    scan.metrics.cancelled = true;
                    break;
                }
                evidence_path.push_back(cursor);
                ++scan.metrics.fallthrough_addresses_visited;
                if ((scan.metrics.fallthrough_addresses_visited % 256U) == 0U) {
                    live_instruction_count.fetch_add(256U, std::memory_order_relaxed);
                    progress_instructions_reported += 256U;
                }
                if ((scan.metrics.fallthrough_addresses_visited % 4096U) == 0U) {
                    if (use_parallel_scan) {
                        notify_progress_coordinator();
                    } else {
                        publish_evidence_progress(false);
                    }
                }
                // Ghidra asks for the next function entry by address. A different function body may overlap this
                // fall-through byte even when its entry is earlier, and body ownership alone is not a boundary.
                if (next_function_entry != function_entries.end() && next_function_entry->first == cursor) {
                    boundary = true;
                    ++scan.metrics.fallthrough_stopped_at_function_entry;
                    ++scan.metrics.fallthrough_stopped_at_function_or_data;
                    break;
                }
                while (data_record != data_records.end() && data_record->first < cursor) {
                    ++data_record;
                }
                if (data_record != data_records.end() && data_record->first == cursor) {
                    boundary = true;
                    ++scan.metrics.fallthrough_stopped_at_function_or_data;
                    break;
                }
                while (instruction_record != instruction_records.end() && instruction_record->first < cursor) {
                    ++instruction_record;
                }
                if (instruction_record == instruction_records.end() || instruction_record->first != cursor) {
                    ++scan.metrics.fallthrough_stopped_at_missing_instruction;
                    if (context.image().is_executable(cursor)) {
                        // Code in executable memory may be queued for a later analysis event; do not turn that
                        // temporary decode gap into permanent no-return evidence for every caller of this target.
                        ++scan.metrics.deferred_executable_fallthroughs;
                    } else {
                        boundary = true;
                        ++scan.metrics.fallthrough_stopped_at_function_or_data;
                    }
                    break;
                }
                const auto instruction = instruction_record;
                const std::uint32_t instruction_length = instruction->second.instruction.length;
                if (instruction_length != 0U &&
                    instruction_length - 1U <= std::numeric_limits<Address>::max() - cursor &&
                    next_function_entry != function_entries.end() &&
                    next_function_entry->first <= cursor + instruction_length - 1U) {
                    // Ghidra also stops when the next function begins inside the current code unit.
                    boundary = true;
                    ++scan.metrics.fallthrough_stopped_at_function_inside_instruction;
                    ++scan.metrics.fallthrough_stopped_at_function_or_data;
                    break;
                }
                if (has_inconsistent_references_to(context, function_body_lookup, cursor,
                                                   reference_indices_by_target, caller_entry)) {
                    indicator = true;
                    ++scan.metrics.inconsistent_reference_indicators;
                    break;
                }
                if (is_non_return_indicator(instruction->second, is_x86)) {
                    indicator = true;
                    ++scan.metrics.instruction_indicators;
                    break;
                }
                if (has_suppressed_call_fallthrough(context, instruction->second, no_return_external_targets)) {
                    // A terminal call ends this linear walk; any later INT3 belongs to a different path and cannot
                    // be attributed to the original call's return behavior.
                    ++scan.metrics.fallthrough_stopped_at_no_return_call;
                    break;
                }
                // Ghidra follows the listing's fall-through chain until a real boundary; checked addition also prevents
                // malformed provider addresses from wrapping into an unrelated earlier code range.
                // FlowKind::none maps to Ghidra's pure FALL_THROUGH type. Calls and conditional branches may
                // have a fallthrough edge, but Java's listing walk does not attribute later instructions to them.
                if (instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::none ||
                    !instruction->second.instruction.flow.has_fallthrough ||
                    instruction->second.instruction.length > std::numeric_limits<Address>::max() - cursor) {
                    ++scan.metrics.flow_or_overflow_stops;
                    break;
                }
                cursor += instruction->second.instruction.length;
            }
            if (scan.metrics.cancelled) {
                break;
            }
            if (indicator || boundary) {
                scan.findings.push_back(PostCallEvidence{reference.target, reference.source, evidence_path});
            }
        }
        const auto unreported_instructions =
            scan.metrics.fallthrough_addresses_visited - progress_instructions_reported;
        if (unreported_instructions != 0U) {
            live_instruction_count.fetch_add(unreported_instructions, std::memory_order_relaxed);
        }
        scan.complete = !scan.metrics.cancelled && scan.metrics.reference_items_examined == last_index - first_index;
        if (use_parallel_scan) {
            notify_progress_coordinator();
        } else {
            publish_evidence_progress(false);
        }
        return scan;
    };
    span.attribute("recode.analyzer.evidence_scan_requested_workers",
                   static_cast<std::int64_t>(requested_workers));
    span.attribute("recode.analyzer.evidence_scan_worker_limit", static_cast<std::int64_t>(worker_limit));
    span.attribute("recode.analyzer.evidence_scan_effective_workers",
                   static_cast<std::int64_t>(effective_worker_count));
    span.attribute("recode.analyzer.evidence_scan_parallel", use_parallel_scan);
    span.attribute("recode.analyzer.evidence_scan_call_reference_count",
                   static_cast<std::int64_t>(call_reference_indices_.size()));
    const auto evidence_scan_started_at = std::chrono::steady_clock::now();
    publish_evidence_progress(true);
    std::vector<PostCallScanChunk> scan_chunks;
    if (!use_parallel_scan) {
        scan_chunks.push_back(scan_reference_range(0U, call_reference_indices_.size()));
    } else {
        scan_chunks.resize(parallel_chunk_count);
        std::atomic_size_t next_chunk{};
        std::atomic_bool worker_failed{};
        std::mutex exception_mutex;
        std::exception_ptr worker_exception;
        std::vector<std::jthread> workers;
        workers.reserve(effective_worker_count);
        active_workers.store(effective_worker_count, std::memory_order_relaxed);
        for (std::size_t worker_index = 0U; worker_index < effective_worker_count; ++worker_index) {
            static_cast<void>(worker_index);
            workers.emplace_back([&] {
                while (!cancellation.is_cancelled() && !worker_failed.load(std::memory_order_relaxed)) {
                    const auto chunk_index = next_chunk.fetch_add(1U, std::memory_order_relaxed);
                    if (chunk_index >= scan_chunks.size()) {
                        break;
                    }
                    const auto first_index = chunk_index * parallel_chunk_size;
                    const auto last_index = std::min(first_index + parallel_chunk_size, call_reference_indices_.size());
                    try {
                        scan_chunks[chunk_index] = scan_reference_range(first_index, last_index);
                    } catch (...) {
                        std::scoped_lock lock{exception_mutex};
                        if (!worker_exception) {
                            worker_exception = std::current_exception();
                        }
                        worker_failed.store(true, std::memory_order_relaxed);
                        break;
                    }
                }
                active_workers.fetch_sub(1U, std::memory_order_relaxed);
                notify_progress_coordinator();
            });
        }
        // The manager's observer contract is analysis-thread-only, so workers signal aggregate changes while the
        // invoking thread performs every progress callback and remains responsive during long reference ranges.
        auto observed_progress_epoch = progress_epoch.load(std::memory_order_relaxed);
        while (active_workers.load(std::memory_order_relaxed) != 0U) {
            std::unique_lock lock{progress_wait_mutex};
            progress_condition.wait_for(lock, std::chrono::milliseconds{250}, [&] {
                return active_workers.load(std::memory_order_relaxed) == 0U ||
                       progress_epoch.load(std::memory_order_relaxed) != observed_progress_epoch;
            });
            observed_progress_epoch = progress_epoch.load(std::memory_order_relaxed);
            lock.unlock();
            publish_evidence_progress(false);
        }
        // Joining before aggregation protects AnalysisContext reads from all later no-return and body mutations.
        for (auto& worker : workers) {
            worker.join();
        }
        if (worker_exception) {
            std::rethrow_exception(worker_exception);
        }
    }
    const auto evidence_scan_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - evidence_scan_started_at);
    span.attribute("recode.analyzer.evidence_scan_elapsed_microseconds", evidence_scan_elapsed.count());
    publish_evidence_progress(true);
    bool reached_incomplete_chunk = false;
    for (const auto& scan : scan_chunks) {
        if (reached_incomplete_chunk) {
            break;
        }
        for (const auto& finding : scan.findings) {
            evidence[finding.target].insert(finding.caller);
            evidence_paths[finding.target].insert_or_assign(finding.caller, finding.path);
        }
        const auto& metrics = scan.metrics;
        reference_index += metrics.reference_items_examined;
        call_references += metrics.call_references;
        external_call_reference_exclusions += metrics.external_call_reference_exclusions;
        calls_with_fallthrough += metrics.calls_with_fallthrough;
        call_return_exclusions += metrics.call_return_exclusions;
        call_fixup_exclusions += metrics.call_fixup_exclusions;
        fallthrough_addresses_visited += metrics.fallthrough_addresses_visited;
        fallthrough_stopped_at_function_or_data += metrics.fallthrough_stopped_at_function_or_data;
        fallthrough_stopped_at_function_entry += metrics.fallthrough_stopped_at_function_entry;
        fallthrough_stopped_at_function_inside_instruction += metrics.fallthrough_stopped_at_function_inside_instruction;
        fallthrough_stopped_at_missing_instruction += metrics.fallthrough_stopped_at_missing_instruction;
        fallthrough_stopped_at_no_return_call += metrics.fallthrough_stopped_at_no_return_call;
        deferred_executable_fallthroughs += metrics.deferred_executable_fallthroughs;
        inconsistent_reference_indicators += metrics.inconsistent_reference_indicators;
        instruction_indicators += metrics.instruction_indicators;
        flow_or_overflow_stops += metrics.flow_or_overflow_stops;
        if (!scan.complete) {
            reached_incomplete_chunk = true;
            cancelled = true;
        }
    }
    cancelled = cancelled || cancellation.is_cancelled();
    span.attribute("recode.analyzer.evidence_scan_processed_reference_count", static_cast<std::int64_t>(reference_index));
    span.attribute("recode.analyzer.evidence_scan_walked_instruction_count",
                   static_cast<std::int64_t>(fallthrough_addresses_visited));
    evidence_targets = evidence.size();
    std::size_t evidence_target_index{};
    for (const auto& [target, callers] : evidence) {
        if ((evidence_target_index % 256U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Non-Returning Functions - Discovered",
                .phase = "applying post-call evidence and repairing callers",
                .completed = evidence_target_index,
                .total = evidence.size(),
                .instructions_examined = fallthrough_addresses_visited,
                .references_examined = reference_index,
                .functions_examined = evidence_target_index,
            });
        }
        ++evidence_target_index;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (callers.size() < context.options().non_return_threshold) {
            ++below_threshold_targets;
            const auto* candidate = context.function_at(target);
            if (candidate == nullptr ||
                (candidate->call_fixup_name && candidate->call_fixup_fallthrough)) {
                continue;
            }
            // Ghidra asks the target-only question only for a below-threshold target that already had suspicious
            // post-call evidence. A global scan invents discoveries for unrelated wrappers and can cascade through
            // tens of thousands of functions without any observed call-site symptom.
            ++target_only_fallback_checks;
            if (!target_only_calls_no_return(context, *candidate, no_return_external_targets, cancellation)) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                continue;
            }
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const bool newly_marked = context.set_function_no_return(target, true);
            inferred_no_return_entries_.insert(target);
            if (newly_marked) {
                ++target_only_fallback_markings;
                // The sparse fallback is intentionally rare, so recording its target makes false-positive fixes
                // traceable without logging inside the per-instruction evidence walk.
                telemetry::log(
                    telemetry::Severity::info, "analyzer",
                    "Inferred a non-returning function from the target-only flow proof",
                    std::array{telemetry::Field{"recode.analyzer.function_entry", std::format("0x{:X}", target)},
                               telemetry::Field{"recode.analyzer.function_name", candidate->name},
                               telemetry::Field{"recode.analyzer.evidence_caller_count",
                                                static_cast<std::int64_t>(callers.size())},
                               telemetry::Field{"recode.analyzer.non_return_threshold",
                                                static_cast<std::int64_t>(context.options().non_return_threshold)}});
                if (context.options().create_analysis_bookmarks) {
                    static_cast<void>(context.add_bookmark(
                        Bookmark{target, "Non-Returning Function", "Non-Returning Function Found"}));
                }
            }
            repair_callers(context, target, reference_indices_by_target, cancellation);
            ++caller_repair_targets;
            continue;
        }
        ++threshold_met_targets;
        if (!context.functions().contains(target)) {
            static_cast<void>(context.create_function(target));
        }
        const bool newly_marked = context.set_function_no_return(target, true);
        if (newly_marked) {
            inferred_no_return_entries_.insert(target);
            // Threshold-supported discoveries need their own address record so Grafana can distinguish them from
            // the conservative single-candidate fallback when an oracle mismatch appears later in body rebuilding.
            telemetry::log(
                telemetry::Severity::info, "analyzer",
                "Inferred a non-returning function from repeated post-call evidence",
                std::array{telemetry::Field{"recode.analyzer.function_entry", std::format("0x{:X}", target)},
                           telemetry::Field{"recode.analyzer.function_name", context.function_at(target)->name},
                           telemetry::Field{"recode.analyzer.evidence_caller_count",
                                            static_cast<std::int64_t>(callers.size())},
                           telemetry::Field{"recode.analyzer.non_return_threshold",
                                            static_cast<std::int64_t>(context.options().non_return_threshold)}});
            if (context.options().create_analysis_bookmarks) {
                static_cast<void>(context.add_bookmark(
                    Bookmark{target, "Non-Returning Function", "Non-Returning Function Found"}));
            }
        }
        if (inferred_no_return_entries_.contains(target)) {
            inferred_postcall_evidence_paths_.insert_or_assign(target, evidence_paths[target]);
        }
        repair_callers(context, target, reference_indices_by_target, cancellation);
        ++caller_repair_targets;
    }
    no_return_retractions += reconcile_inferred_no_return(context, known_names, reference_indices_by_target,
                                                          no_return_external_targets, cancellation);
    const auto no_return_after = static_cast<std::size_t>(std::count_if(
        context.functions().begin(), context.functions().end(), [](const auto& item) { return item.second.no_return; }));
    // A retraction restores caller flow and may expose new post-call evidence on a queued follow-up event. Leave that
    // callback eligible for a full scan; otherwise this pass consumed all current mutations and reached its fixed point.
    bool self_feedback_cycle_guarded = false;
    if (!cancelled && !cancellation.is_cancelled()) {
        current_checkpoint.mutation_sequence = context.latest_mutation_sequence();
        last_analysis_output_checkpoint_ = current_checkpoint;
        if (no_return_retractions == 0U) {
            completed_analysis_checkpoint_ = current_checkpoint;
            consecutive_self_feedback_passes_ = 0U;
        } else if (self_feedback_retry && consecutive_self_feedback_passes_ > 0U) {
            // One full follow-up consumes the newly restored caller flow. If it still retracts inferred marks without
            // any intervening mutation, another queued callback would repeat the observed two-state oscillation.
            completed_analysis_checkpoint_ = current_checkpoint;
            consecutive_self_feedback_passes_ = 0U;
            self_feedback_cycle_guarded = true;
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Non-Returning Functions - Discovered",
                .phase = "deferred repeated self-feedback until analysis state changes",
                .completed = 1U,
                .total = 1U,
                .instructions_examined = fallthrough_addresses_visited,
                .references_examined = reference_index,
                .functions_examined = context.functions().size(),
            });
        } else {
            // A single retry is still allowed because a retraction can expose a new post-call evidence path.
            completed_analysis_checkpoint_.reset();
        }
    }
    span.attribute("recode.analyzer.call_reference_count", static_cast<std::int64_t>(call_references));
    span.attribute("recode.analyzer.external_call_reference_exclusions",
                   static_cast<std::int64_t>(external_call_reference_exclusions));
    span.attribute("recode.analyzer.calls_with_fallthrough", static_cast<std::int64_t>(calls_with_fallthrough));
    span.attribute("recode.analyzer.call_fixup_exclusions", static_cast<std::int64_t>(call_fixup_exclusions));
    span.attribute("recode.analyzer.call_return_exclusions", static_cast<std::int64_t>(call_return_exclusions));
    span.attribute("recode.analyzer.fallthrough_addresses_visited",
                   static_cast<std::int64_t>(fallthrough_addresses_visited));
    span.attribute("recode.analyzer.stopped_at_function_or_data",
                   static_cast<std::int64_t>(fallthrough_stopped_at_function_or_data));
    span.attribute("recode.analyzer.stopped_at_function_entry",
                   static_cast<std::int64_t>(fallthrough_stopped_at_function_entry));
    span.attribute("recode.analyzer.stopped_at_function_inside_instruction",
                   static_cast<std::int64_t>(fallthrough_stopped_at_function_inside_instruction));
    span.attribute("recode.analyzer.stopped_at_missing_instruction",
                   static_cast<std::int64_t>(fallthrough_stopped_at_missing_instruction));
    span.attribute("recode.analyzer.stopped_at_no_return_call",
                   static_cast<std::int64_t>(fallthrough_stopped_at_no_return_call));
    span.attribute("recode.analyzer.deferred_executable_fallthrough_count",
                   static_cast<std::int64_t>(deferred_executable_fallthroughs));
    span.attribute("recode.analyzer.inconsistent_reference_indicators",
                   static_cast<std::int64_t>(inconsistent_reference_indicators));
    span.attribute("recode.analyzer.instruction_indicators", static_cast<std::int64_t>(instruction_indicators));
    span.attribute("recode.analyzer.flow_or_overflow_stops", static_cast<std::int64_t>(flow_or_overflow_stops));
    span.attribute("recode.analyzer.evidence_targets", static_cast<std::int64_t>(evidence_targets));
    span.attribute("recode.analyzer.below_threshold_targets", static_cast<std::int64_t>(below_threshold_targets));
    span.attribute("recode.analyzer.threshold_met_targets", static_cast<std::int64_t>(threshold_met_targets));
    span.attribute("recode.analyzer.no_return_retractions", static_cast<std::int64_t>(no_return_retractions));
    span.attribute("recode.analyzer.pdb_no_return_target_count", static_cast<std::int64_t>(pdb_no_return_targets));
    span.attribute("recode.analyzer.target_only_fallback_checks",
                   static_cast<std::int64_t>(target_only_fallback_checks));
    span.attribute("recode.analyzer.target_only_fallback_markings",
                   static_cast<std::int64_t>(target_only_fallback_markings));
    span.attribute("recode.analyzer.caller_repair_targets", static_cast<std::int64_t>(caller_repair_targets));
    span.attribute("recode.analyzer.no_return_functions_before", static_cast<std::int64_t>(no_return_before));
    span.attribute("recode.analyzer.no_return_functions_after", static_cast<std::int64_t>(no_return_after));
    span.attribute("recode.analyzer.self_feedback_retry", self_feedback_retry);
    span.attribute("recode.analyzer.self_feedback_cycle_guarded", self_feedback_cycle_guarded);
    span.attribute("recode.analyzer.cancelled", cancelled || cancellation.is_cancelled());
    const auto outcome = self_feedback_cycle_guarded ? "self_feedback_cycle_guarded"
                         : cancelled || cancellation.is_cancelled() ? "cancelled"
                         : no_return_retractions > 0U ? "no_return_corrected"
                         : no_return_after != no_return_before ? "no_return_inferred"
                                                              : "no_evidence";
    span.result(outcome);
    telemetry::log(self_feedback_cycle_guarded || cancelled || cancellation.is_cancelled()
                       ? telemetry::Severity::warning
                    : no_return_after != no_return_before ? telemetry::Severity::info
                                                          : telemetry::Severity::debug,
                   "analyzer", self_feedback_cycle_guarded
                                   ? "No-return analysis deferred a repeated self-feedback cycle until new facts arrive"
                                   : "Discovered non-returning function analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.call_reference_count",
                                               static_cast<std::int64_t>(call_references)},
                              telemetry::Field{"recode.analyzer.external_call_reference_exclusions",
                                               static_cast<std::int64_t>(external_call_reference_exclusions)},
                              telemetry::Field{"recode.analyzer.fallthrough_addresses_visited",
                                               static_cast<std::int64_t>(fallthrough_addresses_visited)},
                              telemetry::Field{"recode.analyzer.evidence_targets",
                                               static_cast<std::int64_t>(evidence_targets)},
                              telemetry::Field{"recode.analyzer.threshold_met_targets",
                                               static_cast<std::int64_t>(threshold_met_targets)},
                              telemetry::Field{"recode.analyzer.no_return_retractions",
                                               static_cast<std::int64_t>(no_return_retractions)},
                              telemetry::Field{"recode.analyzer.self_feedback_retry", self_feedback_retry},
                              telemetry::Field{"recode.analyzer.self_feedback_cycle_guarded",
                                               self_feedback_cycle_guarded},
                              telemetry::Field{"recode.analyzer.target_only_fallback_checks",
                                               static_cast<std::int64_t>(target_only_fallback_checks)},
                              telemetry::Field{"recode.analyzer.target_only_fallback_markings",
                                               static_cast<std::int64_t>(target_only_fallback_markings)}});
}

/// Resets only the within-run fast path so the next manager lifecycle performs a fresh consistency pass.
/// @param context Context whose analysis lifecycle has just closed; retained evidence still refers to its function map.
/// @param cancelled Whether the manager ended early; a future run must retry any unfinished consistency work.
void NonReturningFunctionsAnalyzer::analysis_ended(AnalysisContext& context, bool cancelled) {
    static_cast<void>(context);
    static_cast<void>(cancelled);
    completed_analysis_checkpoint_.reset();
    last_analysis_output_checkpoint_.reset();
    consecutive_self_feedback_passes_ = 0U;
}

} // namespace recode::analyzer
