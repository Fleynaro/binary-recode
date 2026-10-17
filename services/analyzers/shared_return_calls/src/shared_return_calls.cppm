// Module purpose: Detects jumps that should use call-return flow semantics and discovers only conservative
// contiguous-function targets. It excludes imported IAT slots from local jump targets. The analyzer consumes stable
// instruction/reference/function snapshots from AnalysisContext, applies flow overrides through that context, and
// reports bounded stage progress to the CLI.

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
    /// @param events Newly delivered code, function, or memory changes that define Ghidra's current analysis scope.
    /// @param cancellation Cooperative stop signal checked during reference and candidate scans.
    /// @return No direct value; flow overrides, discovered functions, and analyzer progress are written to context.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override;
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
    // RefType.isJump() includes COMPUTED_JUMP as well as direct conditional and unconditional references.
    return kind == ReferenceKind::unconditional_jump || kind == ReferenceKind::conditional_jump ||
           kind == ReferenceKind::computed_jump;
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

/// Matches SharedReturnAnalysisCmd.checkIfCouldHaveFallThruTo for a decoded target address.
/// @param context Analysis state supplying the target and address-ordered predecessor instructions.
/// @param target Candidate entry whose missing-instruction and predecessor-fallthrough cases are checked.
/// @return True when the target is undecoded, a Ghidra TERMINATOR (such as a return), or reached by an adjacent
/// instruction's fallthrough.
[[nodiscard]] bool could_have_fallthrough_to(const AnalysisContext& context, Address target) {
    const auto next_or_after = context.instructions().lower_bound(target);
    if (next_or_after == context.instructions().end() || next_or_after->first != target) {
        // Ghidra defers creation when no target instruction exists yet, since later analysis may add a fallthrough.
        return true;
    }
    if (next_or_after->second.instruction.flow.kind == sleigh_runtime::FlowKind::return_op) {
        // FlowInfo::terminal also marks unconditional JMPs because they stop sequential decoding; Ghidra's
        // RefType.TERMINATOR is narrower and does not include UNCONDITIONAL_JUMP, so only return flow matches it.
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

/// Inserts one inclusive interval into the sorted, disjoint scan set used by Ghidra's AddressSet algorithm.
/// @param ranges Mutable normalized intervals whose union represents the eligible jump-source addresses.
/// @param start Inclusive first address to add.
/// @param end Inclusive last address to add; callers must ensure start is not greater than end.
/// @return No direct value; overlapping or adjacent intervals are merged in place.
void add_scan_range(std::vector<AddressRange>& ranges, Address start, Address end) {
    if (start > end) {
        return;
    }
    auto first = std::lower_bound(ranges.begin(), ranges.end(), start, [](const AddressRange& range, Address address) {
        return range.end < address && range.end != std::numeric_limits<Address>::max() && range.end + 1U < address;
    });
    while (first != ranges.end() &&
           (first->start <= end || (end != std::numeric_limits<Address>::max() && first->start == end + 1U))) {
        start = std::min(start, first->start);
        end = std::max(end, first->end);
        first = ranges.erase(first);
    }
    ranges.insert(first, AddressRange{start, end});
}

/// Removes one inclusive interval from the normalized jump-source scan set.
/// @param ranges Mutable sorted intervals whose union represents eligible source addresses.
/// @param start Inclusive first address to remove.
/// @param end Inclusive last address to remove; callers must ensure start is not greater than end.
/// @return No direct value; overlapping intervals are deleted or split while preserving all remaining addresses.
void remove_scan_range(std::vector<AddressRange>& ranges, Address start, Address end) {
    if (start > end) {
        return;
    }
    std::vector<AddressRange> remaining;
    remaining.reserve(ranges.size() + 1U);
    for (const auto& range : ranges) {
        if (range.end < start || range.start > end) {
            remaining.push_back(range);
            continue;
        }
        if (range.start < start) {
            remaining.push_back(AddressRange{range.start, start - 1U});
        }
        if (range.end > end) {
            remaining.push_back(AddressRange{end + 1U, range.end});
        }
    }
    ranges = std::move(remaining);
}

/// Reports whether a source address belongs to the normalized Java-compatible scan set.
/// @param ranges Sorted disjoint scan intervals constructed from selected function symbols.
/// @param address Candidate instruction address whose scan eligibility is requested.
/// @return True when one interval contains the address; false when it falls into an excluded function body or gap.
[[nodiscard]] bool scan_range_contains(const std::vector<AddressRange>& ranges, Address address) {
    const auto after = std::upper_bound(ranges.begin(), ranges.end(), address,
                                        [](Address value, const AddressRange& range) {
                                            return value < range.start;
                                        });
    return after != ranges.begin() && std::prev(after)->contains(address);
}

/// Builds the address set assembled by SharedReturnAnalysisCmd.checkAboveFunction/checkBelowFunction.
/// @param context Analysis state whose ordered functions and exact bodies define the Java scan boundaries.
/// @param selected_entries Function entries represented by the current analyzer address set, in any input order.
/// @return Sorted disjoint source intervals with Java's direction-specific single-range body deletions applied.
[[nodiscard]] std::vector<AddressRange> build_java_jump_scan_set(const AnalysisContext& context,
                                                                 std::vector<Address> selected_entries) {
    std::ranges::sort(selected_entries);
    selected_entries.erase(std::unique(selected_entries.begin(), selected_entries.end()), selected_entries.end());
    std::vector<AddressRange> ranges;
    for (const Address entry : selected_entries) {
        const auto function = context.functions().find(entry);
        if (function == context.functions().end()) {
            continue;
        }
        const auto current = function;
        const auto previous = current == context.functions().begin() ? context.functions().end()
                                                                      : std::prev(current);
        // checkAboveFunction intentionally keeps the preceding function body in this interval. A later selected
        // function can therefore reintroduce a single-range body that an earlier checkBelowFunction removed.
        add_scan_range(ranges, previous == context.functions().end() ? Address{0U} : previous->first, entry);
        if (function->second.body_ranges.size() > 1U) {
            for (const auto& body_range : function->second.body_ranges) {
                add_scan_range(ranges, body_range.start, body_range.end);
            }
        }
        const auto next = std::next(current);
        const Address below_end = next == context.functions().end()
                                      ? std::numeric_limits<Address>::max()
                                      : next->first - 1U;
        add_scan_range(ranges, entry, below_end);
        if (function->second.body_ranges.size() <= 1U) {
            // Only checkBelowFunction deletes this selected body's ranges; checkAbove for its successor may add them
            // back, which is why a blanket source-owner exclusion does not match the original AddressSet contract.
            for (const auto& body_range : function->second.body_ranges) {
                remove_scan_range(ranges, body_range.start, body_range.end);
            }
        }
    }
    return ranges;
}

/// Records why a potential contiguous jump was excluded before expensive candidate-body discovery.
struct ContiguousTargetFilterCounts final {
    /// Decoded instruction starts visited inside selected Java scan intervals.
    std::size_t source_instructions_scanned{};
    /// Sources with multiple control-flow relations cannot provide one unambiguous destination.
    std::size_t source_has_multiple_flows{};
    /// Import-address-table slots are external symbols, even when the PE marks their containing section executable.
    std::size_t target_is_external_import{};

    /// Targets rejected because an instruction may fall through into them or has terminal flow.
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
/// @param computed_jump_overrides_added Output count of computed jump relations converted to call relations.
/// @param caller_cfg_rebuilds_skipped Output count of overrides whose target lies outside the unchanged caller body.
/// @return No direct value; eligible flow relations are updated and callers needing a final CFG are recorded.
void process_jump_to_function(AnalysisContext& context, Reference& jump,
                              FunctionBodyOwnerIndex& function_owners,
                              std::unordered_set<Address>& pending_control_flow_rebuilds,
                              CancellationToken& cancellation, std::size_t& computed_jump_overrides_added,
                              std::size_t& caller_cfg_rebuilds_skipped) {
    if (cancellation.is_cancelled()) {
        return;
    }
    if (context.is_external_iat_address(jump.target)) {
        // The analyzer only creates local functions; external IAT slots are not local jump destinations.
        return;
    }
    if (jump.kind == ReferenceKind::conditional_jump && !context.options().shared_return_allow_conditional_jumps) {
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
    if (instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::branch &&
        instruction->second.instruction.flow.kind != sleigh_runtime::FlowKind::indirect_branch) {
        // Ghidra's RefType.isJump() includes COMPUTED_JUMP; retain the direct-reference target when one is known.
        return;
    }
    if (context.set_flow_override(jump.source, FlowOverride::call_return, jump.target)) {
        const auto original_kind = jump.kind;
        // The local snapshot must follow the listing's kind change because the later contiguous pass consumes it.
        jump.kind = original_kind == ReferenceKind::conditional_jump
                        ? ReferenceKind::conditional_call
                    : original_kind == ReferenceKind::computed_jump ? ReferenceKind::computed_call
                                                                    : ReferenceKind::unconditional_call;
        computed_jump_overrides_added += original_kind == ReferenceKind::computed_jump ? 1U : 0U;
        if (containing != nullptr) {
            if (original_kind == ReferenceKind::unconditional_jump || original_kind == ReferenceKind::computed_jump) {
                // The CFG stores only in-body jump successors. A call-return override to another function cannot
                // change this caller's graph unless the target instruction is also retained in its shared body.
                if (containing->instruction_starts.contains(jump.target)) {
                    // Rebuild once per owner after the batch; multiple overrides then share the final graph update.
                    pending_control_flow_rebuilds.insert(containing->entry);
                } else {
                    ++caller_cfg_rebuilds_skipped;
                }
            } else {
                // An opted-in conditional jump gains call-return suppression that can remove fall-through bytes.
                // Preserve the full body walk for that configuration so the owner index observes the exact new body.
                static_cast<void>(context.rebuild_function_body(containing->entry));
            }
        }
    }
}

/// Retains the neighboring entries cached by SharedReturnAnalysisCmd while its sorted reference scan advances.
/// @remarks Ghidra intentionally lets a forward jump advance only the cached next entry. A later backward jump can
/// therefore keep an earlier previous entry until the scan passes that cached next entry; this observable behavior
/// prevents some interior backward jumps from creating functions.
struct JavaFunctionBoundaryCache final {
    /// Most recently resolved function entry before the previous backward-jump source, when present.
    std::optional<Address> function_before;
    /// Most recently resolved function entry after a source, when present.
    std::optional<Address> function_after;
    /// True when Ghidra's `Address.NO_ADDRESS` sentinel records that no previous entry was found.
    bool function_before_missing{};
    /// True when Ghidra's `Address.NO_ADDRESS` sentinel records that no next entry was found.
    bool function_after_missing{};
    /// Source address that most recently refreshed the previous-entry cache, including a missing result.
    std::optional<Address> function_before_updated_by_source;
    /// Source address that most recently refreshed the next-entry cache, including a missing result.
    std::optional<Address> function_after_updated_by_source;
};

/// Preserves the boundary decision context until the accepted jump target is materialized.
/// @remarks The CLI stores the current progress phase beside oracle errors, making the cache witness available for
/// address-level parity diagnosis without retaining full analysis results.
struct DeferredFunctionTarget final {
    /// Address whose decoded instruction should become a function entry after the scan snapshot finishes.
    Address target;
    /// Jump instruction that first proposed this target in the sorted source scan.
    Address source;
    /// Whether the source jump points forward in the flat PE address space.
    bool forward_jump;
    /// Whether the candidate came from Ghidra's instruction-analyzer scan scope instead of its function-analyzer scope.
    bool instruction_scope;
    /// Stateful Java-compatible function boundaries observed when this source passed the candidate filters.
    JavaFunctionBoundaryCache boundary_cache;
};

/// Formats one optional function boundary for the live CLI progress history.
/// @param address Function entry or update-source address that may be absent when the Java cache is unset.
/// @return Uppercase hexadecimal address prefixed with `0x`, or `none` for an empty optional.
[[nodiscard]] std::string format_optional_boundary_address(std::optional<Address> address) {
    return address ? std::format("0x{:X}", *address) : "none";
}

/// Finds the nearest function entry strictly before one jump source.
/// @param context Analysis state whose ordered function map supplies the previous entry.
/// @param source Address excluded from the query, matching SharedReturnAnalysisCmd.getFunctionBefore().
/// @return Nearest lower function entry, or no value when no function precedes the source.
[[nodiscard]] std::optional<Address> function_entry_before(const AnalysisContext& context, Address source) {
    const auto before = context.functions().lower_bound(source);
    return before == context.functions().begin() ? std::nullopt : std::optional<Address>{std::prev(before)->first};
}

/// Finds the nearest function entry strictly after one jump source.
/// @param context Analysis state whose ordered function map supplies the next entry.
/// @param source Address excluded from the query, matching SharedReturnAnalysisCmd.getFunctionAfter().
/// @return Nearest higher function entry, or no value when no function follows the source.
[[nodiscard]] std::optional<Address> function_entry_after(const AnalysisContext& context, Address source) {
    const auto after = context.functions().upper_bound(source);
    return after == context.functions().end() ? std::nullopt : std::optional<Address>{after->first};
}

/// Creates functions for unconditional jumps in Ghidra's event-scoped contiguous jump scan set.
/// @param context Analysis state whose missing target functions and call-return flows may be updated.
/// @param function_owners Current body-range index used to identify the jump's owning function.
/// @param scan_ranges Sorted source intervals constructed from the functions in the current event scope.
/// @param instruction_scope True when this is the code-added target set handled by SharedReturnJumpAnalyzer.
/// @param pending_control_flow_rebuilds Output set collecting owners whose CFG can be rebuilt after the candidate batch.
/// @param cancellation Cooperative stop signal checked while indexing and processing candidate jumps.
/// @param deferred_function_targets Accepted targets paired with their source and Java boundary-cache witness.
/// @param deferred_target_set Shared deduplication set preventing duplicate queued creations across analyzer scopes.
/// @param reused_existing_targets Output count of candidates whose target was created by an earlier candidate.
/// @param computed_jump_overrides_added Output count of computed jump relations converted to call relations.
/// @param caller_cfg_rebuilds_skipped Output count of external call-return overrides that cannot change caller CFGs.
/// @param filter_counts Output totals explaining why potential candidates were rejected before body discovery.
/// @param jump_references_examined Output aggregate count of eligible flow references examined in this pass.
/// @return No direct value; conservative targets are created and analyzer progress is published through context.
void discover_contiguous_targets(AnalysisContext& context, FunctionBodyOwnerIndex& function_owners,
                                const std::vector<AddressRange>& scan_ranges,
                                bool instruction_scope,
                                std::unordered_set<Address>& pending_control_flow_rebuilds,
                                std::vector<DeferredFunctionTarget>& deferred_function_targets,
                                std::unordered_set<Address>& deferred_target_set,
                                CancellationToken& cancellation, std::size_t& reused_existing_targets,
                                std::size_t& computed_jump_overrides_added,
                                std::size_t& caller_cfg_rebuilds_skipped,
                                ContiguousTargetFilterCounts& filter_counts,
                                std::size_t& jump_references_examined) {
    std::vector<Reference> candidates;
    std::size_t instruction_index{};
    for (const auto& range : scan_ranges) {
        for (auto instruction = context.instructions().lower_bound(range.start);
             instruction != context.instructions().end() && instruction->first <= range.end; ++instruction) {
            if ((instruction_index % 65536U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Shared Return Calls",
                    .phase = "scanning selected function boundary intervals",
                    .completed = instruction_index,
                    .total = 0U,
                    .instructions_examined = instruction_index,
                    .functions_examined = context.functions().size(),
                });
            }
            ++instruction_index;
            if (cancellation.is_cancelled()) {
                return;
            }
            const auto* flow = single_flow_reference(context, instruction->second);
            if (flow == nullptr ||
                (flow->kind != ReferenceKind::unconditional_jump && flow->kind != ReferenceKind::computed_jump)) {
                continue;
            }
            candidates.push_back(*flow);
        }
    }
    filter_counts.source_instructions_scanned += instruction_index;
    std::size_t candidate_index{};

    JavaFunctionBoundaryCache boundary_cache;
    deferred_target_set.reserve(deferred_target_set.size() + candidates.size());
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
        ++jump_references_examined;
        if (cancellation.is_cancelled()) {
            return;
        }
        if (context.is_external_iat_address(jump.target)) {
            ++filter_counts.target_is_external_import;
            continue;
        }
        const auto source_instruction = context.instructions().find(jump.source);
        if (source_instruction == context.instructions().end()) {
            continue;
        }
        const auto* sole_flow = single_flow_reference(context, source_instruction->second);
        if (sole_flow == nullptr ||
            (sole_flow->kind != ReferenceKind::unconditional_jump && sole_flow->kind != ReferenceKind::computed_jump) ||
            sole_flow->target != jump.target) {
            ++filter_counts.source_has_multiple_flows;
            continue;
        }
        // Java filters the candidate's own conditional flow; a separate conditional incoming edge does not skip this
        // unconditional source or prevent it from seeding the invocation-local boundary cache.
        bool crosses_function_boundary{};
        if (jump.source < jump.target) {
            // Preserve SharedReturnAnalysisCmd's next-entry cache. Its NO_ADDRESS sentinel skips the remaining
            // forward candidates once the sorted scan has passed the final function entry.
            if (boundary_cache.function_after_missing) {
                continue;
            }
            if (!boundary_cache.function_after || *boundary_cache.function_after <= jump.source) {
                boundary_cache.function_after = function_entry_after(context, jump.source);
                boundary_cache.function_after_missing = !boundary_cache.function_after.has_value();
                boundary_cache.function_after_updated_by_source = jump.source;
                if (boundary_cache.function_after_missing) {
                    continue;
                }
            }
            crosses_function_boundary = jump.target >= *boundary_cache.function_after;
        } else {
            // The Java command primes the next-entry cache for backward jumps and refreshes it only after the source
            // passes that entry. This deliberately preserves its previous-entry cache across forward jumps.
            if (!boundary_cache.function_after && !boundary_cache.function_after_missing) {
                boundary_cache.function_after = function_entry_after(context, jump.source);
                boundary_cache.function_after_missing = !boundary_cache.function_after.has_value();
                boundary_cache.function_after_updated_by_source = jump.source;
            }
            if (boundary_cache.function_before_missing) {
                if (boundary_cache.function_after_missing) {
                    continue;
                }
                if (boundary_cache.function_after && jump.source < *boundary_cache.function_after) {
                    continue;
                }
                boundary_cache.function_before.reset();
                boundary_cache.function_before_missing = false;
                boundary_cache.function_before_updated_by_source.reset();
                boundary_cache.function_after = function_entry_after(context, jump.source);
                boundary_cache.function_after_missing = !boundary_cache.function_after.has_value();
                boundary_cache.function_after_updated_by_source = jump.source;
            }
            if (!(boundary_cache.function_before &&
                  (boundary_cache.function_after_missing ||
                   (boundary_cache.function_after && jump.source < *boundary_cache.function_after)))) {
                boundary_cache.function_before = function_entry_before(context, jump.source);
                boundary_cache.function_before_missing = !boundary_cache.function_before.has_value();
                boundary_cache.function_before_updated_by_source = jump.source;
                if (boundary_cache.function_before_missing) {
                    continue;
                }
            }
            crosses_function_boundary = boundary_cache.function_before &&
                                        jump.target < *boundary_cache.function_before;
        }
        if (!crosses_function_boundary) {
            continue;
        }
        if (context.function_at(jump.target) == nullptr) {
            // Java updates its boundary cache before createFunction() rejects a fallthrough, undecoded, or unmapped
            // target. Keeping this guard after the boundary decision preserves the next/previous cache state.
            if (jump.source == jump.target || context.image().find_memory_region(jump.target) == std::nullopt ||
                could_have_fallthrough_to(context, jump.target)) {
                ++filter_counts.target_could_be_fallthrough;
                continue;
            }
            ++filter_counts.accepted_candidates;
            // Ghidra queues CreateFunctionCmd through AutoAnalysisManager, so accepted targets must not alter
            // neighbor lookups while this candidate snapshot is still being evaluated. Materialize each target once
            // after the scan; the resulting function-added event revisits incoming jumps in a later pass.
            if (deferred_target_set.insert(jump.target).second) {
                deferred_function_targets.push_back(DeferredFunctionTarget{
                    .target = jump.target,
                    .source = jump.source,
                    .forward_jump = jump.source < jump.target,
                    .instruction_scope = instruction_scope,
                    .boundary_cache = boundary_cache,
                });
            }
        } else {
            ++filter_counts.accepted_candidates;
            // Java calls processFunctionJumpReferences when a contiguous target already exists, so revisit every
            // incoming jump instead of converting only the source that happened to encounter the target.
            ++reused_existing_targets;
            const auto* incoming = context.reference_indices_to(jump.target);
            if (incoming != nullptr) {
                const std::vector<std::size_t> incoming_snapshot = *incoming;
                for (const std::size_t index : incoming_snapshot) {
                    if (index >= context.references().size()) {
                        continue;
                    }
                    Reference reference = context.references()[index];
                    if (is_jump_reference(reference.kind)) {
                        process_jump_to_function(context, reference, function_owners, pending_control_flow_rebuilds,
                                                 cancellation, computed_jump_overrides_added,
                                                 caller_cfg_rebuilds_skipped);
                    }
                }
            }
        }
    }
    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Shared Return Calls",
        .phase = std::format("contiguous scan complete: scanned {}, accepted {}, deferred {}, multi-flow {}, "
                             "external-import {}, possible-fallthrough {}",
                             filter_counts.source_instructions_scanned, filter_counts.accepted_candidates,
                             deferred_function_targets.size(),
                             filter_counts.source_has_multiple_flows, filter_counts.target_is_external_import,
                             filter_counts.target_could_be_fallthrough),
        .completed = candidate_index,
        .total = candidates.size(),
        .instructions_examined = filter_counts.source_instructions_scanned,
        .functions_examined = context.functions().size(),
    });
}

} // namespace

/// Returns the Shared Return Calls priority and its code/function-body event contract.
AnalyzerDescriptor SharedReturnCallsAnalyzer::descriptor() const {
    return {"Shared Return Calls",
            398,
            {EventKind::code_added, EventKind::function_added, EventKind::function_body_changed},
            {}};
}

/// Finds jump references to functions and applies the CALL_RETURN flow override.
/// @param context Analysis state whose instructions, references, and function bodies are inspected or updated.
/// @param events Newly delivered code, function, or function-body changes that define Ghidra's current analysis scope.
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
    std::size_t computed_jump_overrides_added{};
    std::size_t caller_cfg_rebuilds_skipped{};
    ContiguousTargetFilterCounts contiguous_filter_counts;
    bool cancelled = false;
    if (!context.options().shared_return_calls) {
        span.result("disabled");
        return;
    }
    std::set<Address> selected_target_functions;
    std::set<Address> function_scan_entries;
    std::set<Address> instruction_scan_entries;
    std::size_t changed_code_addresses{};
    std::size_t changed_code_jump_references{};
    std::size_t function_scope_event_addresses{};
    for (const auto& event : events) {
        if (event.removed || event.kind == EventKind::reference_added) {
            continue;
        }
        if (event.kind == EventKind::function_added || event.kind == EventKind::function_body_changed) {
            function_scope_event_addresses += event.addresses.size();
            for (const Address address : event.addresses) {
                const auto* function = context.function_at(address);
                if (function != nullptr && function->entry == address) {
                    selected_target_functions.insert(address);
                    function_scan_entries.insert(address);
                }
            }
        }
        if (event.kind != EventKind::code_added) {
            continue;
        }
        for (const Address address : event.addresses) {
            if ((changed_code_addresses % 65536U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Shared Return Calls",
                    .phase = "mapping new code to existing jump destinations",
                    .completed = changed_code_addresses,
                    .references_examined = changed_code_jump_references,
                    .functions_examined = context.functions().size(),
                });
            }
            ++changed_code_addresses;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const auto instruction = context.instructions().find(address);
            if (instruction == context.instructions().end()) {
                continue;
            }
            // Java's instruction analyzer queries references only for sources in its code-change set. A jump to an
            // existing function then becomes the smaller address set passed to SharedReturnAnalysisCmd.
            for (const std::size_t reference_index : instruction->second.reference_indices) {
                if (reference_index >= context.references().size()) {
                    continue;
                }
                const auto& reference = context.references()[reference_index];
                if (!is_jump_reference(reference.kind)) {
                    continue;
                }
                ++changed_code_jump_references;
                const auto* target = context.function_at(reference.target);
                if (target != nullptr && target->entry == reference.target) {
                    selected_target_functions.insert(reference.target);
                    instruction_scan_entries.insert(reference.target);
                }
            }
        }
    }
    // Ghidra uses a function analyzer for additions/body changes and an instruction analyzer for new code. It does
    // not start this work from mapped-memory events, so keep each event family inside its own changed address set.
    span.attribute("recode.analyzer.function_scope_event_address_count",
                   static_cast<std::int64_t>(function_scope_event_addresses));
    const bool reference_only_events =
        !events.empty() && std::ranges::all_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::reference_added;
        });
    if (reference_only_events) {
        // Ghidra schedules this instruction analyzer for code changes, not for reference-only mutations.
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "Shared Return Calls",
            .phase = "ignored reference-only changes outside the code-change scope",
            .completed = changed_code_addresses,
            .total = changed_code_addresses,
            .references_examined = changed_code_jump_references,
            .functions_examined = context.functions().size(),
        });
        span.attribute("recode.analyzer.ignored_reference_only_event", true);
        span.result("reference_only_event");
        return;
    }
    if (cancelled) {
        span.result("cancelled");
        return;
    }
    if (events.empty()) {
        // Direct analyzer calls without a scheduler batch model Ghidra's explicit one-time full-context action.
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(function);
            selected_target_functions.insert(entry);
            function_scan_entries.insert(entry);
        }
    }
    span.attribute("recode.analyzer.code_change_addresses_examined",
                   static_cast<std::int64_t>(changed_code_addresses));
    span.attribute("recode.analyzer.code_change_jump_references",
                   static_cast<std::int64_t>(changed_code_jump_references));
    const std::vector<Address> function_scan_entries_vector(function_scan_entries.begin(),
                                                            function_scan_entries.end());
    const std::vector<Address> instruction_scan_entries_vector(instruction_scan_entries.begin(),
                                                               instruction_scan_entries.end());
    const auto selected_scan_function_count =
        function_scan_entries.size() + instruction_scan_entries.size();
    span.attribute("recode.analyzer.selected_target_function_count",
                   static_cast<std::int64_t>(selected_target_functions.size()));
    span.attribute("recode.analyzer.selected_scan_function_count",
                   static_cast<std::int64_t>(selected_scan_function_count));
    span.attribute("recode.analyzer.function_scope_selected_function_count",
                   static_cast<std::int64_t>(function_scan_entries.size()));
    span.attribute("recode.analyzer.instruction_scope_selected_function_count",
                   static_cast<std::int64_t>(instruction_scan_entries.size()));
    if (selected_target_functions.empty() && function_scan_entries.empty() && instruction_scan_entries.empty()) {
        span.result("no_selected_functions");
        return;
    }
    FunctionBodyOwnerIndex function_owners = [&context] {
        // Body ownership is a read-only snapshot plus synchronous mutation tracking for the remaining callback stages.
        telemetry::Span owner_index_span{"analyzer.shared_return_calls.body_owner_index",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "analyzer"};
        FunctionBodyOwnerIndex index{context};
        owner_index_span.attribute("recode.analyzer.functions_indexed",
                                   static_cast<std::int64_t>(context.functions().size()));
        owner_index_span.result("indexed");
        return index;
    }();
    FunctionBodyObserverScope function_body_observer{context, function_owners};
    std::unordered_set<Address> pending_control_flow_rebuilds;
    // Keep the first sorted-scan candidate and cache state for each target so live oracle failures expose its decision.
    std::vector<DeferredFunctionTarget> deferred_function_targets;
    std::unordered_set<Address> deferred_target_set;
    {
        // Match only destinations selected by current function events or code-added source references, as Java does
        // when its two analyzer types build the callback's target-function address set.
        telemetry::Span known_target_span{"analyzer.shared_return_calls.known_targets",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "analyzer"};
        std::size_t target_index{};
        for (const Address target : selected_target_functions) {
            if ((target_index % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Shared Return Calls",
                    .phase = "processing selected target functions",
                    .completed = target_index,
                    .total = selected_target_functions.size(),
                    .functions_examined = context.functions().size(),
                });
            }
            ++target_index;
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            const auto* incoming = context.reference_indices_to(target);
            if (incoming == nullptr) {
                continue;
            }
            const std::vector<std::size_t> incoming_snapshot = *incoming;
            std::vector<Reference> incoming_jumps;
            incoming_jumps.reserve(incoming_snapshot.size());
            for (const std::size_t index : incoming_snapshot) {
                if (index >= context.references().size()) {
                    continue;
                }
                const auto& reference = context.references()[index];
                if (!is_jump_reference(reference.kind)) {
                    continue;
                }
                incoming_jumps.push_back(reference);
            }
            std::ranges::sort(incoming_jumps, {}, &Reference::source);
            for (auto& jump : incoming_jumps) {
                ++jumps_inspected;
                direct_jumps += jump.kind == ReferenceKind::unconditional_jump ? 1U : 0U;
                conditional_jumps += jump.kind == ReferenceKind::conditional_jump ? 1U : 0U;
                computed_jumps += jump.kind == ReferenceKind::computed_jump ? 1U : 0U;
                process_jump_to_function(context, jump, function_owners, pending_control_flow_rebuilds, cancellation,
                                         computed_jump_overrides_added, caller_cfg_rebuilds_skipped);
                if (cancellation.is_cancelled()) {
                    cancelled = true;
                    break;
                }
            }
            if (cancelled) {
                break;
            }
        }
        known_target_span.attribute("recode.analyzer.target_functions_examined",
                                    static_cast<std::int64_t>(target_index));
        known_target_span.attribute("recode.analyzer.jump_references_examined", static_cast<std::int64_t>(jumps_inspected));
        known_target_span.attribute("recode.analyzer.computed_jump_overrides_added",
                                    static_cast<std::int64_t>(computed_jump_overrides_added));
        known_target_span.attribute("recode.analyzer.cfg_rebuild_entries",
                                    static_cast<std::int64_t>(pending_control_flow_rebuilds.size()));
        known_target_span.result(cancelled ? "cancelled" : "processed");
    }
    // Java applies known-target flow overrides before it asks each SharedReturnAnalysisCmd to build its jumpScanSet.
    // Caller body repairs can change those ordered function-body intervals, so snapshot them only after that phase.
    const auto function_scan_ranges = context.options().shared_return_assume_contiguous_functions_only
                                         ? build_java_jump_scan_set(context, function_scan_entries_vector)
                                         : std::vector<AddressRange>{};
    const auto instruction_scan_ranges = context.options().shared_return_assume_contiguous_functions_only
                                             ? build_java_jump_scan_set(context, instruction_scan_entries_vector)
                                             : std::vector<AddressRange>{};
    span.attribute("recode.analyzer.jump_scan_range_count",
                   static_cast<std::int64_t>(function_scan_ranges.size() + instruction_scan_ranges.size()));
    span.attribute("recode.analyzer.function_scope_scan_range_count",
                   static_cast<std::int64_t>(function_scan_ranges.size()));
    span.attribute("recode.analyzer.instruction_scope_scan_range_count",
                   static_cast<std::int64_t>(instruction_scan_ranges.size()));
    // Ghidra runs two analyzer registrations with independent address sets and command-local boundary caches.
    // Keeping these scans separate prevents one callback's body deletions and candidates from changing the other's cache.
    const auto discover_scope = [&](const std::vector<AddressRange>& scan_ranges, bool instruction_scope) {
        if (cancelled || scan_ranges.empty()) {
            return;
        }
        ++contiguous_passes;
        telemetry::Span contiguous_span{"analyzer.shared_return_calls.contiguous_targets",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                        "analyzer"};
        discover_contiguous_targets(context, function_owners, scan_ranges, instruction_scope,
                                    pending_control_flow_rebuilds, deferred_function_targets,
                                    deferred_target_set, cancellation, reused_existing_targets,
                                    computed_jump_overrides_added, caller_cfg_rebuilds_skipped,
                                    contiguous_filter_counts, jumps_inspected);
        contiguous_span.attribute("recode.analyzer.scope", instruction_scope ? "instruction" : "function");
        contiguous_span.attribute("recode.analyzer.scan_range_count", static_cast<std::int64_t>(scan_ranges.size()));
        contiguous_span.attribute("recode.analyzer.source_instructions_scanned",
                                  static_cast<std::int64_t>(contiguous_filter_counts.source_instructions_scanned));
        contiguous_span.attribute("recode.analyzer.jump_references_examined",
                                  static_cast<std::int64_t>(jumps_inspected));
        contiguous_span.attribute("recode.analyzer.targets_accepted",
                                  static_cast<std::int64_t>(contiguous_filter_counts.accepted_candidates));
        contiguous_span.attribute("recode.analyzer.deferred_function_target_count",
                                  static_cast<std::int64_t>(deferred_function_targets.size()));
        contiguous_span.attribute("recode.analyzer.call_return_cfg_rebuild_entries",
                                  static_cast<std::int64_t>(pending_control_flow_rebuilds.size()));
        contiguous_span.result(cancellation.is_cancelled() ? "cancelled" : "completed");
        cancelled = cancellation.is_cancelled();
    };
    discover_scope(function_scan_ranges, false);
    discover_scope(instruction_scan_ranges, true);
    // CFG state is only consumed after this analyzer callback returns. Flushing even after cancellation keeps every
    // already-published flow override paired with a graph that reflects it.
    std::size_t rebuilt_control_flow_graphs{};
    {
        // Only shared-body jump edges require CFG work; the common external tail jump now exits this stage untouched.
        telemetry::Span cfg_flush_span{"analyzer.shared_return_calls.caller_cfg_flush",
                                       telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                       "analyzer"};
        for (const Address entry : pending_control_flow_rebuilds) {
            if ((rebuilt_control_flow_graphs % 4096U) == 0U) {
                context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                    .analyzer = "Shared Return Calls",
                    .phase = "flushing caller CFG updates",
                    .completed = rebuilt_control_flow_graphs,
                    .total = pending_control_flow_rebuilds.size(),
                    .functions_examined = context.functions().size(),
                });
            }
            static_cast<void>(context.rebuild_function_control_flow_graph_only(entry));
            ++rebuilt_control_flow_graphs;
        }
        cfg_flush_span.attribute("recode.analyzer.cfg_rebuild_entries",
                                 static_cast<std::int64_t>(pending_control_flow_rebuilds.size()));
        cfg_flush_span.attribute("recode.analyzer.cfg_rebuilds_skipped",
                                 static_cast<std::int64_t>(caller_cfg_rebuilds_skipped));
        cfg_flush_span.result("completed");
    }
    context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Shared Return Calls",
        .phase = std::format("caller CFG flush complete: {} rebuilds, {} redundant owner rebuilds skipped",
                             rebuilt_control_flow_graphs, caller_cfg_rebuilds_skipped),
        .completed = rebuilt_control_flow_graphs,
        .total = pending_control_flow_rebuilds.size(),
        .functions_examined = context.functions().size(),
    });
    if (!cancelled && !deferred_function_targets.empty()) {
        // Applying queued targets after the candidate scan preserves the state boundary that Ghidra's analysis
        // manager enforces between SharedReturnAnalysisCmd and scheduled CreateFunctionCmd commands.
        telemetry::Span deferred_creation_span{"analyzer.shared_return_calls.deferred_targets",
                                               telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                               "analyzer"};
        std::size_t created_targets{};
        for (std::size_t index = 0U; index < deferred_function_targets.size(); ++index) {
            // Carry the exact boundary state into progress so an oracle failure can be traced back to its decision.
            const auto& candidate = deferred_function_targets[index];
            context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
                .analyzer = "Shared Return Calls",
                .phase = std::format("materializing target 0x{:X} from {}-scope {} jump 0x{:X}; cached previous={} (updated by {}), next={} (updated by {})",
                                     candidate.target,
                                     candidate.instruction_scope ? "instruction" : "function",
                                     candidate.forward_jump ? "forward" : "backward",
                                     candidate.source,
                                     format_optional_boundary_address(candidate.boundary_cache.function_before),
                                     format_optional_boundary_address(
                                         candidate.boundary_cache.function_before_updated_by_source),
                                     format_optional_boundary_address(candidate.boundary_cache.function_after),
                                     format_optional_boundary_address(
                                         candidate.boundary_cache.function_after_updated_by_source)),
                .completed = index,
                .total = deferred_function_targets.size(),
                .functions_examined = context.functions().size(),
            });
            if (cancellation.is_cancelled()) {
                cancelled = true;
                break;
            }
            // Earlier body expansion may have claimed a queued entry before its own creation turn arrives.
            if (context.function_at(candidate.target) == nullptr &&
                context.create_function(candidate.target, {}, {}, index + 1U,
                                        deferred_function_targets.size())) {
                ++created_targets;
            }
        }
        deferred_creation_span.attribute("recode.analyzer.deferred_target_count",
                                         static_cast<std::int64_t>(deferred_function_targets.size()));
        deferred_creation_span.attribute("recode.analyzer.created_target_count",
                                         static_cast<std::int64_t>(created_targets));
        deferred_creation_span.attribute("recode.analyzer.cancelled", cancelled);
        deferred_creation_span.result(cancelled ? "cancelled" : "materialized");
    }
    span.attribute("recode.analyzer.control_flow_rebuild_entries",
                   static_cast<std::int64_t>(pending_control_flow_rebuilds.size()));
    span.attribute("recode.analyzer.call_return_cfg_rebuilds_skipped",
                   static_cast<std::int64_t>(caller_cfg_rebuilds_skipped));
    const auto overrides_after = count_call_return_overrides();
    const auto functions_after = context.functions().size();
    span.attribute("recode.analyzer.jump_references_inspected", static_cast<std::int64_t>(jumps_inspected));
    span.attribute("recode.analyzer.direct_jump_count", static_cast<std::int64_t>(direct_jumps));
    span.attribute("recode.analyzer.conditional_jump_count", static_cast<std::int64_t>(conditional_jumps));
    span.attribute("recode.analyzer.computed_jump_count", static_cast<std::int64_t>(computed_jumps));
    span.attribute("recode.analyzer.computed_jump_overrides_added",
                   static_cast<std::int64_t>(computed_jump_overrides_added));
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
    span.attribute("recode.analyzer.contiguous_source_instructions_scanned",
                   static_cast<std::int64_t>(contiguous_filter_counts.source_instructions_scanned));
    span.attribute("recode.analyzer.contiguous_targets_filtered_multiple_flows",
                   static_cast<std::int64_t>(contiguous_filter_counts.source_has_multiple_flows));
    span.attribute("recode.analyzer.contiguous_targets_filtered_external_import",
                   static_cast<std::int64_t>(contiguous_filter_counts.target_is_external_import));

    span.attribute("recode.analyzer.contiguous_targets_filtered_fallthrough",
                   static_cast<std::int64_t>(contiguous_filter_counts.target_could_be_fallthrough));
    span.attribute("recode.analyzer.cancelled", cancelled);
    const auto outcome = cancelled ? "cancelled"
                         : overrides_after != overrides_before || functions_after != functions_before
                             ? "shared_return_facts_added"
                             : "no_eligible_jumps";
    span.result(outcome);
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
                               telemetry::Field{"recode.analyzer.computed_jump_overrides_added",
                                                static_cast<std::int64_t>(computed_jump_overrides_added)},
                               telemetry::Field{"recode.analyzer.call_return_cfg_rebuilds_skipped",
                                                static_cast<std::int64_t>(caller_cfg_rebuilds_skipped)},
                              telemetry::Field{"recode.analyzer.contiguous_targets_reused",
                                               static_cast<std::int64_t>(reused_existing_targets)},
                              telemetry::Field{"recode.analyzer.external_iat_targets_filtered",
                                               static_cast<std::int64_t>(contiguous_filter_counts.target_is_external_import)}});
}

} // namespace recode::analyzer
