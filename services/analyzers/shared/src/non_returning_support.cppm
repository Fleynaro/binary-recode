// Module purpose: Provides the address/reference indexes and shared name-catalog operations used by the separate known
// and discovered no-return analyzers. It owns reusable mechanics only; each analyzer retains its independent scheduling,
// evidence rules, state, telemetry, and mutation decisions.
export module analyzer_non_returning_support;

import analyzer;
import std;

export namespace recode::analyzer::non_returning_support {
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

/// Loads the PE no-return database used by Ghidra's NonReturningFunctionNames helper.
/// @param context Analysis settings that may name an explicit database file.
/// @return Exact and wildcard catalog entries, using a bounded native fallback if no file is readable.
/// @remarks The documented GHIDRA_SOURCE_DIR root lets local oracle runs consume the same checked-in PE catalog without
/// embedding a workstation path in profiles.
[[nodiscard]] std::set<std::string> load_no_return_names(const AnalysisContext& context) {
    std::vector<std::filesystem::path> candidates;
    if (!context.options().no_return_names_file.empty()) {
        candidates.push_back(context.options().no_return_names_file);
    }
    if (const char* source_root = std::getenv("GHIDRA_SOURCE_DIR"); source_root != nullptr && *source_root != '\0') {
        candidates.emplace_back(std::filesystem::path{source_root} / "Ghidra" / "Features" / "Base" / "data" /
                                "PEFunctionsThatDoNotReturn");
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

/// Removes default-source PE provider functions made unreachable by newly terminalized call fall-throughs.
/// @param context Mutable listing whose decoded instructions, control-flow references, and provider entries are repaired.
/// @param fallthrough_seeds Call-return addresses selected by the discovered no-return analyzer for flow repair.
/// @param cancellation Cooperative stop signal polled while traversing affected flow and before entry removal.
/// @return Number of unreferenced default-source provider entries removed after the reachable-flow walk.
[[nodiscard]] std::size_t repair_default_provider_functions(AnalysisContext& context,
                                                            std::span<const Address> fallthrough_seeds,
                                                            CancellationToken& cancellation) {
    // Ghidra starts repair only at an instruction with no incoming flow reference. Native adds explicit
    // FALLTHROUGH records for convenience, so those records must not make the call's own return site look referenced.
    const auto has_incoming_flow_reference = [&](Address destination) {
        const auto* incoming = context.reference_indices_to(destination);
        return incoming != nullptr &&
               std::ranges::any_of(*incoming, [&](std::size_t reference_index) {
                   const auto kind = context.references()[reference_index].kind;
                   return (kind != ReferenceKind::fallthrough && is_call_reference(kind)) ||
                          kind == ReferenceKind::unconditional_jump ||
                          kind == ReferenceKind::conditional_jump || kind == ReferenceKind::computed_jump;
               });
    };

    std::vector<Address> pending;
    std::unordered_set<Address> clear_flow_instructions;
    std::unordered_set<Address> code_block_starts;
    for (const Address seed : fallthrough_seeds) {
        if (cancellation.is_cancelled()) {
            return 0U;
        }
        if (!context.instructions().contains(seed) || context.external_entries().contains(seed) ||
            has_incoming_flow_reference(seed)) {
            continue;
        }

        Address after_nops = seed;
        for (;;) {
            const auto nop = context.instructions().find(after_nops);
            if (nop == context.instructions().end() ||
                (nop->second.instruction.mnemonic != "NOP" && nop->second.instruction.mnemonic != "nop")) {
                break;
            }
            const std::uint64_t length = nop->second.instruction.length;
            if (length == 0U || after_nops > std::numeric_limits<Address>::max() - length) {
                break;
            }
            after_nops += length;
        }
        if (context.external_entries().contains(after_nops) || has_incoming_flow_reference(after_nops)) {
            continue;
        }
        pending.push_back(seed);
        code_block_starts.insert(seed);
    }

    while (!pending.empty() && !cancellation.is_cancelled()) {
        const Address current = pending.back();
        pending.pop_back();
        if (!clear_flow_instructions.insert(current).second) {
            continue;
        }
        const auto instruction = context.instructions().find(current);
        if (instruction == context.instructions().end()) {
            continue;
        }
        const auto& decoded = instruction->second.instruction;
        bool has_flow_reference{};
        bool call_return_override{};
        for (const std::size_t reference_index : instruction->second.reference_indices) {
            const auto& reference = context.references()[reference_index];
            const bool is_jump = reference.kind == ReferenceKind::unconditional_jump ||
                                 reference.kind == ReferenceKind::conditional_jump ||
                                 reference.kind == ReferenceKind::computed_jump;
            if (is_jump) {
                has_flow_reference = true;
                code_block_starts.insert(reference.target);
                if (context.instructions().contains(reference.target)) {
                    pending.push_back(reference.target);
                }
            } else if (is_call_reference(reference.kind)) {
                // A call destination is a block boundary, but its callee body is not damaged by the caller's flow.
                has_flow_reference = true;
                call_return_override = call_return_override ||
                                       reference.flow_override == FlowOverride::call_return;
                if (context.instructions().contains(reference.target)) {
                    code_block_starts.insert(reference.target);
                }
            }
        }

        if (decoded.flow.terminal || call_return_override ||
            (!decoded.flow.has_fallthrough && decoded.flow.kind != sleigh_runtime::FlowKind::none)) {
            continue;
        }
        const std::uint64_t length = decoded.length;
        if (length == 0U || current > std::numeric_limits<Address>::max() - length) {
            continue;
        }
        const Address fallthrough = current + length;
        if (decoded.flow.kind != sleigh_runtime::FlowKind::none || has_flow_reference) {
            // SimpleBlockModel ends a block at every control-flow instruction; its sequential continuation starts a
            // separate block even when that continuation is reached only through the call's return path.
            code_block_starts.insert(fallthrough);
        }
        if (context.instructions().contains(fallthrough)) {
            pending.push_back(fallthrough);
        }
    }

    std::vector<Address> removable_entries;
    removable_entries.reserve(clear_flow_instructions.size() / 8U + 1U);
    std::set<Address> data_reference_sources_to_reanalyze;
    for (const Address entry : clear_flow_instructions) {
        if (cancellation.is_cancelled()) {
            return 0U;
        }
        const auto decoded = context.instructions().find(entry);
        if (decoded == context.instructions().end() || decoded->second.instruction.length == 0U) {
            continue;
        }
        const Address instruction_length = decoded->second.instruction.length;
        const Address instruction_end = instruction_length - 1U <= std::numeric_limits<Address>::max() - entry
                                            ? entry + instruction_length - 1U
                                            : std::numeric_limits<Address>::max();
        for (Address destination = entry;; ++destination) {
            if (cancellation.is_cancelled()) {
                return 0U;
            }
            if (const auto* incoming = context.reference_indices_to(destination); incoming != nullptr) {
                const Reference* first_data_reference{};
                bool has_flow_reference{};
                std::string traced_incoming_references;
                const bool trace_incoming_references = context.is_diagnostic_trace_address(destination);
                for (const std::size_t reference_index : *incoming) {
                    const Reference& reference = context.references()[reference_index];
                    const bool source_will_be_cleared = clear_flow_instructions.contains(reference.source);
                    if (trace_incoming_references) {
                        if (!traced_incoming_references.empty()) {
                            traced_incoming_references.push_back(';');
                        }
                        const bool reference_is_flow = is_call_reference(reference.kind) ||
                                                       reference.kind == ReferenceKind::fallthrough ||
                                                       reference.kind == ReferenceKind::conditional_jump ||
                                                       reference.kind == ReferenceKind::unconditional_jump ||
                                                       reference.kind == ReferenceKind::computed_jump;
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
                            std::format("0x{:X}->0x{:X}:{}:flow={}:source_in_clear_flow={}", reference.source,
                                        reference.target, reference_kind,
                                        reference_is_flow ? "true" : "false",
                                        source_will_be_cleared ? "true" : "false");
                    }
                    if (source_will_be_cleared) {
                        // ClearCmd removes outgoing references from the cleared source code before
                        // ClearFlowAndRepairCmd.repairFlowsInto() examines references into clearSet;
                        // those removed edges cannot suppress a surviving source's dataRefSet entry.
                        continue;
                    }
                    const bool flow_reference = is_call_reference(reference.kind) ||
                                                reference.kind == ReferenceKind::fallthrough ||
                                                reference.kind == ReferenceKind::conditional_jump ||
                                                reference.kind == ReferenceKind::unconditional_jump ||
                                                reference.kind == ReferenceKind::computed_jump;
                    if (flow_reference) {
                        // Ghidra repairFlowsInto() prioritizes any flow reference to a destination over data refs.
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
                    context.report_analyzer_diagnostic("no_return_flow_repair_references", facts);
                }
                if (!has_flow_reference && first_data_reference != nullptr) {
                    // Ghidra's clearSet contains complete code-unit ranges, not only instruction starts. It picks
                    // one non-flow reference source per destination and calls codeDefined(dataRefSet) after repair.
                    data_reference_sources_to_reanalyze.insert(first_data_reference->source);
                }
            }
            if (destination == instruction_end) {
                break;
            }
        }
        const Function* function = context.function_at(entry);
        if (function == nullptr || !function->provider_end || function->no_return ||
            context.external_entries().contains(entry) || code_block_starts.contains(entry) ||
            symbol_source_priority(function->name_source) >= symbol_source_priority(SymbolSource::imported)) {
            continue;
        }
        const auto* incoming = context.reference_indices_to(entry);
        const bool has_incoming_control_flow =
            incoming != nullptr &&
            std::ranges::any_of(*incoming, [&](std::size_t reference_index) {
                const auto kind = context.references()[reference_index].kind;
                return is_call_reference(kind) || kind == ReferenceKind::unconditional_jump ||
                       kind == ReferenceKind::conditional_jump || kind == ReferenceKind::computed_jump;
            });
        if (!has_incoming_control_flow) {
            removable_entries.push_back(entry);
        }
    }

    std::size_t removed_count{};
    for (const Address entry : removable_entries) {
        if (cancellation.is_cancelled()) {
            break;
        }
        // Defer mutation until reachability and incoming-edge checks are complete because removal emits scheduler events.
        removed_count += context.remove_function(entry) ? 1U : 0U;
    }
    for (const Address source : data_reference_sources_to_reanalyze) {
        if (cancellation.is_cancelled()) {
            break;
        }
        // Ghidra's codeDefined(dataRefSet) is a scheduler notification, not a new Listing instruction mutation.
        context.notify_no_return_flow_reanalysis_source(source);
    }
    if (!data_reference_sources_to_reanalyze.empty() && !cancellation.is_cancelled()) {
        // ClearFlowAndRepairCmd calls startAnalysis() after publishing dataRefSet. Drain the priority-202
        // Create Thunks Early callback here, before the outer discovered-no-return task advances to another target.
        context.yield_to_higher_priority_analyzers();
    }
    return removed_count;
}
/// Repairs indexed call sites and optionally removes provider entries made unreachable by their new terminal flow.
/// @param context Analysis state whose call overrides, caller bodies, and provider functions are updated.
/// @param target Function or imported address whose calls must become terminal.
/// @param reference_indices_by_target Stable target index built before analyzer mutations.
/// @param cancellation Cooperative stop signal checked between call-site updates and flow walks.
/// @param repair_flow_damage Whether to apply Ghidra's default-on damaged-flow repair after caller updates.
/// @param rebuild_already_terminal_callers Whether Ghidra's discovered analyzer should re-check callers whose
///        `CALL_RETURN` override was already set by an earlier analyzer.
/// @return Number of default-source PE provider functions removed from the damaged fall-through flow.
[[nodiscard]] std::size_t repair_callers(AnalysisContext& context, Address target,
                                         const ReferenceIndicesByTarget& reference_indices_by_target,
                                         CancellationToken& cancellation, bool repair_flow_damage = true,
                                         bool rebuild_already_terminal_callers = false) {
    const auto incoming = reference_indices_by_target.find(target);
    if (incoming == reference_indices_by_target.end()) {
        return 0U;
    }

    std::vector<Address> repair_seeds;
    std::vector<Address> caller_entries_to_rebuild;
    const bool trace_repair_diagnostics =
        rebuild_already_terminal_callers && context.has_analyzer_diagnostic_handler();
    std::unordered_map<Address, Address> first_call_site_by_caller;
    std::unordered_set<Address> scheduled_caller_entries;
    // Ghidra's ReferenceDBManager returns the target RefList iterator in insertion order. Preserve the order of
    // reference indices built from the native event stream; address sorting changes observable flow_changed order.
    for (const std::size_t reference_index : incoming->second) {
        if (cancellation.is_cancelled()) {
            break;
        }
        const auto& reference = context.references()[reference_index];
        if (reference.target != target || !is_call_reference(reference.kind)) {
            continue;
        }
        if (reference.kind == ReferenceKind::external) {
            // Native records an indirect IAT operand as an external pseudo-call so import metadata remains usable.
            // Ghidra sees only the operand's READ reference, so its no-return call repair never changes this flow.
            continue;
        }
        if (reference.fallthrough && reference.flow_override == FlowOverride::call_return) {
            // Known-name callbacks set terminal flow before the discovered analyzer performs Ghidra's repair pass.
            repair_seeds.push_back(*reference.fallthrough);
        }
        const bool flow_override_changed =
            context.set_flow_override(reference.source, FlowOverride::call_return, target);
        if (flow_override_changed && reference.fallthrough) {
            repair_seeds.push_back(*reference.fallthrough);
        }
        if (flow_override_changed || rebuild_already_terminal_callers) {
            if (const auto caller = context.function_containing(reference.source)) {
                // Ghidra's discovered analyzer calls fixCallingFunctionBody() after visiting all incoming references,
                // even when CALL_RETURN was already set. The known-name analyzer only marks the function no-return;
                // keep its existing behavior and enable this extra repair specifically for the discovered pass.
                // Rebuild each caller at its first reference-manager occurrence to preserve callback order.
                if (scheduled_caller_entries.insert(caller->entry).second) {
                    caller_entries_to_rebuild.push_back(caller->entry);
                    if (trace_repair_diagnostics) {
                        first_call_site_by_caller.emplace(caller->entry, reference.source);
                    }
                }
            }
        }
    }
    // FindNoReturnFunctionsAnalyzer.setNoFallThru() applies CALL_RETURN to every call to one target before
    // fixCallingFunctionBody() recomputes any caller. Preserve that two-phase order and rebuild distinct callers in
    // first-reference order, as Ghidra's fixedSet skips subsequent references after the first body update.
    for (const Address caller_entry : caller_entries_to_rebuild) {
        if (cancellation.is_cancelled()) {
            break;
        }
        if (!trace_repair_diagnostics) {
            static_cast<void>(context.rebuild_function_body(caller_entry));
            continue;
        }

        std::vector<AddressRange> old_body_ranges;
        if (const Function* caller = context.function_at(caller_entry); caller != nullptr) {
            old_body_ranges = caller->body_ranges;
        }
        static_cast<void>(context.rebuild_function_body(caller_entry));
        const Function* caller_after = context.function_at(caller_entry);
        const std::span<const AddressRange> new_body_ranges =
            caller_after == nullptr ? std::span<const AddressRange>{}
                                    : std::span<const AddressRange>{caller_after->body_ranges};
        // Match AnalyzerJsonlTrace.recordNoReturnCallerBodyRepair: the diagnostic reports exact body membership,
        // while rebuild_function_body may also return true for CFG or thunk metadata changes when ranges are equal.
        const bool body_changed = !std::ranges::equal(old_body_ranges, new_body_ranges);
        const auto call_site = first_call_site_by_caller.find(caller_entry);
        const auto format_body_ranges = [](std::span<const AddressRange> ranges) {
            std::string formatted;
            for (const AddressRange& range : ranges) {
                if (!formatted.empty()) {
                    formatted.push_back(';');
                }
                formatted += std::format("0x{:X}-0x{:X}", range.start, range.end);
            }
            return formatted;
        };
        const FunctionCandidateDecisionFacts facts{
            {"target", std::format("0x{:X}", target)},
            {"call_site", call_site == first_call_site_by_caller.end()
                              ? std::string{}
                              : std::format("0x{:X}", call_site->second)},
            {"caller_entry", std::format("0x{:X}", caller_entry)},
            {"old_body_ranges", format_body_ranges(old_body_ranges)},
            {"new_body_ranges", format_body_ranges(new_body_ranges)},
            {"body_changed", body_changed ? "true" : "false"},
        };
        context.report_analyzer_diagnostic("no_return_caller_body_repair", facts);
    }
    if (!repair_flow_damage || !context.options().non_returning_repair_flow_damage || cancellation.is_cancelled()) {
        return 0U;
    }
    std::ranges::sort(repair_seeds);
    repair_seeds.erase(std::unique(repair_seeds.begin(), repair_seeds.end()), repair_seeds.end());
    return repair_default_provider_functions(context, repair_seeds, cancellation);
} // Ends repair_callers after its flow-repair result is returned.
} // namespace recode::analyzer::non_returning_support
