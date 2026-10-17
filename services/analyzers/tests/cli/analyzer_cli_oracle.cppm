// Module purpose: This module loads Ghidra function reports into an address-indexed oracle and checks function
// mutations synchronously as analyzer events are emitted. It keeps transient body and no-return disagreements visible
// as pending candidates and charges them only if they remain after the analyzer queue reaches its final state.
module;

#include <nlohmann/json.hpp>

export module analyzer_cli_oracle;

import analyzer_context;
import analyzer_types;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer::cli {

// Keep oracle diagnostics on the shared structured telemetry path used by analyzer modules.
namespace telemetry = recode::observability::telemetry;

/// Indexes expected function entries and verifies their inclusive bodies and return classifications during analysis.
class OracleIndex final {
public:
    /// Loads a functions.json oracle and establishes mismatch behavior for one analysis pass.
    /// @param oracle_path Ghidra oracle report containing function entries and body ranges.
    /// @param allowed_errors Number of distinct mismatches tolerated before the manager should stop.
    /// @param require_all_functions True when this pass must finish every oracle body and report every missing entry;
    /// false keeps valid partial bodies provisional for bounded smoke passes.
    /// @throws std::runtime_error When the report is unreadable, malformed, or internally inconsistent.
    OracleIndex(const std::filesystem::path& oracle_path, std::size_t allowed_errors, bool require_all_functions)
        : allowed_errors_(allowed_errors), require_all_functions_(require_all_functions) {
        load(oracle_path);
    }

    /// Checks one committed function event against the indexed oracle state.
    /// @param context Read-only analysis context after the event's mutation committed.
    /// @param mutation One committed function mutation delivered before manager scheduling.
    /// @param originating_analyzer Active scheduler analyzer that caused the synchronous mutation, or a setup label.
    /// @return True while the distinct mismatch count remains within its configured limit.
    /// @remarks Unexpected entries fail immediately. Body-range disagreements remain live candidates because later
    /// analyzers can shrink or rebuild bodies, and no-return flags can be retracted; only candidates that survive final
    /// reconciliation count as errors.
    [[nodiscard]] bool observe(const AnalysisContext& context, const AnalysisMutation& mutation,
                               std::string_view originating_analyzer) {
        if (mutation.removed) {
            // A removed function is no longer a live body mismatch and must not remain in the pending dashboard count.
            pending_body_mismatches_.erase(mutation.address);
            pending_no_return_mismatches_.erase(mutation.address);
            remove_progress_state(mutation.address);
            return within_limit();
        }
        if (mutation.kind != EventKind::function_added && mutation.kind != EventKind::function_changed) {
            return within_limit();
        }
        const Address address = mutation.address;
        const auto* function = context.function_at(address);
        if (function == nullptr) {
            return within_limit();
        }
        const auto expected = functions_by_entry_.find(address);
        if (expected == functions_by_entry_.end()) {
            const std::string_view source = originating_analyzer.empty() ? "analysis_setup" : originating_analyzer;
            record_mismatch("unexpected_entry:" + address_text(address),
                            "Unexpected function entry " + address_text(address) + " was discovered by analyzer '" +
                                std::string{source} + "'.");
            return within_limit();
        }
        // Exact, growing, or cross-owned ranges remain provisional until later analyzers finish their edits.
        const FunctionProgressState progress_state = classify_body_progress(function->body_ranges, expected->second);
        if (progress_state == FunctionProgressState::body_mismatch) {
            // Function mutations are not final: carving and later body rebuilds can repair a temporary overrun.
            pending_body_mismatches_[address] =
                "Function " + address_text(address) + " currently claims body ranges " +
                ranges_text(function->body_ranges) + "; oracle expects " + ranges_text(expected->second) + ".";
        } else {
            pending_body_mismatches_.erase(address);
        }
        if (const auto expected_no_return = no_return_by_entry_.find(address);
            expected_no_return != no_return_by_entry_.end() && function->no_return != expected_no_return->second) {
            const bool first_live_mismatch = !pending_no_return_mismatches_.contains(address);
            pending_no_return_mismatches_[address] =
                no_return_diagnostic(address, function->name, expected_name(address), function->no_return,
                                     expected_no_return->second, "currently");
            if (first_live_mismatch) {
                log_no_return_flow_snapshot(context, *function, expected_no_return->second);
            }
        } else {
            pending_no_return_mismatches_.erase(address);
        }
        set_progress_state(address, progress_state);
        return within_limit();
    }

    /// Reconciles every final function entry and body range with the oracle.
    /// @param context Read-only final analysis context for the current pass.
    /// @return True when the number of distinct mismatches is within the allowed limit.
    /// @remarks Reconciliation is capped at the first mismatch beyond the limit to avoid flooding the console with
    /// hundreds of follow-on differences after the run has already failed.
    [[nodiscard]] bool finalize(const AnalysisContext& context) {
        // Keep callback-maintained totals intact so an early mismatch return still reports the complete live context.
        for (const auto& [entry, function] : context.functions()) {
            const auto expected = functions_by_entry_.find(entry);
            if (expected == functions_by_entry_.end()) {
                record_mismatch("unexpected_entry:" + address_text(entry),
                                "Unexpected function entry " + address_text(entry) + " remains in the final context.");
            } else {
                const FunctionProgressState final_state =
                    classify_body_progress(function.body_ranges, expected->second);
                if (final_state == FunctionProgressState::exact) {
                    pending_body_mismatches_.erase(entry);
                    set_progress_state(entry, FunctionProgressState::exact);
                } else if (!require_all_functions_ && final_state == FunctionProgressState::provisional) {
                    // Bounded passes may never visit seeded functions; a safe subset is incomplete, not a final error.
                    pending_body_mismatches_.erase(entry);
                    set_progress_state(entry, FunctionProgressState::provisional);
                } else {
                    const std::string message = "Function " + address_text(entry) + " finished with body ranges " +
                                                ranges_text(function.body_ranges) + "; oracle expects " +
                                                ranges_text(expected->second) + ". " +
                                                body_boundary_diagnostic(context, function, expected->second);
                    // Preserve detailed final drift while charging only ranges that a complete pass must resolve.
                    pending_body_mismatches_[entry] = message;
                    set_progress_state(entry, FunctionProgressState::body_mismatch);
                    record_mismatch("final_body:" + address_text(entry), message);
                }
                if (const auto expected_no_return = no_return_by_entry_.find(entry);
                    expected_no_return != no_return_by_entry_.end()) {
                    if (function.no_return == expected_no_return->second) {
                        pending_no_return_mismatches_.erase(entry);
                    } else {
                        const std::string message =
                            no_return_diagnostic(entry, function.name, expected_name(entry), function.no_return,
                                                 expected_no_return->second, "finished");
                        pending_no_return_mismatches_[entry] = message;
                        record_mismatch("final_no_return:" + address_text(entry), message);
                    }
                }
            }
            if (!within_limit()) {
                return false;
            }
        }
        if (require_all_functions_) {
            for (const auto& [entry, ranges] : functions_by_entry_) {
                static_cast<void>(ranges);
                if (!progress_state_by_entry_.contains(entry)) {
                    record_mismatch("missing_entry:" + address_text(entry),
                                    "Oracle function " + address_text(entry) + " was not discovered.");
                    if (!within_limit()) {
                        return false;
                    }
                }
            }
        }
        return within_limit();
    }

    /// Reports the number of functions indexed from the oracle.
    /// @return Number of unique expected function entries.
    [[nodiscard]] std::size_t expected_count() const noexcept {
        return functions_by_entry_.size();
    }

    /// Reports the configured mismatch allowance.
    /// @return Number of distinct oracle mismatches tolerated for the current pass.
    [[nodiscard]] std::size_t allowed_errors() const noexcept {
        return allowed_errors_;
    }

    /// Reports the number of distinct mismatches observed so far.
    /// @return Number of unique mismatch keys collected during callbacks and final reconciliation.
    [[nodiscard]] std::size_t error_count() const noexcept {
        return errors_.size();
    }

    /// Reports whether final reconciliation requires a complete oracle pass.
    /// @return True when missing entries and non-exact final bodies are mismatch candidates.
    [[nodiscard]] bool requires_all_functions() const noexcept {
        return require_all_functions_;
    }

    /// Returns all oracle functions in address order for offline differential report generation.
    /// @return Expected entry addresses and their normalized inclusive body ranges.
    [[nodiscard]] const std::unordered_map<Address, std::vector<AddressRange>>& expected_functions() const noexcept {
        return functions_by_entry_;
    }

    /// Returns compact Ghidra metadata retained for one function without keeping the parsed 100 MB JSON document.
    /// @param entry Expected function entry address.
    /// @return Selected identity, thunk, instruction, and call-count fields, or an empty JSON object.
    [[nodiscard]] const nlohmann::json& expected_metadata(Address entry) const noexcept {
        static const nlohmann::json empty = nlohmann::json::object();
        const auto found = expected_metadata_by_entry_.find(entry);
        return found == expected_metadata_by_entry_.end() ? empty : found->second;
    }

    /// Returns Ghidra's no-return expectation when the oracle row supplied it.
    /// @param entry Expected function entry address.
    /// @return Expected flag, or no value when the source report omitted the field.
    [[nodiscard]] std::optional<bool> expected_no_return(Address entry) const noexcept {
        const auto found = no_return_by_entry_.find(entry);
        return found == no_return_by_entry_.end() ? std::nullopt : std::optional<bool>{found->second};
    }

    /// Returns detailed mismatch diagnostics accumulated for this pass.
    /// @return Stable diagnostic messages in first-detection order.
    [[nodiscard]] const std::vector<std::string>& errors() const noexcept {
        return errors_;
    }

    /// Returns body-range candidates that have not yet been confirmed by pass-end reconciliation.
    /// @return Address-indexed live diagnostics; entries can be removed when later analyzer events repair their bodies.
    [[nodiscard]] const std::map<Address, std::string>& pending_body_mismatches() const noexcept {
        return pending_body_mismatches_;
    }

    /// Returns no-return flag disagreements that may still be changed by later analyzer callbacks.
    /// @return Address-indexed live diagnostics retained until a later mutation or final reconciliation resolves them.
    [[nodiscard]] const std::map<Address, std::string>& pending_no_return_mismatches() const noexcept {
        return pending_no_return_mismatches_;
    }

    /// Reports the current number of expected functions whose no-return flag differs from the oracle.
    /// @return Count of live no-return disagreements, including final mismatches after reconciliation.
    [[nodiscard]] std::size_t no_return_mismatch_count() const noexcept {
        return pending_no_return_mismatches_.size();
    }

    /// Reports cached oracle verification counts without rescanning the growing analysis context.
    /// @return Counts ordered as exact, provisional, body mismatches, and unseen oracle entries.
    [[nodiscard]] std::array<std::size_t, 4> progress_counts() const noexcept {
        const std::size_t matched_count =
            exact_function_count_ + provisional_function_count_ + body_mismatch_function_count_;
        const std::size_t missing_count = functions_by_entry_.size() > matched_count
                                              ? functions_by_entry_.size() - matched_count
                                              : 0U;
        return {exact_function_count_, provisional_function_count_, body_mismatch_function_count_, missing_count};
    }

    /// Summarizes what the native analysis already knew about oracle entries it did not create.
    /// @param context Final analysis state whose decoded instructions, references, proposals, and bodies are inspected.
    /// @return Aggregate evidence counts, per-analyzer candidate counts, and a bounded sorted missing-entry sample;
    /// no complete function output is copied.
    /// @remarks This final-only pass turns a missing-entry error into a useful discovery diagnostic without adding
    /// per-instruction work during analysis or persisting analyzer result payloads.
    [[nodiscard]] nlohmann::json missing_function_evidence(const AnalysisContext& context) const {
        std::unordered_set<Address> proposal_entries;
        std::map<std::string, std::unordered_set<Address>, std::less<>> proposal_entries_by_analyzer;
        const auto add_proposal_entry = [&](Address entry, const std::string& producer) {
            // Candidate entries are useful only when they refer to a missing oracle row and the final context still
            // lacks that entry; proposals for completed functions do not explain the residual discovery gap.
            if (!functions_by_entry_.contains(entry) || context.function_at(entry) != nullptr) {
                return;
            }
            proposal_entries.insert(entry);
            proposal_entries_by_analyzer[producer].insert(entry);
        };
        for (const auto& proposal : context.function_candidate_proposals()) {
            add_proposal_entry(proposal.entry, proposal.producer);
        }
        // Benchmark contexts retain only this entry/producers index, not replayable body and instruction payloads.
        for (const auto& [producer, entries] : context.transient_function_candidate_entries_by_producer()) {
            for (const Address entry : entries) {
                add_proposal_entry(entry, producer);
            }
        }

        std::size_t missing_entries{};
        std::size_t executable_entries{};
        std::size_t decoded_entries{};
        std::size_t function_start_candidates{};
        std::size_t entries_inside_another_function{};
        std::size_t entries_with_proposals{};
        std::size_t entries_with_incoming_references{};
        std::size_t entries_with_incoming_calls{};
        std::size_t entries_with_incoming_jumps{};
        std::size_t entries_with_incoming_data_references{};
        std::size_t entries_with_incoming_external_references{};
        constexpr std::size_t missing_entry_sample_limit = 32U;
        nlohmann::json missing_entry_sample = nlohmann::json::array();
        for (const auto& [entry, expected_ranges] : functions_by_entry_) {
            static_cast<void>(expected_ranges);
            // Exact entries should already be represented in the native function map; the diagnostic concerns misses.
            if (context.function_at(entry) != nullptr) {
                continue;
            }
            ++missing_entries;
            executable_entries += context.executable_region(entry) ? 1U : 0U;
            decoded_entries += context.instructions().contains(entry) ? 1U : 0U;
            function_start_candidates += context.potential_function_starts().contains(entry) ? 1U : 0U;
            const Function* owner = context.function_containing(entry);
            const bool inside_another_function = owner != nullptr && owner->entry != entry;
            if (inside_another_function) {
                ++entries_inside_another_function;
            }
            entries_with_proposals += proposal_entries.contains(entry) ? 1U : 0U;

            const auto* incoming = context.reference_indices_to(entry);
            if (missing_entry_sample.size() < missing_entry_sample_limit) {
                nlohmann::json expected_body = nlohmann::json::array();
                for (const auto& range : expected_ranges) {
                    expected_body.push_back({{"start", address_text(range.start)}, {"end", address_text(range.end)}});
                }
                nlohmann::json reference_sample = nlohmann::json::array();
                std::size_t incoming_call_count{};
                std::size_t incoming_jump_count{};
                if (incoming != nullptr) {
                    for (const std::size_t reference_index : *incoming) {
                        if (reference_index >= context.references().size()) {
                            continue;
                        }
                        const auto& reference = context.references()[reference_index];
                        // Call and jump totals cover every valid incoming relation; the serialized source sample stays
                        // capped so the summary remains small even when a popular thunk has many callers.
                        switch (reference.kind) {
                            case ReferenceKind::conditional_call:
                            case ReferenceKind::unconditional_call:
                            case ReferenceKind::computed_call:
                                ++incoming_call_count;
                                break;
                            case ReferenceKind::conditional_jump:
                            case ReferenceKind::unconditional_jump:
                            case ReferenceKind::computed_jump:
                                ++incoming_jump_count;
                                break;
                            case ReferenceKind::fallthrough:
                            case ReferenceKind::data:
                            case ReferenceKind::scalar:
                            case ReferenceKind::stack:
                            case ReferenceKind::external:
                                break;
                        }
                        if (reference_sample.size() < 4U) {
                            reference_sample.push_back({{"source", address_text(reference.source)},
                                                        {"kind", std::string{reference_kind_label(reference.kind)}}});
                        }
                    }
                }
                missing_entry_sample.push_back({
                    {"entry_address", address_text(entry)},
                    {"expected_body_ranges", std::move(expected_body)},
                    {"executable", context.executable_region(entry).has_value()},
                    {"instruction_decoded", context.instructions().contains(entry)},
                    {"function_start_candidate", context.potential_function_starts().contains(entry)},
                    {"inside_another_native_function_body", inside_another_function},
                    {"native_owner_entry", inside_another_function ? address_text(owner->entry) : std::string{}},
                    {"with_function_candidate_proposal", proposal_entries.contains(entry)},
                    {"incoming_reference_count", incoming == nullptr ? 0U : incoming->size()},
                    {"incoming_call_reference_count", incoming_call_count},
                    {"incoming_jump_reference_count", incoming_jump_count},
                    {"incoming_reference_sample", std::move(reference_sample)},
                });
            }
            if (incoming == nullptr || incoming->empty()) {
                continue;
            }
            ++entries_with_incoming_references;
            bool has_call{};
            bool has_jump{};
            bool has_data{};
            bool has_external{};
            for (const std::size_t reference_index : *incoming) {
                // A stale index would indicate an internal context invariant violation; exclude it defensively from
                // category counts instead of dereferencing it while formatting a diagnostic summary.
                if (reference_index >= context.references().size()) {
                    continue;
                }
                switch (context.references()[reference_index].kind) {
                    case ReferenceKind::conditional_call:
                    case ReferenceKind::unconditional_call:
                    case ReferenceKind::computed_call:
                        has_call = true;
                        break;
                    case ReferenceKind::conditional_jump:
                    case ReferenceKind::unconditional_jump:
                    case ReferenceKind::computed_jump:
                        has_jump = true;
                        break;
                    case ReferenceKind::data:
                    case ReferenceKind::scalar:
                    case ReferenceKind::stack:
                        has_data = true;
                        break;
                    case ReferenceKind::external:
                        // External destinations lack a reliable call/data classification in the compact relation kind.
                        has_external = true;
                        break;
                    case ReferenceKind::fallthrough:
                        break;
                }
            }
            entries_with_incoming_calls += has_call ? 1U : 0U;
            entries_with_incoming_jumps += has_jump ? 1U : 0U;
            entries_with_incoming_data_references += has_data ? 1U : 0U;
            entries_with_incoming_external_references += has_external ? 1U : 0U;
        }

        nlohmann::json proposals_by_analyzer = nlohmann::json::object();
        for (const auto& [analyzer, entries] : proposal_entries_by_analyzer) {
            proposals_by_analyzer[analyzer] = entries.size();
        }
        return {
            {"missing_entries", missing_entries},
            {"executable_entries", executable_entries},
            {"decoded_entries", decoded_entries},
            {"function_start_candidates", function_start_candidates},
            {"inside_another_native_function_body", entries_inside_another_function},
            {"with_function_candidate_proposal", entries_with_proposals},
            {"with_incoming_reference", entries_with_incoming_references},
            {"with_incoming_call_reference", entries_with_incoming_calls},
            {"with_incoming_jump_reference", entries_with_incoming_jumps},
            {"with_incoming_data_reference", entries_with_incoming_data_references},
            {"with_incoming_external_reference", entries_with_incoming_external_references},
            {"candidate_proposals_by_analyzer", std::move(proposals_by_analyzer)},
            {"sampled_missing_entries", std::move(missing_entry_sample)},
        };
    }

private:
    /// Converts a compact listing relation kind to the stable English label used in oracle diagnostics.
    /// @param kind Reference category recorded at the source-to-target relation.
    /// @return Human-readable kind label that is independent of the enum's underlying numeric value.
    [[nodiscard]] static std::string_view reference_kind_label(ReferenceKind kind) noexcept {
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
        }
        return "unknown";
    }

    /// Emits bounded outgoing-flow evidence when a native no-return mutation first disagrees with Ghidra.
    /// @param context Current context used to resolve instructions, references, and imported symbol names.
    /// @param function Oracle-backed function whose live no-return flag is currently different.
    /// @param expected_no_return Ghidra's return classification for this function.
    /// @return No value; structured INFO records capture the function state and up to 32 outgoing flow references.
    /// @remarks This path is reached only for oracle mismatches, so walking this function's own instructions does not
    /// add per-instruction overhead to ordinary analysis.
    void log_no_return_flow_snapshot(const AnalysisContext& context, const Function& function,
                                     bool expected_no_return) const {
        telemetry::log(
            telemetry::Severity::info, "analyzer", "Oracle no-return mismatch captured outgoing flow state",
            std::array{telemetry::Field{"recode.oracle.function_entry", address_text(function.entry)},
                       telemetry::Field{"recode.oracle.function_name", function.name},
                       telemetry::Field{"recode.oracle.actual_no_return", function.no_return},
                       telemetry::Field{"recode.oracle.expected_no_return", expected_no_return},
                       telemetry::Field{"recode.oracle.instruction_count",
                                        static_cast<std::int64_t>(function.instruction_starts.size())},
                       telemetry::Field{"recode.oracle.body_range_count",
                                        static_cast<std::int64_t>(function.body_ranges.size())}});

        std::size_t logged_references{};
        for (const Address instruction_address : function.instruction_starts) {
            if (logged_references >= 32U) {
                break;
            }
            const auto instruction = context.instructions().find(instruction_address);
            if (instruction == context.instructions().end()) {
                continue;
            }
            for (const std::size_t reference_index : instruction->second.reference_indices) {
                if (logged_references >= 32U || reference_index >= context.references().size()) {
                    break;
                }
                const auto& reference = context.references()[reference_index];
                const bool flow_reference =
                    reference.kind == ReferenceKind::fallthrough || reference.kind == ReferenceKind::conditional_jump ||
                    reference.kind == ReferenceKind::unconditional_jump ||
                    reference.kind == ReferenceKind::conditional_call ||
                    reference.kind == ReferenceKind::unconditional_call || reference.kind == ReferenceKind::computed_jump ||
                    reference.kind == ReferenceKind::computed_call || reference.kind == ReferenceKind::external;
                if (!flow_reference) {
                    continue;
                }
                const auto external = std::find_if(
                    context.external_symbols().begin(), context.external_symbols().end(),
                    [&](const ExternalSymbol& symbol) { return symbol.iat_address == reference.target; });
                const std::string external_name = external == context.external_symbols().end()
                                                      ? std::string{}
                                                      : external->library + "!" + external->name;
                const auto* target_function = context.function_at(reference.target);
                const auto& flow_target = instruction->second.instruction.flow.target;
                const std::string flow_target_space = flow_target ? flow_target->space.name() : "none";
                const std::string flow_target_offset =
                    flow_target ? address_text(flow_target->offset) : std::string{"none"};
                const std::string target_call_fixup =
                    target_function && target_function->call_fixup_name ? *target_function->call_fixup_name
                                                                        : std::string{};
                telemetry::log(
                    telemetry::Severity::info, "analyzer", "Oracle no-return mismatch outgoing flow reference",
                    std::array{telemetry::Field{"recode.oracle.function_entry", address_text(function.entry)},
                               telemetry::Field{"recode.oracle.instruction_address", address_text(instruction_address)},
                               telemetry::Field{"recode.oracle.reference_source", address_text(reference.source)},
                               telemetry::Field{"recode.oracle.instruction_mnemonic",
                                                instruction->second.instruction.mnemonic},
                               telemetry::Field{"recode.oracle.flow_target_space", flow_target_space},
                               telemetry::Field{"recode.oracle.flow_target_offset", flow_target_offset},
                               telemetry::Field{"recode.oracle.reference_target", address_text(reference.target)},
                               telemetry::Field{"recode.oracle.reference_kind",
                                                static_cast<std::int64_t>(reference.kind)},
                               telemetry::Field{"recode.oracle.flow_override",
                                                static_cast<std::int64_t>(reference.flow_override)},
                               telemetry::Field{"recode.oracle.reference_fallthrough",
                                                reference.fallthrough ? address_text(*reference.fallthrough)
                                                                      : std::string{"none"}},
                               telemetry::Field{"recode.oracle.external_symbol", external_name},
                               telemetry::Field{"recode.oracle.target_function_present", target_function != nullptr},
                               telemetry::Field{"recode.oracle.target_function_name",
                                                target_function ? target_function->name : std::string{}},
                               telemetry::Field{"recode.oracle.target_function_no_return",
                                                target_function && target_function->no_return},
                               telemetry::Field{"recode.oracle.target_function_call_fixup", target_call_fixup},
                               telemetry::Field{"recode.oracle.target_function_call_fixup_fallthrough",
                                                target_function && target_function->call_fixup_fallthrough},
                               telemetry::Field{"recode.oracle.instruction_flow_kind",
                                                static_cast<std::int64_t>(instruction->second.instruction.flow.kind)},
                               telemetry::Field{"recode.oracle.instruction_has_fallthrough",
                                                instruction->second.instruction.flow.has_fallthrough}});
                ++logged_references;
            }
        }
    }

    /// Classifies an oracle-backed function body as exact, provisional, or currently mismatched.
    enum class FunctionProgressState : std::uint8_t {
        /// The current body ranges exactly equal the final oracle ranges.
        exact,
        /// The current body stays within oracle-owned coverage and can still be refined.
        provisional,
        /// The current body claims bytes not justified by the oracle and awaits reconciliation.
        body_mismatch,
    };

    /// Classifies one live or final body without changing the mismatch ledger.
    /// @param actual Current inclusive ranges owned by the analyzer context.
    /// @param expected Final inclusive ranges supplied by the oracle.
    /// @return Exact, provisional, or mismatched state for progress counters.
    [[nodiscard]] FunctionProgressState classify_body_progress(std::span<const AddressRange> actual,
                                                                std::span<const AddressRange> expected) const {
        if (std::ranges::equal(actual, expected)) {
            return FunctionProgressState::exact;
        }
        if (actual.empty() || ranges_are_subset(actual, expected) || ranges_are_covered_by_oracle_body(actual)) {
            return FunctionProgressState::provisional;
        }
        return FunctionProgressState::body_mismatch;
    }

    /// Adjusts one cached progress counter when an expected function changes classification.
    /// @param state Classification whose aggregate count changes.
    /// @param increment True to add one current function; false to remove one.
    void adjust_progress_count(FunctionProgressState state, bool increment) noexcept {
        switch (state) {
            case FunctionProgressState::exact:
                increment ? ++exact_function_count_ : --exact_function_count_;
                break;
            case FunctionProgressState::provisional:
                increment ? ++provisional_function_count_ : --provisional_function_count_;
                break;
            case FunctionProgressState::body_mismatch:
                increment ? ++body_mismatch_function_count_ : --body_mismatch_function_count_;
                break;
        }
    }

    /// Replaces the cached classification for one oracle-backed function and keeps aggregate counts in sync.
    /// @param entry Function entry address whose classification changed.
    /// @param state New exact, provisional, or body-mismatch classification.
    void set_progress_state(Address entry, FunctionProgressState state) {
        const auto existing = progress_state_by_entry_.find(entry);
        if (existing != progress_state_by_entry_.end()) {
            if (existing->second == state) {
                return;
            }
            adjust_progress_count(existing->second, false);
            existing->second = state;
        } else {
            progress_state_by_entry_.emplace(entry, state);
        }
        adjust_progress_count(state, true);
    }

    /// Removes a function from cached oracle progress when its context entry is deleted.
    /// @param entry Removed function entry address.
    void remove_progress_state(Address entry) {
        const auto existing = progress_state_by_entry_.find(entry);
        if (existing == progress_state_by_entry_.end()) {
            return;
        }
        adjust_progress_count(existing->second, false);
        progress_state_by_entry_.erase(existing);
    }

    /// Parses one hexadecimal address from the oracle's 0x-prefixed string representation.
    /// @param value JSON address value to parse.
    /// @param field JSON field name used in diagnostics.
    /// @return Parsed 64-bit program address.
    /// @throws std::runtime_error When the value is malformed or outside the address width.
    [[nodiscard]] static Address parse_address(const nlohmann::json& value, std::string_view field) {
        if (!value.is_string()) {
            throw std::runtime_error("Oracle field '" + std::string{field} + "' must be a hexadecimal string.");
        }
        std::string text = value.get<std::string>();
        std::string_view digits{text};
        if (digits.starts_with("0x") || digits.starts_with("0X")) {
            digits.remove_prefix(2);
        }
        Address address{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), address, 16);
        if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size()) {
            throw std::runtime_error("Oracle field '" + std::string{field} + "' has invalid address '" + text + "'.");
        }
        return address;
    }

    /// Loads and validates all expected function entries from functions.json.
    /// @param oracle_path Report path selected by the user or repository default.
    /// @throws std::runtime_error When required schema members or function ranges are invalid.
    void load(const std::filesystem::path& oracle_path) {
        std::ifstream input(oracle_path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Could not open function oracle '" + oracle_path.string() + "'.");
        }
        nlohmann::json document;
        try {
            document = nlohmann::json::parse(input);
        } catch (const nlohmann::json::exception& error) {
            throw std::runtime_error("Could not parse function oracle '" + oracle_path.string() + "': " + error.what());
        }
        if (!document.is_object() || !document.contains("functions") || !document["functions"].is_array()) {
            throw std::runtime_error("Function oracle must contain a top-level functions array.");
        }
        for (const auto& row : document["functions"]) {
            if (!row.is_object() || !row.contains("entry_address") || !row.contains("body_ranges") ||
                !row["body_ranges"].is_array()) {
                throw std::runtime_error("Every oracle function must contain entry_address and a body_ranges array.");
            }
            const Address entry = parse_address(row["entry_address"], "entry_address");
            std::vector<AddressRange> ranges;
            ranges.reserve(row["body_ranges"].size());
            for (const auto& range : row["body_ranges"]) {
                if (!range.is_object() || !range.contains("start") || !range.contains("end")) {
                    throw std::runtime_error("Oracle body ranges must contain hexadecimal start and end fields.");
                }
                const Address start = parse_address(range["start"], "body_ranges.start");
                const Address end = parse_address(range["end"], "body_ranges.end");
                if (start > end) {
                    throw std::runtime_error("Oracle body range start exceeds end for function " + address_text(entry) +
                                             ".");
                }
                ranges.push_back(AddressRange{start, end});
            }
            std::ranges::sort(ranges, {}, &AddressRange::start);
            if (!functions_by_entry_.emplace(entry, std::move(ranges)).second) {
                throw std::runtime_error("Function oracle contains duplicate entry " + address_text(entry) + ".");
            }
            if (row.contains("no_return")) {
                if (!row["no_return"].is_boolean()) {
                    throw std::runtime_error("Oracle field 'no_return' must be a boolean when present.");
                }
                no_return_by_entry_.emplace(entry, row["no_return"].get<bool>());
            }
            if (row.contains("name")) {
                if (!row["name"].is_string()) {
                    throw std::runtime_error("Oracle field 'name' must be a string when present.");
                }
                oracle_names_by_entry_.emplace(entry, row["name"].get<std::string>());
            }
            nlohmann::json metadata = nlohmann::json::object();
            for (const std::string_view key : {"name", "function_kind", "is_thunk", "body_address_count",
                                               "original_instruction_count", "called_function_count",
                                               "calling_function_count"}) {
                const auto field = row.find(std::string{key});
                if (field != row.end()) {
                    metadata[std::string{key}] = *field;
                }
            }
            expected_metadata_by_entry_.emplace(entry, std::move(metadata));
        }
        if (document.contains("function_count") && document["function_count"].is_number_integer()) {
            const auto declared = document["function_count"].get<std::size_t>();
            if (declared != functions_by_entry_.size()) {
                throw std::runtime_error("Function oracle function_count does not match its functions array.");
            }
        }
        build_body_coverage_index();
    }

    /// Builds a merged coverage index used to distinguish temporary ownership overlap from bytes absent in the oracle.
    /// @remarks Final per-entry equality remains authoritative; this index only avoids aborting before a known future
    /// function entry can reclaim its expected bytes from a provisional owner.
    void build_body_coverage_index() {
        for (const auto& [entry, ranges] : functions_by_entry_) {
            static_cast<void>(entry);
            oracle_body_coverage_.insert(oracle_body_coverage_.end(), ranges.begin(), ranges.end());
        }
        std::ranges::sort(oracle_body_coverage_, [](const AddressRange& left, const AddressRange& right) {
            if (left.start != right.start) {
                return left.start < right.start;
            }
            return left.end < right.end;
        });
        std::vector<AddressRange> merged;
        merged.reserve(oracle_body_coverage_.size());
        for (const auto& range : oracle_body_coverage_) {
            if (merged.empty()) {
                merged.push_back(range);
                continue;
            }
            auto& previous = merged.back();
            const bool adjacent = previous.end != std::numeric_limits<Address>::max() &&
                                  range.start == previous.end + 1U;
            // Inclusive adjacent ranges form one byte-complete coverage span even when they belong to separate funcs.
            if (range.start <= previous.end || adjacent) {
                previous.end = std::max(previous.end, range.end);
            } else {
                merged.push_back(range);
            }
        }
        oracle_body_coverage_ = std::move(merged);
    }

    /// Formats a live or final no-return mismatch with both names and classification values for triage.
    /// @param entry Function entry whose return classification differs.
    /// @param actual_name Native function name currently stored in the analysis context.
    /// @param expected_name Ghidra function name, or an empty view when the oracle omits it.
    /// @param actual Native analyzer no-return property.
    /// @param expected Oracle no-return property.
    /// @param phase Human-readable lifecycle phase used in the diagnostic.
    /// @return Addressed diagnostic suitable for progress history and the final summary.
    [[nodiscard]] static std::string no_return_diagnostic(Address entry, std::string_view actual_name,
                                                          std::string_view expected_name, bool actual, bool expected,
                                                          std::string_view phase) {
        return "Function " + address_text(entry) + " ('" + std::string{actual_name} + "', oracle name '" +
               std::string{expected_name} + "') " + std::string{phase} + " with no_return=" +
               (actual ? "true" : "false") + "; oracle expects " + (expected ? "true" : "false") + ".";
    }

    /// Returns a stable oracle name view for diagnostics without copying strings on the live callback path.
    /// @param entry Function entry whose expected name is requested.
    /// @return Oracle name when present, otherwise an empty view.
    [[nodiscard]] std::string_view expected_name(Address entry) const noexcept {
        const auto name = oracle_names_by_entry_.find(entry);
        return name == oracle_names_by_entry_.end() ? std::string_view{} : std::string_view{name->second};
    }

    /// Formats an address as a lowercase hexadecimal string with a stable 0x prefix.
    /// @param address Program address to format.
    /// @return Hexadecimal address suitable for console diagnostics and JSON strings.
    [[nodiscard]] static std::string address_text(Address address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::nouppercase << address;
        return output.str();
    }

    /// Formats address ranges for an actionable oracle mismatch message.
    /// @param ranges Inclusive ranges to format in ascending order.
    /// @return Compact comma-separated range list.
    [[nodiscard]] static std::string ranges_text(std::span<const AddressRange> ranges) {
        if (ranges.empty()) {
            return "[]";
        }
        std::string result{"["};
        for (std::size_t index = 0; index < ranges.size(); ++index) {
            if (index != 0U) {
                result.append(", ");
            }
            result.append(address_text(ranges[index].start));
            result.append("-");
            result.append(address_text(ranges[index].end));
        }
        result.push_back(']');
        return result;
    }

    /// Explains the first oracle-owned byte missing from a final function body using the current listing state.
    /// @param context Final analysis context used to inspect mapped memory, decoded instructions, data, and owners.
    /// @param function Function whose final body differs from the oracle.
    /// @param expected Inclusive oracle body ranges in ascending order.
    /// @return A compact boundary diagnostic, or an over-coverage note when every oracle byte is already claimed.
    /// @remarks This runs only for final body mismatches; the extra decode probe is intentionally kept off hot event
    /// callbacks so live verification remains a constant-time indexed membership check.
    [[nodiscard]] static std::string body_boundary_diagnostic(const AnalysisContext& context, const Function& function,
                                                              std::span<const AddressRange> expected) {
        std::optional<Address> first_unclaimed;
        for (const AddressRange& expected_range : expected) {
            Address cursor = expected_range.start;
            bool range_covered = false;
            for (const AddressRange& actual_range : function.body_ranges) {
                if (actual_range.end < cursor) {
                    continue;
                }
                if (actual_range.start > cursor) {
                    break;
                }
                if (actual_range.end >= expected_range.end) {
                    range_covered = true;
                    break;
                }
                if (actual_range.end == std::numeric_limits<Address>::max()) {
                    range_covered = true;
                    break;
                }
                cursor = actual_range.end + 1U;
            }
            if (!range_covered) {
                first_unclaimed = cursor;
                break;
            }
        }
        if (!first_unclaimed) {
            // Over-coverage has no missing expected byte, so its extra ranges remain the primary evidence.
            return "Boundary evidence: all oracle bytes are claimed; the mismatch is extra native body coverage.";
        }

        const Address address = *first_unclaimed;
        std::string detail = "Boundary evidence: first oracle byte not claimed=" + address_text(address) +
                             "; executable=" + (context.image().is_executable(address) ? "true" : "false");
        const auto exact_instruction = context.instructions().find(address);
        if (exact_instruction != context.instructions().end()) {
            // A decoded start excluded from the body points toward ownership or traversal rules, not failed decoding.
            detail.append("; listing has an instruction at that address of length ");
            detail.append(std::to_string(exact_instruction->second.instruction.length));
        } else {
            // An absent start can still be blocked by an earlier instruction that overlaps this byte.
            detail.append("; listing has no instruction start at that address");
        }

        const auto next_instruction = context.instructions().lower_bound(address);
        if (next_instruction != context.instructions().begin()) {
            const auto previous_instruction = std::prev(next_instruction);
            const std::uint32_t previous_length = previous_instruction->second.instruction.length;
            const Address previous_start = previous_instruction->first;
            if (previous_length != 0U &&
                previous_start <= std::numeric_limits<Address>::max() - (previous_length - 1U)) {
                const Address previous_end = previous_start + previous_length - 1U;
                detail.append("; previous instruction=");
                detail.append(address_text(previous_start));
                detail.append("-");
                detail.append(address_text(previous_end));
                detail.append(" fallthrough=");
                detail.append(previous_instruction->second.instruction.flow.has_fallthrough ? "true" : "false");
                if (previous_end >= address) {
                    // Listing code units are non-overlapping, so this is the precise offcut conflict to investigate.
                    detail.append(" (overlaps the missing address)");
                }
            }
        }

        auto data = context.data().upper_bound(address);
        if (data != context.data().begin()) {
            --data;
            const Address data_start = data->first;
            const std::uint32_t data_size = data->second.size;
            if (data_size != 0U && address >= data_start && address - data_start < data_size) {
                // Defined data can reject a decode even when the PE region itself is executable.
                detail.append("; defined data covers it (type='");
                detail.append(data->second.type);
                detail.append("', size=");
                detail.append(std::to_string(data_size));
                detail.push_back(')');
            }
        }

        if (const Function* owner = context.function_containing(address); owner != nullptr) {
            detail.append("; current body owner=");
            detail.append(address_text(owner->entry));
        } else {
            detail.append("; current body owner=none");
        }

        try {
            const auto decoded = context.decode(address);
            if (decoded) {
                detail.append("; standalone decode succeeds (length=");
                detail.append(std::to_string(decoded->length));
                detail.append(")");
            } else {
                detail.append("; standalone decode fails ('");
                detail.append(decoded.error().message);
                detail.append("')");
            }
        } catch (const std::exception& error) {
            // A diagnostic probe must not turn an already-detected oracle mismatch into an analysis failure.
            detail.append("; standalone decode probe failed ('");
            detail.append(error.what());
            detail.append("')");
        } catch (...) {
            detail.append("; standalone decode probe failed with an unknown error");
        }
        return detail;
    }

    /// Checks whether every currently claimed range is contained by one oracle range.
    /// @param current Function ranges visible during a live callback.
    /// @param expected Final inclusive ranges supplied by the oracle.
    /// @return True when current analysis has not claimed bytes beyond the final oracle body.
    [[nodiscard]] static bool ranges_are_subset(std::span<const AddressRange> current,
                                                std::span<const AddressRange> expected) noexcept {
        for (const auto& actual : current) {
            const bool contained = std::ranges::any_of(expected, [&](const AddressRange& oracle_range) {
                return actual.start >= oracle_range.start && actual.end <= oracle_range.end;
            });
            if (!contained) {
                return false;
            }
        }
        return true;
    }

    /// Checks whether each currently claimed byte belongs to at least one expected oracle function body.
    /// @param current Function ranges visible during a live callback.
    /// @return True when any extra ownership is attributable to an expected function that may be discovered later.
    /// @remarks The final per-entry check still rejects persistent overlap after all expected entries are analyzed.
    [[nodiscard]] bool ranges_are_covered_by_oracle_body(std::span<const AddressRange> current) const noexcept {
        for (const auto& actual : current) {
            Address cursor = actual.start;
            while (cursor <= actual.end) {
                // Binary search for the merged oracle span containing the next unchecked byte; a gap is unowned.
                const auto after_cursor =
                    std::ranges::upper_bound(oracle_body_coverage_, cursor, {}, &AddressRange::start);
                if (after_cursor == oracle_body_coverage_.begin()) {
                    return false;
                }
                const auto& coverage = *std::prev(after_cursor);
                if (cursor > coverage.end) {
                    return false;
                }
                if (coverage.end >= actual.end) {
                    break;
                }
                if (coverage.end == std::numeric_limits<Address>::max()) {
                    break;
                }
                cursor = coverage.end + 1U;
            }
        }
        return true;
    }

    /// Stores a mismatch once and keeps diagnostics bounded to the first failure beyond the allowance.
    /// @param key Stable identity used to suppress repeated reports from later function-change events.
    /// @param message User-facing mismatch explanation with address and expected/actual details.
    void record_mismatch(std::string key, std::string message) {
        if (!reported_error_keys_.insert(std::move(key)).second) {
            return;
        }
        if (errors_.size() <= allowed_errors_) {
            errors_.push_back(std::move(message));
        }
    }

    /// Returns whether the current mismatch count has not exceeded the configured allowance.
    /// @return True while analysis may continue without violating the oracle error budget.
    [[nodiscard]] bool within_limit() const noexcept {
        return errors_.size() <= allowed_errors_;
    }

    /// Fast lookup from a function entry to its sorted expected inclusive ranges.
    std::unordered_map<Address, std::vector<AddressRange>> functions_by_entry_;
    /// Expected Ghidra no-return flags, when the report schema includes them.
    std::unordered_map<Address, bool> no_return_by_entry_;
    /// Oracle names included only as diagnostic context when no-return classifications differ.
    std::unordered_map<Address, std::string> oracle_names_by_entry_;
    /// Small oracle fields used by per-function reports after the large input document has been discarded.
    std::unordered_map<Address, nlohmann::json> expected_metadata_by_entry_;
    /// Last verified state per expected entry, used to update dashboard counts in constant time.
    std::unordered_map<Address, FunctionProgressState> progress_state_by_entry_;
    /// Number of currently observed functions whose body exactly matches the oracle.
    std::size_t exact_function_count_{};
    /// Number of observed functions whose body is still a valid partial or cross-owned range.
    std::size_t provisional_function_count_{};
    /// Number of observed functions whose current body extends outside justified oracle coverage.
    std::size_t body_mismatch_function_count_{};
    /// Merged oracle-owned address coverage used to classify partial bodies and temporary cross-function ownership.
    std::vector<AddressRange> oracle_body_coverage_;
    /// Current body disagreements, including confirmed pass-end mismatches retained for final progress output.
    std::map<Address, std::string> pending_body_mismatches_;
    /// Current return-classification disagreements, including final mismatches retained for progress output.
    std::map<Address, std::string> pending_no_return_mismatches_;
    /// Mismatch keys suppress repeated callback reports for the same kind of failure at one entry.
    std::set<std::string, std::less<>> reported_error_keys_;
    /// User-facing mismatch explanations accumulated in first-detection order.
    std::vector<std::string> errors_;
    /// Number of distinct errors tolerated before the runner cancels the current pass.
    std::size_t allowed_errors_{};
    /// Whether absent oracle entries are part of final mismatch accounting.
    bool require_all_functions_{};
};

} // namespace recode::analyzer::cli
