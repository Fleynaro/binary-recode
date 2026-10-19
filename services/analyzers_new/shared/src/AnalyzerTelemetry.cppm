/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0.
 */
// Module purpose: provide the analyzer stage spans and structured lifecycle logs
// added by the instrumented Ghidra oracle. Analyzer methods use this boundary so
// the C++ run records comparable entry, result, cancellation, and program-delta
// evidence while keeping detailed entity inventories out of high-cardinality logs.
export module analyzers_new.AnalyzerTelemetry;
import std;
import analyzers_new.model;
import analyzers_new.task;
import recode.observability.telemetry;

export namespace ghidra::app::plugin::core::analysis {
using ghidra::program::model::address::AddressPtr;
using ghidra::program::model::address::AddressSetView;
using ghidra::program::model::listing::Program;
using ghidra::util::task::TaskMonitor;
using recode::observability::telemetry::Field;
using recode::observability::telemetry::Severity;
using recode::observability::telemetry::Span;

/// Emit the instrumented oracle's bounded semantic analyzer record on the active operation.
/// @param name Stable event category aligned with the paired Java differential trace.
/// @param analyzerName Analyzer name or lifecycle source label.
/// @param address Optional affected address; binary contents are never recorded.
/// @param outcome Bounded semantic result category.
/// @param reason Bounded source decision reason.
/// @param fields Typed scalar metadata used to diagnose the earliest divergence.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java
void recordAnalyzerDifferentialEvent(std::string_view name, std::string_view analyzerName,
                                     const AddressPtr& address, std::string_view outcome,
                                     std::string_view reason, std::span<const Field> fields = {}) noexcept {
    std::vector<Field> attributes;
    attributes.reserve(fields.size() + 5);
    attributes.emplace_back(Field{"event", std::string(name)});
    attributes.emplace_back(Field{"analyzer", std::string(analyzerName)});
    if (address != nullptr) attributes.emplace_back(Field{"address", address->toString()});
    attributes.emplace_back(Field{"outcome", std::string(outcome)});
    attributes.emplace_back(Field{"reason", std::string(reason)});
    attributes.insert(attributes.end(), fields.begin(), fields.end());
    recode::observability::telemetry::log(Severity::trace, "analyzer", "Analyzer semantic event", attributes);
}

/// Mirrors the instrumented oracle's algorithm-stage lifecycle and captures the
/// program counts surrounding one concrete analyzer callback.
class AnalyzerTelemetry final {
public:
    /// Keeps exact stage identity on the active span until the analyzer callback returns.
    class StageScope final {
        /// OTel child span active for this exact algorithm callback.
        Span span_;
        /// Program whose analyzer-visible counters are sampled at both boundaries.
        Program* program_{};
        /// Callback monitor used to distinguish user cancellation at completion.
        TaskMonitor* monitor_{};
        /// Count of functions before the stage, or -1 when unavailable.
        std::int64_t functionsBefore_{-1};
        /// Count of instructions before the stage, or -1 when unavailable.
        std::int64_t instructionsBefore_{-1};
        /// Count of defined data units before the stage, or -1 when unavailable.
        std::int64_t definedDataBefore_{-1};
        /// Original bounded input address count attached at entry.
        std::int64_t inputAddressCount_{};
        /// Original bounded disjoint input range count attached at entry.
        std::int64_t inputRangeCount_{};
        /// Default success message emitted if source code exits without explicit completion.
        std::string completionMessage_;
        /// Original analyzer display name retained for exit events and completion logs.
        std::string analyzerName_;
        /// Monotonic callback start used by the differential exit record.
        std::chrono::steady_clock::time_point startedAt_{std::chrono::steady_clock::now()};
        /// Changed/no-change classification supplied by the analyzer's source completion overload.
        std::optional<bool> stateChanged_;
        /// Last exact terminal outcome reused by the matching structured completion log.
        std::string outcome_;
        /// Prevents close-time fallback from rewriting a source completion outcome.
        bool completed_{};
        /// Prevents duplicate completion logs when close follows explicit completion.
        bool completionLogged_{};

    public:
        /// Starts the oracle-compatible child span and snapshots its input inventory.
        /// @param spanName Stable analyzer-stage name used for cross-runtime correlation.
        /// @param analyzerName Original analyzer display name used by options and logs.
        /// @param program Program whose state changes are attributed to this callback.
        /// @param inputSet Exact inclusive address view delivered to the analyzer.
        /// @param monitor Analyzer callback monitor observed for cancellation.
        /// @param completionMessage Default source completion text for implicit close.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        StageScope(std::string spanName, std::string analyzerName, Program& program,
                   const AddressSetView& inputSet, TaskMonitor& monitor,
                   std::string completionMessage)
            : span_(spanName, {}, recode::observability::telemetry::SpanKind::internal,
                    "analyzer"),
              program_(&program), monitor_(&monitor),
              completionMessage_(std::move(completionMessage)), analyzerName_(std::move(analyzerName)) {
            span_.attribute("recode.analysis.analyzer_id", analyzerName_);
            span_.attribute("recode.analysis.scope", "program");
            span_.attribute("recode.analysis.stage", "algorithm");
            span_.attribute("recode.analyzer.enabled", true);
            span_.attribute("recode.analyzer.program_name", program.getName());
            span_.attribute("recode.analyzer.executable_format", program.getExecutableFormat());
            span_.attribute("recode.analyzer.language_id", program.getLanguageID().getIdAsString());
            span_.attribute("recode.analyzer.machine", program.getLanguage().getProcessor().toString());
            if (!spanName.ends_with(".flow_constants")) sampleProgramCounts();
            if (functionsBefore_ >= 0) span_.attribute("recode.analyzer.functions_before", functionsBefore_);
            if (instructionsBefore_ >= 0) span_.attribute("recode.analyzer.instructions_before", instructionsBefore_);
            if (definedDataBefore_ >= 0) span_.attribute("recode.analyzer.defined_data_before", definedDataBefore_);
            try {
                inputAddressCount_ = inputSet.getNumAddresses();
                inputRangeCount_ = inputSet.getNumAddressRanges();
            } catch (const std::exception&) {
                inputRangeCount_ = std::max<std::int64_t>(0, inputSet.getNumAddressRanges());
            }
            span_.attribute("recode.analysis.input_address_count", inputAddressCount_);
            span_.attribute("recode.analysis.input_address_range_count", inputRangeCount_);
            std::vector<Field> differentialStart{
                Field{"span_name", spanName},
                Field{"input_address_count", inputAddressCount_},
                Field{"input_range_count", inputRangeCount_}};
            if (functionsBefore_ >= 0) differentialStart.emplace_back(Field{"functions_before", functionsBefore_});
            if (instructionsBefore_ >= 0) differentialStart.emplace_back(Field{"instructions_before", instructionsBefore_});
            recordAnalyzerDifferentialEvent("analyzer_enter", analyzerName_, {}, "running",
                "analyzer_callback_entered", differentialStart);
            recode::observability::telemetry::log(Severity::debug, "analyzer",
                "Analyzer algorithm stage started", std::array<Field, 4>{
                    Field{"recode.analysis.analyzer_id", analyzerName_},
                    Field{"recode.analysis.span_name", spanName},
                    Field{"recode.analyzer.input_address_count", inputAddressCount_},
                    Field{"recode.analyzer.input_address_range_count", inputRangeCount_}});
        }

        /// Read supported counters once and retain -1 when the original diagnostic path cannot query one.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void sampleProgramCounts() noexcept {
            if (program_ == nullptr) return;
            try {
                functionsBefore_ = program_->getFunctionManager().getFunctionCount();
                instructionsBefore_ = program_->getListing().getNumInstructions();
                definedDataBefore_ = program_->getListing().getNumDefinedData();
            } catch (const std::exception&) {
                // The Java instrumentation treats count failures as unavailable diagnostics, not analysis failures.
                functionsBefore_ = instructionsBefore_ = definedDataBefore_ = -1;
            }
        }

        /// Attach the completed analyzer-visible deltas only when every initial counter was available.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void recordProgramDeltas() noexcept {
            if (program_ == nullptr || functionsBefore_ < 0 || instructionsBefore_ < 0 || definedDataBefore_ < 0)
                return;
            try {
                const auto functionsAfter = std::int64_t(program_->getFunctionManager().getFunctionCount());
                const auto instructionsAfter = std::int64_t(program_->getListing().getNumInstructions());
                const auto definedDataAfter = std::int64_t(program_->getListing().getNumDefinedData());
                span_.attribute("recode.analyzer.functions_after", functionsAfter);
                span_.attribute("recode.analyzer.functions_delta", functionsAfter - functionsBefore_);
                span_.attribute("recode.analyzer.instructions_after", instructionsAfter);
                span_.attribute("recode.analyzer.instructions_delta", instructionsAfter - instructionsBefore_);
                span_.attribute("recode.analyzer.defined_data_after", definedDataAfter);
                span_.attribute("recode.analyzer.defined_data_delta", definedDataAfter - definedDataBefore_);
            } catch (const std::exception&) {
                // Diagnostic counter failure is intentionally isolated from analyzer output.
            }
        }

        /// Record the source analyzer result once and tag the callback's bounded final state.
        /// @param outcome Stable result category selected by the original lifecycle.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void completeOutcome(std::string_view outcome) noexcept {
            if (completed_) return;
            completed_ = true;
            outcome_ = outcome;
            span_.attribute("recode.analyzer.result", outcome);
            if (monitor_ != nullptr) span_.attribute("recode.analyzer.cancelled", monitor_->isCancelled());
            recordProgramDeltas();
            std::vector<Field> fields{
                Field{"input_address_count", inputAddressCount_},
                Field{"input_range_count", inputRangeCount_},
                Field{"duration_ns", std::int64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now() - startedAt_).count())}};
            recordAnalyzerDifferentialEvent("analyzer_exit", analyzerName_, {}, outcome,
                "analyzer_callback_completed", fields);
            span_.result(outcome);
        }

        /// Emit one stage completion record with the stable analyzer result fields.
        /// @param message Human-readable result for the analyzer stage.
        /// @param severity Lifecycle severity used by the original tracing helper.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void logCompletion(std::string_view message, Severity severity) noexcept {
            if (completionLogged_ || message.empty()) return;
            completionLogged_ = true;
            std::vector<Field> fields;
            fields.emplace_back(Field{"recode.analysis.analyzer_id", analyzerName_});
            fields.emplace_back(Field{"recode.analyzer.result", outcome_});
            if (stateChanged_) fields.emplace_back(Field{"recode.analysis.state_changed", *stateChanged_});
            fields.emplace_back(Field{"recode.analysis.cancelled", monitor_ != nullptr && monitor_->isCancelled()});
            if (functionsBefore_ >= 0) {
                fields.emplace_back(Field{"recode.analyzer.functions_before", functionsBefore_});
                fields.emplace_back(Field{"recode.analyzer.instructions_before", instructionsBefore_});
                fields.emplace_back(Field{"recode.analyzer.defined_data_before", definedDataBefore_});
                try {
                    const auto functionsAfter = std::int64_t(program_->getFunctionManager().getFunctionCount());
                    const auto instructionsAfter = std::int64_t(program_->getListing().getNumInstructions());
                    const auto definedDataAfter = std::int64_t(program_->getListing().getNumDefinedData());
                    fields.emplace_back(Field{"recode.analyzer.functions_after", functionsAfter});
                    fields.emplace_back(Field{"recode.analyzer.functions_delta", functionsAfter - functionsBefore_});
                    fields.emplace_back(Field{"recode.analyzer.instructions_after", instructionsAfter});
                    fields.emplace_back(Field{"recode.analyzer.instructions_delta", instructionsAfter - instructionsBefore_});
                    fields.emplace_back(Field{"recode.analyzer.defined_data_after", definedDataAfter});
                    fields.emplace_back(Field{"recode.analyzer.defined_data_delta", definedDataAfter - definedDataBefore_});
                } catch (const std::exception&) {
                    // Completion telemetry is diagnostic only and cannot alter callback behavior.
                }
            }
            recode::observability::telemetry::log(severity, "analyzer", message, fields);
        }

    public:
        /// Prevent duplicate owners from emitting two outcomes for the same source callback.
        StageScope(const StageScope&) = delete;
        /// Prevent assignment from detaching an active source callback span.
        StageScope& operator=(const StageScope&) = delete;

        /// Move the single active span and its source lifecycle state to a returned value.
        /// @param other Source stage whose completion ownership moves into the new scope.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        StageScope(StageScope&& other) noexcept
            : span_(std::move(other.span_)), program_(std::exchange(other.program_, nullptr)),
              monitor_(std::exchange(other.monitor_, nullptr)), functionsBefore_(other.functionsBefore_),
              instructionsBefore_(other.instructionsBefore_), definedDataBefore_(other.definedDataBefore_),
              inputAddressCount_(other.inputAddressCount_), inputRangeCount_(other.inputRangeCount_),
              completionMessage_(std::move(other.completionMessage_)), analyzerName_(std::move(other.analyzerName_)),
              startedAt_(other.startedAt_), stateChanged_(other.stateChanged_), outcome_(std::move(other.outcome_)), completed_(other.completed_),
              completionLogged_(other.completionLogged_) {
            other.completed_ = true;
            other.completionLogged_ = true;
        }

        /// Finish an unfinished source callback and close its telemetry span.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        ~StageScope() {
            if (program_ == nullptr) return;
            const bool cancelled = monitor_ != nullptr && monitor_->isCancelled();
            if (!completed_) completeOutcome(cancelled ? "cancelled" : "completed_without_terminal_marker");
            if (!completionLogged_) {
                logCompletion(completionMessage_, cancelled ? Severity::warning : Severity::debug);
            }
        }

        /// Record whether a source callback completed with observable changes.
        /// @param stateChanged Whether the original analyzer reported a changed program.
        /// @param message Completion text retained by the oracle's logging helper.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void complete(bool stateChanged, std::string_view message) noexcept {
            const bool cancelled = monitor_ != nullptr && monitor_->isCancelled();
            const auto outcome = cancelled ? "cancelled" : stateChanged ? "ok_with_changes" : "no_state_changes";
            stateChanged_ = stateChanged;
            completeOutcome(outcome);
            logCompletion(message, cancelled ? Severity::warning : stateChanged ? Severity::info : Severity::debug);
        }

        /// Select source completion text from actual change and cancellation state.
        /// @param stateChanged Whether the original analyzer completed a state mutation.
        /// @param changedMessage Text for a changed, noncancelled run.
        /// @param unchangedMessage Text for a no-change, noncancelled run.
        /// @param cancelledMessage Text for a cancelled run.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void complete(bool stateChanged, std::string_view changedMessage,
                      std::string_view unchangedMessage, std::string_view cancelledMessage) noexcept {
            const bool cancelled = monitor_ != nullptr && monitor_->isCancelled();
            const auto outcome = cancelled ? "cancelled" : stateChanged ? "ok_with_changes" : "no_state_changes";
            stateChanged_ = stateChanged;
            completeOutcome(outcome);
            const auto message = cancelled ? cancelledMessage : stateChanged ? changedMessage : unchangedMessage;
            logCompletion(message, cancelled ? Severity::warning : stateChanged ? Severity::info : Severity::debug);
        }

        /// Preserve a typed bounded decision on the active analyzer span.
        /// @param name Stable low-cardinality decision name.
        /// @param address Candidate address associated with one semantic analyzer event.
        /// @param outcome Bounded result category such as accepted or rejected.
        /// @param reason Bounded source reason code, never the binary payload.
        /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
        void recordDifferentialEvent(std::string_view name, const AddressPtr& address,
                                     std::string_view outcome, std::string_view reason) noexcept {
            std::array<Field, 4> fields{
                Field{"span_name", std::string(name)},
                Field{"outcome", std::string(outcome)},
                Field{"reason", std::string(reason)},
                Field{"analyzer", analyzerName_}};
            span_.event("analysis.differential_event", fields);
            recordAnalyzerDifferentialEvent(name, analyzerName_, address, outcome, reason, fields);
        }
    };

    /// Start one algorithm span using the original analyzer callback metadata and input range.
    /// @param spanName Stable analyzer-stage name used for cross-runtime correlation.
    /// @param analyzerName Original display name used by source options and telemetry.
    /// @param program Program whose state is measured around this callback.
    /// @param inputSet Exact inclusive address view delivered to this callback.
    /// @param monitor Callback cancellation/progress monitor.
    /// @param completionMessage Original fallback completion text.
    /// @return Move-only active span owner; the caller completes or unwinds it.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
    static StageScope beginStage(std::string spanName, std::string analyzerName, Program& program,
                                 const AddressSetView& inputSet, TaskMonitor& monitor,
                                 std::string completionMessage) {
        return StageScope(std::move(spanName), std::move(analyzerName), program, inputSet, monitor,
                          std::move(completionMessage));
    }

    /// Emit a semantic decision on the current active telemetry span.
    /// @param name Bounded differential event name.
    /// @param analyzerName Original analyzer name attributed to the decision.
    /// @param address Candidate address; null is retained as an absent location.
    /// @param outcome Bounded event outcome.
    /// @param reason Bounded event reason.
    /// @param fields Typed scalar metadata that explains the decision without payload bytes.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalyzerTelemetry.java (instrumented oracle)
    static void recordDifferentialEvent(std::string_view name, std::string_view analyzerName,
                                        const AddressPtr& address, std::string_view outcome,
                                        std::string_view reason, std::span<const Field> fields = {}) noexcept {
        recordAnalyzerDifferentialEvent(name, analyzerName, address, outcome, reason, fields);
    }
};
}
