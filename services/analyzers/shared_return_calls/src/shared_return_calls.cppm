// Module purpose: Detects jumps that should use call-return flow semantics and discovers only conservative
// contiguous-function targets. The analyzer consumes stable instruction/reference/function snapshots from
// AnalysisContext, applies flow overrides through that context, and reports bounded stage progress to the CLI.

export module analyzer_shared_return_calls;

import analyzer;
import recode.observability.telemetry;
import std;

/// Owns the Shared Return Calls analyzer declaration and implementation.
export namespace recode::analyzer {
class SharedReturnCallsAnalyzer final : public Analyzer {
public:
    /// Returns the shared-return analyzer priority and event contract.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override;

    /// Converts eligible jumps to existing functions into CALL_RETURN flows.
    /// @param context Analysis state whose jump references, function bodies, and flow overrides are read or updated.
    /// @param events Newly delivered events; accumulated state is scanned because candidate jumps cross event batches.
    /// @param cancellation Cooperative stop signal checked during reference and candidate scans.
    /// @return No direct value; flow overrides, discovered functions, and analyzer progress are written to context.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;

private:
    /// Context whose append-only reference prefix has already been checked for jump relations.
    const AnalysisContext* indexed_reference_context_{};
    /// Reference prefix represented by the jump-only callback filter; later appends are checked incrementally.
    std::size_t indexed_reference_count_{};
};
} // namespace recode::analyzer

namespace recode::analyzer {
namespace telemetry = recode::observability::telemetry;
namespace {

/// Indexes function body pages so jump ownership queries avoid full rebuilds after every body mutation.
/// Page buckets are a broad phase only; exact sorted body ranges preserve overlap and lowest-entry semantics.
class FunctionBodyOwnerIndex final {
private:
    /// Number of low address bits used to group exact ranges into 4 KiB lookup pages.
    static constexpr unsigned int body_page_shift = 12U;

    /// Maps one function body to sorted unique lookup pages.
    /// @param function Function whose current normalized ranges or legacy body bytes are indexed.
    /// @return Sorted unique page numbers touched by the body's exact byte set.
    /// @remarks A later query must check the function's exact ranges; page membership never proves ownership.
    [[nodiscard]] static std::vector<Address> body_pages(const Function& function) {
        std::vector<Address> pages;
        const auto append_range = [&pages](Address start, Address end) {
            Address page = start >> body_page_shift;
            const Address last_page = end >> body_page_shift;
            for (;;) {
                if (pages.empty() || pages.back() != page) {
                    pages.push_back(page);
                }
                if (page == last_page) {
                    break;
                }
                ++page;
            }
        };

        if (!function.body_ranges.empty()) {
            for (const auto& range : function.body_ranges) {
                append_range(range.start, range.end);
            }
        } else {
            // Preserve ownership lookup for legacy bodies that have exact bytes but no normalized ranges.
            std::optional<Address> previous_page;
            for (const Address address : function.body) {
                const Address page = address >> body_page_shift;
                if (!previous_page || *previous_page != page) {
                    pages.push_back(page);
                    previous_page = page;
                }
            }
        }
        return pages;
    }

    /// Checks one page-bucket candidate against the exact normalized function body.
    /// @param function Function candidate whose current ranges are tested.
    /// @param address Address whose owning function is requested.
    /// @return True only when the candidate's exact body contains the address.
    [[nodiscard]] static bool body_contains_address(const Function& function, Address address) {
        if (function.body_ranges.empty()) {
            return function.body.contains(address);
        }
        const auto after = std::upper_bound(
            function.body_ranges.begin(), function.body_ranges.end(), address,
            [](Address query, const AddressRange& range) { return query < range.start; });
        return after != function.body_ranges.begin() && std::prev(after)->contains(address);
    }

    /// Removes one owner from each previously indexed page and erases empty buckets.
    /// @param entry Stable function entry to remove from each bucket.
    /// @param pages Sorted unique pages previously associated with the entry.
    void remove_pages(Address entry, const std::vector<Address>& pages) {
        for (const Address page : pages) {
            const auto bucket = entries_by_page_.find(page);
            if (bucket == entries_by_page_.end()) {
                continue;
            }
            const auto owner = std::lower_bound(bucket->second.begin(), bucket->second.end(), entry);
            if (owner != bucket->second.end() && *owner == entry) {
                bucket->second.erase(owner);
            }
            if (bucket->second.empty()) {
                entries_by_page_.erase(bucket);
            }
        }
    }

    /// Inserts one owner into sorted page buckets while suppressing duplicate range pages.
    /// @param entry Stable function entry to add to each bucket.
    /// @param pages Sorted unique pages touched by the current body.
    void add_pages(Address entry, const std::vector<Address>& pages) {
        for (const Address page : pages) {
            auto& owners = entries_by_page_[page];
            const auto owner = std::lower_bound(owners.begin(), owners.end(), entry);
            if (owner == owners.end() || *owner != entry) {
                owners.insert(owner, entry);
            }
        }
    }

    /// Builds the initial page buckets from the ordered function map.
    /// @param context Analysis state whose current function bodies seed this invocation-local index.
    /// @return No direct value; owners are appended in ascending entry order for deterministic queries.
    void rebuild(const AnalysisContext& context) {
        entries_by_page_.clear();
        pages_by_entry_.clear();
        for (const auto& [entry, function] : context.functions()) {
            auto pages = body_pages(function);
            for (const Address page : pages) {
                // Context functions are entry-sorted, so initial page vectors are already in query order.
                entries_by_page_[page].push_back(entry);
            }
            if (!pages.empty()) {
                pages_by_entry_.emplace(entry, std::move(pages));
            }
        }
    }

    /// Maps pages to entry-sorted candidates; hash lookup is safe because only one exact page is queried at a time.
    std::unordered_map<Address, std::vector<Address>> entries_by_page_;
    /// Remembers each indexed function's old pages so body changes can be replaced incrementally.
    std::unordered_map<Address, std::vector<Address>> pages_by_entry_;

public:
    /// Builds the initial page snapshot from current function bodies.
    /// @param context Analysis state whose function bodies populate this owner index.
    explicit FunctionBodyOwnerIndex(const AnalysisContext& context) {
        rebuild(context);
    }

    /// Replaces one function's indexed pages immediately after a body mutation.
    /// @param context Current analysis state used to read the changed function's complete range set.
    /// @param entry Function entry whose body was created, removed, or rebuilt.
    /// @return No direct value; ownership queries immediately observe this function's current body ranges.
    void refresh_function(const AnalysisContext& context, Address entry) {
        const auto* function = context.function_at(entry);
        const std::vector<Address> next_pages = function == nullptr ? std::vector<Address>{} : body_pages(*function);
        const auto previous = pages_by_entry_.find(entry);
        if (function != nullptr && previous != pages_by_entry_.end() && previous->second == next_pages) {
            // Attribute-only changes and range edits within one page need no index mutation; exact queries read live ranges.
            return;
        }
        if (previous != pages_by_entry_.end()) {
            remove_pages(entry, previous->second);
            pages_by_entry_.erase(previous);
        }
        if (function != nullptr && !next_pages.empty()) {
            add_pages(entry, next_pages);
            pages_by_entry_.emplace(entry, next_pages);
        }
    }

    /// Finds the lowest-entry function containing an address through one coarse page bucket.
    /// @param context Current function map used to resolve entry addresses stored in this page index.
    /// @param address Address whose current containing function is requested.
    /// @return The current owning function or null when no indexed body range contains the address.
    [[nodiscard]] const Function* find(const AnalysisContext& context, Address address) const {
        const auto bucket = entries_by_page_.find(address >> body_page_shift);
        if (bucket == entries_by_page_.end()) {
            return nullptr;
        }
        for (const Address entry : bucket->second) {
            const auto* function = context.function_at(entry);
            if (function != nullptr && body_contains_address(*function, address)) {
                return function;
            }
        }
        return nullptr;
    }
};

/// Keeps the shared-return body index synchronized with every context body mutation during one analyzer invocation.
/// The observer is restored before its index reference goes out of scope, including when analysis unwinds on failure.
class FunctionBodyObserverScope final {
private:
    /// Context whose temporary body-mutation callback is installed for this scope.
    AnalysisContext& context_;
    /// Callback that was active before this analyzer temporarily subscribed.
    FunctionBodyMutationObserver previous_observer_;

public:
    /// Installs an index refresh callback for the lifetime of this scope.
    /// @param context Mutable analysis context that emits function body mutations.
    /// @param index Body-owner index kept current while shared-return rules mutate functions.
    FunctionBodyObserverScope(AnalysisContext& context, FunctionBodyOwnerIndex& index)
        : context_(context),
          previous_observer_(context.exchange_function_body_observer(
              [&index](const AnalysisContext& observed_context, Address entry) {
                  index.refresh_function(observed_context, entry);
              })) {}

    /// Restores the prior observer before the referenced index is destroyed.
    ~FunctionBodyObserverScope() {
        static_cast<void>(context_.exchange_function_body_observer(std::move(previous_observer_)));
    }
};

/// Reports whether a reference is one of the jump categories considered by Ghidra.
/// @param kind Reference category to classify.
/// @return True only for direct unconditional or conditional jump references.
[[nodiscard]] bool is_jump_reference(ReferenceKind kind) {
    return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump;
}

/// Reports whether a relation participates in instruction control flow.
/// @param kind Reference category to classify.
/// @return True for fallthrough, direct/computed jump, and direct/computed call relations.
[[nodiscard]] bool is_flow_reference(ReferenceKind kind) {
    switch (kind) {
        case ReferenceKind::fallthrough:
        case ReferenceKind::conditional_jump:
        case ReferenceKind::unconditional_jump:
        case ReferenceKind::conditional_call:
        case ReferenceKind::unconditional_call:
        case ReferenceKind::computed_jump:
        case ReferenceKind::computed_call:
            return true;
        case ReferenceKind::data:
        case ReferenceKind::scalar:
        case ReferenceKind::stack:
        case ReferenceKind::external:
            return false;
    }
    return false;
}

/// Returns the sole flow reference emitted by one instruction using its bounded outgoing-reference index.
/// @param context Analysis state whose reference vector owns the indexed outgoing relations.
/// @param instruction Instruction record whose reference indices identify outgoing relations without a global scan.
/// @return The sole control-flow relation, or null if zero or multiple flow relations leave the instruction.
[[nodiscard]] const Reference* single_flow_reference(const AnalysisContext& context,
                                                     const InstructionRecord& instruction) {
    const Reference* result = nullptr;
    for (const std::size_t reference_index : instruction.reference_indices) {
        if (reference_index >= context.references().size()) {
            continue;
        }
        const auto& reference = context.references()[reference_index];
        if (!is_flow_reference(reference.kind)) {
            continue;
        }
        if (result != nullptr) {
            return nullptr;
        }
        result = &reference;
    }
    return result;
}

/// Mirrors Ghidra's guard against inventing a function where ordinary fallthrough can still reach the address.
/// @param context Analysis state supplying the target instruction and address-ordered predecessor instructions.
/// @param target Candidate entry whose incoming fallthrough and terminal status are checked.
/// @return True when the target is undecoded, terminal, or directly reachable by a predecessor's fallthrough.
[[nodiscard]] bool could_have_fallthrough_to(const AnalysisContext& context, Address target) {
    const auto next_or_after = context.instructions().lower_bound(target);
    if (next_or_after == context.instructions().end() || next_or_after->first != target ||
        next_or_after->second.instruction.flow.terminal) {
        // An undecoded or terminal candidate has no ordinary predecessor fall-through to exclude.
        return true;
    }
    if (next_or_after == context.instructions().begin()) {
        return false;
    }
    const auto predecessor = std::prev(next_or_after);
    const Address length = predecessor->second.instruction.length;
    if (length == 0U || predecessor->first > std::numeric_limits<Address>::max() - length) {
        return false;
    }
    return predecessor->first + length == target && predecessor->second.instruction.flow.has_fallthrough;
}

/// Records why a potential contiguous jump was excluded before expensive candidate-body discovery.
struct ContiguousTargetFilterCounts final {
    /// Sources owned by a single-range function are outside Ghidra's contiguous jump scan set.
    std::size_t source_inside_contiguous_function{};
    /// Sources with multiple control-flow relations cannot provide one unambiguous destination.
    std::size_t source_has_multiple_flows{};
    /// Unconditional destinations also reached by a conditional flow are excluded by the Java default.
    std::size_t target_has_conditional_incoming{};
    /// Undecoded, terminal, or fallthrough-reachable destinations are not safe new function entries.
    std::size_t target_could_be_fallthrough{};
    /// Candidate destination checks that passed the source, target, and boundary filters.
    std::size_t accepted_candidates{};
};

/// Applies the SharedReturnAnalysisCmd destination-function guards to one jump.
/// @param context Analysis state whose instruction and function data are inspected or mutated.
/// @param jump Candidate jump relation copied before mutations so the reference vector may remain stable.
/// @param function_owners Current body-range index refreshed whenever a caller body changes.
/// @param pending_control_flow_rebuilds Output set collecting stable caller entries for the end-of-callback CFG flush.
/// @param cancellation Cooperative stop signal checked before applying flow changes.
/// @return No direct value; eligible flow relations are updated and callers needing a final CFG are recorded.
void process_jump_to_function(AnalysisContext& context, Reference& jump,
                              FunctionBodyOwnerIndex& function_owners,
                              std::unordered_set<Address>& pending_control_flow_rebuilds,
                              CancellationToken& cancellation) {
    if (cancellation.is_cancelled() ||
        (jump.kind == ReferenceKind::conditional_jump && !context.options().shared_return_allow_conditional_jumps)) {
        // SharedReturnAnalyzer's default option excludes conditional branches.
        return;
    }
    const auto instruction = context.instructions().find(jump.source);
    if (instruction == context.instructions().end()) {
        return;
    }
    if (context.function_at(jump.source) != nullptr) {
        // A jump at a function entry is a thunk candidate, not a shared return.
        return;
    }
    const auto containing = function_owners.find(context, jump.source);
    if (containing != nullptr && containing->entry == jump.target) {
        // Internal jumps to the top of the same function are not shared returns.
        return;
    }
    if (context.function_at(jump.target) == nullptr) {
        return;
    }
    if (const auto flow = single_flow_reference(context, instruction->second);
        flow == nullptr || flow->target != jump.target) {
        return;
    }
    if (instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::branch) {
        return;
    }
    if (context.set_flow_override(jump.source, FlowOverride::call_return, jump.target)) {
        const auto original_kind = jump.kind;
        // The local snapshot must follow the listing's kind change because the later contiguous pass consumes it.
        jump.kind = original_kind == ReferenceKind::conditional_jump ? ReferenceKind::conditional_call
                                                                     : ReferenceKind::unconditional_call;
        if (containing != nullptr) {
            if (original_kind == ReferenceKind::unconditional_jump) {
                // An unconditional jump already has no fall-through, and its destination is a different function
                // entry. CALL_RETURN changes the CFG edge kind but leaves the caller's exact body membership intact.
                // Rebuild once per owner after the batch; later jumps in this callback cannot observe an intermediate
                // CFG, and applying all overrides before rebuilding preserves the final graph while avoiding repeated
                // full block splitting for functions with several converted tail jumps.
                pending_control_flow_rebuilds.insert(containing->entry);
            } else {
                // An opted-in conditional jump gains call-return suppression that can remove fall-through bytes.
                // Preserve the full body walk for that configuration so the owner index observes the exact new body.
                static_cast<void>(context.rebuild_function_body(containing->entry));
            }
        }
    }
}

/// Returns neighboring function entries used by the contiguous-function heuristic.
/// @param context Analysis state whose ordered function map supplies predecessor and successor entries.
/// @param source Address compared against the current function entries.
/// @return Nearest function entry before the source and nearest entry after it, when present.
[[nodiscard]] std::pair<std::optional<Address>, std::optional<Address>>
neighboring_functions(const AnalysisContext& context, Address source) {
    const auto& functions = context.functions();
    auto after = functions.lower_bound(source);
    std::optional<Address> before;
    if (after != functions.begin()) {
        before = std::prev(after)->first;
    }
    if (after != functions.end() && after->first == source) {
        ++after;
    }
    return {before, after == functions.end() ? std::nullopt : std::optional<Address>{after->first}};
}

/// Creates functions for unconditional jumps that cross a known contiguous function boundary.
/// @param context Analysis state whose missing target functions and call-return flows may be updated.
/// @param function_owners Current body-range index used to identify the jump's owning function.
/// @param jump_references Snapshot containing only direct jump relations; unrelated references need no second scan.
/// @param pending_control_flow_rebuilds Output set collecting owners whose CFG can be rebuilt after the candidate batch.
/// @param cancellation Cooperative stop signal checked while indexing and processing candidate jumps.
/// @param reused_existing_targets Output count of candidates whose target was created by an earlier candidate.
/// @param filter_counts Output totals explaining why potential candidates were rejected before body discovery.
/// @return No direct value; conservative targets are created and analyzer progress is published through context.
void discover_contiguous_targets(AnalysisContext& context, FunctionBodyOwnerIndex& function_owners,
                                const std::vector<Reference>& jump_references,
                                std::unordered_set<Address>& pending_control_flow_rebuilds,
                                CancellationToken& cancellation, std::size_t& reused_existing_targets,
                                ContiguousTargetFilterCounts& filter_counts) {
    std::vector<Reference> candidates;
    std::unordered_set<Address> conditional_jump_targets;
    std::size_t reference_index{};
    for (const auto& reference : jump_references) {
        if ((reference_index % 65536U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = "indexing contiguous jump candidates and conditional targets",
                .completed = reference_index,
                .total = jump_references.size(),
                .references_examined = reference_index,
                .functions_examined = context.functions().size(),
            });
        }
        ++reference_index;
        if (cancellation.is_cancelled()) {
            return;
        }
        if (!context.options().shared_return_allow_conditional_jumps &&
            reference.kind == ReferenceKind::conditional_jump) {
            // Ghidra memoizes this destination decision; one compact set preserves it without a per-candidate search.
            conditional_jump_targets.insert(reference.target);
        }
        if (reference.kind == ReferenceKind::unconditional_jump && context.function_at(reference.target) == nullptr) {
            candidates.push_back(reference);
        }
    }
    std::size_t candidate_index{};
    for (auto& jump : candidates) {
        if ((candidate_index % 256U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = std::format("checking jump candidate 0x{:X} -> 0x{:X}", jump.source, jump.target),
                .completed = candidate_index,
                .total = candidates.size(),
                .references_examined = candidate_index,
                .functions_examined = context.functions().size(),
            });
        }
        ++candidate_index;
        if (cancellation.is_cancelled()) {
            return;
        }
        if (jump.source == jump.target || context.image().find_memory_region(jump.target) == std::nullopt) {
            continue;
        }
        const auto source_instruction = context.instructions().find(jump.source);
        if (source_instruction == context.instructions().end()) {
            continue;
        }
        const auto* sole_flow = single_flow_reference(context, source_instruction->second);
        if (sole_flow == nullptr || sole_flow->kind != ReferenceKind::unconditional_jump ||
            sole_flow->target != jump.target) {
            ++filter_counts.source_has_multiple_flows;
            continue;
        }
        const auto* source_owner = function_owners.find(context, jump.source);
        if (source_owner != nullptr && source_owner->body_ranges.size() <= 1U) {
            // Ghidra deletes contiguous function bodies from jumpScanSet; only gaps and multi-range bodies remain.
            ++filter_counts.source_inside_contiguous_function;
            continue;
        }
        if (conditional_jump_targets.contains(jump.target)) {
            ++filter_counts.target_has_conditional_incoming;
            continue;
        }
        if (could_have_fallthrough_to(context, jump.target)) {
            ++filter_counts.target_could_be_fallthrough;
            continue;
        }
        const auto [before, after] = neighboring_functions(context, jump.source);
        const bool crosses_forward = after && jump.target >= *after;
        const bool crosses_backward = before && jump.target < *before;
        if (!crosses_forward && !crosses_backward) {
            continue;
        }
        ++filter_counts.accepted_candidates;
        if (context.function_at(jump.target) == nullptr) {
            // Carry the candidate ordinal into any long nested flow walk so a live checkpoint identifies both the
            // address being expanded and its position in this very large contiguous-function pass.
            static_cast<void>(context.create_function(jump.target, {}, {}, candidate_index, candidates.size()));
        } else {
            // Earlier candidates may already have claimed this destination; reusing it avoids rediscovering its full
            // flow body and still lets this source receive its own CALL_RETURN override.
            ++reused_existing_targets;
        }
        if (context.function_at(jump.target) != nullptr) {
            // Function creation and overlap carving publish body events that update the index incrementally.
            process_jump_to_function(context, jump, function_owners, pending_control_flow_rebuilds, cancellation);
        }
    }
    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Shared Return Calls",
        .phase = std::format("contiguous scan complete: accepted {}, skipped in-function {}, multi-flow {}, "
                             "conditional-target {}, possible-fallthrough {}",
                             filter_counts.accepted_candidates, filter_counts.source_inside_contiguous_function,
                             filter_counts.source_has_multiple_flows, filter_counts.target_has_conditional_incoming,
                             filter_counts.target_could_be_fallthrough),
        .completed = candidate_index,
        .total = candidates.size(),
        .references_examined = reference_index,
        .functions_examined = context.functions().size(),
    });
}

} // namespace

/// Returns the Shared Return Calls priority and its code/function event contract.
AnalyzerDescriptor SharedReturnCallsAnalyzer::descriptor() const {
    return {"Shared Return Calls",
            398,
            {EventKind::memory_added, EventKind::code_added, EventKind::reference_added, EventKind::function_added},
            {}};
}

/// Finds jump references to functions and applies the CALL_RETURN flow override.
/// @param context Analysis state whose instructions, references, and function bodies are inspected or updated.
/// @param events Newly delivered events; accumulated state is scanned because candidate jumps cross event batches.
/// @param cancellation Cooperative stop signal checked during every large scan and jump-processing batch.
/// @return No direct value; flow overrides, discovered functions, and progress snapshots are written through context.
void SharedReturnCallsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                        CancellationToken& cancellation) {
    // Ported from Ghidra:
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnJumpAnalyzer.java
    // Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java
    // Relevant methods: added(), processFunctionJumpReferences(), getJumpRefsToFunction(),
    // getSingleFlowReferenceFrom(), and the contiguous-function scan.
    telemetry::Span span{"analyzer.shared_return_calls", telemetry::current_operation_id(),
                         telemetry::SpanKind::internal, "analyzer"};
    span.attribute("recode.analyzer.enabled", context.options().shared_return_calls);
    span.attribute("recode.analyzer.assume_contiguous_functions_only",
                   context.options().shared_return_assume_contiguous_functions_only);
    span.attribute("recode.analyzer.allow_conditional_jumps",
                   context.options().shared_return_allow_conditional_jumps);
    span.attribute("recode.analyzer.reference_count", static_cast<std::int64_t>(context.references().size()));
    span.attribute("recode.analyzer.function_count", static_cast<std::int64_t>(context.functions().size()));
    const auto count_call_return_overrides = [&] {
        return static_cast<std::size_t>(std::count_if(context.references().begin(), context.references().end(),
                                                     [](const Reference& reference) {
                                                         return reference.flow_override == FlowOverride::call_return;
                                                     }));
    };
    const auto overrides_before = count_call_return_overrides();
    const auto functions_before = context.functions().size();
    std::size_t jumps_inspected{};
    std::size_t direct_jumps{};
    std::size_t conditional_jumps{};
    std::size_t computed_jumps{};
    std::size_t contiguous_passes{};
    std::size_t reused_existing_targets{};
    ContiguousTargetFilterCounts contiguous_filter_counts;
    bool cancelled = false;
    if (!context.options().shared_return_calls) {
        span.result("disabled");
        return;
    }
    const std::size_t reference_count_at_start = context.references().size();
    if (indexed_reference_context_ != &context || indexed_reference_count_ > reference_count_at_start) {
        // Reference positions belong to one append-only context; rebinding also handles a reused analyzer safely.
        indexed_reference_context_ = &context;
        indexed_reference_count_ = 0U;
    }
    const bool only_added_reference_events =
        !events.empty() && std::ranges::all_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::reference_added && !event.removed;
        });
    if (only_added_reference_events) {
        bool added_jump_reference = false;
        for (std::size_t index = indexed_reference_count_; index < reference_count_at_start; ++index) {
            if (is_jump_reference(context.references()[index].kind)) {
                added_jump_reference = true;
                break;
            }
        }
        if (!added_jump_reference) {
            // Operand/data references do not change jump ownership or Shared Return's candidate set.
            indexed_reference_count_ = reference_count_at_start;
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = "skipped reference additions without jump relations",
                .completed = reference_count_at_start,
                .total = reference_count_at_start,
                .references_examined = reference_count_at_start,
                .functions_examined = context.functions().size(),
            });
            span.attribute("recode.analyzer.skipped_non_jump_reference_batch", true);
            span.result("non_jump_reference_batch");
            return;
        }
    }
    static_cast<void>(events);
    std::vector<Reference> jumps;
    std::size_t reference_index{};
    for (const auto& reference : context.references()) {
        if ((reference_index % 65536U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = "indexing jump references",
                .completed = reference_index,
                .total = context.references().size(),
                .references_examined = reference_index,
                .functions_examined = context.functions().size(),
            });
        }
        ++reference_index;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        if (is_jump_reference(reference.kind)) {
            jumps.push_back(reference);
            ++jumps_inspected;
            direct_jumps += reference.kind == ReferenceKind::unconditional_jump ? 1U : 0U;
            conditional_jumps += reference.kind == ReferenceKind::conditional_jump ? 1U : 0U;
            computed_jumps += reference.kind == ReferenceKind::computed_jump ? 1U : 0U;
        }
    }
    FunctionBodyOwnerIndex function_owners{context};
    FunctionBodyObserverScope function_body_observer{context, function_owners};
    std::unordered_set<Address> pending_control_flow_rebuilds;
    std::size_t jump_index{};
    for (auto& jump : jumps) {
        if ((jump_index % 4096U) == 0U) {
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = "processing jumps to known functions",
                .completed = jump_index,
                .total = jumps.size(),
                .references_examined = jump_index,
                .functions_examined = context.functions().size(),
            });
        }
        ++jump_index;
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        process_jump_to_function(context, jump, function_owners, pending_control_flow_rebuilds, cancellation);
    }
    // Conditional-jump body rebuilds can append relations during the preceding pass. Include those new jumps while
    // avoiding a second walk over every existing data/scalar/call relation.
    for (std::size_t index = reference_count_at_start; index < context.references().size(); ++index) {
        const auto& reference = context.references()[index];
        if (is_jump_reference(reference.kind)) {
            jumps.push_back(reference);
        }
    }
    // The Java default assumes contiguous functions, but still requires a known
    // function boundary before it creates a missing target. This pass mirrors that
    // conservative above/below-function scan without inventing targets in gaps.
    if (!cancelled && context.options().shared_return_assume_contiguous_functions_only) {
        contiguous_passes = 1U;
        discover_contiguous_targets(context, function_owners, jumps, pending_control_flow_rebuilds, cancellation,
                                    reused_existing_targets,
                                    contiguous_filter_counts);
        cancelled = cancellation.is_cancelled();
    }
    // CFG state is only consumed after this analyzer callback returns. Flushing even after cancellation keeps every
    // already-published flow override paired with a graph that reflects it.
    for (const Address entry : pending_control_flow_rebuilds) {
        static_cast<void>(context.rebuild_function_control_flow_graph_only(entry));
    }
    span.attribute("recode.analyzer.control_flow_rebuild_entries",
                   static_cast<std::int64_t>(pending_control_flow_rebuilds.size()));
    const auto overrides_after = count_call_return_overrides();
    const auto functions_after = context.functions().size();
    span.attribute("recode.analyzer.jump_references_inspected", static_cast<std::int64_t>(jumps_inspected));
    span.attribute("recode.analyzer.direct_jump_count", static_cast<std::int64_t>(direct_jumps));
    span.attribute("recode.analyzer.conditional_jump_count", static_cast<std::int64_t>(conditional_jumps));
    span.attribute("recode.analyzer.computed_jump_count", static_cast<std::int64_t>(computed_jumps));
    span.attribute("recode.analyzer.call_return_overrides_before", static_cast<std::int64_t>(overrides_before));
    span.attribute("recode.analyzer.call_return_overrides_after", static_cast<std::int64_t>(overrides_after));
    span.attribute("recode.analyzer.call_return_overrides_added",
                   static_cast<std::int64_t>(overrides_after) - static_cast<std::int64_t>(overrides_before));
    span.attribute("recode.analyzer.functions_before", static_cast<std::int64_t>(functions_before));
    span.attribute("recode.analyzer.functions_after", static_cast<std::int64_t>(functions_after));
    span.attribute("recode.analyzer.contiguous_discovery_passes", static_cast<std::int64_t>(contiguous_passes));
    span.attribute("recode.analyzer.contiguous_targets_reused",
                   static_cast<std::int64_t>(reused_existing_targets));
    span.attribute("recode.analyzer.contiguous_targets_accepted",
                   static_cast<std::int64_t>(contiguous_filter_counts.accepted_candidates));
    span.attribute("recode.analyzer.contiguous_targets_filtered_inside_functions",
                   static_cast<std::int64_t>(contiguous_filter_counts.source_inside_contiguous_function));
    span.attribute("recode.analyzer.contiguous_targets_filtered_multiple_flows",
                   static_cast<std::int64_t>(contiguous_filter_counts.source_has_multiple_flows));
    span.attribute("recode.analyzer.contiguous_targets_filtered_conditional_incoming",
                   static_cast<std::int64_t>(contiguous_filter_counts.target_has_conditional_incoming));
    span.attribute("recode.analyzer.contiguous_targets_filtered_fallthrough",
                   static_cast<std::int64_t>(contiguous_filter_counts.target_could_be_fallthrough));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : overrides_after != overrides_before || functions_after != functions_before
                             ? "shared_return_facts_added"
                             : "no_eligible_jumps";
    span.result(outcome);
    if (!cancelled) {
        // Keep callback filtering conservative: jumps appended during this callback remain visible to the next event.
        indexed_reference_count_ = reference_count_at_start;
    }
    telemetry::log(cancelled ? telemetry::Severity::warning
                             : overrides_after != overrides_before || functions_after != functions_before
                                   ? telemetry::Severity::info
                                   : telemetry::Severity::debug,
                   "analyzer", "Shared-return analysis completed",
                   std::array{telemetry::Field{"recode.analyzer.result", std::string{outcome}},
                              telemetry::Field{"recode.analyzer.jump_references_inspected",
                                               static_cast<std::int64_t>(jumps_inspected)},
                              telemetry::Field{"recode.analyzer.call_return_overrides_added",
                                               static_cast<std::int64_t>(overrides_after) -
                                                   static_cast<std::int64_t>(overrides_before)},
                              telemetry::Field{"recode.analyzer.functions_created",
                                               static_cast<std::int64_t>(functions_after) -
                                                   static_cast<std::int64_t>(functions_before)},
                              telemetry::Field{"recode.analyzer.contiguous_targets_reused",
                                               static_cast<std::int64_t>(reused_existing_targets)}});
}

} // namespace recode::analyzer
