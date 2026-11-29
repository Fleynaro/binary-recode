// Module purpose: This module writes opt-in JSON Lines traces for analyzer scheduler invocations and their observable
// context mutations, candidate decisions, and bounded work checkpoints.
export module analyzer_execution_trace;

import analyzer_context;
import analyzer_types;
import std;

export namespace recode::analyzer {

/// One bounded artifact-family count at an analyzer callback boundary.
struct AnalyzerTraceArtifactCount {
    /// Stable machine-readable family name.
    std::string_view family;
    /// Current family cardinality.
    std::uint64_t count{};
};

/// Writes shared invocation and command streams plus full, decision-focused, or command-only callback details.
///
/// Tracing is opt-in through `RECODE_ANALYZER_JSONL_TRACE_DIR`; `decisions` keeps causal decisions and `commands` keeps
/// only callback boundaries in detail files. Both compact modes retain shared invocation and deferred-command streams.
/// The writer streams records to disk and does not retain event address arrays after the corresponding row is written.
class AnalyzerJsonlTrace final {
    struct OracleEventProjection {
        const AnalysisEvent* source{};
        std::vector<AddressRange> memory_ranges;
        std::vector<AddressRange> external_ranges;
    };
    struct RangeCursor {
        std::size_t event_index{};
        std::size_t range_index{};
    };

public:
    /// Creates a uniquely named run directory beneath the supplied root and opens its shared invocation stream.
    /// @param root Directory beneath which this analysis run receives a new `run-*` folder.
    /// @throws std::runtime_error When a directory or trace file cannot be created.
    explicit AnalyzerJsonlTrace(std::filesystem::path root)
        : root_(std::filesystem::absolute(root).lexically_normal()), detail_mode_(read_detail_mode()) {
        std::error_code error;
        std::filesystem::create_directories(root_, error);
        if (error) {
            throw std::runtime_error("Cannot create analyzer JSONL trace root: " + error.message());
        }

        const auto epoch_milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
                                            std::chrono::system_clock::now().time_since_epoch())
                                            .count();
        for (std::uint64_t suffix = 0U; suffix < 10000U; ++suffix) {
            const auto candidate = root_ / std::format("run-{}-{}", epoch_milliseconds, suffix);
            error.clear();
            if (std::filesystem::create_directory(candidate, error)) {
                run_directory_ = candidate;
                break;
            }
            if (error && error != std::errc::file_exists) {
                throw std::runtime_error("Cannot create analyzer JSONL run directory: " + error.message());
            }
        }
        if (run_directory_.empty()) {
            throw std::runtime_error("Cannot allocate a unique analyzer JSONL run directory.");
        }
        run_id_ = run_directory_.filename().string();
        std::filesystem::create_directory(run_directory_ / "details", error);
        if (error) {
            throw std::runtime_error("Cannot create analyzer JSONL details directory: " + error.message());
        }
        invocation_stream_.open(run_directory_ / "analyzer-invocations.jsonl", std::ios::binary | std::ios::trunc);
        if (!invocation_stream_) {
            throw std::runtime_error("Cannot open analyzer JSONL invocation stream.");
        }
        command_stream_.open(run_directory_ / "deferred-function-creations.jsonl",
                             std::ios::binary | std::ios::trunc);
        if (!command_stream_) {
            throw std::runtime_error("Cannot open analyzer JSONL deferred-command stream.");
        }
    }

    AnalyzerJsonlTrace(const AnalyzerJsonlTrace&) = delete;
    AnalyzerJsonlTrace& operator=(const AnalyzerJsonlTrace&) = delete;
    AnalyzerJsonlTrace(AnalyzerJsonlTrace&&) = delete;
    AnalyzerJsonlTrace& operator=(AnalyzerJsonlTrace&&) = delete;

    /// Enables tracing only when its directory environment variable is nonempty.
    /// @return A configured writer, or null when tracing is disabled.
    /// @throws std::runtime_error When the configured directory cannot be initialized.
    [[nodiscard]] static std::unique_ptr<AnalyzerJsonlTrace> from_environment() {
        const char* const value = std::getenv("RECODE_ANALYZER_JSONL_TRACE_DIR");
        if (value == nullptr || std::string_view{value}.empty()) {
            return {};
        }
        return std::make_unique<AnalyzerJsonlTrace>(std::filesystem::path{value});
    }

    /// Opens a per-invocation detail file and writes exact analyzer inputs to the shared stream.
    /// @param analyzer Stable display name from the registered descriptor.
    /// @param priority Scheduler priority; lower values run first.
    /// @param triggers Event families subscribed by this analyzer.
    /// @param callback_methods Virtual callback methods invoked for this coalesced scheduler task.
    /// @param input_events Exact point addresses and inclusive address ranges delivered by the scheduler.
    /// @param artifacts_before Context artifact counts sampled immediately before the callback.
    /// @param cache_preferred True when the scheduler selected its preferred cache phase queue.
    /// @return Monotonic invocation ID, or zero after a trace-write failure.
    std::uint64_t begin_invocation(std::string_view analyzer, std::int32_t priority,
                                   std::span<const EventKind> triggers,
                                   std::span<const std::string_view> callback_methods,
                                   std::span<const AnalysisEvent> input_events,
                                   std::span<const AnalyzerTraceArtifactCount> artifacts_before,
                                   bool cache_preferred, const AnalysisContext* context = nullptr) {
        if (failure_) {
            return 0U;
        }

        ActiveInvocation invocation;
        invocation.id = next_invocation_id_++;
        invocation.analyzer.assign(analyzer);
        invocation.detail_name = std::format("details/{:08}_{}.jsonl", invocation.id, filename_slug(analyzer));
        invocation.detail_stream.open(run_directory_ / invocation.detail_name, std::ios::binary | std::ios::trunc);
        if (!invocation.detail_stream) {
            fail("Cannot open an analyzer invocation detail file.");
            return 0U;
        }
        active_invocations_.push_back(std::move(invocation));

        std::vector<OracleEventProjection> oracle_input_events;
        oracle_input_events.reserve(input_events.size());
        for (const AnalysisEvent& event : input_events) {
            oracle_input_events.push_back(project_oracle_address_set_event(event, context));
        }
        const std::uint64_t input_address_count = address_set_cardinality(oracle_input_events);
        const std::size_t input_range_batch_count = oracle_input_range_batch_count(oracle_input_events);
        write_detail_record("invocation_started", [&](std::ostream& output) {
            output << ",\"analyzer\":";
            write_string(output, analyzer);
            output << ",\"priority\":" << priority << ",\"callback_methods\":";
            write_string_array(output, callback_methods);
            output << ",\"input_event_count\":" << oracle_input_events.size()
                   << ",\"input_address_count\":" << input_address_count
                   << ",\"cache_preferred\":" << (cache_preferred ? "true" : "false")
                   << ",\"artifacts_before\":";
            write_counts(output, artifacts_before);
        });
        if (!failure_) {
            write_invocation_start(analyzer, priority, triggers, callback_methods, oracle_input_events, input_address_count,
                                   input_range_batch_count, artifacts_before, cache_preferred);
        }
        if (!failure_ && input_range_batch_count != 0U) {
            write_invocation_input_range_batches(analyzer, priority, oracle_input_events);
        }
        if (failure_) {
            active_invocations_.back().detail_stream.close();
            active_invocations_.pop_back();
            return 0U;
        }
        ++invocation_count_;
        return active_invocations_.back().id;
    }

    /// Records one committed context mutation while an analyzer callback is active.
    void record_mutation(const AnalysisContext& context, const AnalysisMutation& mutation) noexcept {
        // FUNCTION_MODIFIERS is a scheduler-only native subtype. Ghidra's ProgramChangeRecord listener exposes the
        // corresponding committed change once as FUNCTION_CHANGED, which the context also emits above it.
        if (!is_active() || mutation.kind == EventKind::function_modifier_changed) {
            return;
        }
        if (!mutation.scheduler_notification) {
            ++active_invocations_.back().mutation_counts[std::string{event_kind_name(mutation.kind)}];
        }
        write_detail_record(mutation.scheduler_notification ? "scheduler_notification" : "mutation",
                            [&](std::ostream& output) {
                                output << ",\"event_kind\":";
                                write_string(output, event_kind_name(mutation.kind));
                                output << ",\"address\":";
                                write_address(output, mutation.address);
                                output << ",\"mutation_sequence\":" << mutation.sequence << ",\"removed\":"
                                       << (mutation.removed ? "true" : "false");
                                if (mutation.scheduler_notification) {
                                    output << ",\"notification\":";
                                    write_string(output, mutation.kind == EventKind::code_added ? "code_defined"
                                                                                              : "function_defined");
                                }
                                if (mutation.external_space_address) {
                                    output << ",\"address_space\":\"EXTERNAL\"";
                                }
                                if (!mutation.scheduler_notification &&
                                    (mutation.kind == EventKind::function_added ||
                                     mutation.kind == EventKind::function_body_changed ||
                                     mutation.kind == EventKind::function_changed)) {
                                    if (const Function* function = context.function_at(mutation.address);
                                        function != nullptr) {
                                        output << ",\"function_name\":";
                                        write_string(output, function->name);
                                        output << ",\"is_external\":"
                                               << (function->external ? "true" : "false");
                                    } else if (mutation.external_space_address && mutation.external_function_name) {
                                        output << ",\"function_name\":";
                                        write_string(output, *mutation.external_function_name);
                                        output << ",\"is_external\":true";
                                    }
                }
                                if (mutation.address_end) {
                                    output << ",\"address_end\":";
                                    write_address(output, *mutation.address_end);
                                }
                                if (mutation.reference_target) {
                                    output << ",\"target\":";
                                    write_address(output, *mutation.reference_target);
                                    output << ",\"reference_kind\":";
                                    write_string(output, reference_kind_name(*mutation.reference_kind));
                                    output << ",\"operand_index\":";
                                    if (mutation.reference_operand_index) {
                                        output << *mutation.reference_operand_index;
                                    } else {
                                        output << "null";
                                    }
                                    output << ",\"access\":";
                                    write_string(output, reference_access_name(*mutation.reference_access));
                }
                            });
    }

    /// Records one function-candidate acceptance, rejection, or deferral decision.
    void record_candidate_decision(Address entry, std::string_view producer, std::string_view outcome,
                                   std::string_view reason, std::optional<Address> conflicting_owner,
                                   const FunctionCandidateDecisionFacts& facts) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("function_candidate_decision", [&](std::ostream& output) {
            output << ",\"entry\":";
            write_address(output, entry);
            output << ",\"producer\":";
            write_string(output, producer);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"reason\":";
            write_string(output, reason);
            output << ",\"conflicting_owner\":";
            if (conflicting_owner) {
                write_address(output, *conflicting_owner);
            } else {
                output << "null";
            }
            for (const auto& [key, value] : facts) {
                output << ',';
                write_string(output, key);
                output << ':';
                write_string(output, value);
            }
        });
    }

    /// Records a bounded analyzer-specific diagnostic in the active invocation detail stream.
    void record_analyzer_diagnostic(std::string_view name, const FunctionCandidateDecisionFacts& facts) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("analyzer_diagnostic", [&](std::ostream& output) {
            output << ",\"diagnostic\":";
            write_string(output, name);
            for (const auto& [key, value] : facts) {
                output.put(',');
                write_string(output, key);
                output.put(':');
                write_string(output, value);
            }
        });
    }

    /// Records a function-candidate decision emitted while a deferred creation command is executing.
    /// @param command_id Manager scheduler sequence identifying the enclosing deferred creation command.
    /// @param parent_invocation_id Analyzer callback that submitted the command, or zero for restored work.
    /// @param entry Candidate function entry whose creation path emitted the decision.
    /// @param producer Analyzer name that requested the enclosing command.
    /// @param outcome Stable candidate decision outcome such as observed, accepted, rejected, or deferred.
    /// @param reason Stable reason explaining the candidate decision.
    /// @param conflicting_owner Existing function entry that prevented or affected the decision, when present.
    /// @param facts Bounded causal facts attached by the function-creation path.
    /// @sideeffects Streams a command-scoped diagnostic row to the deferred-command JSONL file.
    void record_deferred_function_creation_decision(
        std::uint64_t command_id, std::uint64_t parent_invocation_id, Address entry,
        std::string_view producer, std::string_view outcome, std::string_view reason,
        std::optional<Address> conflicting_owner,
        const FunctionCandidateDecisionFacts& facts) noexcept {
        write_command_record([&](std::ostream& output) {
            output << ",\"record_type\":\"function_creation_command_decision\",\"command_id\":"
                   << command_id << ",\"parent_invocation_id\":" << parent_invocation_id
                   << ",\"entry\":";
            write_address(output, entry);
            output << ",\"producer\":";
            write_string(output, producer);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"reason\":";
            write_string(output, reason);
            output << ",\"conflicting_owner\":";
            if (conflicting_owner) {
                write_address(output, *conflicting_owner);
            } else {
                output << "null";
            }
            output << ",\"facts\":{";
            bool first = true;
            for (const auto& [key, value] : facts) {
                if (!first) {
                    output.put(',');
                }
                first = false;
                write_string(output, key);
                output.put(':');
                write_string(output, value);
            }
            output << '}';
        });
    }

    /// Records one EntryPointAnalyzer seed discovery or validation decision.
    void record_entry_point_seed_decision(Address entry, std::string_view stage, std::string_view outcome,
                                          std::string_view reason,
                                          const FunctionCandidateDecisionFacts& facts) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("entry_point_seed_decision", [&](std::ostream& output) {
            output << ",\"entry\":";
            write_address(output, entry);
            output << ",\"stage\":";
            write_string(output, stage);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"reason\":";
            write_string(output, reason);
            for (const auto& [key, value] : facts) {
                output << ',';
                write_string(output, key);
                output << ':';
                write_string(output, value);
            }
        });
    }

    /// Records an analyzer-internal traversal or bounded work checkpoint.
    void record_work_progress(const AnalyzerWorkProgressSnapshot& progress) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("work_progress", [&](std::ostream& output) {
            output << ",\"analyzer\":";
            write_string(output, progress.analyzer);
            output << ",\"phase\":";
            write_string(output, progress.phase);
            output << ",\"completed\":" << progress.completed << ",\"total\":" << progress.total
                   << ",\"instructions_examined\":" << progress.instructions_examined
                   << ",\"references_examined\":" << progress.references_examined
                   << ",\"functions_examined\":" << progress.functions_examined
                   << ",\"is_final\":" << (progress.is_final ? "true" : "false");
        });
    }

    /// Records the address-order in which Disassemble Entry Points commits decoded instructions.
    /// @param address Start address of the newly committed instruction.
    /// @param length Instruction size in bytes.
    void record_disassembly_instruction(Address address, std::uint32_t length) noexcept {
        if (!is_active()) {
            return;
        }
        write_detail_record("disassembly_instruction", [&](std::ostream& output) {
            output << ",\"address\":";
            write_address(output, address);
            output << ",\"length\":" << length;
        });
    }

    /// Completes the detail file and publishes exact outputs to the shared invocation stream.
    /// @param output_events Events queued by this callback before the next manager dispatch.
    /// @param artifacts_after Context artifact counts sampled after the callback.
    /// @param elapsed_microseconds Callback wall duration, excluding scheduler accounting.
    /// @param outcome Stable result label such as `completed`, `cancelled`, or `failed`.
    /// @param error Optional callback error detail; empty on a successful return.
    void finish_invocation(std::span<const AnalysisEvent> output_events,
                           std::span<const AnalyzerTraceArtifactCount> artifacts_after,
                           std::uint64_t elapsed_microseconds, std::string_view outcome,
                           std::string_view error = {}) noexcept {
        if (!is_active()) {
            return;
        }
        ActiveInvocation& invocation = active_invocations_.back();
        const std::string_view detail_name = invocation.detail_name;
        write_detail_record("invocation_finished", [&](std::ostream& output) {
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"elapsed_microseconds\":" << elapsed_microseconds << ",\"output_event_count\":"
                   << visible_event_count(output_events) << ",\"artifacts_after\":";
            write_counts(output, artifacts_after);
            if (!error.empty()) {
                output << ",\"error\":";
                write_string(output, error);
            }
        });
        invocation.detail_stream.close();
        if (invocation.detail_stream.fail() && !failure_) {
            fail("Failed to close an analyzer invocation detail file.");
        }
        if (!failure_) {
            write_invocation_finish(detail_name, output_events, artifacts_after,
                                    elapsed_microseconds, outcome, error);
            invocation_stream_.flush();
            if (!invocation_stream_ && !failure_) {
                fail("Failed while flushing the analyzer invocation stream.");
            }
        }
        active_invocations_.pop_back();
    }

    /// Records the input boundary for a deferred function-creation command.
    /// @param command_id Manager-wide scheduler sequence assigned when the request was queued.
    /// @param parent_invocation_id Analyzer invocation that submitted the command, or zero for restored work.
    /// @param priority Scheduler priority at which the command executes.
    /// @param producer Analyzer name retained for candidate provenance.
    /// @param repair_placeholders True when one-byte existing bodies may be replaced.
    /// @param entries Ordered addresses submitted to the command.
    /// @param artifacts_before Artifact counts immediately before command execution.
    void begin_deferred_function_creation(std::uint64_t command_id, std::uint64_t parent_invocation_id,
                                          std::int32_t priority, std::string_view producer,
                                          bool repair_placeholders, std::span<const Address> entries,
                                          std::span<const AnalyzerTraceArtifactCount> artifacts_before) noexcept {
        write_command_record([&](std::ostream& output) {
            output << ",\"record_type\":\"function_creation_command_started\",\"command_id\":"
                   << command_id << ",\"parent_invocation_id\":" << parent_invocation_id
                   << ",\"priority\":" << priority << ",\"producer\":";
            write_string(output, producer);
            output << ",\"repair_placeholders\":" << (repair_placeholders ? "true" : "false")
                   << ",\"entry_count\":" << entries.size() << ",\"entries\":[";
            for (std::size_t index = 0U; index < entries.size(); ++index) {
                if (index != 0U) {
                    output.put(',');
                }
                write_address(output, entries[index]);
            }
            output << "],\"artifacts_before\":";
            write_counts(output, artifacts_before);
        });
    }

    /// Records one result while applying a deferred function-creation command.
    /// @param command_id Manager-wide scheduler sequence assigned when the request was queued.
    /// @param parent_invocation_id Analyzer invocation that submitted the command, or zero for restored work.
    /// @param entry Target address processed by the command.
    /// @param outcome Stable outcome: `created`, `repaired`, `already_present`, `rejected`, or `cancelled`.
    void record_deferred_function_creation_target(std::uint64_t command_id, std::uint64_t parent_invocation_id,
                                                   Address entry, std::string_view outcome) noexcept {
        write_command_record([&](std::ostream& output) {
            output << ",\"record_type\":\"function_creation_command_target\",\"command_id\":"
                   << command_id << ",\"parent_invocation_id\":" << parent_invocation_id << ",\"entry\":";
            write_address(output, entry);
            output << ",\"outcome\":";
            write_string(output, outcome);
        });
    }

    /// Records one committed context mutation while a deferred CreateFunctionCmd-equivalent command is active.
    /// @details Command-level detail rows are emitted only in full mode and omit code-added mutations because their
    /// byte coverage is already retained in the command finish summary. This avoids duplicating one JSONL row per
    /// decoded instruction on large programs.
    void record_deferred_function_creation_mutation(std::uint64_t command_id, std::uint64_t parent_invocation_id,
                                                     const AnalysisContext& context,
                                                     const AnalysisMutation& mutation) noexcept {
        if (detail_mode_ != DetailMode::full || mutation.scheduler_notification ||
            mutation.kind == EventKind::function_modifier_changed || mutation.kind == EventKind::code_added) {
            return;
        }
        write_command_record([&](std::ostream& output) {
            output << ",\"record_type\":\"function_creation_command_mutation\",\"command_id\":"
                   << command_id << ",\"parent_invocation_id\":" << parent_invocation_id
                   << ",\"mutation_sequence\":" << mutation.sequence << ",\"event_kind\":";
            write_string(output, event_kind_name(mutation.kind));
            output << ",\"address\":";
            write_address(output, mutation.address);
            output << ",\"removed\":" << (mutation.removed ? "true" : "false");
            if (mutation.address_end) {
                output << ",\"address_end\":";
                write_address(output, *mutation.address_end);
            }
            if (mutation.external_space_address) {
                output << ",\"address_space\":\"EXTERNAL\"";
            }
            if (mutation.reference_target) {
                output << ",\"target\":";
                write_address(output, *mutation.reference_target);
                if (mutation.reference_kind) {
                    output << ",\"reference_kind\":";
                    write_string(output, reference_kind_name(*mutation.reference_kind));
                }
                output << ",\"operand_index\":";
                if (mutation.reference_operand_index) {
                    output << *mutation.reference_operand_index;
                } else {
                    output << "null";
                }
                if (mutation.reference_access) {
                    output << ",\"access\":";
                    write_string(output, reference_access_name(*mutation.reference_access));
                }
            }
            if (mutation.external_function_name) {
                output << ",\"function_name\":";
                write_string(output, *mutation.external_function_name);
                output << ",\"is_external\":true";
            } else if (mutation.kind == EventKind::function_added ||
                       mutation.kind == EventKind::function_body_changed ||
                       mutation.kind == EventKind::function_changed) {
                if (const Function* function = context.function_at(mutation.address); function != nullptr) {
                    output << ",\"function_name\":";
                    write_string(output, function->name);
                    output << ",\"is_external\":" << (function->external ? "true" : "false");
                }
            }
        });
    }

    /// Records the committed output of a deferred function-creation command.
    /// @param command_id Manager-wide scheduler sequence assigned when the request was queued.
    /// @param parent_invocation_id Analyzer invocation that submitted the command, or zero for restored work.
    /// @param outcomes Per-entry creation results in execution order.
    /// @param output_events Aggregate context events emitted while applying the command.
    /// @param artifacts_after Artifact counts after command execution.
    /// @param elapsed_microseconds Command execution wall duration.
    /// @param outcome Stable command result label.
    void finish_deferred_function_creation(
        std::uint64_t command_id, std::uint64_t parent_invocation_id,
        std::span<const AnalysisEvent> output_events,
        std::span<const AnalyzerTraceArtifactCount> artifacts_after,
        std::uint64_t elapsed_microseconds, std::string_view outcome,
        std::uint64_t targets_created, std::uint64_t placeholders_repaired,
        std::uint64_t targets_already_present, std::uint64_t targets_rejected,
        std::uint64_t targets_cancelled) noexcept {
        write_command_record([&](std::ostream& output) {
            output << ",\"record_type\":\"function_creation_command_finished\",\"command_id\":"
                   << command_id << ",\"parent_invocation_id\":" << parent_invocation_id
                   << ",\"elapsed_microseconds\":" << elapsed_microseconds << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"target_outcome_counts\":{\"created\":" << targets_created
                   << ",\"repaired\":" << placeholders_repaired
                   << ",\"already_present\":" << targets_already_present
                   << ",\"rejected\":" << targets_rejected
                   << ",\"cancelled\":" << targets_cancelled << '}';
            output << ",\"output_events\":";
            write_event_array(output, output_events);
            output << ",\"artifacts_after\":";
            write_counts(output, artifacts_after);
        });
    }

    /// Returns the absolute directory containing this run's shared and detail files.
    [[nodiscard]] const std::filesystem::path& run_directory() const noexcept {
        return run_directory_;
    }

    /// Returns the number of invocations whose start records were successfully opened.
    [[nodiscard]] std::size_t invocation_count() const noexcept {
        return invocation_count_;
    }

    /// Returns the first writer failure, if any.
    [[nodiscard]] const std::optional<std::string>& failure_message() const noexcept {
        return failure_;
    }

private:
    /// Selects the detail stream density while leaving shared invocation and command records intact.
    enum class DetailMode : std::uint8_t {
        full,
        decisions,
        commands
    };

    /// Reads the optional detail mode so large runs can retain causal decisions without per-instruction rows.
    /// @return Full tracing when unset, or decision tracing when explicitly requested.
    /// @throws std::runtime_error When the environment value is unsupported.
    [[nodiscard]] static DetailMode read_detail_mode() {
        const char* const value = std::getenv("RECODE_ANALYZER_JSONL_TRACE_DETAIL");
        if (value == nullptr || std::string_view{value}.empty() || std::string_view{value} == "full") {
            return DetailMode::full;
        }
        if (std::string_view{value} == "decisions") {
            return DetailMode::decisions;
        }
        if (std::string_view{value} == "commands") {
            return DetailMode::commands;
        }
        throw std::runtime_error("RECODE_ANALYZER_JSONL_TRACE_DETAIL must be 'full', 'decisions', or 'commands'.");
    }

    /// Returns whether a detail record belongs in the compact decision stream.
    /// @param record_type Stable JSONL detail record label supplied by the caller.
    /// @return True for callback boundaries and causal decisions retained by decision mode.
    [[nodiscard]] bool keep_detail_record(std::string_view record_type) const noexcept {
        if (detail_mode_ == DetailMode::full) {
            return true;
        }
        const bool invocation_boundary =
            record_type == "invocation_started" || record_type == "invocation_finished";
        return invocation_boundary ||
               (detail_mode_ == DetailMode::decisions &&
                (record_type == "function_candidate_decision" || record_type == "entry_point_seed_decision" ||
                 record_type == "analyzer_diagnostic"));
    }

    static void merge_address_ranges_in_place(std::vector<AddressRange>& ranges) {
        std::erase_if(ranges, [](const AddressRange& range) { return range.start > range.end; });
        std::ranges::sort(ranges, [](const AddressRange& left, const AddressRange& right) {
            return std::tie(left.start, left.end) < std::tie(right.start, right.end);
        });
        std::size_t merged_count{};
        for (const AddressRange& range : ranges) {
            if (merged_count == 0U) {
                ranges[merged_count++] = range;
                continue;
            }
            AddressRange& previous = ranges[merged_count - 1U];
            const bool touches = range.start <= previous.end ||
                                 (previous.end != std::numeric_limits<Address>::max() &&
                                  range.start == previous.end + 1U);
            if (touches) {
                previous.end = std::max(previous.end, range.end);
            } else {
                ranges[merged_count++] = range;
            }
        }
        ranges.resize(merged_count);
    }

    [[nodiscard]] static bool range_set_contains(std::span<const AddressRange> ranges, Address address) {
        const auto after = std::upper_bound(ranges.begin(), ranges.end(), address,
                                            [](Address value, const AddressRange& range) {
                                                return value < range.start;
                                            });
        return after != ranges.begin() && address <= std::prev(after)->end;
    }

    /// Projects native scheduler events to Ghidra's callback AddressSet without copying the source event's large
    /// address and trace vectors. In-place range compaction limits peak memory for multi-million-instruction batches.
    [[nodiscard]] static OracleEventProjection project_oracle_address_set_event(
        const AnalysisEvent& source, const AnalysisContext* context) {
        OracleEventProjection result{.source = &source,
                                     .memory_ranges = source.memory_ranges,
                                     .external_ranges = source.external_memory_ranges};
        if (source.kind == EventKind::code_added) {
            result.memory_ranges.clear();
            result.external_ranges.clear();
            const auto append_code_unit_range = [&](Address address) {
                if (context == nullptr) {
                    result.memory_ranges.push_back(AddressRange{address, address});
                    return;
                }
                const auto instruction = context->instructions().find(address);
                if (instruction == context->instructions().end() || instruction->second.instruction.length == 0U ||
                    static_cast<Address>(instruction->second.instruction.length - 1U) >
                        std::numeric_limits<Address>::max() - address) {
                    result.memory_ranges.push_back(AddressRange{address, address});
                    return;
                }
                result.memory_ranges.push_back(AddressRange{
                    address, address + static_cast<Address>(instruction->second.instruction.length - 1U)});
            };
            if (!source.trace_code_unit_addresses.empty() || !source.trace_point_addresses.empty()) {
                for (std::size_t index = 0U; index < source.trace_code_unit_addresses.size(); ++index) {
                    const Address address = source.trace_code_unit_addresses[index];
                    const std::uint8_t length = index < source.trace_code_unit_lengths.size()
                                                    ? source.trace_code_unit_lengths[index]
                                                    : std::uint8_t{};
                    if (length == 0U || static_cast<Address>(length - 1U) >
                                            std::numeric_limits<Address>::max() - address) {
                        append_code_unit_range(address);
                    } else {
                        result.memory_ranges.push_back(
                            AddressRange{address, address + static_cast<Address>(length - 1U)});
                    }
                }
                for (const Address address : source.trace_point_addresses) {
                    result.memory_ranges.push_back(AddressRange{address, address});
                }
            } else {
                for (std::size_t index = 0U; index < source.addresses.size(); ++index) {
                    const Address address = source.addresses[index];
                    const std::uint8_t length = index < source.trace_code_unit_lengths.size()
                                                    ? source.trace_code_unit_lengths[index]
                                                    : std::uint8_t{};
                    if (length != 0U && static_cast<Address>(length - 1U) <=
                                             std::numeric_limits<Address>::max() - address) {
                        result.memory_ranges.push_back(
                            AddressRange{address, address + static_cast<Address>(length - 1U)});
                    } else {
                        append_code_unit_range(address);
                    }
                }
            }
        } else if ((source.kind == EventKind::function_added || source.kind == EventKind::function_body_changed ||
                    source.kind == EventKind::function_changed) &&
                   !source.reanalyze_all_scope) {
            // Ghidra's functionDefined()/functionSignatureChanged() callback receives an AddressSet containing the
            // entry point only; a changed body is not a callback range.
            result.memory_ranges.clear();
            result.external_ranges.clear();
            for (const Address address : source.addresses) {
                result.memory_ranges.push_back(AddressRange{address, address});
            }
        }
        merge_address_ranges_in_place(result.memory_ranges);
        merge_address_ranges_in_place(result.external_ranges);
        const std::size_t base_memory_range_count = result.memory_ranges.size();
        for (const Address address : source.addresses) {
            if (range_set_contains(std::span<const AddressRange>{result.memory_ranges.data(), base_memory_range_count},
                                   address) ||
                range_set_contains(result.external_ranges, address)) {
                continue;
            }
            result.memory_ranges.push_back(AddressRange{address, address});
        }
        merge_address_ranges_in_place(result.memory_ranges);
        return result;
    }

    /// Computes the unique address-set cardinality without expanding ranges into individual addresses.
    /// External ranges remain separate because their offsets may overlap PE memory virtual addresses.
    [[nodiscard]] static std::uint64_t address_set_cardinality(
        std::span<const OracleEventProjection> events) {
        const auto ranges_cardinality = [&](auto select_ranges) {
            const auto later_range = [&](const RangeCursor& left, const RangeCursor& right) {
                const AddressRange& left_range = select_ranges(events[left.event_index])[left.range_index];
                const AddressRange& right_range = select_ranges(events[right.event_index])[right.range_index];
                return std::tie(left_range.start, left_range.end) > std::tie(right_range.start, right_range.end);
            };
            std::priority_queue<RangeCursor, std::vector<RangeCursor>, decltype(later_range)> pending{later_range};
            for (std::size_t event_index{}; event_index < events.size(); ++event_index) {
                if (!select_ranges(events[event_index]).empty())
                    pending.push(RangeCursor{event_index, 0U});
            }

            std::uint64_t cardinality{};
            std::optional<AddressRange> merged;
            const auto add_length = [&cardinality](const AddressRange& range) {
                const Address width = range.end - range.start;
                const std::uint64_t length = width == std::numeric_limits<Address>::max()
                                                 ? std::numeric_limits<std::uint64_t>::max()
                                                 : static_cast<std::uint64_t>(width) + 1U;
                if (length > std::numeric_limits<std::uint64_t>::max() - cardinality)
                    cardinality = std::numeric_limits<std::uint64_t>::max();
                else
                    cardinality += length;
            };
            while (!pending.empty()) {
                const RangeCursor cursor = pending.top();
                pending.pop();
                const auto& ranges = select_ranges(events[cursor.event_index]);
                const AddressRange& range = ranges[cursor.range_index];
                if (!merged) {
                    merged = range;
                } else {
                    const bool touches = range.start <= merged->end ||
                                         (merged->end != std::numeric_limits<Address>::max() &&
                                          range.start == merged->end + 1U);
                    if (touches) {
                        merged->end = std::max(merged->end, range.end);
                    } else {
                        add_length(*merged);
                        merged = range;
                    }
                }
                if (cursor.range_index + 1U < ranges.size())
                    pending.push(RangeCursor{cursor.event_index, cursor.range_index + 1U});
            }
            if (merged)
                add_length(*merged);
            return cardinality;
        };
        const std::uint64_t cardinality = ranges_cardinality(
            [](const OracleEventProjection& event) -> const std::vector<AddressRange>& { return event.memory_ranges; });
        const std::uint64_t external_cardinality = ranges_cardinality(
            [](const OracleEventProjection& event) -> const std::vector<AddressRange>& { return event.external_ranges; });
        if (external_cardinality > std::numeric_limits<std::uint64_t>::max() - cardinality) {
            return std::numeric_limits<std::uint64_t>::max();
        }
        return cardinality + external_cardinality;
    }

    static void write_oracle_event_array(std::ostream& output,
                                         std::span<const OracleEventProjection> events,
                                         std::int32_t priority) {
        output.put('[');
        for (std::size_t index = 0U; index < events.size(); ++index) {
            if (index != 0U) {
                output.put(',');
            }
            const OracleEventProjection& projection = events[index];
            const AnalysisEvent& event = *projection.source;
            output << "{\"kind\":";
            write_string(output, event_kind_name(event.kind));
            output << ",\"removed\":" << (event.removed ? "true" : "false")
                   << ",\"sequence\":" << event.sequence << ",\"last_sequence\":" << event.sequence
                   << ",\"source_event_count\":1,\"minimum_analyzer_priority\":" << priority
                   << ",\"addresses\":[";
            bool first_address = true;
            for (const AddressRange& range : projection.external_ranges) {
                if (!first_address) output.put(',');
                first_address = false;
                write_address(output, range.start);
            }
            for (const AddressRange& range : projection.memory_ranges) {
                if (!first_address) output.put(',');
                first_address = false;
                write_address(output, range.start);
            }
            output << "],\"address_batches\":[],\"memory_ranges\":[";
            bool first_range = true;
            const auto write_range = [&output, &first_range](const AddressRange& range) {
                if (!first_range) output.put(',');
                first_range = false;
                output << "{\"start\":";
                write_address(output, range.start);
                output << ",\"end\":";
                write_address(output, range.end);
                output.put('}');
            };
            for (const AddressRange& range : projection.external_ranges) write_range(range);
            for (const AddressRange& range : projection.memory_ranges) write_range(range);
            output << "]}";
        }
        output.put(']');
    }

    /// Keeps one JSONL input-address record below a bounded range count, even when an analyzer receives a huge set.
    static constexpr std::size_t input_range_batch_limit{256U};

    /// Counts bounded input range records needed to preserve large invocation inputs without one enormous JSON row.
    [[nodiscard]] static std::size_t oracle_input_range_batch_count(
        std::span<const OracleEventProjection> events) noexcept {
        std::size_t total_ranges{};
        for (const OracleEventProjection& event : events) {
            const std::size_t event_ranges = event.external_ranges.size() + event.memory_ranges.size();
            if (event_ranges > std::numeric_limits<std::size_t>::max() - total_ranges)
                return std::numeric_limits<std::size_t>::max();
            total_ranges += event_ranges;
        }
        if (total_ranges <= input_range_batch_limit)
            return 0U;

        std::size_t batches{};
        for (const OracleEventProjection& event : events) {
            const std::size_t event_ranges = event.external_ranges.size() + event.memory_ranges.size();
            const std::size_t event_batches = event_ranges / input_range_batch_limit +
                                              (event_ranges % input_range_batch_limit != 0U ? 1U : 0U);
            if (event_batches > std::numeric_limits<std::size_t>::max() - batches)
                return std::numeric_limits<std::size_t>::max();
            batches += event_batches;
        }
        return batches;
    }

    /// Writes oversized callback inputs as bounded complete JSONL records so a crash can truncate only one small row.
    void write_invocation_input_range_batches(std::string_view analyzer, std::int32_t priority,
                                              std::span<const OracleEventProjection> events) noexcept {
        for (std::size_t event_index{}; event_index < events.size() && !failure_; ++event_index) {
            const OracleEventProjection& projection = events[event_index];
            const AnalysisEvent& event = *projection.source;
            const std::size_t event_range_count = projection.external_ranges.size() + projection.memory_ranges.size();
            for (std::size_t range_offset{}; range_offset < event_range_count && !failure_;
                 range_offset += input_range_batch_limit) {
                const std::size_t range_count = std::min(input_range_batch_limit, event_range_count - range_offset);
                const auto range_at = [&](std::size_t index) -> const AddressRange& {
                    return index < projection.external_ranges.size()
                               ? projection.external_ranges[index]
                               : projection.memory_ranges[index - projection.external_ranges.size()];
                };
                write_invocation_row([&](std::ostream& output) {
                    output << ",\"record_type\":\"analyzer_invocation_input_range_batch\",\"analyzer\":";
                    write_string(output, analyzer);
                    output << ",\"priority\":" << priority << ",\"event_index\":" << event_index
                           << ",\"event_kind\":";
                    write_string(output, event_kind_name(event.kind));
                    output << ",\"sequence\":" << event.sequence << ",\"last_sequence\":" << event.sequence
                           << ",\"source_event_count\":1,\"range_offset\":" << range_offset
                           << ",\"addresses\":";
                    output.put('[');
                    for (std::size_t index{}; index < range_count; ++index) {
                        if (index != 0U)
                            output.put(',');
                        write_address(output, range_at(range_offset + index).start);
                    }
                    output << "],\"memory_ranges\":";
                    output.put('[');
                    for (std::size_t index{}; index < range_count; ++index) {
                        if (index != 0U)
                            output.put(',');
                        const AddressRange& range = range_at(range_offset + index);
                        output << "{\"start\":";
                        write_address(output, range.start);
                        output << ",\"end\":";
                        write_address(output, range.end);
                        output.put('}');
                    }
                    output.put(']');
                }, true);
            }
        }
    }

    struct ActiveInvocation {
        std::uint64_t id{};
        std::uint64_t detail_sequence{};
        std::string analyzer;
        std::string detail_name;
        std::ofstream detail_stream;
        std::map<std::string, std::uint64_t, std::less<>> mutation_counts;
    };

    [[nodiscard]] bool is_active() const noexcept {
        return !active_invocations_.empty() && active_invocations_.back().detail_stream.is_open() && !failure_;
    }

    static void write_string(std::ostream& output, std::string_view value) {
        constexpr char hex[] = "0123456789ABCDEF";
        output.put('"');
        for (const unsigned char byte : value) {
            switch (byte) {
                case '"': output << "\\\""; break;
                case '\\': output << "\\\\"; break;
                case '\b': output << "\\b"; break;
                case '\f': output << "\\f"; break;
                case '\n': output << "\\n"; break;
                case '\r': output << "\\r"; break;
                case '\t': output << "\\t"; break;
                default:
                    if (byte < 0x20U) {
                        output << "\\u00" << hex[(byte >> 4U) & 0x0fU] << hex[byte & 0x0fU];
                    } else {
                        output.put(static_cast<char>(byte));
                    }
                    break;
            }
        }
        output.put('"');
    }

    static void write_address(std::ostream& output, Address address) {
        std::format_to(std::ostreambuf_iterator<char>{output}, "\"0x{:X}\"", address);
    }

    template <typename Range>
    static void write_string_array(std::ostream& output, const Range& values) {
        output.put('[');
        bool first = true;
        for (const auto& value : values) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, value);
        }
        output.put(']');
    }

    template <typename Range>
    static void write_counts(std::ostream& output, const Range& counts) {
        output.put('{');
        bool first = true;
        for (const auto& count : counts) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, count.family);
            output.put(':');
            output << count.count;
        }
        output.put('}');
    }

    static void write_event(std::ostream& output, const AnalysisEvent& event) {
        // A callback summary is an AddressSet, not a mutation list. Code-added summaries can contain millions of
        // instruction starts and a matching per-instruction extent vector. Emit their exact byte coverage as merged
        // ranges (detail JSONL retains the individual mutations) to avoid duplicating that data in a giant JSON row.
        std::vector<AddressRange> compact_code_ranges;
        const std::span<const Address> code_unit_addresses = event.trace_code_unit_addresses.empty()
                                                                  ? std::span<const Address>{event.addresses}
                                                                  : std::span<const Address>{
                                                                        event.trace_code_unit_addresses};
        const bool compact_code_added = event.kind == EventKind::code_added && event.memory_ranges.empty() &&
                                        !code_unit_addresses.empty();
        if (compact_code_added) {
            compact_code_ranges.reserve(code_unit_addresses.size());
            for (std::size_t index = 0U; index < code_unit_addresses.size(); ++index) {
                const Address start = code_unit_addresses[index];
                const std::uint8_t length = index < event.trace_code_unit_lengths.size()
                                                ? event.trace_code_unit_lengths[index]
                                                : std::uint8_t{};
                const Address end = length == 0U || static_cast<Address>(length - 1U) >
                                                       std::numeric_limits<Address>::max() - start
                                        ? start
                                        : start + static_cast<Address>(length - 1U);
                compact_code_ranges.push_back(AddressRange{start, end});
            }
            std::ranges::sort(compact_code_ranges, [](const AddressRange& left, const AddressRange& right) {
                return std::tie(left.start, left.end) < std::tie(right.start, right.end);
            });
            std::size_t merged_count{};
            for (const AddressRange& range : compact_code_ranges) {
                if (merged_count == 0U) {
                    compact_code_ranges[merged_count++] = range;
                    continue;
                }
                AddressRange& previous = compact_code_ranges[merged_count - 1U];
                const bool touches = range.start <= previous.end ||
                                     (previous.end != std::numeric_limits<Address>::max() &&
                                      range.start == previous.end + 1U);
                if (touches) {
                    previous.end = std::max(previous.end, range.end);
                } else {
                    compact_code_ranges[merged_count++] = range;
                }
            }
            compact_code_ranges.resize(merged_count);
        }
        output << "{\"kind\":";
        write_string(output, event_kind_name(event.kind));
        output << ",\"removed\":" << (event.removed ? "true" : "false")
               << ",\"sequence\":" << event.sequence << ",\"last_sequence\":" << event.last_sequence
               << ",\"source_event_count\":" << event.source_event_count
               << ",\"minimum_analyzer_priority\":" << event.minimum_analyzer_priority << ",\"addresses\":[";
        const std::size_t address_count = compact_code_added ? compact_code_ranges.size() : event.addresses.size();
        for (std::size_t index = 0U; index < address_count; ++index) {
            if (index != 0U) {
                output.put(',');
            }
            write_address(output, compact_code_added ? compact_code_ranges[index].start : event.addresses[index]);
        }
        output << "],\"address_batches\":[";
        const std::size_t address_batch_count = compact_code_added ? 0U : event.address_batches.size();
        for (std::size_t index = 0U; index < address_batch_count; ++index) {
            if (index != 0U) {
                output.put(',');
            }
            const auto& batch = event.address_batches[index];
            output << "{\"first_address_index\":" << batch.first_address_index
                   << ",\"address_count\":" << batch.address_count << ",\"first_sequence\":"
                   << batch.first_sequence << ",\"last_sequence\":" << batch.last_sequence << '}';
        }
        output << "],\"memory_ranges\":[";
        bool first_memory_range = true;
        const auto write_memory_range = [&output, &first_memory_range](const AddressRange& range) {
            if (!first_memory_range) {
                output.put(',');
            }
            first_memory_range = false;
            output << "{\"start\":";
            write_address(output, range.start);
            output << ",\"end\":";
            write_address(output, range.end);
            output.put('}');
        };
        // Ghidra's AddressSet orders EXTERNAL_SPACE before the PE's RAM ranges. Preserve that flattened order
        // in the shared oracle trace format while keeping external ranges separate for native analyzers.
        for (const AddressRange& range : event.external_memory_ranges) {
            write_memory_range(range);
        }
        if (!event.memory_ranges.empty()) {
            for (const AddressRange& range : event.memory_ranges) {
                write_memory_range(range);
            }
        } else if (compact_code_added) {
            for (const AddressRange& range : compact_code_ranges) {
                write_memory_range(range);
            }
        } else if (event.kind == EventKind::code_added &&
                   (!event.trace_code_unit_addresses.empty() || !event.trace_code_unit_lengths.empty())) {
            // Deferred command output retains the native mutation granularity (one event per CodeUnit), while
            // Ghidra reports coalesced code ranges. Preserve exact byte coverage in the shared schema so the
            // comparator can canonicalize segmentation without discarding instruction extents.
            const std::span<const Address> code_unit_addresses = event.trace_code_unit_addresses.empty()
                                                                      ? std::span<const Address>{event.addresses}
                                                                      : std::span<const Address>{
                                                                            event.trace_code_unit_addresses};
            for (std::size_t index = 0U; index < code_unit_addresses.size(); ++index) {
                const Address start = code_unit_addresses[index];
                const std::uint8_t length = index < event.trace_code_unit_lengths.size()
                                                ? event.trace_code_unit_lengths[index]
                                                : std::uint8_t{};
                const Address end = length == 0U || static_cast<Address>(length - 1U) >
                                                       std::numeric_limits<Address>::max() - start
                                        ? start
                                        : start + static_cast<Address>(length - 1U);
                write_memory_range(AddressRange{start, end});
            }
        }
        output << "]}";
    }

    static void write_event_array(std::ostream& output, std::span<const AnalysisEvent> events) {
        output.put('[');
        bool first = true;
        for (const AnalysisEvent& event : events) {
            if (event.kind == EventKind::function_modifier_changed) {
                continue;
            }
            if (!first) {
                output.put(',');
            }
            first = false;
            write_event(output, event);
        }
        output.put(']');
    }

    [[nodiscard]] static std::size_t visible_event_count(std::span<const AnalysisEvent> events) noexcept {
        return static_cast<std::size_t>(std::ranges::count_if(events, [](const AnalysisEvent& event) {
            return event.kind != EventKind::function_modifier_changed;
        }));
    }

    static void write_kind_count_object(std::ostream& output,
                                        const std::map<std::string, std::uint64_t, std::less<>>& counts) {
        output.put('{');
        bool first = true;
        for (const auto& [kind, count] : counts) {
            if (!first) {
                output.put(',');
            }
            first = false;
            write_string(output, kind);
            output.put(':');
            output << count;
        }
        output.put('}');
    }

    static std::string_view event_kind_name(EventKind kind) noexcept {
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
            case EventKind::flow_changed: return "flow_changed";
            case EventKind::constant_added: return "constant_added";
            case EventKind::function_name_changed: return "function_name_changed";
            case EventKind::function_body_changed: return "function_body_changed";
            case EventKind::function_modifier_changed: return "function_modifier_changed";
        }
        return "unknown";
    }

    static std::string_view reference_kind_name(ReferenceKind kind) noexcept {
        switch (kind) {
            case ReferenceKind::fallthrough: return "FALL_THROUGH";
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
            case ReferenceKind::parameter: return "PARAM";
            case ReferenceKind::indirection: return "INDIRECTION";
        }
        return "UNKNOWN";
    }

    static std::string_view reference_access_name(ReferenceAccess access) noexcept {
        switch (access) {
            case ReferenceAccess::unspecified: return "unspecified";
            case ReferenceAccess::read: return "read";
            case ReferenceAccess::write: return "write";
            case ReferenceAccess::read_write: return "read_write";
        }
        return "unspecified";
    }

    static std::string filename_slug(std::string_view value) {
        std::string slug;
        slug.reserve(std::min<std::size_t>(value.size(), 64U));
        for (const unsigned char character : value) {
            if (slug.size() == 64U) {
                break;
            }
            slug.push_back(std::isalnum(character) != 0 ? static_cast<char>(std::tolower(character)) : '_');
        }
        while (!slug.empty() && slug.back() == '_') {
            slug.pop_back();
        }
        return slug.empty() ? "analyzer" : slug;
    }

    template <typename Writer>
    void write_detail_record(std::string_view record_type, Writer&& writer) noexcept {
        if (!is_active() || !keep_detail_record(record_type)) {
            return;
        }
        try {
            ActiveInvocation& invocation = active_invocations_.back();
            auto& output = invocation.detail_stream;
            output << "{\"schema_version\":1,\"run_id\":";
            write_string(output, run_id_);
            output << ",\"invocation_id\":" << invocation.id << ",\"sequence\":"
                   << ++invocation.detail_sequence << ",\"record_type\":";
            write_string(output, record_type);
            writer(output);
            output << "}\n";
            if (!output) {
                fail("Failed while writing an analyzer invocation detail record.");
            } else {
            }
        } catch (const std::exception& error) {
            fail(std::string{"Failed while writing an analyzer invocation detail record: "} + error.what());
        } catch (...) {
            fail("Failed while writing an analyzer invocation detail record.");
        }
    }

    void write_invocation_start(std::string_view analyzer, std::int32_t priority,
                                std::span<const EventKind> triggers,
                                std::span<const std::string_view> callback_methods,
                                std::span<const OracleEventProjection> input_events,
                                std::uint64_t input_address_count,
                                std::size_t input_range_batch_count,
                                std::span<const AnalyzerTraceArtifactCount> artifacts_before,
                                bool cache_preferred) noexcept {
        write_invocation_row([&](std::ostream& output) {
            output << ",\"record_type\":\"analyzer_invocation_started\",\"analyzer\":";
            write_string(output, analyzer);
            output << ",\"priority\":" << priority << ",\"trigger_kinds\":[";
            for (std::size_t index = 0U; index < triggers.size(); ++index) {
                if (index != 0U) {
                    output.put(',');
                }
                write_string(output, event_kind_name(triggers[index]));
            }
            output << "],\"callback_methods\":";
            write_string_array(output, callback_methods);
            output << ",\"cache_preferred\":" << (cache_preferred ? "true" : "false")
                   << ",\"detail_file\":";
            write_string(output, active_invocations_.back().detail_name);
            output << ",\"input_address_count\":" << input_address_count << ",\"input_events\":";
            if (input_range_batch_count == 0U) {
                write_oracle_event_array(output, input_events, priority);
            } else {
                // The exact large input follows in bounded analyzer_invocation_input_range_batch rows.
                output.put('[');
                output.put(']');
            }
            output << ",\"input_range_batch_count\":" << input_range_batch_count;
            output << ",\"artifacts_before\":";
            write_counts(output, artifacts_before);
        });
    }

    void write_invocation_finish(std::string_view detail_name, std::span<const AnalysisEvent> output_events,
                                 std::span<const AnalyzerTraceArtifactCount> artifacts_after,
                                 std::uint64_t elapsed_microseconds, std::string_view outcome,
                                 std::string_view error) noexcept {
        write_invocation_row([&](std::ostream& output) {
            output << ",\"record_type\":\"analyzer_invocation_finished\",\"analyzer\":";
            write_string(output, active_invocations_.back().analyzer);
            output << ",\"detail_file\":";
            write_string(output, detail_name);
            output << ",\"outcome\":";
            write_string(output, outcome);
            output << ",\"elapsed_microseconds\":" << elapsed_microseconds
                   << ",\"output_events\":";
            write_event_array(output, output_events);
            output << ",\"artifacts_after\":";
            write_counts(output, artifacts_after);
            output << ",\"mutation_count\":";
            std::uint64_t mutation_count{};
            for (const auto& [kind, count] : active_invocations_.back().mutation_counts) {
                static_cast<void>(kind);
                mutation_count += count;
            }
            output << mutation_count << ",\"mutation_counts_by_kind\":";
            write_kind_count_object(output, active_invocations_.back().mutation_counts);
            if (!error.empty()) {
                output << ",\"error\":";
                write_string(output, error);
            }
        });
    }

    template <typename Writer>
    void write_invocation_row(Writer&& writer, bool flush_after = false) noexcept {
        if (failure_ || !invocation_stream_.is_open()) {
            return;
        }
        try {
            auto& output = invocation_stream_;
            output << "{\"schema_version\":1,\"run_id\":";
            write_string(output, run_id_);
            output << ",\"invocation_id\":" << active_invocations_.back().id;
            writer(output);
            output << "}\n";
            if (flush_after)
                output.flush();
            if (!output) {
                fail("Failed while writing the analyzer invocation stream.");
            }
        } catch (const std::exception& error) {
            fail(std::string{"Failed while writing the analyzer invocation stream: "} + error.what());
        } catch (...) {
            fail("Failed while writing the analyzer invocation stream.");
        }
    }

    template <typename Writer>
    void write_command_record(Writer&& writer) noexcept {
        if (failure_ || !command_stream_.is_open()) {
            return;
        }
        try {
            auto& output = command_stream_;
            output << "{\"schema_version\":1,\"run_id\":";
            write_string(output, run_id_);
            writer(output);
            output << "}\n";
            if (!output) {
                fail("Failed while writing an analyzer deferred-command record.");
            }
        } catch (const std::exception& error) {
            fail(std::string{"Failed while writing an analyzer deferred-command record: "} + error.what());
        } catch (...) {
            fail("Failed while writing an analyzer deferred-command record.");
        }
    }

    void fail(std::string message) noexcept {
        if (!failure_) {
            failure_ = std::move(message);
        }
        for (auto& invocation : active_invocations_) {
            if (invocation.detail_stream.is_open()) {
                invocation.detail_stream.close();
            }
        }
        if (command_stream_.is_open()) {
            command_stream_.close();
        }
    }

    std::filesystem::path root_;
    DetailMode detail_mode_{DetailMode::full};
    std::filesystem::path run_directory_;
    std::ofstream invocation_stream_;
    std::ofstream command_stream_;
    std::string run_id_;
    std::uint64_t next_invocation_id_{1U};
    std::vector<ActiveInvocation> active_invocations_;
    std::size_t invocation_count_{};
    std::optional<std::string> failure_;
};

/// Temporarily composes JSONL callbacks with the context's existing oracle or CLI observers.
class AnalyzerJsonlTraceObserverScope final {
public:
    /// Installs trace observers without replacing callbacks already owned by the analysis caller.
    AnalyzerJsonlTraceObserverScope(AnalysisContext& context, AnalyzerJsonlTrace& trace)
        : context_(context), trace_(trace) {
        previous_trace_callback_ranges_enabled_ = context_.exchange_trace_callback_ranges_enabled(true);
        previous_mutation_observer_ = context_.exchange_event_observer(
            [this](const AnalysisContext&, const AnalysisMutation& mutation) {
                trace_.record_mutation(context_, mutation);
                if (previous_mutation_observer_) {
                    previous_mutation_observer_(context_, mutation);
                }
            });
        previous_candidate_facts_handler_ = context_.exchange_function_candidate_decision_facts_handler(
            [this](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
                   std::optional<Address> owner, const FunctionCandidateDecisionFacts& facts) {
                trace_.record_candidate_decision(entry, producer, outcome, reason, owner, facts);
            });
        previous_diagnostic_handler_ = context_.exchange_analyzer_diagnostic_handler(
            [this](std::string_view name, const FunctionCandidateDecisionFacts& facts) {
                trace_.record_analyzer_diagnostic(name, facts);
                if (previous_diagnostic_handler_) {
                    previous_diagnostic_handler_(name, facts);
                }
            });
        previous_seed_decision_handler_ = context_.exchange_entry_point_seed_decision_handler(
            [this](Address entry, std::string_view stage, std::string_view outcome, std::string_view reason,
                   const FunctionCandidateDecisionFacts& facts) {
                trace_.record_entry_point_seed_decision(entry, stage, outcome, reason, facts);
            });
        previous_work_progress_handler_ = context_.exchange_analyzer_work_progress_handler(
            [this](const AnalyzerWorkProgressSnapshot& progress) {
                trace_.record_work_progress(progress);
                if (previous_work_progress_handler_) {
                    previous_work_progress_handler_(progress);
                }
            });
        previous_disassembly_instruction_handler_ = context_.exchange_disassembly_instruction_trace_handler(
            [this](Address address, std::uint32_t length) {
                if (context_.active_analyzer_name() == "Disassemble Entry Points") {
                    trace_.record_disassembly_instruction(address, length);
                }
                if (previous_disassembly_instruction_handler_) {
                    previous_disassembly_instruction_handler_(address, length);
                }
            });
    }

    AnalyzerJsonlTraceObserverScope(const AnalyzerJsonlTraceObserverScope&) = delete;
    AnalyzerJsonlTraceObserverScope& operator=(const AnalyzerJsonlTraceObserverScope&) = delete;

    /// Restores the context callbacks that were installed before tracing started.
    ~AnalyzerJsonlTraceObserverScope() {
        static_cast<void>(context_.exchange_trace_callback_ranges_enabled(previous_trace_callback_ranges_enabled_));
        static_cast<void>(context_.exchange_event_observer(std::move(previous_mutation_observer_)));
        static_cast<void>(context_.exchange_function_candidate_decision_facts_handler(
            std::move(previous_candidate_facts_handler_)));
        static_cast<void>(context_.exchange_analyzer_diagnostic_handler(std::move(previous_diagnostic_handler_)));
        static_cast<void>(context_.exchange_entry_point_seed_decision_handler(std::move(previous_seed_decision_handler_)));
        static_cast<void>(context_.exchange_analyzer_work_progress_handler(std::move(previous_work_progress_handler_)));
        static_cast<void>(context_.exchange_disassembly_instruction_trace_handler(
            std::move(previous_disassembly_instruction_handler_)));
    }

private:
    AnalysisContext& context_;
    AnalyzerJsonlTrace& trace_;
    AnalysisMutationObserver previous_mutation_observer_;
    FunctionCandidateDecisionFactsHandler previous_candidate_facts_handler_;
    AnalyzerDiagnosticHandler previous_diagnostic_handler_;
    EntryPointSeedDecisionHandler previous_seed_decision_handler_;
    AnalyzerWorkProgressHandler previous_work_progress_handler_;
    DisassemblyFlowInstructionHandler previous_disassembly_instruction_handler_;
    bool previous_trace_callback_ranges_enabled_{};
};

/// Captures candidate decisions generated after an analyzer callback has queued deferred function creation.
class AnalyzerJsonlTraceDeferredFunctionCreationScope final {
public:
    /// Installs temporary observers that route mutations and optional nested creation decisions to the command stream.
    /// @param context Analysis context whose creation callback is active for the deferred command.
    /// @param trace Trace writer that owns the shared deferred-command JSONL stream.
    /// @param command_id Scheduler sequence identifying the command being applied.
    /// @param parent_invocation_id Analyzer callback that submitted the command, or zero for restored work.
    /// @remarks Existing decision handlers are chained and restored on destruction, so instrumentation does not alter
    /// analyzer callback ownership or lifetime.
    AnalyzerJsonlTraceDeferredFunctionCreationScope(AnalysisContext& context, AnalyzerJsonlTrace& trace,
                                                     std::uint64_t command_id,
                                                     std::uint64_t parent_invocation_id,
                                                     bool capture_candidate_decisions = true)
        : context_(context), trace_(trace), command_id_(command_id),
          parent_invocation_id_(parent_invocation_id),
          capture_candidate_decisions_(capture_candidate_decisions) {
        previous_mutation_observer_ = context_.exchange_event_observer(
            [this](const AnalysisContext& context, const AnalysisMutation& mutation) {
                trace_.record_deferred_function_creation_mutation(
                    command_id_, parent_invocation_id_, context, mutation);
                if (previous_mutation_observer_) {
                    previous_mutation_observer_(context, mutation);
                }
            });
        if (capture_candidate_decisions_) {
            previous_handler_ = context_.exchange_function_candidate_decision_facts_handler(
                [this](Address entry, std::string_view producer, std::string_view outcome,
                       std::string_view reason, std::optional<Address> owner,
                       const FunctionCandidateDecisionFacts& facts) {
                    trace_.record_deferred_function_creation_decision(
                        command_id_, parent_invocation_id_, entry, producer, outcome, reason, owner, facts);
                    if (previous_handler_) {
                        previous_handler_(entry, producer, outcome, reason, owner, facts);
                    }
                });
        }
    }

    /// Restores the decision handler that was installed before this command began.
    ~AnalyzerJsonlTraceDeferredFunctionCreationScope() {
        if (capture_candidate_decisions_) {
            static_cast<void>(context_.exchange_function_candidate_decision_facts_handler(
                std::move(previous_handler_)));
        }
        static_cast<void>(context_.exchange_event_observer(std::move(previous_mutation_observer_)));
    }

    /// Prevents copying the scoped callback owner and installing duplicate restoration actions.
    AnalyzerJsonlTraceDeferredFunctionCreationScope(const AnalyzerJsonlTraceDeferredFunctionCreationScope&) = delete;

    /// Prevents assigning a scoped callback owner whose references and restoration target are fixed at construction.
    AnalyzerJsonlTraceDeferredFunctionCreationScope& operator=(
        const AnalyzerJsonlTraceDeferredFunctionCreationScope&) = delete;

private:
    AnalysisContext& context_;
    AnalyzerJsonlTrace& trace_;
    std::uint64_t command_id_{};
    std::uint64_t parent_invocation_id_{};
    bool capture_candidate_decisions_{};
    AnalysisMutationObserver previous_mutation_observer_;
    FunctionCandidateDecisionFactsHandler previous_handler_;
};

} // namespace recode::analyzer
