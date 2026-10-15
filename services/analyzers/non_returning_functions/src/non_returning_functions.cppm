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

/// Returns whether an instruction is a concrete post-call no-return indicator.
[[nodiscard]] bool is_non_return_indicator(const InstructionRecord& record) {
    std::string text = record.instruction.mnemonic + " " + record.instruction.assembly;
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return text.find("int3") != std::string::npos || text.find("ud2") != std::string::npos ||
           text.find("debugbreak") != std::string::npos;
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
                          const ReferenceIndicesByTarget& reference_indices_by_target,
                          CancellationToken& cancellation) {
    const auto names = load_no_return_names(context);
    // The native event model currently carries seed addresses rather than the
    // affected symbol ranges delivered by Ghidra's AddressSetView. Scan the
    // complete provider symbol set so a known symbol inside a section is not
    // skipped merely because it is not itself a region-start seed.
    static_cast<void>(events);
    for (const auto& symbol : context.image().exported_symbols()) {
        if (cancellation.is_cancelled() || symbol.forwarded || !symbol.name ||
            !known_no_return_name(*symbol.name, names))
            continue;
        if (!context.functions().contains(symbol.address_va)) {
            static_cast<void>(context.create_function(symbol.address_va, *symbol.name));
        }
        static_cast<void>(context.set_function_no_return(symbol.address_va, true));
        if (context.options().create_analysis_bookmarks)
            static_cast<void>(context.add_bookmark(
                Bookmark{symbol.address_va, "Non-Returning Function", "Known no-return function"}));
        repair_callers(context, symbol.address_va, reference_indices_by_target, cancellation);
    }
    // COFF symbols are the PE equivalent of non-exported primary symbols in
    // Ghidra's symbol table and must participate in known-name analysis too.
    for (const auto& symbol : context.image().coff_symbols()) {
        const auto address = context.image().rva_to_va(static_cast<pe::Rva>(symbol.value));
        if (!address || symbol.section_number <= 0 || cancellation.is_cancelled() ||
            !known_no_return_name(symbol.name, names)) {
            continue;
        }
        if (!context.functions().contains(*address)) {
            static_cast<void>(context.create_function(*address, symbol.name));
        }
        static_cast<void>(context.set_function_no_return(*address, true));
        repair_callers(context, *address, reference_indices_by_target, cancellation);
    }
    for (const auto& symbol : context.external_symbols()) {
        if (cancellation.is_cancelled())
            return;
        if (!known_no_return_name(symbol.name, names))
            continue;
        static_cast<void>(context.set_external_no_return(symbol.iat_address, true));
        if (context.options().create_analysis_bookmarks)
            static_cast<void>(context.add_bookmark(
                Bookmark{symbol.iat_address, "Non-Returning Function", "Known external no-return function"}));
        repair_callers(context, symbol.iat_address, reference_indices_by_target, cancellation);
    }
}

} // namespace

/// Returns the early known no-return analyzer contract.
AnalyzerDescriptor KnownNoReturnFunctionsAnalyzer::descriptor() const {
    return {"Non-Returning Functions - Known", 97, {EventKind::memory_added, EventKind::external_added}, {}};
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
        const auto reference_indices_by_target = index_references_by_target(
            context, cancellation, "Non-Returning Functions - Known");
        mark_known_functions(context, events, reference_indices_by_target, cancellation);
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

/// Applies known-name and repeated INT3/UD2 evidence to call targets, then propagates target-only no-return behavior.
/// @param context Accumulated analysis state containing functions, references, decoded instructions, and options.
/// @param events Newly delivered events; global evidence is recomputed because no-return chains can cross batches.
/// @param cancellation Token checked while scanning shared analysis state; cancellation stops further mutations.
/// @return No value; discovered no-return facts and call-flow repairs are written into `context`.
void NonReturningFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                            CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java
    // Relevant methods: added(), detectNoReturn(), targetOnlyCallsNoReturn(), setNoFallThru(), and
    // fixCallingFunctionBody(). The evidence threshold and call-flow override are retained.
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
    std::size_t calls_with_fallthrough{};
    std::size_t call_fixup_exclusions{};
    std::size_t call_return_exclusions{};
    std::size_t fallthrough_addresses_visited{};
    std::size_t fallthrough_stopped_at_function_or_data{};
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
    std::size_t fixed_point_passes{};
    std::size_t fixed_point_markings{};
    std::size_t caller_repair_targets{};
    bool cancelled = false;
    if (!enabled) {
        span.result("disabled");
        return;
    }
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
    std::size_t reference_index{};
    {
        for (const std::size_t relation_index : call_reference_indices_) {
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            if ((reference_index % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Non-Returning Functions - Discovered",
                    .phase = "checking post-call reference evidence",
                    .completed = reference_index,
                    .total = call_reference_indices_.size(),
                    .instructions_examined = fallthrough_addresses_visited,
                    .references_examined = reference_index,
                    .functions_examined = context.functions().size(),
                });
            }
            ++reference_index;
            const auto& reference = context.references()[relation_index];
            ++call_references;
            if (!reference.fallthrough)
                continue;
            ++calls_with_fallthrough;
            // A no-return target suppresses its stored fallthrough even if the corresponding override is pending.
            if (suppresses_call_fallthrough(context, reference, no_return_external_targets)) {
                ++call_return_exclusions;
                continue;
            }
            // Ghidra skips heuristic no-return evidence when the target's resolved call-fixup explicitly falls through.
            const auto* target_function = context.function_at(reference.target);
            if (target_function && target_function->call_fixup_name && target_function->call_fixup_fallthrough) {
                ++call_fixup_exclusions;
                continue;
            }
            const auto caller = function_body_lookup.find(context, reference.source);
            bool indicator = false;
            bool boundary = false;
            Address cursor = *reference.fallthrough;
            const std::optional<Address> caller_entry = caller ? std::optional<Address>{caller->entry} : std::nullopt;
            evidence_path.clear();
            const auto& instruction_records = context.instructions();
            const auto& data_records = context.data();
            // Fall-through walks advance monotonically through address-ordered maps. Resolve each path's starting
            // position once, then advance stable iterators instead of repeating logarithmic tree searches per step.
            auto instruction_record = instruction_records.lower_bound(cursor);
            auto data_record = data_records.lower_bound(cursor);
            while (true) {
                if ((fallthrough_addresses_visited % 256U) == 0U && cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                evidence_path.push_back(cursor);
                ++fallthrough_addresses_visited;
                if ((fallthrough_addresses_visited % 4096U) == 0U) {
                    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                        .analyzer = "Non-Returning Functions - Discovered",
                        .phase = "walking post-call instruction paths",
                        .completed = fallthrough_addresses_visited,
                        .instructions_examined = fallthrough_addresses_visited,
                        .references_examined = reference_index,
                        .functions_examined = context.functions().size(),
                    });
                }
                const auto following = function_body_lookup.find(context, cursor);
                if (following && (!caller || following->entry != caller->entry)) {
                    boundary = true;
                    ++fallthrough_stopped_at_function_or_data;
                    break;
                }
                while (data_record != data_records.end() && data_record->first < cursor) {
                    ++data_record;
                }
                if (data_record != data_records.end() && data_record->first == cursor) {
                    boundary = true;
                    ++fallthrough_stopped_at_function_or_data;
                    break;
                }
                while (instruction_record != instruction_records.end() && instruction_record->first < cursor) {
                    ++instruction_record;
                }
                if (instruction_record == instruction_records.end() || instruction_record->first != cursor) {
                    ++fallthrough_stopped_at_missing_instruction;
                    if (context.image().is_executable(cursor)) {
                        // Code in executable memory may be queued for a later analysis event; do not turn that
                        // temporary decode gap into permanent no-return evidence for every caller of this target.
                        ++deferred_executable_fallthroughs;
                    } else {
                        boundary = true;
                        ++fallthrough_stopped_at_function_or_data;
                    }
                    break;
                }
                const auto instruction = instruction_record;
                if (has_inconsistent_references_to(context, function_body_lookup, cursor,
                                                   reference_indices_by_target, caller_entry)) {
                    indicator = true;
                    ++inconsistent_reference_indicators;
                    break;
                }
                if (is_non_return_indicator(instruction->second)) {
                    indicator = true;
                    ++instruction_indicators;
                    break;
                }
                if (has_suppressed_call_fallthrough(context, instruction->second, no_return_external_targets)) {
                    // A terminal call ends this linear walk; any later INT3 belongs to a different path and cannot
                    // be attributed to the original call's return behavior.
                    ++fallthrough_stopped_at_no_return_call;
                    break;
                }
                // Ghidra follows the listing's fall-through chain until a real boundary; checked addition also prevents
                // malformed provider addresses from wrapping into an unrelated earlier code range.
                if (!instruction->second.instruction.flow.has_fallthrough ||
                    instruction->second.instruction.length > std::numeric_limits<Address>::max() - cursor) {
                    ++flow_or_overflow_stops;
                    break;
                }
                cursor += instruction->second.instruction.length;
            }
            if (cancelled) {
                break;
            }
            if (indicator || boundary) {
                evidence[reference.target].insert(reference.source);
                evidence_paths[reference.target].insert_or_assign(reference.source, evidence_path);
            }
        }
    }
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
            continue;
        }
        ++threshold_met_targets;
        if (!context.functions().contains(target)) {
            static_cast<void>(context.create_function(target));
        }
        const bool newly_marked = context.set_function_no_return(target, true);
        if (newly_marked) {
            inferred_no_return_entries_.insert(target);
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
    // A function with no return and only calls to already-known no-return
    // targets is itself non-returning (FindNoReturnFunctionsAnalyzer's
    // targetOnlyCallsNoReturn() rule).
    const std::size_t maximum_pass_count = context.functions().size();
    for (std::size_t pass = 0; pass < maximum_pass_count && !cancelled; ++pass) {
        ++fixed_point_passes;
        bool discovered_new_no_return_function = false;
        std::size_t functions_examined_this_pass{};
        for (const auto& [entry, function] : context.functions()) {
            if ((functions_examined_this_pass % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Non-Returning Functions - Discovered",
                    .phase = "fixed-point propagation pass " + std::to_string(pass + 1U),
                    .completed = functions_examined_this_pass,
                    .total = context.functions().size(),
                    .instructions_examined = fallthrough_addresses_visited,
                    .references_examined = reference_index,
                    .functions_examined = functions_examined_this_pass,
                });
            }
            ++functions_examined_this_pass;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // A fall-through call-fixup is explicit returning-flow evidence and must not be replaced by propagation.
            if (function.call_fixup_name && function.call_fixup_fallthrough) {
                continue;
            }
            if (target_only_calls_no_return(context, function, no_return_external_targets, cancellation)) {
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
                const bool newly_marked = context.set_function_no_return(entry, true);
                if (newly_marked) {
                    inferred_no_return_entries_.insert(entry);
                }
                fixed_point_markings += newly_marked ? 1U : 0U;
                discovered_new_no_return_function = newly_marked || discovered_new_no_return_function;
                // Repair existing targets once per invocation and newly inferred targets as soon as they appear.
                if (pass == 0U || newly_marked) {
                    repair_callers(context, entry, reference_indices_by_target, cancellation);
                    ++caller_repair_targets;
                }
            }
        }
        // The fixed point is monotonic until the final return-path reconciliation; a pass without a new flag avoids
        // repeating expensive CFG reconstruction in the same evidence state.
        if (!discovered_new_no_return_function) {
            break;
        }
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
    span.attribute("recode.analyzer.calls_with_fallthrough", static_cast<std::int64_t>(calls_with_fallthrough));
    span.attribute("recode.analyzer.call_fixup_exclusions", static_cast<std::int64_t>(call_fixup_exclusions));
    span.attribute("recode.analyzer.call_return_exclusions", static_cast<std::int64_t>(call_return_exclusions));
    span.attribute("recode.analyzer.fallthrough_addresses_visited",
                   static_cast<std::int64_t>(fallthrough_addresses_visited));
    span.attribute("recode.analyzer.stopped_at_function_or_data",
                   static_cast<std::int64_t>(fallthrough_stopped_at_function_or_data));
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
    span.attribute("recode.analyzer.fixed_point_passes", static_cast<std::int64_t>(fixed_point_passes));
    span.attribute("recode.analyzer.fixed_point_markings", static_cast<std::int64_t>(fixed_point_markings));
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
                              telemetry::Field{"recode.analyzer.threshold_met_targets",
                                               static_cast<std::int64_t>(threshold_met_targets)},
                              telemetry::Field{"recode.analyzer.no_return_retractions",
                                               static_cast<std::int64_t>(no_return_retractions)},
                              telemetry::Field{"recode.analyzer.self_feedback_retry", self_feedback_retry},
                              telemetry::Field{"recode.analyzer.self_feedback_cycle_guarded",
                                               self_feedback_cycle_guarded},
                              telemetry::Field{"recode.analyzer.fixed_point_passes",
                                               static_cast<std::int64_t>(fixed_point_passes)}});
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
