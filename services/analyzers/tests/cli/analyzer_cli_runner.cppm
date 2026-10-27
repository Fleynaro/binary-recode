// Module purpose: This module owns the analyzer benchmark lifecycle: loading a fresh PE-backed context for every pass,
// registering the built-in pipeline, attaching real-time oracle/progress observers, and producing compact timing and
// artifact summaries. It deliberately discards each full context after counting its artifacts.
module;

#include <nlohmann/json.hpp>

export module analyzer_cli_runner;

import analyzer_cli_config;
import analyzer_cli_differential;
import analyzer_cli_oracle;
import analyzer_cli_progress;
import analyzer_context;
import analyzer_manager;
import analyzer_types;
import pe_loader;
import recode.observability.telemetry;
import std;

export namespace recode::analyzer::cli {

namespace telemetry = recode::observability::telemetry;

/// Runs fresh-context analyzer passes and aggregates per-analyzer benchmark measurements.
class BenchmarkRunner final {
public:
    /// Creates a runner from a fully expanded and validated CLI configuration.
    /// @param configuration Effective settings and paths for the benchmark session.
    explicit BenchmarkRunner(CliConfiguration configuration)
        : configuration_(std::move(configuration)),
          progress_monitor_(std::make_unique<ProgressMonitor>(configuration_)) {}

    /// Executes requested passes, writes the final summary, and prints a readable report.
    /// @return Zero when every attempted pass completed within its oracle allowance; otherwise a non-zero failure code.
    [[nodiscard]] int run() {
        const auto session_started = std::chrono::steady_clock::now();
        const std::string session_start_utc = timestamp_utc();
        std::vector<nlohmann::json> runs;
        runs.reserve(configuration_.repeat_count);
        bool tolerated_oracle_errors = false;

        for (std::size_t run_index = 1U; run_index <= configuration_.repeat_count; ++run_index) {
            auto result = run_pass(run_index);
            tolerated_oracle_errors = tolerated_oracle_errors ||
                                      result.value("status", std::string{}) == "completed_with_tolerated_errors";
            const bool failed = result.value("status", std::string{}) == "failed";
            runs.push_back(std::move(result));
            if (failed) {
                // A pass that exceeded the oracle budget is already a decisive failure and should not consume more runs.
                break;
            }
        }

        const auto elapsed = std::chrono::steady_clock::now() - session_started;
        const std::string final_status = std::ranges::any_of(runs, [](const auto& run) {
                                               return run.value("status", std::string{}) == "failed";
                                           })
                                             ? "failed"
                                             : tolerated_oracle_errors ? "completed_with_tolerated_errors"
                                                                       : "completed";
        const auto summary = build_summary(runs, final_status, session_start_utc, timestamp_utc(), elapsed);
        write_summary(summary);
        print_summary(summary);
        return final_status == "failed" ? 1 : 0;
    }

private:
    /// Writes the final native bookmark set in the same address/category shape as the Ghidra exporter.
    /// @param context Completed or partially completed analysis context whose retained bookmarks are exported.
    /// @param output_path Destination JSON file replaced after the inventory is fully assembled.
    /// @param executable_path Input binary named in the inventory metadata.
    /// @param enabled_analyzers Analyzer names that ran in the current pass.
    /// @throws std::runtime_error If the output directory or file cannot be written.
    static void write_native_bookmark_inventory(const AnalysisContext& context,
                                                const std::filesystem::path& output_path,
                                                const std::filesystem::path& executable_path,
                                                const std::vector<std::string>& enabled_analyzers) {
        std::vector<nlohmann::json> bookmarks;
        for (const auto& bookmark : context.bookmarks()) {
            std::ostringstream address;
            address << "0x" << std::uppercase << std::hex << bookmark.address;
            bookmarks.push_back({{"address", address.str()}, {"category", bookmark.category},
                                 {"comment", bookmark.comment}});
        }
        // Fixed-width PE virtual addresses keep lexical order stable and make this inventory reproducible.
        std::ranges::sort(bookmarks, [](const nlohmann::json& left, const nlohmann::json& right) {
            return std::tuple{left.at("address").get<std::string>(),
                              left.at("category").get<std::string>(),
                              left.at("comment").get<std::string>()} <
                   std::tuple{right.at("address").get<std::string>(),
                              right.at("category").get<std::string>(),
                              right.at("comment").get<std::string>()};
        });
        nlohmann::json counts_by_category = nlohmann::json::object();
        for (const auto& bookmark : bookmarks) {
            const std::string category = bookmark.at("category").get<std::string>();
            counts_by_category[category] = counts_by_category.value(category, 0U) + 1U;
        }
        const nlohmann::json inventory{
            {"schema_version", 1},
            {"input_executable", executable_path.filename().string()},
            {"enabled_analyzers", enabled_analyzers},
            {"definition", "All native bookmarks retained in AnalysisContext after the pass"},
            {"count", bookmarks.size()},
            {"counts_by_category", std::move(counts_by_category)},
            {"bookmarks", std::move(bookmarks)},
        };
        const auto parent = output_path.parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
        std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not write native bookmark inventory to '" + output_path.string() + "'.");
        }
        output << inventory.dump(2) << '\n';
        if (!output) {
            throw std::runtime_error("Native bookmark inventory write failed for '" + output_path.string() + "'.");
        }
    }

    /// Writes an opt-in row-level stack inventory for comparisons that need more than the summary cardinality.
    /// @param context Completed or partially completed native analysis context.
    /// @param output_path Destination JSON file replaced after the inventory is assembled.
    /// @param executable_path Input executable named in the inventory metadata.
    /// @param enabled_analyzers Analyzer names active in the current pass.
    /// @param run_index One-based analysis pass number for repeated runs.
    static void write_native_stack_variable_inventory(const AnalysisContext& context,
                                                      const std::filesystem::path& output_path,
                                                      const std::filesystem::path& executable_path,
                                                      const std::vector<std::string>& enabled_analyzers,
                                                      std::size_t run_index) {
        const auto format_address = [](Address address) {
            std::ostringstream formatted;
            formatted << "0x" << std::uppercase << std::hex << address;
            return formatted.str();
        };
        nlohmann::json functions = nlohmann::json::array();
        std::size_t variable_count{};
        for (const auto& [entry, function] : context.functions()) {
            if (function.external || function.stack_variables.empty()) {
                continue;
            }
            auto ordered_variables = function.stack_variables;
            std::ranges::sort(ordered_variables, [](const StackVariable& left, const StackVariable& right) {
                return std::tuple{left.offset, left.size, left.name, left.parameter} <
                       std::tuple{right.offset, right.size, right.name, right.parameter};
            });
            nlohmann::json variables = nlohmann::json::array();
            for (const auto& variable : ordered_variables) {
                variables.push_back({{"offset", variable.offset},
                                     {"size", variable.size},
                                     {"name", variable.name},
                                     {"parameter", variable.parameter}});
            }
            variable_count += ordered_variables.size();
            functions.push_back({{"entry_address", format_address(entry)},
                                 {"name", function.name},
                                 {"stack_frame_size", function.stack_frame_size},
                                 {"stack_pointer_delta", function.stack_pointer_delta},
                                 {"frame_pointer", function.frame_pointer
                                                       ? nlohmann::json(*function.frame_pointer)
                                                       : nlohmann::json(nullptr)},
                                 {"variables", std::move(variables)}});
        }
        const nlohmann::json inventory{
            {"schema_version", 1},
            {"input_executable", executable_path.filename().string()},
            {"run", run_index},
            {"enabled_analyzers", enabled_analyzers},
            {"variable_count", variable_count},
            {"functions", std::move(functions)},
        };
        const auto parent = output_path.parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
        std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not write native stack-variable inventory to '" + output_path.string() + "'.");
        }
        output << inventory.dump(2) << '\n';
        if (!output) {
            throw std::runtime_error("Native stack-variable inventory write failed for '" + output_path.string() + "'.");
        }
    }

    /// Writes per-instruction native stack references in the same row shape as the Ghidra diagnostic exporter.
    /// @param context Completed or partially completed native analysis context.
    /// @param output_path Destination JSON file replaced after the rows are assembled.
    /// @param executable_path Input executable named in the inventory metadata.
    /// @param enabled_analyzers Analyzer names active in the current pass.
    /// @param run_index One-based analysis pass number for repeated runs.
    static void write_native_stack_reference_inventory(const AnalysisContext& context,
                                                       const std::filesystem::path& output_path,
                                                       const std::filesystem::path& executable_path,
                                                       const std::vector<std::string>& enabled_analyzers,
                                                       std::size_t run_index) {
        const auto format_address = [](Address address) {
            std::ostringstream formatted;
            formatted << "0x" << std::uppercase << std::hex << address;
            return formatted.str();
        };
        const auto format_stack_offset = [](std::int64_t offset) {
            const bool negative = offset < 0;
            const auto magnitude = negative ? static_cast<std::uint64_t>(-(offset + 1)) + 1U
                                            : static_cast<std::uint64_t>(offset);
            std::ostringstream formatted;
            formatted << "Stack[" << (negative ? "-0x" : "0x") << std::uppercase << std::hex << magnitude << ']';
            return formatted.str();
        };
        std::vector<nlohmann::json> references;
        for (const auto& reference : context.references()) {
            if (reference.kind != ReferenceKind::stack || !reference.stack_offset) {
                continue;
            }
            const auto* function = context.function_containing(reference.source);
            references.push_back({
                {"function_entry", function == nullptr ? nlohmann::json(nullptr)
                                                         : nlohmann::json(format_address(function->entry))},
                {"function_name", function == nullptr ? nlohmann::json(nullptr) : nlohmann::json(function->name)},
                {"source_address", format_address(reference.source)},
                {"target", format_stack_offset(*reference.stack_offset)},
            });
        }
        std::ranges::sort(references, [](const nlohmann::json& left, const nlohmann::json& right) {
            return std::tuple{left.at("source_address").get<std::string>(), left.at("target").get<std::string>()} <
                   std::tuple{right.at("source_address").get<std::string>(), right.at("target").get<std::string>()};
        });
        const nlohmann::json inventory{
            {"schema_version", 1},
            {"input_executable", executable_path.filename().string()},
            {"run", run_index},
            {"enabled_analyzers", enabled_analyzers},
            {"reference_count", references.size()},
            {"references", std::move(references)},
        };
        const auto parent = output_path.parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
        std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not write native stack-reference inventory to '" + output_path.string() + "'.");
        }
        output << inventory.dump(2) << '\n';
        if (!output) {
            throw std::runtime_error("Native stack-reference inventory write failed for '" + output_path.string() + "'.");
        }
    }

    /// Loads the executable, executes one isolated analysis pass, and returns only aggregate measurements.
    /// @param run_index One-based pass number used by the progress and summary reports.
    /// @return Compact run record with timings, entity counts, oracle status, and diagnostics.
    [[nodiscard]] nlohmann::json run_pass(std::size_t run_index) {
        const auto run_started = std::chrono::steady_clock::now();
        const std::string run_started_utc = timestamp_utc();
        progress_monitor_->begin_run(configuration_, run_index, configuration_.repeat_count);
        telemetry::Span pass_span{"analysis.analyzer_cli.pass", telemetry::current_operation_id(),
                                  telemetry::SpanKind::internal, "analyzer"};
        pass_span.attribute("recode.analysis.run_index", static_cast<std::int64_t>(run_index));
        pass_span.attribute("recode.analysis.repeat_count", static_cast<std::int64_t>(configuration_.repeat_count));
        pass_span.attribute("recode.analysis.strings_oracle.enabled", !configuration_.strings_oracle_path.empty());

        std::unique_ptr<AnalysisContext> context;
        std::unique_ptr<OracleIndex> oracle;
        std::unique_ptr<StringOracleIndex> strings_oracle;
        std::optional<AnalysisProgressSnapshot> latest_progress;
        std::optional<DisassemblyProgressSnapshot> latest_disassembly_progress;
        std::optional<AnalyzerWorkProgressSnapshot> latest_analyzer_work_progress;
        std::unique_ptr<DifferentialTraceWriter> differential_trace;
        std::optional<std::filesystem::path> differential_pass_directory;
        std::optional<std::filesystem::path> strings_differential_pass_directory;
        std::optional<std::size_t> differential_discrepancy_count;
        std::optional<std::size_t> differential_string_dossier_count;
        std::optional<std::string> traced_active_analyzer;
        std::map<std::string, std::size_t, std::less<>> traced_invocation_counts;
        std::atomic_bool analyzer_results_ready{};
        std::map<std::string, std::uint64_t, std::less<>> observer_overhead_by_analyzer;
        AnalysisResult analysis_result;
        std::string pass_status{"failed"};
        std::string failure_message;
        bool pass_timed_out{};

        try {
            auto image = pe::PeLoader::load_file(configuration_.executable_path);
            if (!image) {
                throw std::runtime_error("PE loader rejected the target: " + image.error().message);
            }
            context = std::make_unique<AnalysisContext>(std::move(*image), "x86-64.sla");
            context->options() = configuration_.analysis_options;
            context->set_diagnostic_trace_addresses(configuration_.trace_addresses);
            context->set_analyzer_cache_configuration_identity(
                configuration_.analyzer_cache_configuration_identity);
            // Oracle validation uses exact normalized ranges and this CLI discards the context after summarizing, so
            // avoid expanding every function byte into a second address tree during a memory-heavy benchmark pass.
            context->set_materialize_function_body_bytes(false);
            // Replayable proposal bodies exist for production persistence, but this transient benchmark verifies
            // selected bodies live and discards the context, so retain only compact duplicate-aware counts.

            if (configuration_.oracle_enabled) {
                oracle = std::make_unique<OracleIndex>(configuration_.oracle_path,
                                                       configuration_.allowed_oracle_errors,
                                                       configuration_.require_all_functions);
            }
            if (!configuration_.strings_oracle_path.empty()) {
                strings_oracle = std::make_unique<StringOracleIndex>(configuration_.strings_oracle_path);
            }
            if (configuration_.differential_report_directory) {
                if (oracle == nullptr) {
                    throw std::runtime_error("Differential reports require an initialized function oracle.");
                }
                auto report_directory = *configuration_.differential_report_directory;
                if (configuration_.repeat_count > 1U) {
                    std::ostringstream run_directory;
                    run_directory << "run_" << std::setfill('0') << std::setw(3) << run_index;
                    report_directory /= run_directory.str();
                }
                std::filesystem::create_directories(report_directory);
                differential_pass_directory = report_directory;
                differential_trace = std::make_unique<DifferentialTraceWriter>(
                    report_directory / "native-trace.jsonl");
                differential_trace->write("trace_started", "native", std::nullopt, "enabled",
                                           "differential_trace_configured",
                                           {{"target", configuration_.executable_path.string()},
                                            {"oracle", configuration_.oracle_path.string()}});
            }
            if (strings_oracle != nullptr && configuration_.strings_differential_report_directory) {
                auto report_directory = *configuration_.strings_differential_report_directory;
                if (configuration_.repeat_count > 1U) {
                    std::ostringstream run_directory;
                    run_directory << "run_" << std::setfill('0') << std::setw(3) << run_index;
                    report_directory /= run_directory.str();
                }
                std::filesystem::create_directories(report_directory);
                strings_differential_pass_directory = std::move(report_directory);
            } else if (strings_oracle != nullptr && differential_pass_directory) {
                strings_differential_pass_directory = *differential_pass_directory / "strings";
                std::filesystem::create_directories(*strings_differential_pass_directory);
            }
            AutoAnalysisManager manager(*context);
            manager.register_builtin_analyzers();
            manager.set_progress_handler([&](const AnalysisProgressSnapshot& progress) {
                if (differential_trace != nullptr) {
                    if (traced_active_analyzer &&
                        (!progress.active_analyzer_id || *traced_active_analyzer != *progress.active_analyzer_id)) {
                        const auto previous = std::ranges::find_if(
                            progress.analyzers, [&](const AnalyzerProgressEntry& analyzer) {
                                return analyzer.id == *traced_active_analyzer;
                            });
                        const bool failed = previous != progress.analyzers.end() &&
                                            previous->state == AnalyzerProgressState::failed;
                        differential_trace->write(
                            "analyzer_exit",
                            previous == progress.analyzers.end() ? *traced_active_analyzer : previous->name,
                            std::nullopt, failed ? "failed" : "completed", "analyzer_dispatch_transition",
                            {{"stage", progress.stage}, {"message", progress.message}});
                        traced_active_analyzer.reset();
                    }
                    if (progress.active_analyzer_id) {
                        const auto active = std::ranges::find_if(
                            progress.analyzers, [&](const AnalyzerProgressEntry& analyzer) {
                                return analyzer.id == *progress.active_analyzer_id;
                            });
                        if (active != progress.analyzers.end()) {
                            const auto [seen, inserted] = traced_invocation_counts.try_emplace(
                                active->id, active->invocation_count);
                            if (inserted || active->invocation_count > seen->second) {
                                seen->second = active->invocation_count;
                                differential_trace->write(
                                    "analyzer_enter", active->name, std::nullopt, "running",
                                    "analyzer_callback_entered",
                                    {{"id", active->id}, {"invocation_count", active->invocation_count},
                                     {"stage", progress.stage}, {"message", progress.message}});
                            }
                            traced_active_analyzer = active->id;
                        }
                    }
                }
                latest_progress = progress;
                if (progress.stage == "analyzer_results_ready") {
                    // This manager checkpoint follows every analyzer callback; only its bounded result handoff may
                    // use the small completion grace when the 50-minute pass deadline is reached.
                    analyzer_results_ready.store(true, std::memory_order_release);
                }
                publish_progress(*progress_monitor_, progress, *context, oracle.get());
            });
            context->set_disassembly_progress_handler([&](const DisassemblyProgressSnapshot& progress) {
                latest_disassembly_progress = progress;
                progress_monitor_->on_disassembly_progress(progress, *context, oracle.get());
            });
            context->set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
                latest_analyzer_work_progress = progress;
                progress_monitor_->on_analyzer_work_progress(progress, *context, oracle.get());
            });
            context->set_event_observer([&](const AnalysisContext& observed_context, const AnalysisMutation& event) {
                const bool function_mutation_event =
                    event.kind == EventKind::function_added || event.kind == EventKind::function_changed ||
                    event.kind == EventKind::function_body_changed || event.kind == EventKind::function_name_changed;
                if (differential_trace != nullptr && function_mutation_event) {
                    const Function* changed = observed_context.function_at(event.address);
                    nlohmann::json fields{{"mutation_sequence", event.sequence},
                                          {"mutation", event.kind == EventKind::function_added
                                                            ? "function_added"
                                                            : event.removed
                                                                  ? "function_removed"
                                                                  : event.kind == EventKind::function_body_changed
                                                                        ? "function_body_changed"
                                                                        : event.kind == EventKind::function_name_changed
                                                                              ? "function_name_changed"
                                                                              : "function_changed"},
                                          {"removed", event.removed}};
                    if (changed != nullptr) {
                        nlohmann::json body_ranges = nlohmann::json::array();
                        for (const auto& range : changed->body_ranges) {
                            std::ostringstream start;
                            std::ostringstream end;
                            start << "0x" << std::uppercase << std::hex << range.start;
                            end << "0x" << std::uppercase << std::hex << range.end;
                            body_ranges.push_back({{"start", start.str()}, {"end", end.str()}});
                        }
                        fields["name"] = changed->name;
                        fields["body_ranges"] = std::move(body_ranges);
                        fields["instruction_count"] = changed->instruction_starts.size();
                        fields["no_return"] = changed->no_return;
                        fields["is_thunk"] = changed->thunk;
                        fields["call_fixup"] = changed->call_fixup_name.value_or(std::string{});
                        if (changed->thunk_target) {
                            std::ostringstream target;
                            target << "0x" << std::uppercase << std::hex << *changed->thunk_target;
                            fields["thunk_target"] = target.str();
                        }
                    }
                    const std::string_view mutation_analyzer =
                        latest_progress && latest_progress->active_analyzer_id
                            ? std::string_view{*latest_progress->active_analyzer_id}
                            : std::string_view{"analysis_setup"};
                    // Capture the reason before moving `fields`; argument evaluation order must not make this JSON
                    // lookup observe a moved-from object while the trace writer copies the remaining payload.
                    const std::string mutation_reason = fields.at("mutation").get<std::string>();
                    differential_trace->write("function_mutation", mutation_analyzer, event.address,
                                              event.removed ? "removed" : "committed", mutation_reason,
                                              std::move(fields));
                }
                std::optional<Address> matched_reference_target;
                if (event.kind == EventKind::reference_added) {
                    // Reference mutations carry their source address, so a target-only diagnostic selection must be
                    // resolved through the committed source index before deciding whether this event is interesting.
                    if (const auto* reference_indices = observed_context.reference_indices_from(event.address);
                        reference_indices != nullptr) {
                        for (const std::size_t reference_index : *reference_indices) {
                            if (reference_index >= observed_context.references().size()) {
                                continue;
                            }
                            const Address target = observed_context.references()[reference_index].target;
                            if (std::ranges::find(configuration_.trace_addresses, target) !=
                                configuration_.trace_addresses.end()) {
                                matched_reference_target = target;
                                break;
                            }
                        }
                    }
                }
                const bool trace_event =
                    std::ranges::find(configuration_.trace_addresses, event.address) !=
                        configuration_.trace_addresses.end() ||
                    matched_reference_target.has_value();
                const bool oracle_function_event =
                    oracle != nullptr &&
                    (event.kind == EventKind::function_added || event.kind == EventKind::function_changed);
                if (trace_event) {
                    const std::string_view trace_analyzer =
                        latest_progress && latest_progress->active_analyzer_id
                            ? std::string_view{*latest_progress->active_analyzer_id}
                            : std::string_view{"analysis_setup"};
                    progress_monitor_->on_trace_event(observed_context, event, trace_analyzer,
                                                      matched_reference_target);
                }
                const bool string_data_event = strings_oracle != nullptr && event.kind == EventKind::data_added;
                if (!oracle_function_event && !string_data_event) {
                    return;
                }
                const auto observer_started = std::chrono::steady_clock::now();
                const std::string_view originating_analyzer =
                    latest_progress && latest_progress->active_analyzer_id
                        ? std::string_view{*latest_progress->active_analyzer_id}
                        : std::string_view{"analysis_setup"};
                bool accepted = true;
                try {
                    if (string_data_event) {
                        strings_oracle->observe(observed_context, event, originating_analyzer);
                        progress_monitor_->on_string_oracle_event(*strings_oracle);
                        accepted = strings_oracle->mismatch_count() <= configuration_.allowed_oracle_errors;
                    }
                    if (oracle_function_event) {
                        const bool function_accepted =
                            oracle->observe(observed_context, event, originating_analyzer);
                        progress_monitor_->on_oracle_event(observed_context, *oracle, event, function_accepted,
                                                           originating_analyzer,
                                                           latest_analyzer_work_progress
                                                               ? std::addressof(*latest_analyzer_work_progress)
                                                               : nullptr);
                        accepted = accepted && function_accepted;
                    }
                    const std::size_t function_errors = oracle == nullptr ? 0U : oracle->error_count();
                    const std::size_t string_errors =
                        strings_oracle == nullptr ? 0U : strings_oracle->mismatch_count();
                    // Both output families draw from the same user-configured error budget.
                    if (function_errors > configuration_.allowed_oracle_errors ||
                        string_errors > configuration_.allowed_oracle_errors - function_errors) {
                        accepted = false;
                    }
                } catch (...) {
                    record_observer_overhead(observer_started, latest_progress, observer_overhead_by_analyzer);
                    throw;
                }
                record_observer_overhead(observer_started, latest_progress, observer_overhead_by_analyzer);
                if (!accepted) {
                    manager.cancel();
                    const std::size_t function_errors = oracle == nullptr ? 0U : oracle->error_count();
                    const std::size_t string_errors =
                        strings_oracle == nullptr ? 0U : strings_oracle->mismatch_count();
                    if (function_errors > configuration_.allowed_oracle_errors) {
                        const auto& diagnostics = oracle->errors();
                        throw std::runtime_error(diagnostics.empty()
                                                     ? "Function oracle mismatch allowance exceeded."
                                                     : diagnostics.back());
                    }
                    if (strings_oracle != nullptr &&
                        string_errors > configuration_.allowed_oracle_errors - function_errors) {
                        const auto string_summary = strings_oracle->summary();
                        const auto sample = string_summary.at("mismatch_samples");
                        const std::string address = sample.empty()
                                                        ? "unknown address"
                                                        : sample.back().value("address", "unknown address");
                        throw std::runtime_error("String oracle mismatch allowance exceeded at " + address + ".");
                    }
                    throw std::runtime_error("Combined oracle mismatch allowance exceeded.");
                }
            });
            context->set_function_candidate_decision_handler(
                [&](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
                    std::optional<Address> conflicting_owner) {
                    if (differential_trace == nullptr || oracle == nullptr) {
                        return;
                    }
                    const bool expected_entry = oracle->expected_functions().contains(entry);
                    if (!expected_entry && outcome == "rejected") {
                        return;
                    }
                    nlohmann::json fields{{"producer", producer}, {"conflicting_owner", nullptr}};
                    if (conflicting_owner) {
                        std::ostringstream owner;
                        owner << "0x" << std::uppercase << std::hex << *conflicting_owner;
                        fields["conflicting_owner"] = owner.str();
                    }
                    differential_trace->write("function_candidate", producer, entry, outcome, reason,
                                              std::move(fields));
                });

            const auto analysis_time_limit = configuration_.analysis_time_limit;
            pass_span.attribute("recode.analysis.time_limit_ms", static_cast<std::int64_t>(analysis_time_limit.count()));
            if (analysis_time_limit == std::chrono::milliseconds::zero()) {
                // A correctness run without a deadline calls the manager directly and avoids an artificial sentinel.
                analysis_result = manager.analyze();
            } else {
                const auto elapsed_before_analysis = std::chrono::steady_clock::now() - run_started;
                const auto remaining_duration = analysis_time_limit -
                                                std::chrono::duration_cast<std::chrono::milliseconds>(
                                                    elapsed_before_analysis);
                if (remaining_duration <= std::chrono::milliseconds::zero()) {
                    pass_timed_out = true;
                    analysis_result.cancelled = true;
                } else {
                    std::mutex watchdog_mutex;
                    std::condition_variable watchdog_condition;
                    bool analysis_finished{};
                    std::atomic_bool timeout_fired{};
                    std::thread timeout_watchdog([&] {
                        std::unique_lock lock{watchdog_mutex};
                        bool analysis_returned = watchdog_condition.wait_for(
                            lock, remaining_duration, [&] { return analysis_finished; });
                        if (!analysis_returned && analyzer_results_ready.load(std::memory_order_acquire)) {
                            // The last progress callback serializes the final ledger on the analysis thread. Give that
                            // already-complete pipeline a bounded handoff window instead of converting reporting delay
                            // into a false analyzer timeout; active analysis still receives no extra work budget.
                            analysis_returned = watchdog_condition.wait_for(
                                lock, analysis_result_finalization_grace_duration, [&] { return analysis_finished; });
                        }
                        if (!analysis_returned) {
                            lock.unlock();
                            timeout_fired.store(true, std::memory_order_release);
                            manager.cancel();
                            std::unique_lock cancellation_lock{watchdog_mutex};
                            const bool stopped_after_cancellation = watchdog_condition.wait_for(
                                cancellation_lock, analysis_cancellation_grace_duration,
                                [&] { return analysis_finished; });
                            cancellation_lock.unlock();
                            if (!stopped_after_cancellation) {
                                progress_monitor_->force_timeout_and_exit(
                                    "Analysis exceeded its configured time limit and ignored cooperative cancellation; "
                                    "the CLI stopped the process after its bounded completion and cancellation grace periods.");
                            }
                        }
                    });
                    try {
                        analysis_result = manager.analyze();
                    } catch (...) {
                        {
                            std::scoped_lock lock{watchdog_mutex};
                            analysis_finished = true;
                        }
                        watchdog_condition.notify_one();
                        timeout_watchdog.join();
                        throw;
                    }
                    {
                        std::scoped_lock lock{watchdog_mutex};
                        analysis_finished = true;
                    }
                    watchdog_condition.notify_one();
                    timeout_watchdog.join();
                    pass_timed_out = timeout_fired.load(std::memory_order_acquire);
                }
            }
            bool oracle_within_budget = !pass_timed_out;
            if (pass_timed_out) {
                failure_message = "Analysis exceeded its configured pass limit; the active analyzer was asked to stop.";
                progress_monitor_->record_error("timeout", failure_message);
                if (oracle != nullptr) {
                    // Do not spend additional unbounded time reconciling every unseen oracle entry after a timeout.
                    progress_monitor_->refresh_oracle(*context, *oracle);
                }
            } else if (oracle != nullptr) {
                oracle_within_budget = oracle->finalize(*context);
                progress_monitor_->refresh_oracle(*context, *oracle);
            }
            bool strings_within_budget = strings_oracle == nullptr;
            if (strings_oracle != nullptr) {
                if (!pass_timed_out && context != nullptr) {
                    strings_oracle->finalize(*context);
                }
                progress_monitor_->refresh_string_oracle(*strings_oracle);
                const auto string_summary = strings_oracle->summary();
                const std::size_t string_mismatches = string_summary.at("mismatch_count").get<std::size_t>();
                const std::size_t final_inventory_mismatches = strings_oracle->final_inventory_mismatch_count();
                strings_within_budget = string_mismatches <= configuration_.allowed_oracle_errors &&
                                        final_inventory_mismatches <= configuration_.allowed_oracle_errors;
                if (!pass_timed_out && !strings_within_budget) {
                    failure_message =
                        "String oracle comparison found " + std::to_string(string_mismatches) +
                        " analyzer-delta mismatches and " + std::to_string(final_inventory_mismatches) +
                        " final-inventory mismatches (" +
                        std::to_string(string_summary.at("missing_or_mismatched_expected_strings").get<std::size_t>()) +
                        " missing or mismatched expected, " +
                        std::to_string(string_summary.at("native_only_strings").get<std::size_t>()) +
                        " delta-native-only); allowed " + std::to_string(configuration_.allowed_oracle_errors) +
                        " in each comparison.";
                    progress_monitor_->record_error("string_oracle", failure_message);
                }
            }
            for (const auto& error : analysis_result.errors) {
                progress_monitor_->record_error("analyzer", error);
            }
            if (pass_timed_out) {
                pass_status = "failed";
            } else if (analysis_result.completed && !analysis_result.cancelled && oracle_within_budget &&
                       strings_within_budget) {
                const bool string_mismatches = strings_oracle != nullptr && !strings_oracle->exact();
                pass_status = (oracle != nullptr && oracle->error_count() > 0U) || string_mismatches
                                  ? "completed_with_tolerated_errors"
                                  : "completed";
            } else {
                if (failure_message.empty()) {
                    failure_message = !analysis_result.errors.empty()
                                          ? analysis_result.errors.front()
                                          : "Analysis did not complete within the configured oracle error budget.";
                }
            }
        } catch (const std::exception& error) {
            failure_message = error.what();
            progress_monitor_->record_error(context == nullptr ? "setup" : "analysis", failure_message);
        } catch (...) {
            failure_message = "Unknown exception while preparing or running the analyzer pipeline.";
            progress_monitor_->record_error(context == nullptr ? "setup" : "analysis", failure_message);
        }

        std::vector<std::string> analyzer_names;
        std::optional<std::filesystem::path> stack_variables_inventory_path;
        std::optional<std::filesystem::path> stack_references_inventory_path;
        if (latest_progress) {
            for (const auto& analyzer : latest_progress->analyzers) {
                const bool internal_function_start_phase =
                    analyzer.name.starts_with("Function Start ") && analyzer.name != "Function Start Search";
                if (analyzer.state != AnalyzerProgressState::disabled && !internal_function_start_phase) {
                    analyzer_names.push_back(analyzer.name);
                }
            }
        }
        if (configuration_.native_bookmarks_override && context != nullptr) {
            try {
                write_native_bookmark_inventory(*context, *configuration_.native_bookmarks_override,
                                                configuration_.executable_path, analyzer_names);
            } catch (const std::exception& error) {
                failure_message = std::string{"Native bookmark inventory export failed: "} + error.what();
                pass_status = "failed";
                progress_monitor_->record_error("native_bookmark_export", failure_message);
            }
        }
        if (configuration_.stack_variables_override && context != nullptr) {
            try {
                auto output_path = *configuration_.stack_variables_override;
                if (configuration_.repeat_count > 1U) {
                    const std::string run_filename = output_path.stem().string() + ".run-" +
                                                     std::to_string(run_index) + output_path.extension().string();
                    output_path.replace_filename(run_filename);
                }
                write_native_stack_variable_inventory(*context, output_path, configuration_.executable_path,
                                                      analyzer_names, run_index);
                stack_variables_inventory_path = std::move(output_path);
            } catch (const std::exception& error) {
                failure_message = std::string{"Native stack-variable inventory export failed: "} + error.what();
                pass_status = "failed";
                progress_monitor_->record_error("stack_variable_export", failure_message);
            }
        }
        if (configuration_.stack_references_override && context != nullptr) {
            try {
                auto output_path = *configuration_.stack_references_override;
                if (configuration_.repeat_count > 1U) {
                    const std::string run_filename = output_path.stem().string() + ".run-" +
                                                     std::to_string(run_index) + output_path.extension().string();
                    output_path.replace_filename(run_filename);
                }
                write_native_stack_reference_inventory(*context, output_path, configuration_.executable_path,
                                                       analyzer_names, run_index);
                stack_references_inventory_path = std::move(output_path);
            } catch (const std::exception& error) {
                failure_message = std::string{"Native stack-reference inventory export failed: "} + error.what();
                pass_status = "failed";
                progress_monitor_->record_error("stack_reference_export", failure_message);
            }
        }
        if (differential_trace != nullptr && differential_pass_directory && context != nullptr && oracle != nullptr) {
            try {
                if (traced_active_analyzer) {
                    differential_trace->write("analyzer_exit", *traced_active_analyzer, std::nullopt,
                                              pass_status == "failed" ? "failed" : "completed",
                                              "analysis_pass_ended");
                    traced_active_analyzer.reset();
                }
                differential_trace->write("trace_finished", "native", std::nullopt, pass_status,
                                          "analysis_pass_finished");
                differential_trace->flush();
                differential_discrepancy_count = write_differential_report(
                    *context, *oracle, *differential_pass_directory, analyzer_names,
                    configuration_.analysis_options,
                    *differential_pass_directory / "native-trace.jsonl", configuration_.ghidra_trace_path);
            } catch (const std::exception& error) {
                failure_message = std::string{"Differential report generation failed: "} + error.what();
                pass_status = "failed";
                progress_monitor_->record_error("differential_report", failure_message);
            } catch (...) {
                failure_message = "Differential report generation failed with an unknown exception.";
                pass_status = "failed";
                progress_monitor_->record_error("differential_report", failure_message);
            }
        }
        if (strings_differential_pass_directory && strings_oracle != nullptr && context != nullptr) {
            try {
                differential_string_dossier_count = write_string_differential_report(
                    *context, strings_oracle->summary(), *strings_differential_pass_directory, analyzer_names,
                    context->options(), configuration_.ghidra_string_context_path);
            } catch (const std::exception& error) {
                failure_message = std::string{"String differential report generation failed: "} + error.what();
                pass_status = "failed";
                progress_monitor_->record_error("string_differential_report", failure_message);
            } catch (...) {
                failure_message = "String differential report generation failed with an unknown exception.";
                pass_status = "failed";
                progress_monitor_->record_error("string_differential_report", failure_message);
            }
        }

        const auto elapsed = std::chrono::steady_clock::now() - run_started;
        if (context != nullptr) {
            const std::string message = pass_status == "failed"
                                            ? failure_message.empty() ? "Analysis pass failed." : failure_message
                                            : pass_status == "completed_with_tolerated_errors"
                                                  ? "Analysis completed with oracle mismatches inside the allowed budget."
                                                  : "Analysis and oracle verification completed.";
            progress_monitor_->finish_run(pass_status, message, *context, oracle.get(), elapsed);
        } else {
            const std::string message = failure_message.empty() ? "Failed before an analysis context was created."
                                                                 : failure_message;
            progress_monitor_->fail_without_context(message, elapsed);
        }

        pass_span.attribute("recode.analysis.duration_ms",
                            static_cast<std::int64_t>(
                                std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()));
        pass_span.attribute("recode.analysis.status", pass_status);
        pass_span.attribute("recode.analysis.oracle.error_count",
                            static_cast<std::int64_t>(oracle == nullptr ? 0U : oracle->error_count()));
        pass_span.attribute("recode.analysis.strings_oracle.mismatch_count",
                            static_cast<std::int64_t>(strings_oracle == nullptr ? 0U
                                                                                : strings_oracle->mismatch_count()));
        pass_span.attribute("recode.analysis.strings_oracle.final_inventory_mismatch_count",
                            static_cast<std::int64_t>(strings_oracle == nullptr
                                                          ? 0U
                                                          : strings_oracle->final_inventory_mismatch_count()));
        pass_span.attribute("recode.analysis.strings_oracle.exact",
                            strings_oracle != nullptr && strings_oracle->exact());
        pass_span.attribute("recode.analysis.timed_out", pass_timed_out);
        pass_span.result(pass_status == "failed" ? "error" : "ok");
        telemetry::log(pass_status == "failed" ? telemetry::Severity::error : telemetry::Severity::info,
                       "analyzer", "Analyzer CLI benchmark pass ended",
                       std::array{telemetry::Field{"recode.analysis.status", pass_status},
                                  telemetry::Field{"recode.analysis.run_index", static_cast<std::int64_t>(run_index)},
                                  telemetry::Field{"recode.analysis.timed_out", pass_timed_out},
                                  telemetry::Field{"recode.analysis.oracle.error_count",
                                                   static_cast<std::int64_t>(oracle == nullptr ? 0U
                                                                                              : oracle->error_count())},
                                  telemetry::Field{"recode.analysis.strings_oracle.mismatch_count",
                                                   static_cast<std::int64_t>(strings_oracle == nullptr
                                                                                 ? 0U
                                                                                 : strings_oracle->mismatch_count())},
                                  telemetry::Field{"recode.analysis.strings_oracle.final_inventory_mismatch_count",
                                                   static_cast<std::int64_t>(
                                                       strings_oracle == nullptr
                                                           ? 0U
                                                           : strings_oracle->final_inventory_mismatch_count())},
                                  telemetry::Field{"recode.analysis.strings_oracle.exact",
                                                   strings_oracle != nullptr && strings_oracle->exact()}});

        auto run_summary = make_run_summary(run_index, pass_status, run_started_utc, elapsed, context.get(), oracle.get(),
                                            strings_oracle.get(), latest_progress, latest_disassembly_progress,
                                            latest_analyzer_work_progress, observer_overhead_by_analyzer,
                                            analysis_result, failure_message, pass_timed_out);
        if (stack_variables_inventory_path) {
            run_summary["stack_variables_inventory"] = {
                {"path", stack_variables_inventory_path->string()},
                {"variable_count", context == nullptr ? 0U : context->artifact_statistics().stack_variables},
            };
        }
        if (stack_references_inventory_path) {
            run_summary["stack_references_inventory"] = {
                {"path", stack_references_inventory_path->string()},
                {"reference_count", context == nullptr ? 0U : static_cast<std::size_t>(std::count_if(
                    context->references().begin(), context->references().end(), [](const Reference& reference) {
                        return reference.kind == ReferenceKind::stack && reference.stack_offset.has_value();
                    }))},
            };
        }
        if (differential_pass_directory) {
            run_summary["differential_report"] = {
                {"directory", differential_pass_directory->string()},
                {"discrepant_functions", differential_discrepancy_count.value_or(0U)},
                {"index", (*differential_pass_directory / "index.md").string()},
                {"native_trace", (*differential_pass_directory / "native-trace.jsonl").string()},
                {"strings_index", !strings_differential_pass_directory
                                      ? nlohmann::json(nullptr)
                                      : nlohmann::json((*strings_differential_pass_directory / "index.md").string())},
                {"string_dossiers", differential_string_dossier_count.value_or(0U)},
                {"ghidra_string_context", configuration_.ghidra_string_context_path.empty()
                                             ? nlohmann::json(nullptr)
                                             : nlohmann::json(configuration_.ghidra_string_context_path.string())},
                {"ghidra_trace", configuration_.ghidra_trace_path.empty()
                                     ? nlohmann::json(nullptr)
                                     : nlohmann::json(configuration_.ghidra_trace_path.string())},
            };
        }
        if (strings_differential_pass_directory) {
            run_summary["strings_differential_report"] = {
                {"directory", strings_differential_pass_directory->string()},
                {"index", (*strings_differential_pass_directory / "index.md").string()},
                {"dossiers", differential_string_dossier_count.value_or(0U)},
                {"ghidra_context", configuration_.ghidra_string_context_path.empty()
                                       ? nlohmann::json(nullptr)
                                       : nlohmann::json(configuration_.ghidra_string_context_path.string())},
            };
        }
        return run_summary;
    }

    /// Attributes synchronous CLI oracle/progress observer time to the active analyzer for fairer timing summaries.
    /// @param started Observer callback start time measured by steady_clock.
    /// @param progress Most recent manager snapshot, which identifies the active analyzer during dispatch.
    /// @param totals Per-analyzer observer-time accumulator updated in place.
    void record_observer_overhead(
        std::chrono::steady_clock::time_point started,
        const std::optional<AnalysisProgressSnapshot>& progress,
        std::map<std::string, std::uint64_t, std::less<>>& totals) const {
        if (!progress || !progress->active_analyzer_id) {
            return;
        }
        const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started);
        totals[*progress->active_analyzer_id] += static_cast<std::uint64_t>(std::max<std::int64_t>(elapsed.count(), 0));
    }

    /// Maps native reference kinds to stable Ghidra ReferenceType-style names for aggregate inventory comparisons.
    /// @param kind Canonical native relation kind retained by the analysis context.
    /// @return Stable uppercase reference category; `FALL_THROUGH` identifies native-only sequential-flow rows.
    [[nodiscard]] static std::string_view reference_kind_name(ReferenceKind kind) noexcept {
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

    /// Maps symbol provenance to stable source labels used by the Ghidra symbol inventory.
    /// @param source Native source-priority category recorded with one symbol.
    /// @return Ghidra-style source bucket for summary comparisons.
    [[nodiscard]] static std::string_view symbol_source_name(SymbolSource source) noexcept {
        switch (source) {
            case SymbolSource::default_source: return "DEFAULT";
            case SymbolSource::analysis: return "ANALYSIS";
            case SymbolSource::ai: return "AI";
            case SymbolSource::imported: return "IMPORTED";
            case SymbolSource::user_defined: return "USER_DEFINED";
        }
        return "UNKNOWN";
    }

    /// Converts an analysis context into collection counts without retaining result payloads.
    /// @param context Completed or partially completed context for one pass.
    /// @return Named artifact cardinalities and bounded category breakdowns included in summary JSON.
    [[nodiscard]] static nlohmann::json artifact_counts(const AnalysisContext& context) {
        const auto& statistics = context.artifact_statistics();
        std::map<std::string, std::size_t, std::less<>> references_by_kind;
        std::map<std::string, std::size_t, std::less<>> references_by_source;
        for (const auto& reference : context.references()) {
            // Kind and provenance counts reveal category-level drift without retaining million-row exports.
            ++references_by_kind[std::string{reference_kind_name(reference.kind)}];
            ++references_by_source[reference.analysis_source ? "ANALYSIS" : "DEFAULT"];
        }
        std::map<std::string, std::size_t, std::less<>> data_by_type;
        for (const auto& [address, data] : context.data()) {
            static_cast<void>(address);
            ++data_by_type[data.type];
        }
        std::map<std::string, std::size_t, std::less<>> symbols_by_kind;
        std::map<std::string, std::size_t, std::less<>> symbols_by_source;
        for (const auto& symbol : context.symbols()) {
            ++symbols_by_kind[symbol.kind];
            ++symbols_by_source[std::string{symbol_source_name(symbol.source)}];
        }
        std::size_t stack_parameters{};
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            stack_parameters += static_cast<std::size_t>(std::count_if(
                function.stack_variables.begin(), function.stack_variables.end(),
                [](const StackVariable& variable) { return variable.parameter; }));
        }
        nlohmann::json address_table_records = nlohmann::json::array();
        for (const auto& table : context.address_tables()) {
            // Table targets explain false-positive and missed address-table bookmarks that a count cannot distinguish.
            address_table_records.push_back({
                {"address", table.address},
                {"entry_size", table.entry_size},
                {"targets", table.targets},
                {"relative", table.relative},
                {"relocation_backed", table.relocation_backed},
                {"split", table.split},
                {"secondary_index_address", table.secondary_index_address
                                                 ? nlohmann::json{*table.secondary_index_address}
                                                 : nlohmann::json{}},
                {"secondary_index_values", table.secondary_index_values},
            });
        }
        return {
            {"instructions", context.instructions().size()},
            {"functions", context.functions().size()},
            {"references", context.references().size()},
            {"references_by_kind", references_by_kind},
            {"references_by_source", references_by_source},
            {"data_items", context.data().size()},
            {"data_items_by_type", data_by_type},
            {"strings", context.strings().size()},
            {"symbols", context.symbols().size()},
            {"symbols_by_kind", symbols_by_kind},
            {"symbols_by_source", symbols_by_source},
            {"stack_variables", statistics.stack_variables},
            {"stack_parameters", stack_parameters},
            {"constants", context.constant_facts().size()},
            {"bookmarks", context.bookmarks().size()},
            {"address_tables", context.address_tables().size()},
            {"address_table_records", std::move(address_table_records)},
            {"embedded_media", context.embedded_media().size()},
            {"pdb_symbols", context.pdb_symbols().size()},
            {"pdb_types", context.pdb_types().size()},
            {"external_entries", context.external_entries().size()},
        };
    }

    /// Converts one final scheduler analyzer row into a compact summary record.
    /// @param analyzer Final manager snapshot entry for one registered analyzer.
    /// @return Per-analyzer execution state, timing, invocation totals, and net artifact changes.
    [[nodiscard]] static nlohmann::json analyzer_summary(
        const AnalyzerProgressEntry& analyzer,
        const std::map<std::string, std::uint64_t, std::less<>>& observer_overhead_by_analyzer) {
        const auto& delta = analyzer.entity_delta;
        const auto overhead = observer_overhead_by_analyzer.find(analyzer.id);
        const std::uint64_t observer_overhead =
            overhead == observer_overhead_by_analyzer.end() ? 0U : overhead->second;
        const std::uint64_t measured_analyzer_time =
            analyzer.elapsed_microseconds > observer_overhead
                ? analyzer.elapsed_microseconds - observer_overhead
                : 0U;
        return {
            {"id", analyzer.id},
            {"name", analyzer.name},
            {"state", analyzer_state_name(analyzer.state)},
            {"invocation_count", analyzer.invocation_count},
            {"elapsed_microseconds", measured_analyzer_time},
            {"elapsed_milliseconds", static_cast<double>(measured_analyzer_time) / 1000.0},
            {"manager_callback_microseconds", analyzer.elapsed_microseconds},
            {"oracle_and_progress_callback_microseconds", observer_overhead},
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
            }},
            {"detail", analyzer.detail},
        };
    }

    /// Converts scheduler state values into stable lowercase strings.
    /// @param state Analyzer lifecycle value from the native manager.
    /// @return Stable state string for reports.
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

    /// Creates a compact pass record after the context's final counts are known.
    /// @param run_index One-based sequential pass number.
    /// @param status Pass status shown in both JSON reports.
    /// @param elapsed Wall-clock time from context preparation through finalization.
    /// @param context Final context, or null when preparation failed before construction.
    /// @param oracle Final oracle index, or null when oracle checks were disabled or loading failed.
    /// @param strings_oracle Final Ghidra string inventory comparison, or null when string checking is disabled.
    /// @param progress Last manager progress snapshot, when the manager started.
    /// @param disassembly_progress Last entry-point flow checkpoint, when that analyzer started.
    /// @param analyzer_work_progress Last internal phase checkpoint, when a long analyzer reported work.
    /// @param result Aggregate manager result, including completed analyzers and bounded errors.
    /// @param failure_message First setup or analysis failure explanation.
    /// @param timed_out True when the pass exceeded its wall-clock safety limit.
    /// @return JSON summary with timings and entity counts but no full analyzer artifact payloads.
    [[nodiscard]] nlohmann::json make_run_summary(
        std::size_t run_index, std::string_view status, std::string_view started_at_utc,
        std::chrono::steady_clock::duration elapsed,
        const AnalysisContext* context, const OracleIndex* oracle, const StringOracleIndex* strings_oracle,
        const std::optional<AnalysisProgressSnapshot>& progress,
        const std::optional<DisassemblyProgressSnapshot>& disassembly_progress,
        const std::optional<AnalyzerWorkProgressSnapshot>& analyzer_work_progress,
        const std::map<std::string, std::uint64_t, std::less<>>& observer_overhead_by_analyzer,
        const AnalysisResult& result,
        std::string_view failure_message, bool timed_out) const {
        nlohmann::json analyzer_rows = nlohmann::json::array();
        if (progress) {
            for (const auto& analyzer : progress->analyzers) {
                analyzer_rows.push_back(analyzer_summary(analyzer, observer_overhead_by_analyzer));
            }
        }
        nlohmann::json diagnostics = nlohmann::json::array();
        for (const auto& error : result.errors) {
            diagnostics.push_back({{"category", "analyzer"}, {"message", error}});
        }
        if (oracle != nullptr) {
            for (const auto& error : oracle->errors()) {
                diagnostics.push_back({{"category", "oracle"}, {"message", error}});
            }
        }
        if (strings_oracle != nullptr) {
            const auto string_comparison = strings_oracle->summary();
            for (const auto& sample : string_comparison.at("mismatch_samples")) {
                diagnostics.push_back({
                    {"category", "string_oracle"},
                    {"address", sample.value("address", std::string{"unknown"})},
                    {"message", sample.value("reason", std::string{"String output mismatch"})},
                    {"native", sample.value("native", nlohmann::json::object())},
                    {"ghidra", sample.value("ghidra", nlohmann::json::object())},
                });
            }
            const auto& final_inventory = string_comparison.at("final_inventory");
            for (const auto& sample : final_inventory.at("mismatch_samples")) {
                diagnostics.push_back({
                    {"category", "string_oracle_final_inventory"},
                    {"address", sample.value("address", std::string{"unknown"})},
                    {"classification", sample.value("category", std::string{"unknown"})},
                    {"message", sample.value("reason", std::string{"Final string inventory mismatch"})},
                    {"native", sample.value("native", nlohmann::json::object())},
                    {"ghidra", sample.value("ghidra", nlohmann::json::object())},
                });
            }
        }
        if (!failure_message.empty() &&
            std::ranges::none_of(diagnostics, [&](const auto& row) {
                return row.value("message", std::string{}) == failure_message;
            })) {
            diagnostics.push_back({{"category", "run"}, {"message", failure_message}});
        }
        const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
        nlohmann::json oracle_summary{
            {"enabled", oracle != nullptr},
            {"expected_functions", oracle == nullptr ? 0U : oracle->expected_count()},
            {"allowed_errors", oracle == nullptr ? 0U : oracle->allowed_errors()},
            {"errors_detected", oracle == nullptr ? 0U : oracle->error_count()},
            {"require_all_functions", oracle == nullptr ? false : oracle->requires_all_functions()},
        };
        const nlohmann::json strings_oracle_summary =
            strings_oracle == nullptr ? nlohmann::json(nullptr) : strings_oracle->summary();
        if (oracle != nullptr && context != nullptr) {
            const auto counts = oracle->progress_counts();
            oracle_summary["exact_functions"] = counts[0];
            oracle_summary["provisional_functions"] = counts[1];
            oracle_summary["body_mismatch_functions"] = counts[2];
            oracle_summary["no_return_mismatch_functions"] = oracle->no_return_mismatch_count();
            oracle_summary["call_fixup_mismatch_functions"] = oracle->call_fixup_mismatch_count();
            oracle_summary["missing_or_pending_functions"] = counts[3];
            oracle_summary["missing_evidence"] = oracle->missing_function_evidence(*context);
        } else {
            oracle_summary["exact_functions"] = 0U;
            oracle_summary["provisional_functions"] = 0U;
            oracle_summary["body_mismatch_functions"] = 0U;
            oracle_summary["no_return_mismatch_functions"] = 0U;
            oracle_summary["call_fixup_mismatch_functions"] = 0U;
            oracle_summary["missing_or_pending_functions"] = 0U;
            oracle_summary["missing_evidence"] = nullptr;
        }
        nlohmann::json disassembly_work = nullptr;
        if (disassembly_progress) {
            const auto& work = *disassembly_progress;
            disassembly_work = {
                {"seeds_completed", work.seeds_completed},
                {"seed_count", work.seed_count},
                {"reused_seed_flows", work.reused_seed_flows},
                {"seeds_with_new_instructions", work.seeds_with_new_instructions},
                {"current_seed", work.current_seed},
                {"flow_addresses_examined", work.addresses_examined},
                {"current_seed_flow_addresses_examined", work.current_seed_addresses_examined},
                {"current_seed_instructions_decoded", work.current_seed_instructions_decoded},
                {"pending_worklist_addresses", work.pending_addresses},
            };
        }
        nlohmann::json analyzer_work = nullptr;
        if (analyzer_work_progress) {
            const auto& work = *analyzer_work_progress;
            analyzer_work = {
                {"analyzer", work.analyzer},
                {"phase", work.phase},
                {"completed", work.completed},
                {"total", work.total},
                {"instructions_examined", work.instructions_examined},
                {"references_examined", work.references_examined},
                {"functions_examined", work.functions_examined},
                {"is_final", work.is_final},
            };
        }
        return {
            {"run", run_index},
            {"status", status},
            {"started_at_utc", started_at_utc},
            {"elapsed_milliseconds", elapsed_ms},
            {"analysis_time_limit_milliseconds", configuration_.analysis_time_limit.count()},
            {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
            {"timed_out", timed_out},
            {"analysis_completed", result.completed},
            {"cancelled", result.cancelled},
            {"executed_analyzer_count", result.executed_analyzers.size()},
            {"executed_analyzers", result.executed_analyzers},
            {"analyzer_jsonl_trace", {
                {"enabled", !result.jsonl_trace_directory.empty()},
                {"directory", result.jsonl_trace_directory},
                {"invocation_count", result.jsonl_trace_invocation_count},
            }},
            {"analyzer_phase_cache", {
                {"enabled", result.cache_enabled},
                {"restored", result.cache_restored},
                {"stored", result.cache_stored},
                {"key", result.cache_key},
                {"directory", result.cache_directory},
                {"cacheable_invocation_count", result.cacheable_invocations},
                {"phase_milliseconds", result.cache_phase_milliseconds},
                {"restore_milliseconds", result.cache_restore_milliseconds},
                {"write_milliseconds", result.cache_write_milliseconds},
            }},
            {"artifacts", context == nullptr ? nlohmann::json::object() : artifact_counts(*context)},
            {"oracle", std::move(oracle_summary)},
            {"strings_oracle", strings_oracle_summary},
            {"disassembly_work", std::move(disassembly_work)},
            {"analyzer_work", std::move(analyzer_work)},
            {"analyzers", std::move(analyzer_rows)},
            {"errors", std::move(diagnostics)},
        };
    }

    /// Builds session-level averages while preserving each completed pass as an individual record.
    /// @param runs Per-pass measurement records collected by run_pass.
    /// @param status Final session status.
    /// @param started_at_utc Session start timestamp.
    /// @param finished_at_utc Session completion timestamp.
    /// @param elapsed Total wall-clock session duration.
    /// @return Schema-versioned summary document for the requested benchmark.
    [[nodiscard]] nlohmann::json build_summary(const std::vector<nlohmann::json>& runs, std::string_view status,
                                               std::string_view started_at_utc, std::string_view finished_at_utc,
                                               std::chrono::steady_clock::duration elapsed) const {
        std::map<std::string, std::vector<std::uint64_t>, std::less<>> analyzer_times;
        nlohmann::json artifact_totals = nlohmann::json::object();
        std::size_t artifact_measurements{};
        for (const auto& run : runs) {
            if (run.contains("analyzers") && run["analyzers"].is_array()) {
                for (const auto& analyzer : run["analyzers"]) {
                    analyzer_times[analyzer.value("id", std::string{})].push_back(
                        analyzer.value("elapsed_microseconds", std::uint64_t{}));
                }
            }
            if (run.contains("artifacts") && run["artifacts"].is_object()) {
                for (const auto& [name, count] : run["artifacts"].items()) {
                    if (count.is_number()) {
                        artifact_totals[name] = artifact_totals.value(name, std::uint64_t{}) +
                                                count.get<std::uint64_t>();
                        continue;
                    }
                    if (!count.is_object()) {
                        continue;
                    }
                    // Category maps average each stable kind independently while preserving scalar totals above.
                    if (!artifact_totals.contains(name) || !artifact_totals[name].is_object()) {
                        artifact_totals[name] = nlohmann::json::object();
                    }
                    for (const auto& [category, category_count] : count.items()) {
                        artifact_totals[name][category] =
                            artifact_totals[name].value(category, std::uint64_t{}) +
                            category_count.get<std::uint64_t>();
                    }
                }
                ++artifact_measurements;
            }
        }
        nlohmann::json averages = nlohmann::json::array();
        for (const auto& [name, measurements] : analyzer_times) {
            const auto total_microseconds =
                std::accumulate(measurements.begin(), measurements.end(), std::uint64_t{});
            const double average_microseconds =
                measurements.empty() ? 0.0 : static_cast<double>(total_microseconds) / measurements.size();
            nlohmann::json per_run = nlohmann::json::array();
            for (std::size_t index = 0; index < measurements.size(); ++index) {
                per_run.push_back({
                    {"run", index + 1U},
                    {"elapsed_microseconds", measurements[index]},
                    {"elapsed_milliseconds", static_cast<double>(measurements[index]) / 1000.0},
                });
            }
            averages.push_back({
                {"id", name},
                {"average_microseconds", average_microseconds},
                {"average_milliseconds", average_microseconds / 1000.0},
                {"measurement_count", measurements.size()},
                {"per_run", std::move(per_run)},
            });
        }
        nlohmann::json average_artifacts = nlohmann::json::object();
        for (const auto& [name, total] : artifact_totals.items()) {
            if (total.is_object()) {
                average_artifacts[name] = nlohmann::json::object();
                for (const auto& [category, category_total] : total.items()) {
                    average_artifacts[name][category] =
                        artifact_measurements == 0U
                            ? 0.0
                            : static_cast<double>(category_total.get<std::uint64_t>()) / artifact_measurements;
                }
                continue;
            }
            average_artifacts[name] = artifact_measurements == 0U
                                          ? 0.0
                                          : static_cast<double>(total.get<std::uint64_t>()) / artifact_measurements;
        }
        nlohmann::json strings_oracle_runs = nlohmann::json::array();
        std::size_t strings_oracle_measurements{};
        std::size_t strings_oracle_exact_runs{};
        std::uint64_t total_string_mismatches{};
        for (const auto& run : runs) {
            if (!run.contains("strings_oracle") || !run["strings_oracle"].is_object()) {
                continue;
            }
            const auto& comparison = run["strings_oracle"];
            const auto mismatch_count = comparison.value("mismatch_count", std::uint64_t{});
            ++strings_oracle_measurements;
            total_string_mismatches += mismatch_count;
            strings_oracle_exact_runs += comparison.value("exact", false) ? 1U : 0U;
            strings_oracle_runs.push_back({
                {"run", run.value("run", 0U)},
                {"mismatch_count", mismatch_count},
                {"exact", comparison.value("exact", false)},
                {"comparison_complete", comparison.value("comparison_complete", false)},
            });
        }
        const nlohmann::json strings_oracle_summary{
            {"enabled", !configuration_.strings_oracle_path.empty()},
            {"path", configuration_.strings_oracle_path.empty()
                         ? nlohmann::json(nullptr)
                         : nlohmann::json(configuration_.strings_oracle_path.string())},
            {"measurement_count", strings_oracle_measurements},
            {"exact_run_count", strings_oracle_exact_runs},
            {"total_mismatch_count", total_string_mismatches},
            {"average_mismatch_count", strings_oracle_measurements == 0U
                                            ? 0.0
                                            : static_cast<double>(total_string_mismatches) /
                                                  strings_oracle_measurements},
            {"per_run", std::move(strings_oracle_runs)},
        };
        std::size_t cached_runs{};
        std::size_t stored_runs{};
        std::size_t cached_invocations{};
        std::uint64_t cache_restore_milliseconds{};
        std::uint64_t cache_write_milliseconds{};
        nlohmann::json phase_cache_runs = nlohmann::json::array();
        for (const auto& run : runs) {
            if (!run.contains("analyzer_phase_cache") || !run["analyzer_phase_cache"].is_object()) {
                continue;
            }
            const auto& cache = run["analyzer_phase_cache"];
            const bool enabled = cache.value("enabled", false);
            const bool restored = cache.value("restored", false);
            const bool stored = cache.value("stored", false);
            cached_runs += restored ? 1U : 0U;
            stored_runs += stored ? 1U : 0U;
            cached_invocations += cache.value("cacheable_invocation_count", 0U);
            cache_restore_milliseconds += cache.value("restore_milliseconds", std::uint64_t{});
            cache_write_milliseconds += cache.value("write_milliseconds", std::uint64_t{});
            if (enabled) {
                phase_cache_runs.push_back({
                    {"run", run.value("run", 0U)},
                    {"restored", restored},
                    {"stored", stored},
                    {"key", cache.value("key", std::string{})},
                    {"directory", cache.value("directory", std::string{})},
                    {"cacheable_invocation_count", cache.value("cacheable_invocation_count", 0U)},
                    {"phase_milliseconds", cache.value("phase_milliseconds", std::uint64_t{})},
                    {"restore_milliseconds", cache.value("restore_milliseconds", std::uint64_t{})},
                    {"write_milliseconds", cache.value("write_milliseconds", std::uint64_t{})},
                });
            }
        }
        const nlohmann::json phase_cache_summary{
            {"enabled", cached_runs != 0U || stored_runs != 0U || !phase_cache_runs.empty()},
            {"stored_run_count", stored_runs},
            {"restored_run_count", cached_runs},
            {"cached_invocation_count", cached_invocations},
            {"total_restore_milliseconds", cache_restore_milliseconds},
            {"total_write_milliseconds", cache_write_milliseconds},
            {"per_run", std::move(phase_cache_runs)},
        };
        nlohmann::json jsonl_trace_runs = nlohmann::json::array();
        std::size_t jsonl_trace_invocation_count{};
        for (const auto& run : runs) {
            if (!run.contains("analyzer_jsonl_trace") || !run["analyzer_jsonl_trace"].is_object()) {
                continue;
            }
            const auto& trace = run["analyzer_jsonl_trace"];
            if (!trace.value("enabled", false)) {
                continue;
            }
            jsonl_trace_invocation_count += trace.value("invocation_count", std::size_t{});
            jsonl_trace_runs.push_back({
                {"run", run.value("run", 0U)},
                {"directory", trace.value("directory", std::string{})},
                {"invocation_count", trace.value("invocation_count", std::size_t{})},
            });
        }
        const nlohmann::json jsonl_trace_summary{
            {"enabled", !jsonl_trace_runs.empty()},
            {"invocation_count", jsonl_trace_invocation_count},
            {"per_run", std::move(jsonl_trace_runs)},
        };
        return {
            {"schema_version", 1},
            {"status", status},
            {"started_at_utc", started_at_utc},
            {"finished_at_utc", finished_at_utc},
            {"elapsed_milliseconds",
             std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()},
            {"target_executable", configuration_.executable_path.string()},
            {"configuration", configuration_.configuration_path.string()},
            {"profile", configuration_.profile_name},
            {"oracle", {
                {"enabled", configuration_.oracle_enabled},
                {"path", configuration_.oracle_enabled ? configuration_.oracle_path.string() : std::string{}},
                {"allowed_errors_per_run", configuration_.allowed_oracle_errors},
                {"require_all_functions", configuration_.require_all_functions},
            }},
            {"strings_oracle", strings_oracle_summary},
            {"analyzer_jsonl_trace", jsonl_trace_summary},
            {"analyzer_phase_cache", phase_cache_summary},
            {"telemetry_enabled", !configuration_.telemetry_disabled},
            {"repeat_count_requested", configuration_.repeat_count},
            {"completed_run_count", runs.size()},
            {"analysis_limits", {
                {"maximum_analysis_time_milliseconds", configuration_.analysis_time_limit.count()},
                {"result_finalization_grace_milliseconds", analysis_result_finalization_grace_duration.count()},
                {"cancellation_grace_milliseconds", analysis_cancellation_grace_duration.count()},
                {"maximum_disassembly_instructions", configuration_.analysis_options.maximum_disassembly_instructions},
                {"maximum_events", configuration_.analysis_options.maximum_events},
                {"non_returning_evidence_workers", configuration_.analysis_options.non_returning_evidence_workers},
                {"address_table_index_workers", configuration_.analysis_options.address_table_index_workers},
                {"decompiler_timeout_ms", configuration_.analysis_options.decompiler_timeout.count()},
            }},
            {"runs", runs},
            {"analyzer_averages", std::move(averages)},
            {"average_artifact_counts", std::move(average_artifacts)},
        };
    }

    /// Writes the final JSON summary and reports filesystem failures clearly.
    /// @param summary Complete schema-versioned benchmark report.
    /// @throws std::runtime_error When the output directory or file cannot be written.
    void write_summary(const nlohmann::json& summary) const {
        const auto parent = configuration_.summary_json_path.parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
        std::ofstream output(configuration_.summary_json_path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Could not write summary JSON to '" +
                                     configuration_.summary_json_path.string() + "'.");
        }
        output << summary.dump(2) << '\n';
        if (!output) {
            throw std::runtime_error("Summary JSON write failed for '" +
                                     configuration_.summary_json_path.string() + "'.");
        }
    }

    /// Prints a compact session summary and analyzer timing table to stdout.
    /// @param summary Complete schema-versioned benchmark report.
    void print_summary(const nlohmann::json& summary) const {
        std::cout << "\n╭─ ANALYZER BENCHMARK SUMMARY ─────────────────────────────────────────────────╮\n";
        std::cout << "│ Status: " << summary.value("status", std::string{"unknown"}) << '\n';
        std::cout << "│ Target: " << configuration_.executable_path.string() << '\n';
        std::cout << "│ Profile: " << configuration_.profile_name << "   passes "
                  << summary.value("completed_run_count", 0U) << '/'
                  << configuration_.repeat_count << "   elapsed "
                  << format_duration(summary.value("elapsed_milliseconds", std::int64_t{})) << '\n';
        if (summary.contains("analyzer_phase_cache") && summary["analyzer_phase_cache"].is_object() &&
            summary["analyzer_phase_cache"].value("enabled", false)) {
            const auto& cache = summary["analyzer_phase_cache"];
            std::cout << "  Analyzer phase cache: " << cache.value("stored_run_count", 0U) << " stored, "
                      << cache.value("restored_run_count", 0U) << " restored, "
                      << cache.value("cached_invocation_count", 0U) << " cached calls, "
                      << cache.value("total_restore_milliseconds", std::uint64_t{}) << " ms restore, "
                      << cache.value("total_write_milliseconds", std::uint64_t{}) << " ms write\n";
        }
        if (summary.contains("analyzer_jsonl_trace") && summary["analyzer_jsonl_trace"].is_object() &&
            summary["analyzer_jsonl_trace"].value("enabled", false)) {
            const auto& trace = summary["analyzer_jsonl_trace"];
            std::cout << "  Analyzer JSONL traces: " << trace.value("invocation_count", 0U)
                      << " callback invocations across " << trace["per_run"].size() << " run(s)\n";
            for (const auto& run : trace["per_run"]) {
                std::cout << "    Run " << run.value("run", 0U) << ": "
                          << run.value("directory", std::string{}) << '\n';
            }
        }
        if (!configuration_.strings_oracle_path.empty() && summary.contains("strings_oracle") &&
            summary["strings_oracle"].is_object()) {
            const auto& string_comparison = summary["strings_oracle"];
            std::cout << "│ String oracle: " << string_comparison.value("exact_run_count", 0U) << '/'
                      << string_comparison.value("measurement_count", 0U) << " exact passes   "
                      << string_comparison.value("total_mismatch_count", std::uint64_t{}) << " total mismatches\n";
        }
        std::cout << "├─ AVERAGE ANALYZER TIME ───────────────────────────────────────────────────────┤\n";
        std::cout << "│ " << std::left << std::setw(43) << "Analyzer" << std::right << std::setw(12) << "Avg ms"
                  << std::setw(12) << "Passes" << '\n';
        if (summary.contains("analyzer_averages") && summary["analyzer_averages"].is_array()) {
            for (const auto& row : summary["analyzer_averages"]) {
                std::cout << "│ " << std::left << std::setw(43) << row.value("id", std::string{}).substr(0, 43)
                          << std::right << std::setw(12) << std::fixed << std::setprecision(3)
                          << row.value("average_milliseconds", 0.0)
                          << std::setw(12) << row.value("measurement_count", 0U) << '\n';
            }
        }
        std::cout << "├─ ENTITY AVERAGES ────────────────────────────────────────────────────────────┤\n";
        if (summary.contains("average_artifact_counts") && summary["average_artifact_counts"].is_object()) {
            for (const auto& [name, count] : summary["average_artifact_counts"].items()) {
                if (count.is_object()) {
                    // Print bounded category maps inline so their Ghidra comparison remains visible in the CLI summary.
                    std::cout << "  " << std::left << std::setw(34) << name << " categories:";
                    for (const auto& [category, average] : count.items()) {
                        std::cout << ' ' << category << '=' << std::fixed << std::setprecision(2)
                                  << average.get<double>();
                    }
                    std::cout << '\n';
                    continue;
                }
                std::cout << "│ " << std::left << std::setw(34) << name << std::right << std::fixed
                          << std::setprecision(2) << count.get<double>() << '\n';
            }
        }
        std::cout << "│ Progress JSON: " << configuration_.progress_json_path.string() << '\n';
        std::cout << "│ Summary JSON:  " << configuration_.summary_json_path.string() << '\n';
        std::cout << "╰──────────────────────────────────────────────────────────────────────────────╯\n";
    }

    /// Formats a non-negative millisecond duration as HH:MM:SS.mmm.
    /// @param milliseconds Duration from the run or session steady clock.
    /// @return Fixed-width human-readable time string.
    [[nodiscard]] static std::string format_duration(std::int64_t milliseconds) {
        const auto non_negative = static_cast<std::uint64_t>(std::max<std::int64_t>(milliseconds, 0));
        const auto hours = non_negative / 3600000U;
        const auto minutes = (non_negative / 60000U) % 60U;
        const auto seconds = (non_negative / 1000U) % 60U;
        const auto remainder = non_negative % 1000U;
        std::ostringstream output;
        output << std::setfill('0') << std::setw(2) << hours << ':' << std::setw(2) << minutes << ':'
               << std::setw(2) << seconds << '.' << std::setw(3) << remainder;
        return output.str();
    }

    /// Produces an ISO-8601 UTC timestamp for report boundaries.
    /// @return Current UTC time with millisecond precision.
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

    /// Fully resolved configuration retained for all repeated passes and output paths.
    CliConfiguration configuration_;
    /// Progress surface shared by the manager callback and live oracle callback.
    std::unique_ptr<ProgressMonitor> progress_monitor_;
};

/// Parses CLI arguments, opens the benchmark telemetry span, and runs the session.
/// @param argc Number of process command-line tokens.
/// @param argv Process command-line token array, including the executable name.
/// @return Zero on completed analysis; one on configuration, runtime, oracle, or output failure.
export int run_cli(int argc, char* const argv[]) {
    telemetry::Span benchmark_span{"analysis.analyzer_cli.benchmark", telemetry::make_operation_id(),
                                   telemetry::SpanKind::internal, "analyzer"};
    try {
        auto configuration = parse_command_line(argc, argv);
        if (configuration.help_requested) {
            std::cout << usage_text();
            benchmark_span.result("ok");
            return 0;
        }
        load_profile_configuration(configuration);
        benchmark_span.attribute("recode.analysis.target_extension", configuration.executable_path.extension().string());
        benchmark_span.attribute("recode.analysis.profile", configuration.profile_name);
        benchmark_span.attribute("recode.analysis.repeat_count", static_cast<std::int64_t>(configuration.repeat_count));
        benchmark_span.attribute("recode.analysis.oracle.enabled", configuration.oracle_enabled);
        BenchmarkRunner runner{std::move(configuration)};
        const int result = runner.run();
        benchmark_span.result(result == 0 ? "ok" : "error");
        return result;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer CLI session failed",
                       std::array{telemetry::Field{"recode.analysis.cli.failure_category",
                                                   std::string{"configuration_or_runtime"}}});
        benchmark_span.fail("Analyzer CLI session failed");
        return 1;
    } catch (...) {
        std::cerr << "ERROR: Unknown analyzer CLI failure.\n";
        telemetry::log(telemetry::Severity::error, "analyzer", "Analyzer CLI session failed",
                       std::array{telemetry::Field{"recode.analysis.cli.failure_category",
                                                   std::string{"unknown"}}});
        benchmark_span.fail("Analyzer CLI session failed with an unknown exception");
        return 1;
    }
}

} // namespace recode::analyzer::cli
