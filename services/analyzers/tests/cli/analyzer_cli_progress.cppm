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
import std;

export namespace recode::analyzer::cli {

/// Renders analyzer and oracle progress to an interactive terminal and a JSON progress file.
class ProgressMonitor final {
public:
    /// Creates the monitor and detects whether stdout supports an interactive terminal dashboard.
    /// @param configuration Effective session configuration containing output paths and dashboard preference.
    explicit ProgressMonitor(const CliConfiguration& configuration)
        : progress_path_(configuration.progress_json_path),
          target_path_(configuration.executable_path.string()),
          configuration_path_(configuration.configuration_path.string()),
          profile_name_(configuration.profile_name),
          oracle_path_(configuration.oracle_enabled ? configuration.oracle_path.string() : std::string{}),
          oracle_enabled_(configuration.oracle_enabled),
          oracle_required_(configuration.require_all_functions),
          oracle_allowed_errors_(configuration.allowed_oracle_errors),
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
            elapsed_milliseconds_ = 0U;
            stage_ = "preparing";
            status_ = "running";
            message_ = "Loading executable and preparing analyzer pipeline";
            analyzer_rows_.clear();
            artifact_counts_.clear();
            progress_history_.clear();
            function_event_history_.clear();
            live_body_candidate_entries_.clear();
            errors_.clear();
            dropped_history_count_ = 0U;
            oracle_expected_count_ = 0U;
            oracle_exact_count_ = 0U;
            oracle_provisional_count_ = 0U;
            oracle_body_mismatch_count_ = 0U;
            oracle_missing_count_ = 0U;
            oracle_error_count_ = 0U;
            oracle_reported_errors_ = 0U;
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
        stage_ = progress.stage;
        message_ = progress.message;
        analyzer_rows_ = progress.analyzers;
        artifact_counts_ = collect_artifact_counts(context);
        if (oracle != nullptr) {
            update_oracle_counts_locked(*oracle);
            sync_oracle_errors_locked(*oracle);
        }
        append_progress_event_locked(stage_, message_, progress.active_analyzer_id);
        update_elapsed_locked();
        write_progress_throttled_locked(false);
    }

    /// Records one function mutation after its real-time oracle comparison.
    /// @param context Current analysis state containing the changed function.
    /// @param oracle Oracle index used to validate the event.
    /// @param event Function-added or function-changed event observed by the context callback.
    /// @param accepted True when the oracle mismatch budget still permits analysis to continue.
    void on_oracle_event(const AnalysisContext& context, const OracleIndex& oracle, const AnalysisEvent& event,
                        bool accepted) {
        std::scoped_lock lock{mutex_};
        update_oracle_counts_locked(oracle);
        sync_oracle_errors_locked(oracle);
        for (const Address address : event.addresses) {
            const auto* function = context.function_at(address);
            const auto body_mismatch = oracle.pending_body_mismatches().find(address);
            // A later exact or provisional body event closes the earlier candidate without adding a confirmed error.
            const bool resolved_body_mismatch = body_mismatch == oracle.pending_body_mismatches().end() &&
                                                live_body_candidate_entries_.erase(address) > 0U;
            nlohmann::json record{
                {"time_utc", timestamp_utc()},
                {"event", event_kind_name(event.kind)},
                {"address", address_text(address)},
                {"body_range_count", function == nullptr ? 0U : function->body_ranges.size()},
                {"oracle_check", !accepted ? "error_limit_exceeded"
                                            : body_mismatch != oracle.pending_body_mismatches().end()
                                                  ? "body_mismatch_pending_reconciliation"
                                                  : resolved_body_mismatch ? "body_mismatch_resolved"
                                                                           : "within_error_budget"},
                {"error_count", oracle.error_count()},
            };
            if (body_mismatch != oracle.pending_body_mismatches().end()) {
                live_body_candidate_entries_.insert(address);
                record["body_mismatch_candidate"] = body_mismatch->second;
            } else if (resolved_body_mismatch) {
                record["body_mismatch_resolved"] = true;
            }
            append_history_locked(function_event_history_, record.dump());
        }
        if (!accepted) {
            stage_ = "oracle_verification";
            message_ = "Oracle mismatch limit exceeded; stopping this analysis pass";
            append_progress_event_locked(stage_, message_, std::nullopt);
        }
        // This callback runs for every function mutation, so keep its count O(1) and defer full scans to analyzer checkpoints.
        artifact_counts_["functions"] = context.functions().size();
        update_elapsed_locked();
        // Retain every oracle callback but rate-limit disk and screen refreshes so validation output does not dominate
        // analyzer time. A failed budget is flushed and drawn immediately.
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

    /// Returns a stable name for function mutation events stored in the progress JSON.
    /// @param kind Event kind emitted by AnalysisContext.
    /// @return Function event name, or unknown when the event is outside the function lifecycle.
    [[nodiscard]] static std::string_view event_kind_name(EventKind kind) noexcept {
        switch (kind) {
            case EventKind::function_added: return "function_added";
            case EventKind::function_changed: return "function_changed";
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
        std::size_t stack_variables{};
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            stack_variables += function.stack_variables.size();
        }
        return {
            {"instructions", context.instructions().size()},
            {"functions", context.functions().size()},
            {"references", context.references().size()},
            {"data_items", context.data().size()},
            {"strings", context.strings().size()},
            {"symbols", context.symbols().size()},
            {"stack_variables", stack_variables},
            {"constants", context.constant_facts().size()},
            {"bookmarks", context.bookmarks().size()},
            {"address_tables", context.address_tables().size()},
            {"embedded_media", context.embedded_media().size()},
            {"pdb_symbols", context.pdb_symbols().size()},
            {"pdb_types", context.pdb_types().size()},
            {"external_entries", context.external_entries().size()},
            {"function_candidate_proposals", context.function_candidate_proposals().size()},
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
        oracle_body_mismatch_count_ = counts[2];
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
        append_history_locked(progress_history_, event.dump());
    }

    /// Adds one serialized event to bounded history while counting discarded oldest entries.
    /// @param history Serialized JSON history collection to update.
    /// @param item One complete serialized JSON object.
    void append_history_locked(std::deque<std::string>& history, std::string item) {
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
        constexpr auto minimum_interval = std::chrono::milliseconds{250};
        if (urgent || !has_written_progress_ || now - last_progress_write_ >= minimum_interval) {
            write_progress_locked();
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
                progress_events.push_back(nlohmann::json::parse(event));
            }
            nlohmann::json function_events = nlohmann::json::array();
            for (const auto& event : function_event_history_) {
                function_events.push_back(nlohmann::json::parse(event));
            }
            nlohmann::json errors = nlohmann::json::array();
            for (const auto& [category, message] : errors_) {
                errors.push_back({{"category", category}, {"message", message}});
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
                {"artifacts", std::move(artifacts)},
                {"analyzers", analyzer_rows_json()},
                {"oracle", {
                    {"enabled", oracle_enabled_},
                    {"path", oracle_path_},
                    {"expected_functions", oracle_expected_count_},
                    {"exact_functions", oracle_exact_count_},
                    {"provisional_functions", oracle_provisional_count_},
                    {"body_mismatch_functions", oracle_body_mismatch_count_},
                    {"missing_or_pending_functions", oracle_missing_count_},
                    {"errors_detected", oracle_error_count_},
                    {"allowed_errors", oracle_allowed_errors_},
                    {"require_all_functions", oracle_required_},
                }},
                {"errors", std::move(errors)},
                {"progress_history", std::move(progress_events)},
                {"function_event_history", std::move(function_events)},
                {"dropped_history_event_count", dropped_history_count_},
            };
            std::ofstream output(progress_path_, std::ios::binary | std::ios::trunc);
            if (!output) {
                if (!progress_write_failed_) {
                    std::cerr << "WARNING: Could not write progress JSON to " << progress_path_.string() << ".\n";
                    progress_write_failed_ = true;
                }
                return;
            }
            output << document.dump(2) << '\n';
            if (!output && !progress_write_failed_) {
                std::cerr << "WARNING: Progress JSON write was incomplete at " << progress_path_.string() << ".\n";
                progress_write_failed_ = true;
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
                      << " | " << format_duration(elapsed_milliseconds_) << '\n';
            std::cout.flush();
            return;
        }

        // ANSI clear-and-home keeps the dashboard in one terminal viewport instead of appending noisy log lines.
        std::cout << "\x1b[2J\x1b[H";
        std::cout << "╭─ RECODE ANALYZER LAB ─────────────────────────────────────────────────────────╮\n";
        std::cout << "│ Pass " << run_index_ << '/' << run_count_ << "   " << std::left << std::setw(12) << status_
                  << "   elapsed " << format_duration(elapsed_milliseconds_) << '\n';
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
                      << "   body drift " << oracle_body_mismatch_count_ << "   missing " << oracle_missing_count_
                      << "   errors " << oracle_error_count_ << '/' << oracle_allowed_errors_ << " allowed\n";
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
            std::this_thread::sleep_for(std::chrono::milliseconds{350});
            if (stop.stop_requested()) {
                break;
            }
            std::scoped_lock lock{mutex_};
            if (status_ == "running") {
                update_elapsed_locked();
                // --no-dashboard suppresses only console output; snapshots still advance during silent callbacks.
                if (dashboard_enabled_) {
                    render_locked();
                }
                if (std::chrono::steady_clock::now() - last_progress_write_ >= std::chrono::seconds{1}) {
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
    /// Target executable path displayed in the dashboard and JSON metadata.
    std::string target_path_;
    /// Resolved profile path shown for reproducing a benchmark run.
    std::string configuration_path_;
    /// Effective profile name used to interpret analyzer toggles.
    std::string profile_name_;
    /// Oracle path, or an empty string when verification is disabled.
    std::string oracle_path_;
    /// Latest analyzer rows reported by the manager.
    std::vector<AnalyzerProgressEntry> analyzer_rows_;
    /// Current aggregate artifact counts, without any artifact payloads.
    std::map<std::string, std::size_t, std::less<>> artifact_counts_;
    /// Serialized stage history, capped to keep frequent runs bounded.
    std::deque<std::string> progress_history_;
    /// Serialized function-added/function-changed audit events.
    std::deque<std::string> function_event_history_;
    /// Entries with a live body candidate, used to record when later analyzer mutations repair it.
    std::set<Address> live_body_candidate_entries_;
    /// Categorized diagnostics written to the progress JSON and dashboard.
    std::vector<std::pair<std::string, std::string>> errors_;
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
    /// One-based current pass number.
    std::size_t run_index_{};
    /// Total sequential pass count.
    std::size_t run_count_{};
    /// Current wall-clock elapsed time in milliseconds.
    std::uint64_t elapsed_milliseconds_{};
    /// Expected function count loaded from the oracle.
    std::size_t oracle_expected_count_{};
    /// Exact body matches currently present in the context.
    std::size_t oracle_exact_count_{};
    /// Oracle entries with a body range still growing within expected coverage.
    std::size_t oracle_provisional_count_{};
    /// Oracle entries whose current body differs but may still be repaired before the pass ends.
    std::size_t oracle_body_mismatch_count_{};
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
