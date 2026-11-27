// Module purpose: Infers no-return behavior from repeated post-call indicators and repairs affected native call flows.
// It owns heuristic evidence, retraction, target-only fallback, and event-driven reconciliation independently from the
// catalog-based Known analyzer, while relying on shared indexing mechanics from analyzer_non_returning_support.
export module analyzer_non_returning_functions_discovered;

import analyzer;
import analyzer_non_returning_support;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer {
/// Infers no-return behavior from call-site evidence and reconciles heuristic decisions as the listing grows.
class DiscoveredNoReturnFunctionsAnalyzer final : public Analyzer {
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
    /// Keeps enough Listing state to roll back a repair if later native callbacks retract its heuristic no-return fact.
    struct ClearedCallFallthrough final {
        /// Decoded instruction removed from the Listing at the former call fall-through.
        sleigh_runtime::Instruction instruction;
        /// Function body that owned the instruction before it was cleared, if any.
        std::optional<Address> owner_function_entry;
        /// Flow and operand references removed with the instruction or its disabled call fall-through edge.
        std::vector<Reference> removed_references;
        /// No-return destinations whose terminal calls justified this clearing decision.
        std::set<Address> no_return_targets;
    };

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

    /// Reversible Listing removals are retained by address until every terminal call that caused them remains valid.
    std::map<Address, ClearedCallFallthrough> cleared_call_fallthroughs_;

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
using namespace recode::analyzer::non_returning_support;

/// Returns the FindNoReturnFunctionsAnalyzer priority and instruction-event contract.
AnalyzerDescriptor DiscoveredNoReturnFunctionsAnalyzer::descriptor() const {
    AnalyzerDescriptor descriptor{
        "Non-Returning Functions - Discovered",
        302,
        {EventKind::code_added, EventKind::flow_changed},
        {}};
    descriptor.callback_event_aliases.emplace(EventKind::flow_changed, EventKind::code_added);
    // FindNoReturnFunctionsAnalyzer is an INSTRUCTION_ANALYZER in Ghidra. External, reference, function, and PDB
    // mutations do not independently schedule it; the pass reads accumulated program state when code is defined.
    // AutoAnalysisManager maps flow-override/fallthrough changes back to codeDefined(), so retain flow_changed as
    // the native equivalent of an instruction-analysis reentry.
    descriptor.priority_reentry_triggers = {EventKind::code_added, EventKind::flow_changed};
    return descriptor;
}

/// Applies Ghidra's reachable SimpleBlockModel traversal to one candidate function.
/// @param context Analysis state containing current function bodies and decoded references.
/// @param function Candidate body whose reachable exits are being checked.
/// @param no_return_external_targets Imported targets already known not to return.
/// @param cancellation Cooperative stop signal polled while indexing and traversing large bodies.
/// @return True only when every reachable path terminates through a no-return destination.
bool DiscoveredNoReturnFunctionsAnalyzer::target_only_calls_no_return(const AnalysisContext& context,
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
            const bool target_external_does_not_return =
                !context.is_external_iat_address(reference.target) &&
                no_return_external_targets.contains(reference.target);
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
std::size_t DiscoveredNoReturnFunctionsAnalyzer::reconcile_inferred_no_return(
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
                        bool path_instruction_is_terminal = false;
                        if (const auto instruction = context.instructions().find(path[index]);
                            instruction != context.instructions().end()) {
                            path_instruction_is_terminal = has_suppressed_call_fallthrough(
                                context, instruction->second, no_return_external_targets, *entry);
                        } else if (const auto* outgoing = context.reference_indices_from(path[index])) {
                            // A prior flow repair may have cleared this code unit while a later event adds its call
                            // reference. The saved evidence path still identifies the address, so inspect its pending
                            // source relations even though the decoded instruction is temporarily absent.
                            path_instruction_is_terminal = std::any_of(
                                outgoing->begin(), outgoing->end(), [&](std::size_t reference_index) {
                                    if (reference_index >= context.references().size()) {
                                        return false;
                                    }
                                    const Reference& reference = context.references()[reference_index];
                                    return reference.target != *entry &&
                                           suppresses_call_fallthrough(context, reference,
                                                                       no_return_external_targets);
                                });
                        }
                        if (path_instruction_is_terminal) {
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
void DiscoveredNoReturnFunctionsAnalyzer::analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                                            CancellationToken& cancellation) {
    context.begin_no_return_flow_reanalysis();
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
    std::size_t repair_flow_provider_functions_removed{};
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
        cleared_call_fallthroughs_.clear();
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
            repair_flow_provider_functions_removed += repair_callers(
                context, symbol.address_va, reference_indices_by_target, cancellation, true, true);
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
            repair_flow_provider_functions_removed += repair_callers(
                context, symbol.iat_address, reference_indices_by_target, cancellation, true, true);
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
        repair_flow_provider_functions_removed += repair_callers(
            context, symbol.address, reference_indices_by_target, cancellation, true, true);
        ++pdb_no_return_targets;
        ++caller_repair_targets;
    }
    // Earlier event batches may infer no-return from a partial walk; recheck saved witnesses against current call flow.
    const auto no_return_external_targets = index_no_return_external_targets(context);
    no_return_retractions += reconcile_inferred_no_return(context, known_names, reference_indices_by_target,
                                                          no_return_external_targets, cancellation);
    cancelled = cancellation.is_cancelled();
    std::size_t restored_fallthrough_instructions{};
    if (!cancelled && !cleared_call_fallthroughs_.empty()) {
        for (auto snapshot = cleared_call_fallthroughs_.begin(); snapshot != cleared_call_fallthroughs_.end();) {
            const bool still_terminal = std::ranges::any_of(snapshot->second.no_return_targets, [&](Address target) {
                const Function* function = context.function_at(target);
                return (function != nullptr && function->no_return) || no_return_external_targets.contains(target);
            });
            if (still_terminal) {
                ++snapshot;
                continue;
            }
            if (context.instructions().contains(snapshot->first)) {
                snapshot = cleared_call_fallthroughs_.erase(snapshot);
                continue;
            }
            if (!context.define_instruction(snapshot->second.instruction)) {
                ++snapshot;
                continue;
            }
            for (const Reference& reference : snapshot->second.removed_references) {
                static_cast<void>(context.add_reference(reference));
            }
            if (snapshot->second.owner_function_entry &&
                context.functions().contains(*snapshot->second.owner_function_entry)) {
                static_cast<void>(context.rebuild_function_body(*snapshot->second.owner_function_entry));
            }
            ++restored_fallthrough_instructions;
            snapshot = cleared_call_fallthroughs_.erase(snapshot);
        }
        if (restored_fallthrough_instructions != 0U) {
            // Restored decoded flow can add relations; extend the existing append-only indexes before this pass uses
            // them for evidence and caller repairs.
            append_reference_indexes(context, cancellation, "Non-Returning Functions - Discovered",
                                     reference_indices_by_target_, indexed_reference_count_,
                                     &call_reference_indices_);
        }
    }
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
            repair_flow_provider_functions_removed += repair_callers(context, target, reference_indices_by_target,
                                                                    cancellation, true, true);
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
        repair_flow_provider_functions_removed += repair_callers(context, target, reference_indices_by_target,
                                                                cancellation, true, true);
        ++caller_repair_targets;
    }
    no_return_retractions += reconcile_inferred_no_return(context, known_names, reference_indices_by_target,
                                                          no_return_external_targets, cancellation);
    // Ghidra publishes each call's CALL_RETURN override while applying setNoFallThru(), then its higher-priority
    // FunctionAnalyzer callbacks can consume those flow changes before the later ClearFlowAndRepairCmd pass removes
    // unreachable Listing code. Drain those earlier-priority callbacks at the same phase boundary.
    if (!cancellation.is_cancelled() && caller_repair_targets != 0U) {
        context.yield_to_higher_priority_analyzers();
    }
    std::map<Address, std::vector<std::pair<Address, Address>>> repaired_call_fallthroughs_by_target;
    std::map<Address, ClearedCallFallthrough> fallthrough_snapshots;
    if (context.options().non_returning_repair_flow_damage && !cancellation.is_cancelled()) {
        for (const Reference& reference : context.references()) {
            if (!is_call_reference(reference.kind) || reference.flow_override != FlowOverride::call_return ||
                !reference.fallthrough) {
                continue;
            }
            const Function* target_function = context.function_at(reference.target);
            const bool target_does_not_return =
                (target_function != nullptr && target_function->no_return) ||
                no_return_external_targets.contains(reference.target);
            if (target_does_not_return) {
                repaired_call_fallthroughs_by_target[reference.target].emplace_back(reference.source,
                                                                                     *reference.fallthrough);
                const auto instruction = context.instructions().find(*reference.fallthrough);
                if (instruction != context.instructions().end()) {
                    auto& snapshot = fallthrough_snapshots[*reference.fallthrough];
                    if (snapshot.instruction.length == 0U) {
                        snapshot.instruction = instruction->second.instruction;
                        if (const Function* owner = context.function_containing(*reference.fallthrough)) {
                            snapshot.owner_function_entry = owner->entry;
                        }
                    }
                    snapshot.no_return_targets.insert(reference.target);
                }
            }
        }
    }
    std::size_t repaired_fallthrough_instructions{};
    for (const auto& [target, repaired_call_fallthroughs] : repaired_call_fallthroughs_by_target) {
        static_cast<void>(target);
        if (cancellation.is_cancelled()) {
            cancelled = true;
            break;
        }
        std::vector<Address> removed_fallthrough_addresses;
        std::vector<Reference> removed_fallthrough_references;
        std::map<Address, sleigh_runtime::Instruction> removed_instruction_snapshots;
        std::map<Address, std::set<Address>> removed_instruction_no_return_targets;
        std::map<Address, std::optional<Address>> removed_instruction_owners;
        const std::size_t target_repaired_instructions = context.clear_unreferenced_call_fallthrough_instructions(
            repaired_call_fallthroughs, &removed_fallthrough_addresses, &removed_fallthrough_references,
            &removed_instruction_snapshots, &removed_instruction_no_return_targets,
            &removed_instruction_owners);
        repaired_fallthrough_instructions += target_repaired_instructions;
        for (const Address address : removed_fallthrough_addresses) {
            auto [candidate, snapshot_inserted] = fallthrough_snapshots.try_emplace(address);
            static_cast<void>(snapshot_inserted);
            auto& snapshot = candidate->second;
            if (snapshot.instruction.length == 0U) {
                if (const auto removed = removed_instruction_snapshots.find(address);
                    removed != removed_instruction_snapshots.end()) {
                    snapshot.instruction = removed->second;
                }
            }
            if (!snapshot.owner_function_entry) {
                if (const auto owner = removed_instruction_owners.find(address);
                    owner != removed_instruction_owners.end()) {
                    snapshot.owner_function_entry = owner->second;
                }
            }
            if (const auto causes = removed_instruction_no_return_targets.find(address);
                causes != removed_instruction_no_return_targets.end()) {
                snapshot.no_return_targets.insert(causes->second.begin(), causes->second.end());
            }
            for (const Reference& reference : removed_fallthrough_references) {
                const bool belongs_to_snapshot = reference.source == address ||
                                                 (reference.kind == ReferenceKind::fallthrough &&
                                                  reference.target == address);
                if (!belongs_to_snapshot) {
                    continue;
                }
                const bool already_saved = std::ranges::any_of(
                    snapshot.removed_references, [&](const Reference& saved) {
                        return saved.source == reference.source && saved.target == reference.target &&
                               saved.kind == reference.kind && saved.operand_index == reference.operand_index &&
                               saved.stack_offset == reference.stack_offset;
                    });
                if (!already_saved) {
                    snapshot.removed_references.push_back(reference);
                }
            }
            auto [stored, inserted] = cleared_call_fallthroughs_.try_emplace(address, std::move(snapshot));
            if (!inserted) {
                stored->second.no_return_targets.insert(snapshot.no_return_targets.begin(),
                                                        snapshot.no_return_targets.end());
                if (stored->second.owner_function_entry == std::nullopt) {
                    stored->second.owner_function_entry = snapshot.owner_function_entry;
                }
                if (!snapshot.removed_references.empty()) {
                    stored->second.removed_references = std::move(snapshot.removed_references);
                }
            }
        }
        if (target_repaired_instructions != 0U) {
            // The context compacts its reference vector when Listing edges are erased; discard positional indexes so
            // the next discovered-no-return callback rebuilds them against the new order.
            indexed_reference_count_ = 0U;
            reference_indices_by_target_.clear();
            call_reference_indices_.clear();
        }
        // Ghidra applies one ClearFlowAndRepairCmd per no-return target, and that command calls startAnalysis before
        // the next target is repaired. Preserve this boundary so higher-priority callbacks see the same intermediate
        // Listing state instead of the native batch's fully cleared aggregate.
        if (!cancellation.is_cancelled()) {
            context.yield_to_higher_priority_analyzers();
        }
    }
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
    span.attribute("recode.analyzer.repaired_fallthrough_instructions",
                   static_cast<std::int64_t>(repaired_fallthrough_instructions));
    span.attribute("recode.analyzer.restored_fallthrough_instructions",
                   static_cast<std::int64_t>(restored_fallthrough_instructions));
    span.attribute("recode.analyzer.repair_flow_provider_functions_removed",
                   static_cast<std::int64_t>(repair_flow_provider_functions_removed));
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
                              telemetry::Field{"recode.analyzer.repair_flow_provider_functions_removed",
                                               static_cast<std::int64_t>(repair_flow_provider_functions_removed)},
                              telemetry::Field{"recode.analyzer.repaired_fallthrough_instructions",
                                               static_cast<std::int64_t>(repaired_fallthrough_instructions)},
                              telemetry::Field{"recode.analyzer.restored_fallthrough_instructions",
                                               static_cast<std::int64_t>(restored_fallthrough_instructions)},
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
void DiscoveredNoReturnFunctionsAnalyzer::analysis_ended(AnalysisContext& context, bool cancelled) {
    static_cast<void>(context);
    static_cast<void>(cancelled);
    completed_analysis_checkpoint_.reset();
    last_analysis_output_checkpoint_.reset();
    consecutive_self_feedback_passes_ = 0U;
}

} // namespace recode::analyzer
