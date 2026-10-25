// Module purpose: This module turns native analyzer snapshots and live oracle callbacks into a compact terminal
// dashboard plus a detailed progress JSON document. It owns only telemetry about the benchmark run, not the analyzer's
// full artifact collections, so progress reporting remains useful without persisting analysis results.
module;

#include <nlohmann/json.hpp>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

export module analyzer_cli_progress;

import analyzer_cli_config;
import analyzer_cli_oracle;
import analyzer_context;
import analyzer_types;
import sleigh_runtime;
import std;

export namespace recode::analyzer::cli {

/// Formats one native reference kind for address-scoped progress traces.
/// @param kind Flow, call, or data relationship attached to a decoded instruction.
/// @return Stable English label suitable for the human-readable progress JSON contract.
[[nodiscard]] std::string_view trace_reference_kind_label(ReferenceKind kind) noexcept {
    switch (kind) {
        case ReferenceKind::fallthrough:
            return "fallthrough";
        case ReferenceKind::conditional_jump:
            return "conditional_jump";
        case ReferenceKind::unconditional_jump:
            return "unconditional_jump";
        case ReferenceKind::conditional_call:
            return "conditional_call";
        case ReferenceKind::unconditional_call:
            return "unconditional_call";
        case ReferenceKind::computed_jump:
            return "computed_jump";
        case ReferenceKind::computed_call:
            return "computed_call";
        case ReferenceKind::data:
            return "data";
        case ReferenceKind::scalar:
            return "scalar";
        case ReferenceKind::stack:
            return "stack";
        case ReferenceKind::external:
            return "external";
        case ReferenceKind::parameter:
            return "parameter";
    }
    return "unknown";
}

/// Formats one flow override so a trace can explain why an instruction stopped following its original edge.
/// @param override_kind Native flow override stored on a source-to-destination reference.
/// @return Stable English label suitable for the human-readable progress JSON contract.
[[nodiscard]] std::string_view trace_flow_override_label(FlowOverride override_kind) noexcept {
    switch (override_kind) {
        case FlowOverride::none:
            return "none";
        case FlowOverride::call_return:
            return "CALL_RETURN";
    }
    return "unknown";
}

/// Formats a memory-access direction for reference rows retained in address-scoped traces.
/// @param access Access-direction evidence attached to a native listing reference.
/// @return Stable English label suitable for progress JSON consumers.
[[nodiscard]] std::string_view trace_reference_access_label(ReferenceAccess access) noexcept {
    switch (access) {
        case ReferenceAccess::unspecified: return "unspecified";
        case ReferenceAccess::read: return "read";
        case ReferenceAccess::write: return "write";
        case ReferenceAccess::read_write: return "read_write";
    }
    return "unknown";
}

/// Renders analyzer and oracle progress to an interactive terminal and a JSON progress file.
class ProgressMonitor final {
public:
    /// Creates the monitor and detects whether stdout supports an interactive terminal dashboard.
    /// @param configuration Effective session configuration containing output paths and dashboard preference.
    explicit ProgressMonitor(const CliConfiguration& configuration)
        : progress_path_(configuration.progress_json_path),
          summary_path_(configuration.summary_json_path),
          target_path_(configuration.executable_path.string()),
          configuration_path_(configuration.configuration_path.string()),
          profile_name_(configuration.profile_name),
          oracle_path_(configuration.oracle_enabled ? configuration.oracle_path.string() : std::string{}),
          strings_oracle_path_(configuration.strings_oracle_path.string()),
          oracle_allowed_errors_(configuration.allowed_oracle_errors),
          analysis_time_limit_(configuration.analysis_time_limit),
          maximum_disassembly_instructions_(configuration.analysis_options.maximum_disassembly_instructions),
          maximum_events_(configuration.analysis_options.maximum_events),
          oracle_enabled_(configuration.oracle_enabled),
          oracle_required_(configuration.require_all_functions),
          dashboard_enabled_(configuration.dashboard_enabled),
          interactive_console_(dashboard_enabled_ && detect_interactive_console()) {}

    /// Stops the periodic renderer before its owned state is destroyed.
    ~ProgressMonitor() {
        stop_renderer();
    }

    /// Initializes the progress document and dashboard for one fresh analysis pass.
    /// @param configuration Effective benchmark configuration for this run.
    /// @param run_index One-based pass index shown in the console and JSON.
    /// @param run_count Total sequential pass count.
    void begin_run(const CliConfiguration& configuration, std::size_t run_index, std::size_t run_count) {
        stop_renderer();
        {
            std::scoped_lock lock{mutex_};
            run_index_ = run_index;
            run_count_ = run_count;
            run_started_ = std::chrono::steady_clock::now();
            run_started_at_utc_ = timestamp_utc();
            elapsed_milliseconds_ = 0U;
            stage_ = "preparing";
            status_ = "running";
            message_ = "Loading executable and preparing analyzer pipeline";
            analyzer_rows_.clear();
            active_analyzer_started_at_.clear();
            analyzer_wall_elapsed_microseconds_.clear();
            disassembly_progress_.reset();
            analyzer_work_progress_.reset();
            artifact_counts_.clear();
            progress_history_.clear();
            trace_checkpoint_keys_.clear();
            trace_checkpoint_key_order_.clear();
            function_event_history_.clear();
            trace_event_history_.clear();
            live_body_candidate_entries_.clear();
            live_no_return_candidate_entries_.clear();
            live_call_fixup_candidate_entries_.clear();
            errors_.clear();
            dropped_history_count_ = 0U;
            oracle_expected_count_ = 0U;
            oracle_exact_count_ = 0U;
            oracle_provisional_count_ = 0U;
            oracle_body_mismatch_count_ = 0U;
            oracle_no_return_mismatch_count_ = 0U;
            oracle_call_fixup_mismatch_count_ = 0U;
            oracle_missing_count_ = 0U;
            oracle_error_count_ = 0U;
            oracle_reported_errors_ = 0U;
            strings_oracle_summary_ = nlohmann::json(nullptr);
            analyzer_phase_cache_ = {{"enabled", false}, {"state", "disabled"}};
            append_progress_event_locked("preparing", message_, std::nullopt);
            write_progress_locked();
            render_locked();
        }
        // Keep elapsed time and JSON snapshots live even when the caller suppresses terminal rendering.
        renderer_ = std::jthread([this](std::stop_token stop) { render_loop(stop); });
    }

    /// Updates analyzer-stage details and artifact totals from a manager snapshot.
    /// @param progress Full native analyzer scheduler progress snapshot.
    /// @param context Current state used only to compute aggregate artifact counts.
    /// @param oracle Optional live oracle index; null disables oracle progress columns.
    void on_progress(const AnalysisProgressSnapshot& progress, const AnalysisContext& context,
                     const OracleIndex* oracle) {
        std::scoped_lock lock{mutex_};
        analyzer_work_progress_.reset();
        if (progress.stage != "disassembling_entry_points") {
            disassembly_progress_.reset();
        }
        stage_ = progress.stage;
        message_ = progress.message;
        analyzer_rows_ = progress.analyzers;
        analyzer_phase_cache_ = {
            {"enabled", progress.phase_cache_enabled},
            {"state", progress.phase_cache_restored ? "restored"
                                                     : progress.phase_cache_stored ? "stored" : "active"},
            {"key", progress.phase_cache_key},
            {"cacheable_invocation_count", progress.phase_cache_invocation_count},
            {"restore_milliseconds", progress.phase_cache_restore_milliseconds},
            {"write_milliseconds", progress.phase_cache_write_milliseconds},
        };
        update_active_analyzer_elapsed_locked();
        artifact_counts_ = collect_artifact_counts(context);
        if (oracle != nullptr) {
            update_oracle_counts_locked(*oracle);
            sync_oracle_errors_locked(*oracle);
        }
        append_progress_event_locked(stage_, message_, progress.active_analyzer_id);
        update_elapsed_locked();
        write_progress_throttled_locked(false);
    }

    /// Updates the visible work ledger while one analyzer is traversing a long entry-point flow.
    /// @param progress Bounded seed, worklist, and current-address counts from the active analyzer.
    /// @param context Current state used for O(1) decoded-instruction, function, and reference counts.
    /// @param oracle Optional live oracle index whose aggregate counters remain visible during the traversal.
    void on_disassembly_progress(const DisassemblyProgressSnapshot& progress, const AnalysisContext& context,
                                 const OracleIndex* oracle) {
        std::scoped_lock lock{mutex_};
        disassembly_progress_ = progress;
        stage_ = "disassembling_entry_points";
        artifact_counts_["instructions"] = context.instructions().size();
        artifact_counts_["functions"] = context.functions().size();
        artifact_counts_["references"] = context.references().size();
        message_ = "Seeds " + std::to_string(progress.seeds_completed) + "/" +
                   std::to_string(progress.seed_count) + "; flow addresses inspected " +
                   std::to_string(progress.addresses_examined) + "; instructions " +
                   std::to_string(context.instructions().size()) + "; current seed " +
                   address_text(progress.current_seed);
        if (oracle != nullptr) {
            update_oracle_counts_locked(*oracle);
            sync_oracle_errors_locked(*oracle);
        }
        append_progress_event_locked(stage_, message_, std::string{"Disassemble Entry Points"});
        update_elapsed_locked();
        write_progress_throttled_locked(false);
    }

    /// Updates the live work ledger while one analyzer scans large accumulated context collections.
    /// @param progress Bounded counters for the active analyzer phase.
    /// @param context Current state used only for aggregate artifact counts.
    /// @param oracle Optional oracle index whose real-time counters remain visible.
    void on_analyzer_work_progress(const AnalyzerWorkProgressSnapshot& progress, const AnalysisContext& context,
                                   const OracleIndex* oracle) {
        const auto observed_at = std::chrono::steady_clock::now();
        std::scoped_lock lock{mutex_};
        const bool analyzer_changed = !analyzer_work_progress_ ||
                                      analyzer_work_progress_->analyzer != progress.analyzer;
        const bool trace_checkpoint = progress.phase.starts_with("TRACE ");
        const bool important_trace_checkpoint = progress.phase.starts_with("TRACE candidate");
        if (trace_checkpoint && !remember_trace_checkpoint_locked(progress.phase)) {
            // Repeated callback snapshots with only a new scheduler sequence do not add decision evidence. Keep the
            // latest live counters while leaving the bounded history and disk writer alone.
            analyzer_work_progress_ = progress;
            update_elapsed_locked();
            write_progress_throttled_locked(false);
            return;
        }
        constexpr auto minimum_publish_interval = std::chrono::seconds{1};
        if (!progress.is_final && !trace_checkpoint && !analyzer_changed &&
            last_analyzer_work_publish_ != std::chrono::steady_clock::time_point{} &&
            observed_at - last_analyzer_work_publish_ < minimum_publish_interval) {
            // Keep the latest counters visible to the periodic renderer, but avoid formatting and history work for
            // every instruction or candidate in a high-volume analyzer loop.
            analyzer_work_progress_ = progress;
            return;
        }
        last_analyzer_work_publish_ = observed_at;
        analyzer_work_progress_ = progress;
        stage_ = "analyzer_work";
        message_ = progress.analyzer + " | " + progress.phase + " | " + std::to_string(progress.completed);
        if (progress.total != 0U) {
            message_ += "/" + std::to_string(progress.total);
        }
        message_ += " | refs " + std::to_string(progress.references_examined) + " | instructions " +
                    std::to_string(progress.instructions_examined) + " | functions " +
                    std::to_string(progress.functions_examined);
        artifact_counts_["instructions"] = context.instructions().size();
        artifact_counts_["functions"] = context.functions().size();
        artifact_counts_["references"] = context.references().size();
        if (oracle != nullptr) {
            update_oracle_counts_locked(*oracle);
            sync_oracle_errors_locked(*oracle);
        }
        append_progress_event_locked(stage_, message_, progress.analyzer);
        update_elapsed_locked();
        // Final candidate decisions are persisted immediately. Scope/callback snapshots still enter the bounded
        // history, but follow the normal file-write interval so a wide trace-address selection cannot force thousands
        // of full progress-document rewrites on a large binary.
        write_progress_throttled_locked(progress.is_final || important_trace_checkpoint);
    }

    /// Retains focused context mutations for configured addresses without logging every instruction insertion.
    /// @param context Current analysis state used to attach instruction and function-body facts to the mutation.
    /// @param mutation Committed event whose source or directly affected address is selected in the JSON profile.
    /// @param originating_analyzer Active analyzer name, or `analysis_setup` before scheduler dispatch begins.
    /// @param matched_reference_target Optional configured destination reached by a reference mutation whose event
    ///                                 address identifies the source instead of the destination.
    /// @return No direct value; the bounded trace event is written to the live progress document.
    /// @sideeffects Appends one sanitized event record to the progress trace history and rewrites its JSON snapshot.
    void on_trace_event(const AnalysisContext& context, const AnalysisMutation& mutation,
                        std::string_view originating_analyzer,
                        std::optional<Address> matched_reference_target = std::nullopt) {
        std::scoped_lock lock{mutex_};
        nlohmann::json record{
            {"time_utc", timestamp_utc()},
            {"event", event_kind_name(mutation.kind)},
            {"address", address_text(mutation.address)},
            {"sequence", mutation.sequence},
            {"removed", mutation.removed},
            {"originating_analyzer", originating_analyzer.empty() ? "analysis_setup"
                                                                    : std::string{originating_analyzer}},
        };
        if (mutation.kind == EventKind::code_added) {
            if (const auto instruction = context.instructions().find(mutation.address);
                instruction != context.instructions().end()) {
                const auto& flow = instruction->second.instruction.flow;
                record["instruction_length"] = instruction->second.instruction.length;
                record["flow_fallthrough"] = flow.has_fallthrough;
                nlohmann::json pcode = nlohmann::json::array();
                for (const auto& operation : instruction->second.instruction.pcode) {
                    nlohmann::json encoded{{"opcode", sleigh_runtime::opcode_name(operation.opcode)}};
                    if (operation.output) {
                        encoded["output_space"] = operation.output->space;
                    }
                    pcode.push_back(std::move(encoded));
                }
                record["pcode"] = std::move(pcode);
                if (flow.target) {
                    record["flow_target_space"] = flow.target->space;
                    record["flow_target"] = address_text(flow.target->offset);
                }
            }
        }
        if (mutation.kind == EventKind::flow_changed) {
            if (const auto instruction = context.instructions().find(mutation.address);
                instruction != context.instructions().end()) {
                // A flow-change trace is requested only for selected addresses, so it can retain exact edge identity
                // and the function classification behind a CALL_RETURN decision without adding hot-loop log volume.
                constexpr std::size_t outgoing_reference_sample_limit = 8U;
                const auto& reference_indices = instruction->second.reference_indices;
                nlohmann::json outgoing_references = nlohmann::json::array();
                for (const std::size_t reference_index : reference_indices) {
                    if (reference_index >= context.references().size()) {
                        // Trace rendering must remain safe if corrupted diagnostic state contains a stale index.
                        continue;
                    }
                    const Reference& reference = context.references()[reference_index];
                    if (outgoing_references.size() < outgoing_reference_sample_limit) {
                        nlohmann::json encoded{
                            {"target", address_text(reference.target)},
                            {"kind", std::string{trace_reference_kind_label(reference.kind)}},
                            {"flow_override", std::string{trace_flow_override_label(reference.flow_override)}},
                        };
                        if (reference.fallthrough) {
                            encoded["fallthrough"] = address_text(*reference.fallthrough);
                        }
                        if (reference.flow_original_kind) {
                            encoded["original_kind"] =
                                std::string{trace_reference_kind_label(*reference.flow_original_kind)};
                        }
                        if (reference.flow_original_fallthrough) {
                            encoded["original_fallthrough"] = address_text(*reference.flow_original_fallthrough);
                        }
                        if (const auto* target_function = context.function_at(reference.target);
                            target_function != nullptr) {
                            encoded["target_function_entry"] = address_text(target_function->entry);
                            encoded["target_function_name"] = target_function->name;
                            encoded["target_function_no_return"] = target_function->no_return;
                        } else if (const auto* target_owner = context.function_containing(reference.target);
                                   target_owner != nullptr) {
                            encoded["target_body_owner_entry"] = address_text(target_owner->entry);
                            encoded["target_body_owner_no_return"] = target_owner->no_return;
                        }
                        if (const auto external = std::find_if(
                                context.external_symbols().begin(), context.external_symbols().end(),
                                [&](const ExternalSymbol& symbol) { return symbol.iat_address == reference.target; });
                            external != context.external_symbols().end()) {
                            // Selected flow traces need the import identity because IAT calls have no local function
                            // object, yet a mistaken imported no-return fact can prune the caller's body immediately.
                            encoded["target_external_library"] = external->library;
                            encoded["target_external_name"] = external->name;
                            encoded["target_external_no_return"] = external->no_return;
                            encoded["target_external_is_function"] = external->function;
                        }
                        outgoing_references.push_back(std::move(encoded));
                    }
                }
                record["outgoing_reference_count"] = reference_indices.size();
                record["outgoing_references"] = std::move(outgoing_references);
                record["outgoing_reference_sample_limit"] = outgoing_reference_sample_limit;
            }
        }
        if (mutation.kind == EventKind::data_added) {
            // A selected interior byte may inherit a CodeUnit that began earlier, so resolve the owning data start
            // instead of reporting only an empty address-level event.
            if (const auto data_object = data_object_trace_json(context, mutation.address)) {
                record["data_object"] = *data_object;
            }
        }
        if (mutation.kind == EventKind::address_table_added) {
            // Table creation events are emitted at the primary start; retain a bounded row sample to show which
            // pointer targets survived validation and reference-based trimming.
            constexpr std::size_t address_table_target_sample_limit = 16U;
            const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                            [&](const AddressTableRecord& candidate) {
                                                return candidate.address == mutation.address;
                                            });
            if (table != context.address_tables().end()) {
                nlohmann::json targets = nlohmann::json::array();
                for (std::size_t index = 0U;
                     index < std::min(table->targets.size(), address_table_target_sample_limit); ++index) {
                    targets.push_back(address_text(table->targets[index]));
                }
                record["address_table"] = {
                    {"entry_size", table->entry_size},
                    {"target_count", table->targets.size()},
                    {"target_sample", std::move(targets)},
                    {"target_sample_limit", address_table_target_sample_limit},
                    {"relative", table->relative},
                    {"relocation_backed", table->relocation_backed},
                    {"split", table->split},
                };
                const Address table_bytes = static_cast<Address>(table->targets.size()) * table->entry_size;
                if (table_bytes <= std::numeric_limits<Address>::max() - table->address) {
                    const Address following_cell = table->address + table_bytes;
                    record["address_table"]["following_cell_address"] = address_text(following_cell);
                    if (const auto following_data = data_object_trace_json(context, following_cell)) {
                        record["address_table"]["following_cell_data"] = *following_data;
                    }
                }
            }
        }
        if (matched_reference_target) {
            // Keep both sides of a selected edge: the destination explains why an analyzer accepted a candidate,
            // while the source shows which instruction or data object introduced that destination.
            constexpr std::size_t reference_sample_limit = 8U;
            record["matched_reference_target"] = address_text(*matched_reference_target);
            if (const auto target_data = data_object_trace_json(context, *matched_reference_target)) {
                record["target_data_object"] = *target_data;
            }
            nlohmann::json incoming_references = nlohmann::json::array();
            const auto* incoming_indices = context.reference_indices_to(*matched_reference_target);
            if (incoming_indices != nullptr) {
                for (const std::size_t reference_index : *incoming_indices) {
                    if (reference_index >= context.references().size()) {
                        // Diagnostic serialization must remain safe if an index was invalidated by faulty state.
                        continue;
                    }
                    if (incoming_references.size() < reference_sample_limit) {
                        incoming_references.push_back(reference_trace_json(context.references()[reference_index]));
                    }
                }
                record["incoming_reference_count"] = incoming_indices->size();
            } else {
                record["incoming_reference_count"] = 0U;
            }
            record["incoming_references"] = std::move(incoming_references);
            record["incoming_reference_sample_limit"] = reference_sample_limit;

            nlohmann::json outgoing_references = nlohmann::json::array();
            const auto* outgoing_indices = context.reference_indices_from(mutation.address);
            if (outgoing_indices != nullptr) {
                for (const std::size_t reference_index : *outgoing_indices) {
                    if (reference_index >= context.references().size()) {
                        // Keep the trace bounded and robust even if a source index is stale.
                        continue;
                    }
                    if (outgoing_references.size() < reference_sample_limit) {
                        outgoing_references.push_back(reference_trace_json(context.references()[reference_index]));
                    }
                }
                record["outgoing_reference_count"] = outgoing_indices->size();
            } else {
                record["outgoing_reference_count"] = 0U;
            }
            record["outgoing_references"] = std::move(outgoing_references);
            record["outgoing_reference_sample_limit"] = reference_sample_limit;
        }
        if (const auto* function = context.function_at(mutation.address); function != nullptr) {
            record["function_instruction_count"] = function->instruction_starts.size();
            // Expose automatic thunk classification alongside the range snapshot because thunk creation intentionally
            // stores only the wrapper entry instruction and can explain a truncated-looking tail-jump body.
            record["function_is_thunk"] = function->thunk;
            if (function->thunk_target) {
                record["thunk_target"] = address_text(*function->thunk_target);
            }
            nlohmann::json ranges = nlohmann::json::array();
            for (const auto& range : function->body_ranges) {
                ranges.push_back({{"start", address_text(range.start)}, {"end", address_text(range.end)}});
            }
            record["function_body_ranges"] = std::move(ranges);
        }
        if (const auto* owner = context.function_containing(mutation.address); owner != nullptr) {
            record["body_owner_entry"] = address_text(owner->entry);
        }
        append_history_locked(trace_event_history_, std::move(record));
        update_elapsed_locked();
        write_progress_locked();
    }

    /// Records one function mutation after its real-time oracle comparison.
    /// @param context Current analysis state containing the changed function.
    /// @param oracle Oracle index used to validate the event.
    /// @param mutation Function-added or function-changed mutation observed by the context callback.
    /// @param accepted True when the oracle mismatch budget still permits analysis to continue.
    /// @param originating_analyzer Active scheduler analyzer responsible for the synchronous mutation.
    /// @param analyzer_work_progress Latest bounded work checkpoint, used only when it belongs to the same analyzer.
    void on_oracle_event(const AnalysisContext& context, const OracleIndex& oracle, const AnalysisMutation& mutation,
                        bool accepted, std::string_view originating_analyzer,
                        const AnalyzerWorkProgressSnapshot* analyzer_work_progress) {
        std::scoped_lock lock{mutex_};
        const std::size_t previously_reported_errors = oracle_reported_errors_;
        update_oracle_counts_locked(oracle);
        sync_oracle_errors_locked(oracle);
        const bool new_oracle_error = oracle_reported_errors_ != previously_reported_errors;
        const Address address = mutation.address;
        const auto* function = context.function_at(address);
        const auto body_mismatch = oracle.pending_body_mismatches().find(address);
        const auto no_return_mismatch = oracle.pending_no_return_mismatches().find(address);
        const auto call_fixup_mismatch = oracle.pending_call_fixup_mismatches().find(address);
        // A later exact or provisional body event closes the earlier candidate without adding a confirmed error.
        const bool resolved_body_mismatch = body_mismatch == oracle.pending_body_mismatches().end() &&
                                            live_body_candidate_entries_.erase(address) > 0U;
        bool new_body_mismatch_candidate = false;
        if (body_mismatch != oracle.pending_body_mismatches().end()) {
            // Exact/provisional mutations are represented by aggregate counters; retain only the first drift event.
            new_body_mismatch_candidate = live_body_candidate_entries_.insert(address).second;
        }
        // Heuristic no-return flags may be retracted by later analyzer events, so keep them as candidates until final
        // reconciliation just like body-range drift.
        const bool resolved_no_return_mismatch = no_return_mismatch == oracle.pending_no_return_mismatches().end() &&
                                                 live_no_return_candidate_entries_.erase(address) > 0U;
        bool new_no_return_mismatch_candidate = false;
        if (no_return_mismatch != oracle.pending_no_return_mismatches().end()) {
            new_no_return_mismatch_candidate = live_no_return_candidate_entries_.insert(address).second;
        }
        // Compiler-spec fixups can arrive after a function is created, so retain only the first live discrepancy.
        const bool resolved_call_fixup_mismatch =
            call_fixup_mismatch == oracle.pending_call_fixup_mismatches().end() &&
            live_call_fixup_candidate_entries_.erase(address) > 0U;
        bool new_call_fixup_mismatch_candidate = false;
        if (call_fixup_mismatch != oracle.pending_call_fixup_mismatches().end()) {
            new_call_fixup_mismatch_candidate = live_call_fixup_candidate_entries_.insert(address).second;
        }
        if (new_oracle_error || new_body_mismatch_candidate || resolved_body_mismatch ||
            new_no_return_mismatch_candidate || resolved_no_return_mismatch || new_call_fixup_mismatch_candidate ||
            resolved_call_fixup_mismatch || !accepted) {
            // The aggregate counters cover every successful check, while the bounded history keeps actionable
            // diagnostics without constructing a timestamped JSON object for each of hundreds of thousands of hits.
            nlohmann::json record{
                {"time_utc", timestamp_utc()},
                {"event", event_kind_name(mutation.kind)},
                {"address", address_text(address)},
                {"originating_analyzer", originating_analyzer.empty() ? "analysis_setup"
                                                                        : std::string{originating_analyzer}},
                {"body_range_count", function == nullptr ? 0U : function->body_ranges.size()},
                {"oracle_check", !accepted ? "error_limit_exceeded"
                                            : new_oracle_error ? "confirmed_mismatch"
                                                               : body_mismatch != oracle.pending_body_mismatches().end()
                                                                     ? "body_mismatch_pending_reconciliation"
                                                                     : no_return_mismatch !=
                                                                               oracle.pending_no_return_mismatches().end()
                                                                           ? "no_return_mismatch_pending_reconciliation"
                                                                           : call_fixup_mismatch !=
                                                                                     oracle.pending_call_fixup_mismatches().end()
                                                                                 ? "call_fixup_mismatch_pending_reconciliation"
                                                                                 : resolved_body_mismatch
                                                                                       ? "body_mismatch_resolved"
                                                                                       : resolved_no_return_mismatch
                                                                                             ? "no_return_mismatch_resolved"
                                                                                             : resolved_call_fixup_mismatch
                                                                                                   ? "call_fixup_mismatch_resolved"
                                                                                                   : "verified"},
                {"error_count", oracle.error_count()},
            };
            if (analyzer_work_progress != nullptr &&
                analyzer_work_progress->analyzer == originating_analyzer) {
                // Preserve the source witness for a synchronous mutation so a bounded error-stop run can explain
                // which candidate jump created an unexpected entry even when dashboard sampling skipped that tick.
                record["analyzer_work_phase"] = analyzer_work_progress->phase;
                record["analyzer_work_completed"] = analyzer_work_progress->completed;
                record["analyzer_work_total"] = analyzer_work_progress->total;
            }
            if (new_body_mismatch_candidate) {
                record["body_mismatch_candidate"] = body_mismatch->second;
            } else if (resolved_body_mismatch) {
                record["body_mismatch_resolved"] = true;
            }
            if (new_no_return_mismatch_candidate) {
                record["no_return_mismatch_candidate"] = no_return_mismatch->second;
            } else if (resolved_no_return_mismatch) {
                record["no_return_mismatch_resolved"] = true;
            }
            if (new_call_fixup_mismatch_candidate) {
                record["call_fixup_mismatch_candidate"] = call_fixup_mismatch->second;
            } else if (resolved_call_fixup_mismatch) {
                record["call_fixup_mismatch_resolved"] = true;
            }
            append_history_locked(function_event_history_, std::move(record));
        }
        if (!accepted) {
            stage_ = "oracle_verification";
            message_ = "Oracle mismatch limit exceeded; stopping this analysis pass";
            append_progress_event_locked(stage_, message_, std::nullopt);
        }
        // This callback runs for every function mutation, so keep its count O(1) and defer full scans to analyzer checkpoints.
        artifact_counts_["functions"] = context.functions().size();
        update_elapsed_locked();
        // Oracle membership is checked for every mutation, while only actionable diagnostics enter the audit history.
        // A failed budget is flushed and drawn immediately.
        write_progress_throttled_locked(!accepted);
        if (!accepted) {
            render_locked();
        }
    }

    /// Refreshes oracle counts and retains diagnostics from final pass reconciliation.
    /// @param context Final analysis context for the pass.
    /// @param oracle Oracle index after exact and missing-entry checks.
    void refresh_oracle(const AnalysisContext& context, const OracleIndex& oracle) {
        std::scoped_lock lock{mutex_};
        update_oracle_counts_locked(oracle);
        sync_oracle_errors_locked(oracle);
        write_progress_locked();
        render_locked();
    }

    /// Publishes a bounded live string comparison after each string-data mutation.
    /// @param oracle Ghidra string inventory index already updated for the current native data event.
    /// @sideeffects Updates the progress JSON and interactive dashboard without retaining native string payloads.
    void on_string_oracle_event(const StringOracleIndex& oracle) {
        std::scoped_lock lock{mutex_};
        strings_oracle_summary_ = oracle.summary();
        write_progress_throttled_locked(false);
    }

    /// Publishes final or timeout-incomplete string comparison totals.
    /// @param oracle Ghidra string inventory index after final reconciliation, or the last live state after timeout.
    /// @sideeffects Rewrites the progress JSON and refreshes the terminal dashboard.
    void refresh_string_oracle(const StringOracleIndex& oracle) {
        std::scoped_lock lock{mutex_};
        strings_oracle_summary_ = oracle.summary();
        write_progress_locked();
        render_locked();
    }

    /// Adds an analyzer or setup diagnostic to the progress document.
    /// @param category Stable diagnostic source such as analyzer, oracle, or input.
    /// @param message Human-readable explanation captured from the failed stage.
    void record_error(std::string category, std::string message) {
        std::scoped_lock lock{mutex_};
        errors_.emplace_back(std::move(category), std::move(message));
        write_progress_locked();
        render_locked();
    }

    /// Marks one pass complete and writes its final progress snapshot.
    /// @param status Final state such as completed, completed_with_tolerated_errors, or failed.
    /// @param message Short terminal explanation shown beside the final state.
    /// @param context Final analysis context used for aggregate artifact counts.
    /// @param oracle Optional oracle state used for final exact/missing counts.
    /// @param elapsed Actual wall-clock duration measured by the runner.
    void finish_run(std::string status, std::string message, const AnalysisContext& context,
                    const OracleIndex* oracle, std::chrono::steady_clock::duration elapsed) {
        stop_renderer();
        std::scoped_lock lock{mutex_};
        update_active_analyzer_elapsed_locked();
        status_ = std::move(status);
        stage_ = status_ == "failed" ? "failed" : "complete";
        message_ = std::move(message);
        elapsed_milliseconds_ =
            static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
        artifact_counts_ = collect_artifact_counts(context);
        if (oracle != nullptr) {
            update_oracle_counts_locked(*oracle);
            sync_oracle_errors_locked(*oracle);
        }
        append_progress_event_locked(stage_, message_, std::nullopt);
        write_progress_locked();
        render_locked();
    }

    /// Marks a pass as failed when PE loading or context construction failed before artifacts existed.
    /// @param message Setup failure explanation shown in the terminal and progress JSON.
    /// @param elapsed Wall-clock duration from pass start through the setup failure.
    void fail_without_context(std::string message, std::chrono::steady_clock::duration elapsed) {
        stop_renderer();
        std::scoped_lock lock{mutex_};
        status_ = "failed";
        stage_ = "failed";
        message_ = std::move(message);
        elapsed_milliseconds_ =
            static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
        append_progress_event_locked(stage_, message_, std::nullopt);
        write_progress_locked();
        render_locked();
    }

    /// Persists a bounded failure summary and terminates when an analyzer ignores cooperative cancellation.
    /// @param message Diagnostic explaining that the bounded cancellation grace expired.
    /// @remarks This method is called from the watchdog while analyzer code and the renderer may still be running.
    /// It deliberately avoids `mutex_`: a non-cooperative analyzer can hold that lock indirectly through a progress
    /// callback, so waiting for it would defeat the wall-clock cap. The last detailed progress snapshot remains on
    /// disk; this compact summary records the timeout outcome without racing mutable monitor state.
    [[noreturn]] void force_timeout_and_exit(std::string message) noexcept {
        try {
            write_forced_timeout_summary(message);
            std::cerr << "FAILED: " << message << '\n';
            std::cerr.flush();
        } catch (...) {
            std::cerr << "FAILED: Analyzer CLI exceeded its 50-minute limit and could not finish cancellation.\n";
            std::cerr.flush();
        }
        std::_Exit(1);
    }

private:
    /// Detects an interactive console and enables UTF-8 plus ANSI cursor control where supported.
    /// @return True when stdout is an attached terminal capable of refreshing a screen.
    [[nodiscard]] static bool detect_interactive_console() noexcept {
#if defined(_WIN32)
        const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode{};
        if (output == INVALID_HANDLE_VALUE || output == nullptr || !GetConsoleMode(output, &mode)) {
            return false;
        }
        SetConsoleOutputCP(CP_UTF8);
        static_cast<void>(SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING));
        return true;
#else
        return ::isatty(STDOUT_FILENO) != 0;
#endif
    }

    /// Produces a timestamp with UTC offset suitable for the progress JSON schema.
    /// @return Current UTC wall-clock time in ISO-8601 form.
    [[nodiscard]] static std::string timestamp_utc() {
        const auto now = std::chrono::system_clock::now();
        const auto seconds = std::chrono::time_point_cast<std::chrono::seconds>(now);
        const auto fraction = std::chrono::duration_cast<std::chrono::milliseconds>(now - seconds).count();
        const auto calendar = std::chrono::floor<std::chrono::days>(seconds);
        const std::chrono::year_month_day date{calendar};
        const std::chrono::hh_mm_ss time{seconds - calendar};
        std::ostringstream output;
        output << std::setfill('0') << std::setw(4) << static_cast<int>(date.year()) << '-'
               << std::setw(2) << static_cast<unsigned>(date.month()) << '-'
               << std::setw(2) << static_cast<unsigned>(date.day()) << 'T' << std::setw(2) << time.hours().count()
               << ':' << std::setw(2) << time.minutes().count() << ':' << std::setw(2) << time.seconds().count()
               << '.' << std::setw(3) << fraction << 'Z';
        return output.str();
    }

    /// Formats an address with a lowercase hexadecimal prefix for event records.
    /// @param address Program address to format.
    /// @return Hexadecimal address string.
    [[nodiscard]] static std::string address_text(Address address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::nouppercase << address;
        return output.str();
    }

    /// Encodes one committed reference with enough provenance to explain an address-table or string candidate.
    /// @param reference Source-to-destination relation selected by the configured trace target.
    /// @return Bounded JSON fields describing endpoints, classification, provenance, and optional edge metadata.
    [[nodiscard]] static nlohmann::json reference_trace_json(const Reference& reference) {
        nlohmann::json encoded{
            {"source", address_text(reference.source)},
            {"target", address_text(reference.target)},
            {"kind", std::string{trace_reference_kind_label(reference.kind)}},
            {"access", std::string{trace_reference_access_label(reference.access)}},
            {"analysis_source", reference.analysis_source},
            {"added_sequence", reference.reference_added_sequence},
            {"flow_override", std::string{trace_flow_override_label(reference.flow_override)}},
        };
        if (reference.operand_index) {
            encoded["operand_index"] = *reference.operand_index;
        }
        if (reference.stack_offset) {
            encoded["stack_offset"] = *reference.stack_offset;
        }
        if (reference.fallthrough) {
            encoded["fallthrough"] = address_text(*reference.fallthrough);
        }
        if (reference.flow_original_kind) {
            encoded["original_kind"] = std::string{trace_reference_kind_label(*reference.flow_original_kind)};
        }
        if (reference.flow_original_fallthrough) {
            encoded["original_fallthrough"] = address_text(*reference.flow_original_fallthrough);
        }
        return encoded;
    }

    /// Finds the Listing data CodeUnit covering a diagnostic address and describes it without copying its content.
    /// @param context Analysis state whose ordered data map contains native Listing data objects.
    /// @param address Exact address whose owning CodeUnit is requested; it may be an interior byte.
    /// @return Bounded datatype and ownership metadata, or no value when the byte is not covered by data.
    [[nodiscard]] static std::optional<nlohmann::json> data_object_trace_json(const AnalysisContext& context,
                                                                               Address address) {
        auto item = context.data().upper_bound(address);
        if (item == context.data().begin()) {
            return std::nullopt;
        }
        --item;
        const DataObject& object = item->second;
        const Address length = static_cast<Address>(object.size);
        if (length == 0U || length - 1U > std::numeric_limits<Address>::max() - object.address ||
            address > object.address + length - 1U) {
            return std::nullopt;
        }
        nlohmann::json encoded{{"start", address_text(object.address)},
                              {"size", object.size},
                              {"type", object.type},
                              {"read_only", object.read_only},
                              {"alignment", object.alignment},
                              {"string_data", object.string_data},
                              {"character_width", object.character_width}};
        if (object.referenced_address) {
            encoded["referenced_address"] = address_text(*object.referenced_address);
        }
        return encoded;
    }

    /// Returns a stable name for function mutation events stored in the progress JSON.
    /// @param kind Event kind emitted by AnalysisContext.
    /// @return Function event name, or unknown when the event is outside the function lifecycle.
    [[nodiscard]] static std::string_view event_kind_name(EventKind kind) noexcept {
        switch (kind) {
            case EventKind::memory_added: return "memory_added";
            case EventKind::external_added: return "external_added";
            case EventKind::external_changed: return "external_changed";
            case EventKind::external_entry_added: return "external_entry_added";
            case EventKind::code_added: return "code_added";
            case EventKind::data_added: return "data_added";
            case EventKind::data_archive_added: return "data_archive_added";
            case EventKind::address_table_added: return "address_table_added";
            case EventKind::embedded_media_added: return "embedded_media_added";
            case EventKind::symbol_added: return "symbol_added";
            case EventKind::pdb_symbol_added: return "pdb_symbol_added";
            case EventKind::pdb_type_added: return "pdb_type_added";
            case EventKind::reference_added: return "reference_added";
            case EventKind::function_added: return "function_added";
            case EventKind::function_changed: return "function_changed";
            case EventKind::function_body_changed: return "function_body_changed";
            case EventKind::flow_changed: return "flow_changed";
            case EventKind::constant_added: return "constant_added";
            case EventKind::function_name_changed: return "function_name_changed";
            default: return "other";
        }
    }

    /// Converts analyzer lifecycle values into stable JSON state names.
    /// @param state Current analyzer state from the scheduler snapshot.
    /// @return Lowercase stable state value.
    [[nodiscard]] static std::string_view analyzer_state_name(AnalyzerProgressState state) noexcept {
        switch (state) {
            case AnalyzerProgressState::pending: return "pending";
            case AnalyzerProgressState::running: return "running";
            case AnalyzerProgressState::completed: return "completed";
            case AnalyzerProgressState::skipped: return "skipped";
            case AnalyzerProgressState::disabled: return "disabled";
            case AnalyzerProgressState::failed: return "failed";
        }
        return "unknown";
    }

    /// Counts current artifact collections without copying their contents into the progress report.
    /// @param context Analysis context whose aggregate entity sizes are measured.
    /// @return Named artifact cardinalities for the progress file and dashboard.
    [[nodiscard]] static std::map<std::string, std::size_t, std::less<>>
    collect_artifact_counts(const AnalysisContext& context) {
        const auto& statistics = context.artifact_statistics();
        return {
            {"instructions", context.instructions().size()},
            {"functions", context.functions().size()},
            {"references", context.references().size()},
            {"data_items", context.data().size()},
            {"strings", context.strings().size()},
            {"symbols", context.symbols().size()},
            {"stack_variables", statistics.stack_variables},
            {"constants", context.constant_facts().size()},
            {"bookmarks", context.bookmarks().size()},
            {"address_tables", context.address_tables().size()},
            {"embedded_media", context.embedded_media().size()},
            {"pdb_symbols", context.pdb_symbols().size()},
            {"pdb_types", context.pdb_types().size()},
            {"external_entries", context.external_entries().size()},
            {"function_candidate_proposals", context.function_candidate_proposal_count()},
        };
    }

    /// Converts scheduler progress rows into JSON objects containing stage timing and net entity deltas.
    /// @return JSON array that describes all registered analyzer rows in the latest scheduler snapshot.
    [[nodiscard]] nlohmann::json analyzer_rows_json() const {
        nlohmann::json rows = nlohmann::json::array();
        for (const auto& analyzer : analyzer_rows_) {
            const auto& delta = analyzer.entity_delta;
            rows.push_back({
                {"id", analyzer.id},
                {"name", analyzer.name},
                {"state", analyzer_state_name(analyzer.state)},
                {"invocation_count", analyzer.invocation_count},
                {"elapsed_microseconds", analyzer.elapsed_microseconds},
                {"input_event_count", analyzer.input_event_count},
                {"input_address_count", analyzer.input_address_count},
                {"emitted_event_count", analyzer.emitted_event_count},
                {"entity_delta", {
                    {"instructions", delta.instructions},
                    {"functions", delta.functions},
                    {"references", delta.references},
                    {"data_items", delta.data_items},
                    {"symbols", delta.symbols},
                    {"stack_variables", delta.stack_variables},
                    {"constants", delta.constants},
                    {"bookmarks", delta.bookmarks},
                    {"address_tables", delta.address_tables},
                    {"embedded_media", delta.embedded_media},
                    {"pdb_symbols", delta.pdb_symbols},
                    {"pdb_types", delta.pdb_types},
                    {"data_archives", delta.data_archives},
                    {"external_entries", delta.external_entries},
                    {"strings", delta.strings},
                    {"function_start_candidates", delta.function_start_candidates},
                    {"function_candidate_proposals", delta.function_candidate_proposals},
                }},
                {"detail", analyzer.detail},
            });
        }
        return rows;
    }

    /// Keeps analyzer wall time visible while manager callbacks are still running.
    /// @remarks Native elapsed values cover scheduled callback time; this adds the current live interval and retains
    /// completed live intervals so dashboard and JSON rows never display a misleading zero for active analyzers.
    void update_active_analyzer_elapsed_locked() {
        const auto now = std::chrono::steady_clock::now();
        for (auto& analyzer : analyzer_rows_) {
            auto active = active_analyzer_started_at_.find(analyzer.id);
            auto& accumulated = analyzer_wall_elapsed_microseconds_[analyzer.id];
            if (analyzer.state == AnalyzerProgressState::running) {
                if (active == active_analyzer_started_at_.end()) {
                    active = active_analyzer_started_at_.emplace(analyzer.id, now).first;
                }
                const auto live_elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - active->second);
                const auto wall_elapsed = accumulated + static_cast<std::uint64_t>(live_elapsed.count());
                analyzer.elapsed_microseconds = std::max(analyzer.elapsed_microseconds, wall_elapsed);
                continue;
            }
            if (active != active_analyzer_started_at_.end()) {
                const auto completed_interval =
                    std::chrono::duration_cast<std::chrono::microseconds>(now - active->second);
                accumulated += static_cast<std::uint64_t>(completed_interval.count());
                active_analyzer_started_at_.erase(active);
            }
            analyzer.elapsed_microseconds = std::max(analyzer.elapsed_microseconds, accumulated);
        }
    }

    /// Refreshes oracle counters and retains new mismatch diagnostics.
    /// @param context Current analysis context.
    /// @param oracle Active per-pass oracle index.
    void update_oracle_counts_locked(const OracleIndex& oracle) {
        oracle_expected_count_ = oracle.expected_count();
        oracle_allowed_errors_ = oracle.allowed_errors();
        oracle_error_count_ = oracle.error_count();
        const auto counts = oracle.progress_counts();
        oracle_exact_count_ = counts[0];
        oracle_provisional_count_ = counts[1];
        // OracleIndex orders these cached counts as exact, provisional, body mismatch, then unseen.
        oracle_body_mismatch_count_ = counts[2];
        oracle_no_return_mismatch_count_ = oracle.no_return_mismatch_count();
        oracle_call_fixup_mismatch_count_ = oracle.call_fixup_mismatch_count();
        oracle_missing_count_ = counts[3];
    }

    /// Copies newly observed oracle diagnostics into the progress document exactly once.
    /// @param oracle Active per-pass oracle index that owns mismatch messages.
    void sync_oracle_errors_locked(const OracleIndex& oracle) {
        const auto& oracle_errors = oracle.errors();
        while (oracle_reported_errors_ < oracle_errors.size()) {
            errors_.emplace_back("oracle", oracle_errors[oracle_reported_errors_]);
            ++oracle_reported_errors_;
        }
    }

    /// Appends a progress history item and keeps the file bounded during noisy repeated updates.
    /// @param stage Stable stage key for the progress event.
    /// @param message User-facing description of the stage transition.
    /// @param analyzer Optional stable ID of the active analyzer.
    void append_progress_event_locked(std::string_view stage, std::string_view message,
                                      const std::optional<std::string>& analyzer) {
        nlohmann::json event{
            {"time_utc", timestamp_utc()},
            {"run", run_index_},
            {"stage", stage},
            {"message", message},
            {"active_analyzer", analyzer ? nlohmann::json{*analyzer} : nlohmann::json{nullptr}},
        };
        append_history_locked(progress_history_, std::move(event));
    }

    /// Remembers one unique trace state while ignoring the callback sequence that changes on identical replays.
    /// @param phase Address-scoped trace snapshot emitted by an analyzer.
    /// @return True for a new state; false when an identical state was already retained this pass.
    bool remember_trace_checkpoint_locked(std::string_view phase) {
        std::string key{phase};
        constexpr std::string_view sequence_marker{"callback-seq="};
        const auto sequence_position = key.find(sequence_marker);
        if (sequence_position != std::string::npos) {
            const auto value_start = sequence_position + sequence_marker.size();
            const auto value_end = key.find(' ', value_start);
            const auto end = value_end == std::string::npos ? key.size() : value_end;
            key.replace(sequence_position, end - sequence_position, "callback-seq=*");
        }
        if (trace_checkpoint_keys_.contains(key)) {
            return false;
        }
        constexpr std::size_t maximum_trace_checkpoint_keys = 5000U;
        if (trace_checkpoint_key_order_.size() >= maximum_trace_checkpoint_keys) {
            trace_checkpoint_keys_.erase(trace_checkpoint_key_order_.front());
            trace_checkpoint_key_order_.pop_front();
        }
        trace_checkpoint_key_order_.push_back(key);
        trace_checkpoint_keys_.insert(std::move(key));
        return true;
    }

    /// Adds one structured event to bounded history while counting discarded oldest entries.
    /// @param history JSON history collection to update.
    /// @param item Complete JSON object retained for the next progress-file serialization.
    void append_history_locked(std::deque<nlohmann::json>& history, nlohmann::json item) {
        constexpr std::size_t maximum_history_entries = 5000U;
        if (history.size() >= maximum_history_entries) {
            // Drop the oldest bounded-history entry in constant time instead of shifting thousands of strings.
            history.pop_front();
            ++dropped_history_count_;
        }
        history.push_back(std::move(item));
    }

    /// Updates elapsed time from the current pass start time.
    void update_elapsed_locked() {
        if (run_started_ != std::chrono::steady_clock::time_point{}) {
            elapsed_milliseconds_ = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - run_started_).count());
        }
    }

    /// Flushes oracle progress only when the last disk write is old or the current check failed.
    /// @param urgent True when an oracle mismatch exceeded its allowance and must be visible immediately.
    void write_progress_throttled_locked(bool urgent) noexcept {
        const auto now = std::chrono::steady_clock::now();
        // Full-history JSON snapshots are limited to five seconds while the dashboard remains responsive at 1 Hz.
        // Error-budget failures still bypass the interval so an urgent stop is recorded immediately.
        constexpr auto minimum_interval = std::chrono::seconds{5};
        if (urgent || !has_written_progress_ || now - last_progress_write_ >= minimum_interval) {
            write_progress_locked();
        }
    }

    /// Writes a compact failed benchmark summary without touching monitor state owned by the analysis thread.
    /// @param diagnostic Human-readable timeout reason also stored in the error list.
    /// @remarks The in-progress JSON snapshot still contains detailed counts and timing as of its last checkpoint.
    /// This summary intentionally uses null for live values that cannot be read safely during forced termination.
    void write_forced_timeout_summary(std::string_view diagnostic) const {
        const auto parent = summary_path_.parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
        const auto bounded_elapsed = analysis_time_limit_ +
                                     analysis_result_finalization_grace_duration +
                                     analysis_cancellation_grace_duration;
        const nlohmann::json diagnostics = nlohmann::json::array({
            {{"category", "timeout"}, {"message", diagnostic}},
        });
        const nlohmann::json oracle_summary{
            {"enabled", oracle_enabled_},
            {"expected_functions", nullptr},
            {"allowed_errors", oracle_allowed_errors_},
            {"errors_detected", nullptr},
            {"require_all_functions", oracle_required_},
            {"exact_functions", nullptr},
            {"provisional_functions", nullptr},
            {"body_mismatch_functions", nullptr},
            {"no_return_mismatch_functions", nullptr},
            {"call_fixup_mismatch_functions", nullptr},
            {"missing_or_pending_functions", nullptr},
        };
        const nlohmann::json strings_oracle_summary{
            {"enabled", !strings_oracle_path_.empty()},
            {"oracle_path", strings_oracle_path_.empty() ? nlohmann::json(nullptr)
                                                          : nlohmann::json(strings_oracle_path_)},
            {"comparison_complete", false},
            {"exact", false},
            {"mismatch_count", nullptr},
        };
        const nlohmann::json run{
            {"run", run_index_},
            {"status", "failed"},
            {"started_at_utc", run_started_at_utc_},
            {"elapsed_milliseconds", bounded_elapsed.count()},
            {"analysis_time_limit_milliseconds", analysis_time_limit_.count()},
            {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
            {"timed_out", true},
            {"analysis_completed", false},
            {"cancelled", true},
            {"executed_analyzer_count", nullptr},
            {"executed_analyzers", nlohmann::json::array()},
            {"artifacts", nullptr},
            {"oracle", oracle_summary},
            {"strings_oracle", strings_oracle_summary},
            {"disassembly_work", nullptr},
            {"analyzer_work", nullptr},
            {"analyzers", nlohmann::json::array()},
            {"errors", diagnostics},
        };
        const nlohmann::json summary{
            {"schema_version", 1},
            {"status", "failed"},
            {"started_at_utc", run_started_at_utc_},
            {"finished_at_utc", timestamp_utc()},
            {"elapsed_milliseconds", bounded_elapsed.count()},
            {"target_executable", target_path_},
            {"configuration", configuration_path_},
            {"profile", profile_name_},
            {"oracle", {
                {"enabled", oracle_enabled_},
                {"path", oracle_path_},
                {"allowed_errors_per_run", oracle_allowed_errors_},
                {"require_all_functions", oracle_required_},
            }},
            {"repeat_count_requested", run_count_},
            {"completed_run_count", 1U},
            {"analysis_limits", {
                {"maximum_analysis_time_milliseconds", analysis_time_limit_.count()},
                {"result_finalization_grace_milliseconds", analysis_result_finalization_grace_duration.count()},
                {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
                {"maximum_disassembly_instructions", maximum_disassembly_instructions_},
                {"maximum_events", maximum_events_},
            }},
            {"runs", nlohmann::json::array({run})},
            {"analyzer_averages", nlohmann::json::array()},
            {"average_artifact_counts", nlohmann::json::object()},
            {"strings_oracle", strings_oracle_summary},
        };
        std::ofstream output(summary_path_, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not write timeout summary JSON.");
        }
        output << summary.dump(0) << '\n';
        if (!output) {
            throw std::runtime_error("Timeout summary JSON write was incomplete.");
        }
    }

    /// Rewrites the progress document using current aggregate state and event history.
    void write_progress_locked() noexcept {
        try {
            const auto parent = progress_path_.parent_path();
            if (!parent.empty()) {
                std::filesystem::create_directories(parent);
            }
            nlohmann::json artifacts = nlohmann::json::object();
            for (const auto& [name, count] : artifact_counts_) {
                artifacts[name] = count;
            }
            nlohmann::json progress_events = nlohmann::json::array();
            for (const auto& event : progress_history_) {
                progress_events.push_back(event);
            }
            nlohmann::json function_events = nlohmann::json::array();
            for (const auto& event : function_event_history_) {
                function_events.push_back(event);
            }
            nlohmann::json trace_events = nlohmann::json::array();
            for (const auto& event : trace_event_history_) {
                trace_events.push_back(event);
            }
            nlohmann::json errors = nlohmann::json::array();
            for (const auto& [category, message] : errors_) {
                errors.push_back({{"category", category}, {"message", message}});
            }
            nlohmann::json active_work = nullptr;
            if (analyzer_work_progress_) {
                const auto& work = *analyzer_work_progress_;
                active_work = {
                    {"analyzer", work.analyzer},
                    {"phase", work.phase},
                    {"completed", work.completed},
                    {"total", work.total},
                    {"instructions_examined", work.instructions_examined},
                    {"references_examined", work.references_examined},
                    {"functions_examined", work.functions_examined},
                    {"is_final", work.is_final},
                };
            } else if (disassembly_progress_) {
                const auto& work = *disassembly_progress_;
                const auto instruction_count = artifact_counts_.find("instructions");
                active_work = {
                    {"analyzer", "Disassemble Entry Points"},
                    {"seed_index", work.seeds_completed},
                    {"seed_count", work.seed_count},
                    {"reused_seed_flows", work.reused_seed_flows},
                    {"seeds_with_new_instructions", work.seeds_with_new_instructions},
                    {"current_seed", address_text(work.current_seed)},
                    {"flow_addresses_examined", work.addresses_examined},
                    {"current_seed_flow_addresses_examined", work.current_seed_addresses_examined},
                    {"current_seed_instructions_decoded", work.current_seed_instructions_decoded},
                    {"pending_worklist_addresses", work.pending_addresses},
                    {"instructions_in_context", instruction_count == artifact_counts_.end()
                                                        ? 0U
                                                        : instruction_count->second},
                    {"time_limit_milliseconds", analysis_time_limit_.count()},
                    {"result_finalization_grace_milliseconds", analysis_result_finalization_grace_duration.count()},
                    {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
                };
            }
            const nlohmann::json document{
                {"schema_version", 1},
                {"updated_at_utc", timestamp_utc()},
                {"run", run_index_},
                {"run_count", run_count_},
                {"status", status_},
                {"target_executable", target_path_},
                {"configuration", configuration_path_},
                {"profile", profile_name_},
                {"stage", stage_},
                {"message", message_},
                {"elapsed_milliseconds", elapsed_milliseconds_},
                {"analysis_time_limit_milliseconds", analysis_time_limit_.count()},
                {"result_finalization_grace_milliseconds", analysis_result_finalization_grace_duration.count()},
                {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
                {"active_work", std::move(active_work)},
                {"analyzer_phase_cache", analyzer_phase_cache_},
                {"artifacts", std::move(artifacts)},
                {"analyzers", analyzer_rows_json()},
                {"oracle", {
                    {"enabled", oracle_enabled_},
                    {"path", oracle_path_},
                    {"expected_functions", oracle_expected_count_},
                    {"exact_functions", oracle_exact_count_},
                    {"provisional_functions", oracle_provisional_count_},
                    {"body_mismatch_functions", oracle_body_mismatch_count_},
                    {"no_return_mismatch_functions", oracle_no_return_mismatch_count_},
                    {"call_fixup_mismatch_functions", oracle_call_fixup_mismatch_count_},
                    {"missing_or_pending_functions", oracle_missing_count_},
                    {"errors_detected", oracle_error_count_},
                    {"allowed_errors", oracle_allowed_errors_},
                    {"require_all_functions", oracle_required_},
                }},
                {"strings_oracle", strings_oracle_summary_},
                {"errors", std::move(errors)},
                {"progress_history", std::move(progress_events)},
                {"function_event_history", std::move(function_events)},
                {"trace_events", std::move(trace_events)},
                {"dropped_history_event_count", dropped_history_count_},
            };
            // Keep the temporary beside the destination so replacement stays on one volume and readers see a whole
            // previous or next snapshot instead of a truncated file.
            auto temporary_path = progress_path_;
            temporary_path += ".tmp";
            std::ofstream output(temporary_path, std::ios::binary | std::ios::trunc);
            if (!output) {
                if (!progress_write_failed_) {
                    std::cerr << "WARNING: Could not write progress JSON to " << temporary_path.string() << ".\n";
                    progress_write_failed_ = true;
                }
                return;
            }
            output << document.dump(0) << '\n';
            output.flush();
            if (!output) {
                if (!progress_write_failed_) {
                    std::cerr << "WARNING: Progress JSON write was incomplete at " << temporary_path.string()
                              << ".\n";
                    progress_write_failed_ = true;
                }
                return;
            }
            output.close();
            if (!output) {
                if (!progress_write_failed_) {
                    std::cerr << "WARNING: Progress JSON could not be closed at " << temporary_path.string() << ".\n";
                    progress_write_failed_ = true;
                }
                return;
            }
            std::error_code replace_error;
            std::filesystem::rename(temporary_path, progress_path_, replace_error);
            if (replace_error) {
                if (!progress_write_failed_) {
                    std::cerr << "WARNING: Could not atomically replace progress JSON at " << progress_path_.string()
                              << ": " << replace_error.message() << ".\n";
                    progress_write_failed_ = true;
                }
                return;
            }
            if (output) {
                last_progress_write_ = std::chrono::steady_clock::now();
                has_written_progress_ = true;
            }
        } catch (const std::exception& error) {
            if (!progress_write_failed_) {
                std::cerr << "WARNING: Progress JSON update failed: " << error.what() << '\n';
                progress_write_failed_ = true;
            }
        }
    }

    /// Draws one complete dashboard frame or a plain progress line when output is redirected.
    void render_locked() const {
        if (!dashboard_enabled_) {
            return;
        }
        if (!interactive_console_) {
            std::cout << "[run " << run_index_ << '/' << run_count_ << "] " << stage_ << " | " << message_
                      << " | " << format_duration(elapsed_milliseconds_);
            if (analyzer_phase_cache_.value("enabled", false)) {
                std::cout << " | cache " << analyzer_phase_cache_.value("state", std::string{"active"})
                          << " / " << analyzer_phase_cache_.value("cacheable_invocation_count", 0U) << " calls";
            }
            std::cout << '\n';
            std::cout.flush();
            return;
        }

        // ANSI clear-and-home keeps the dashboard in one terminal viewport instead of appending noisy log lines.
        std::cout << "\x1b[0J\x1b[H";
        std::cout << "╭─ RECODE ANALYZER LAB ─────────────────────────────────────────────────────────╮\n";
        std::cout << "│ Pass " << run_index_ << '/' << run_count_ << "   " << std::left << std::setw(12) << status_
                  << "   elapsed " << format_duration(elapsed_milliseconds_) << " / "
                  << (analysis_time_limit_ == std::chrono::milliseconds::zero()
                          ? std::string{"unbounded"}
                          : format_duration(static_cast<std::uint64_t>(analysis_time_limit_.count())))
                  << '\n';
        std::cout << "│ Profile: " << profile_name_ << '\n';
        std::cout << "│ Target:  " << target_path_ << '\n';
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤\n";
        const std::size_t completed = static_cast<std::size_t>(std::ranges::count_if(
            analyzer_rows_, [](const AnalyzerProgressEntry& row) {
                return row.state == AnalyzerProgressState::completed;
            }));
        const std::size_t total = static_cast<std::size_t>(std::ranges::count_if(
            analyzer_rows_, [](const AnalyzerProgressEntry& row) {
                return row.state != AnalyzerProgressState::disabled;
            }));
        constexpr std::size_t bar_width = 26U;
        const std::size_t filled = total == 0U ? 0U : std::min(bar_width, completed * bar_width / total);
        std::cout << "│ Pipeline [" << std::string(filled, '#') << std::string(bar_width - filled, '-')
                  << "] " << completed << '/' << total << " analyzers completed\n";
        std::cout << "│ Stage: " << message_ << '\n';
        std::cout << "├─ ENTITY COUNTS ──────────────────────────────────────────────────────────────┤\n";
        print_artifact_line("instructions", "functions", "references", "data_items");
        print_artifact_line("strings", "symbols", "stack_variables", "function_candidate_proposals");
        if (disassembly_progress_) {
            const auto& work = *disassembly_progress_;
            std::cout << "│ DISASSEMBLY  seeds " << work.seeds_completed << '/' << work.seed_count
                      << "   cached " << work.reused_seed_flows << "   new-flow seeds "
                      << work.seeds_with_new_instructions
                      << "   flow addresses " << work.addresses_examined << "   current seed "
                      << address_text(work.current_seed) << "   pending " << work.pending_addresses << '\n';
        }
        if (analyzer_work_progress_) {
            const auto& work = *analyzer_work_progress_;
            std::cout << "│ ANALYZER WORK " << work.analyzer << " | " << work.phase << " | " << work.completed;
            if (work.total != 0U) {
                std::cout << '/' << work.total;
            }
            std::cout << " | refs " << work.references_examined << " | instructions "
                      << work.instructions_examined << " | functions " << work.functions_examined << '\n';
        }
        std::cout << "├─ ANALYZER LEDGER ────────────────────────────────────────────────────────────┤\n";
        std::vector<const AnalyzerProgressEntry*> rows;
        rows.reserve(analyzer_rows_.size());
        for (const auto& row : analyzer_rows_) {
            rows.push_back(std::addressof(row));
        }
        std::ranges::stable_sort(rows, [](const auto* left, const auto* right) {
            const auto rank = [](AnalyzerProgressState state) {
                switch (state) {
                    case AnalyzerProgressState::running: return 0;
                    case AnalyzerProgressState::failed: return 1;
                    case AnalyzerProgressState::completed: return 2;
                    case AnalyzerProgressState::pending: return 3;
                    case AnalyzerProgressState::skipped: return 4;
                    case AnalyzerProgressState::disabled: return 5;
                }
                return 6;
            };
            return rank(left->state) < rank(right->state);
        });
        constexpr std::size_t visible_rows = 6U;
        for (std::size_t index = 0; index < std::min(visible_rows, rows.size()); ++index) {
            const auto& row = *rows[index];
            std::string_view marker = "WAIT";
            if (row.state == AnalyzerProgressState::running) marker = "RUN ";
            else if (row.state == AnalyzerProgressState::completed) marker = "DONE";
            else if (row.state == AnalyzerProgressState::skipped) marker = "SKIP";
            else if (row.state == AnalyzerProgressState::disabled) marker = "OFF ";
            else if (row.state == AnalyzerProgressState::failed) marker = "FAIL";
            std::cout << "│ " << marker << "  " << std::left << std::setw(38) << row.name.substr(0, 38)
                      << "  calls " << std::right << std::setw(4) << row.invocation_count
                      << "  " << format_duration(row.elapsed_microseconds / 1000U) << '\n';
        }
        if (rows.size() > visible_rows) {
            std::cout << "│ ... " << (rows.size() - visible_rows)
                      << " more analyzer rows are recorded in the progress JSON\n";
        }
        if (oracle_enabled_) {
            std::cout << "├─ ORACLE ─────────────────────────────────────────────────────────────────────┤\n";
            std::cout << "│ exact " << oracle_exact_count_ << "   provisional " << oracle_provisional_count_
                      << "   body drift " << oracle_body_mismatch_count_
                      << "   no-return drift " << oracle_no_return_mismatch_count_
                      << "   call-fixup drift " << oracle_call_fixup_mismatch_count_
                      << "   missing " << oracle_missing_count_
                      << "   errors " << oracle_error_count_ << '/'
                      // The sentinel means unlimited, so avoid wrapping its raw integer in the dashboard.
                      << (oracle_allowed_errors_ == std::numeric_limits<std::size_t>::max()
                              ? "unlimited"
                              : std::to_string(oracle_allowed_errors_))
                      << " allowed\n";
        }
        if (!strings_oracle_path_.empty()) {
            if (strings_oracle_summary_.is_object()) {
                const auto expected = strings_oracle_summary_.value("expected_delta_count", 0U);
                const auto matched = strings_oracle_summary_.value("matched_added_or_changed_strings", 0U);
                const auto mismatches = strings_oracle_summary_.value("mismatch_count", 0U);
                std::cout << "│ STRING ORACLE " << matched << '/' << expected << " matched   " << mismatches
                          << " mismatches   "
                          << (strings_oracle_summary_.value("comparison_complete", false) ? "complete" : "live")
                          << '\n';
                const auto final_inventory =
                    strings_oracle_summary_.value("final_inventory", nlohmann::json::object());
                if (final_inventory.value("comparison_complete", false)) {
                    std::cout << "  FINAL STRINGS: native "
                              << final_inventory.value("native_defined_strings", 0U) << " / Ghidra "
                              << final_inventory.value("ghidra_defined_strings", 0U) << "; analyzer mismatches "
                              << final_inventory.value("analyzer_output_mismatch_count", 0U) << "; baseline differences "
                              << final_inventory.value("baseline_mismatch_count", 0U) << '\n';
                } else {
                    std::cout << "  FINAL STRINGS: inventory reconciliation pending\n";
                }
            } else {
                std::cout << "│ STRING ORACLE loading inventory\n";
            }
        }
        std::cout << "├──────────────────────────────────────────────────────────────────────────────┤\n";
        if (!errors_.empty()) {
            const auto first_visible = errors_.size() > 2U ? errors_.size() - 2U : 0U;
            for (std::size_t index = first_visible; index < errors_.size(); ++index) {
                std::cout << "│ ERROR [" << errors_[index].first << "] " << errors_[index].second << '\n';
            }
        }
        std::cout << "╰──────────────────────────────────────────────────────────────────────────────╯\n";
        std::cout.flush();
    }

    /// Prints four selected artifact counts on one compact dashboard row.
    /// @param first First artifact key to display.
    /// @param second Second artifact key to display.
    /// @param third Third artifact key to display.
    /// @param fourth Fourth artifact key to display.
    void print_artifact_line(std::string_view first, std::string_view second, std::string_view third,
                             std::string_view fourth) const {
        std::cout << "│ ";
        for (const auto key : {first, second, third, fourth}) {
            const auto found = artifact_counts_.find(key);
            const auto count = found == artifact_counts_.end() ? 0U : found->second;
            std::cout << key << ' ' << count << "   ";
        }
        std::cout << '\n';
    }

    /// Formats a non-negative millisecond value as HH:MM:SS.mmm.
    /// @param milliseconds Duration converted from the run clock or analyzer microseconds.
    /// @return Fixed-width human-readable time string.
    [[nodiscard]] static std::string format_duration(std::uint64_t milliseconds) {
        const auto hours = milliseconds / 3600000U;
        const auto minutes = (milliseconds / 60000U) % 60U;
        const auto seconds = (milliseconds / 1000U) % 60U;
        const auto remainder = milliseconds % 1000U;
        std::ostringstream output;
        output << std::setfill('0') << std::setw(2) << hours << ':' << std::setw(2) << minutes << ':'
               << std::setw(2) << seconds << '.' << std::setw(3) << remainder;
        return output.str();
    }

    /// Refreshes elapsed time and the live JSON file while a long analyzer callback is running.
    /// @param stop Token requested by the owning monitor when the pass ends or the object is destroyed.
    void render_loop(std::stop_token stop) {
        while (!stop.stop_requested()) {
            // A one-second frame keeps a readable live dashboard without making terminal I/O a hot-loop cost.
            std::this_thread::sleep_for(std::chrono::seconds{1});
            if (stop.stop_requested()) {
                break;
            }
            std::scoped_lock lock{mutex_};
            if (status_ == "running") {
                update_elapsed_locked();
                update_active_analyzer_elapsed_locked();
                // --no-dashboard suppresses only console output; snapshots still advance during silent callbacks.
                if (dashboard_enabled_) {
                    render_locked();
                }
                if (std::chrono::steady_clock::now() - last_progress_write_ >= std::chrono::seconds{5}) {
                    write_progress_locked();
                }
            }
        }
    }

    /// Stops and joins the optional dashboard clock thread without holding its state mutex.
    void stop_renderer() noexcept {
        if (renderer_.joinable()) {
            renderer_.request_stop();
            renderer_.join();
        }
    }

    /// Progress JSON output path supplied by the CLI or selected profile.
    std::filesystem::path progress_path_;
    /// Summary JSON output path used by normal completion and the hard-timeout watchdog.
    std::filesystem::path summary_path_;
    /// Target executable path displayed in the dashboard and JSON metadata.
    std::string target_path_;
    /// Resolved profile path shown for reproducing a benchmark run.
    std::string configuration_path_;
    /// Effective profile name used to interpret analyzer toggles.
    std::string profile_name_;
    /// Oracle path, or an empty string when verification is disabled.
    std::string oracle_path_;
    /// Ghidra string inventory path, or an empty string when entity comparison is disabled.
    std::string strings_oracle_path_;
    /// Latest analyzer rows reported by the manager.
    std::vector<AnalyzerProgressEntry> analyzer_rows_;
    /// Start time of each analyzer callback batch currently active in the scheduler.
    std::map<std::string, std::chrono::steady_clock::time_point, std::less<>> active_analyzer_started_at_;
    /// Completed analyzer wall intervals retained alongside callback-only manager timing.
    std::map<std::string, std::uint64_t, std::less<>> analyzer_wall_elapsed_microseconds_;
    /// Latest live flow counts, retained without copying the context's decoded instruction records.
    std::optional<DisassemblyProgressSnapshot> disassembly_progress_;
    /// Latest internal work checkpoint supplied by the active analyzer callback.
    std::optional<AnalyzerWorkProgressSnapshot> analyzer_work_progress_;
    /// Current aggregate artifact counts, without any artifact payloads.
    std::map<std::string, std::size_t, std::less<>> artifact_counts_;
    /// Structured stage history, capped so repeated analyzer updates stay bounded without reparsing JSON text.
    std::deque<nlohmann::json> progress_history_;
    /// Unique address-scoped trace states retained for the current pass; the key FIFO bounds memory at 5,000 items.
    std::unordered_set<std::string> trace_checkpoint_keys_;
    std::deque<std::string> trace_checkpoint_key_order_;
    /// Structured function-added/function-changed audit events retained for the live progress report.
    std::deque<nlohmann::json> function_event_history_;
    /// Structured instruction/function mutations for only user-selected diagnostic addresses.
    std::deque<nlohmann::json> trace_event_history_;
    /// Entries with a live body candidate, used to record when later analyzer mutations repair it.
    std::set<Address> live_body_candidate_entries_;
    /// Entries with a live no-return candidate, used to record later callback resolution in bounded history.
    std::set<Address> live_no_return_candidate_entries_;
    /// Entries with a live call-fixup candidate, used to record later callback resolution in bounded history.
    std::set<Address> live_call_fixup_candidate_entries_;
    /// Categorized diagnostics written to the progress JSON and dashboard.
    std::vector<std::pair<std::string, std::string>> errors_;
    /// Latest bounded per-address string comparison summary for live progress and timeout reporting.
    nlohmann::json strings_oracle_summary_{nullptr};
    /// Current phase-cache status, key, skipped callback count, and serialization timings.
    nlohmann::json analyzer_phase_cache_{{"enabled", false}, {"state", "disabled"}};
    /// Current user-facing stage message.
    std::string message_{"Preparing analysis"};
    /// Stable stage key from the most recent progress update.
    std::string stage_{"preparing"};
    /// Current pass lifecycle state.
    std::string status_{"preparing"};
    /// Synchronizes manager callbacks, oracle callbacks, and the periodic renderer.
    std::mutex mutex_;
    /// Periodic worker that keeps elapsed time and JSON live, with an optional terminal renderer.
    std::jthread renderer_;
    /// Steady-clock starting point for the current analysis pass.
    std::chrono::steady_clock::time_point run_started_{};
    /// UTC start time stored so an emergency timeout summary remains self-contained.
    std::string run_started_at_utc_;
    /// One-based current pass number.
    std::size_t run_index_{};
    /// Total sequential pass count.
    std::size_t run_count_{};
    /// Current wall-clock elapsed time in milliseconds.
    std::uint64_t elapsed_milliseconds_{};
    /// Last high-frequency analyzer checkpoint published to the JSON history and stage message.
    std::chrono::steady_clock::time_point last_analyzer_work_publish_{};
    /// Expected function count loaded from the oracle.
    std::size_t oracle_expected_count_{};
    /// Exact body matches currently present in the context.
    std::size_t oracle_exact_count_{};
    /// Oracle entries with a body range still growing within expected coverage.
    std::size_t oracle_provisional_count_{};
    /// Oracle entries whose current body differs but may still be repaired before the pass ends.
    std::size_t oracle_body_mismatch_count_{};
    /// Oracle-backed functions whose native no-return property currently differs from the oracle.
    std::size_t oracle_no_return_mismatch_count_{};
    /// Oracle-backed functions whose native compiler-spec call-fixup currently differs from the oracle.
    std::size_t oracle_call_fixup_mismatch_count_{};
    /// Oracle entries not yet seen in the current context.
    std::size_t oracle_missing_count_{};
    /// Mismatch count retained by the active OracleIndex.
    std::size_t oracle_error_count_{};
    /// Number of mismatch messages already copied from the active OracleIndex.
    std::size_t oracle_reported_errors_{};
    /// Number of oldest history entries discarded after the JSON history cap.
    std::size_t dropped_history_count_{};
    /// Per-pass allowed oracle mismatch count.
    std::size_t oracle_allowed_errors_{};
    /// Active per-pass deadline; zero means the watchdog is disabled for this run.
    std::chrono::milliseconds analysis_time_limit_{};
    /// Instruction cap copied for a self-contained forced-timeout summary.
    std::uint64_t maximum_disassembly_instructions_{};
    /// Manager event cap copied for a self-contained forced-timeout summary.
    std::uint64_t maximum_events_{};
    /// Whether oracle checks are active.
    bool oracle_enabled_{};
    /// Whether final verification requires every oracle function to be found.
    bool oracle_required_{};
    /// Whether the refreshed screen is enabled by CLI/profile settings.
    bool dashboard_enabled_{};
    /// Whether stdout is connected to a terminal.
    bool interactive_console_{};
    /// Ensures a file-writing warning is printed only once.
    bool progress_write_failed_{};
    /// Steady-clock time of the most recent successful progress file write.
    std::chrono::steady_clock::time_point last_progress_write_{};
    /// Distinguishes an initial clock value from a successful progress file write.
    bool has_written_progress_{};
};

/// Updates the monitor from one native analyzer scheduler snapshot.
/// @param monitor Monitor that owns progress output.
/// @param progress Snapshot emitted by AutoAnalysisManager.
/// @param context Current context for aggregate entity counts.
/// @param oracle Active oracle index, or null when verification is disabled.
export void publish_progress(ProgressMonitor& monitor, const AnalysisProgressSnapshot& progress,
                             const AnalysisContext& context, const OracleIndex* oracle) {
    monitor.on_progress(progress, context, oracle);
}

} // namespace recode::analyzer::cli
