// Module purpose: This module maps the analyzer RPC catalog, selected options, and result lifecycle through a narrow
// callback supplied by the backend composition root.
export module recode.runtime.rpc.service.analysis;

import analyzer;
// The analyzer types re-export PE-loader values; this explicit import makes that BMI edge visible to MSVC's scanner.
import pe_loader;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

export namespace recode::runtime::rpc::service {

namespace legacy = recode::analyzer;
namespace telemetry = recode::observability::telemetry;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;
using recode::runtime::rpc::RpcError;

/// Owns analyzer catalog DTOs, request option validation, and analysis lifecycle response mapping.
/// Native project mutation stays with BackendService through the supplied execution callback.
class AnalysisRpcService final {
public:
    /// Returns the built-in analyzer catalog with the frontend's stable IDs, defaults, and setting schemas.
    [[nodiscard]] static JsonValue catalog() {
        return analysis_catalog();
    }

    /// Validates selected analyzer options, streams native stage snapshots, and maps the final lifecycle response.
    /// @param params RPC parameters containing analyzer IDs and per-analyzer settings.
    /// @param project_open Whether the composition root currently owns an open native project.
    /// @param listing_version Stable presentation version included in the analysis identity.
    /// @param run_analysis Callback that executes the validated native analyzer profile with a progress observer.
    /// @param publish_progress Best-effort publisher for one standard JSON-RPC progress notification.
    /// @return A completed analysis response with final states from the actual native analyzer pipeline.
    template <typename RunAnalysis, typename PublishProgress>
    [[nodiscard]] static JsonValue start(const JsonValue& params, bool project_open, std::uint64_t listing_version,
                                         RunAnalysis&& run_analysis, PublishProgress&& publish_progress) {
        telemetry::Span span{"rpc.analysis.start", telemetry::current_operation_id(), telemetry::SpanKind::server,
                             "analysis"};
        span.attribute("recode.project.open", project_open);
        span.attribute("recode.analysis.listing_version", static_cast<std::int64_t>(listing_version));
        const auto analysis_started = std::chrono::steady_clock::now();
        std::string stage{"project_validation"};
        std::optional<legacy::AnalysisProgressSnapshot> latest_progress;
        bool progress_publisher_available = true;
        std::int64_t notification_sequence{};
        const auto emit_progress = [&](legacy::AnalysisProgressSnapshot progress) {
            if (!progress_publisher_available)
                return;
            // Non-scheduler stages omit the ledger so each notification can reuse the last complete scheduler view.
            if (progress.analyzers.empty() && latest_progress.has_value()) {
                progress.analyzers = latest_progress->analyzers;
                progress.active_analyzer_id = latest_progress->active_analyzer_id;
                progress.last_completed_analyzer_id = latest_progress->last_completed_analyzer_id;
                progress.completed_analyzer_count = latest_progress->completed_analyzer_count;
                progress.total_analyzer_count = latest_progress->total_analyzer_count;
            } else if (!progress.analyzers.empty()) {
                latest_progress = progress;
            }
            ++notification_sequence;
            try {
                const auto elapsed_microseconds = std::chrono::duration_cast<std::chrono::microseconds>(
                                                      std::chrono::steady_clock::now() - analysis_started)
                                                      .count();
                std::invoke(publish_progress, make_progress_notification(
                                                  progress, telemetry::current_operation_id().value(),
                                                  notification_sequence, elapsed_microseconds));
            } catch (const std::exception&) {
                // A disconnected UI observer cannot invalidate committed or in-flight analysis work.
                progress_publisher_available = false;
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Analysis progress notification failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_delivery",
                                                          std::string{"disabled_after_exception"}}});
            } catch (...) {
                // Disable a publisher with an unknown failure rather than retrying an unsafe transport operation.
                progress_publisher_available = false;
                telemetry::log(telemetry::Severity::warning, "rpc",
                               "Analysis progress notification failed; continuing without further updates",
                               std::array{telemetry::Field{"recode.analysis.progress_delivery",
                                                          std::string{"disabled_after_unknown_exception"}}});
            }
        };
        const auto emit_phase = [&](legacy::AnalysisProgressPhase phase, std::string stage_id, std::string message) {
            legacy::AnalysisProgressSnapshot progress{
                .phase = phase,
                .stage = std::move(stage_id),
                .message = std::move(message),
            };
            emit_progress(std::move(progress));
        };
        std::vector<JsonValue> final_events;
        legacy::AnalysisProgressHandler progress_handler = [&](const legacy::AnalysisProgressSnapshot& progress) {
            emit_progress(progress);
        };
        try {
            if (!project_open)
                throw RpcError{-32001, "No project is open"};
            const auto* ids = params.find("analyzerIds");
            stage = "option_validation";
            auto options = selected_analysis_options(params);
            span.attribute("recode.analysis.requested_analyzer_count", static_cast<std::int64_t>(ids->array().size()));
            emit_phase(legacy::AnalysisProgressPhase::preparing, "validating_analysis_profile",
                       "Validating the selected analysis profile");
            stage = "analysis_execution";
            if constexpr (std::is_invocable_v<RunAnalysis, legacy::AnalysisOptions,
                                              legacy::AnalysisProgressHandler>) {
                std::invoke(std::forward<RunAnalysis>(run_analysis), std::move(options), progress_handler);
            } else {
                std::invoke(std::forward<RunAnalysis>(run_analysis), std::move(options));
            }
            stage = "response_mapping";
            emit_phase(legacy::AnalysisProgressPhase::finalizing, "analysis_response_ready",
                       "Analysis results are committed; preparing the final status");
            if (latest_progress.has_value()) {
                for (const auto& analyzer : latest_progress->analyzers) {
                    const auto phase = progress_event_phase(analyzer.state);
                    if (phase.empty())
                        continue;
                    final_events.push_back(object({{"analyzerId", analyzer.id},
                                                   {"phase", std::string{phase}},
                                                   {"message", progress_event_message(analyzer)}}));
                }
            }
            span.attribute("recode.analysis.response_event_count", static_cast<std::int64_t>(final_events.size()));
            span.result("completed");
            return object({{"analysisId", "analysis." + std::to_string(listing_version)},
                           {"status", "completed"},
                           {"events", std::move(final_events)}});
        } catch (const RpcError& error) {
            emit_phase(legacy::AnalysisProgressPhase::failed, "analysis_failed",
                       bounded_progress_error(error.what()));
            span.attribute("recode.analysis.failure_stage", stage);
            span.attribute("rpc.error.code", error.code());
            span.fail(error.what());
            throw;
        } catch (const std::exception& error) {
            emit_phase(legacy::AnalysisProgressPhase::failed, "analysis_failed",
                       bounded_progress_error(error.what()));
            span.attribute("recode.analysis.failure_stage", stage);
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            emit_phase(legacy::AnalysisProgressPhase::failed, "analysis_failed",
                       "Analysis failed with an unexpected backend error");
            span.attribute("recode.analysis.failure_stage", stage);
            span.exception("unknown", "Analysis RPC failed with a non-standard exception");
            throw;
        }
    }

    /// Validates a queued run request and returns its immutable effective option snapshot.
    [[nodiscard]] static legacy::AnalysisOptions validate_and_select_options(const JsonValue& params) {
        return selected_analysis_options(params);
    }

    /// Builds a standard progress notification for a durable task callback.
    [[nodiscard]] static JsonValue task_progress_notification(const legacy::AnalysisProgressSnapshot& progress,
                                                              std::string operation_id, std::int64_t sequence,
                                                              std::int64_t elapsed_microseconds) {
        return make_progress_notification(progress, std::move(operation_id), sequence, elapsed_microseconds);
    }

private:
    /// Maps the native analyzer lifecycle phase to its versioned JSON notification value.
    /// @param phase Native phase from the project and analyzer lifecycle.
    /// @return Stable lowercase value consumed by the frontend contract.
    [[nodiscard]] static std::string_view progress_phase_name(legacy::AnalysisProgressPhase phase) noexcept {
        switch (phase) {
            case legacy::AnalysisProgressPhase::preparing: return "preparing";
            case legacy::AnalysisProgressPhase::running: return "running";
            case legacy::AnalysisProgressPhase::finalizing: return "finalizing";
            case legacy::AnalysisProgressPhase::completed: return "completed";
            case legacy::AnalysisProgressPhase::failed: return "failed";
        }
        return "finalizing";
    }

    /// Maps one native analyzer state to its versioned JSON notification value.
    /// @param state Native lifecycle state for one registered analyzer.
    /// @return Stable lowercase value consumed by the frontend contract.
    [[nodiscard]] static std::string_view progress_state_name(legacy::AnalyzerProgressState state) noexcept {
        switch (state) {
            case legacy::AnalyzerProgressState::pending: return "pending";
            case legacy::AnalyzerProgressState::running: return "running";
            case legacy::AnalyzerProgressState::completed: return "completed";
            case legacy::AnalyzerProgressState::skipped: return "skipped";
            case legacy::AnalyzerProgressState::disabled: return "disabled";
            case legacy::AnalyzerProgressState::failed: return "failed";
        }
        return "failed";
    }

    /// Maps one final native stage state to the backward-compatible analysis event phase.
    /// @param state Final state retained for the analyzer row.
    /// @return Final event phase, or an empty view for a row that is not terminal.
    [[nodiscard]] static std::string_view progress_event_phase(legacy::AnalyzerProgressState state) noexcept {
        switch (state) {
            case legacy::AnalyzerProgressState::completed: return "completed";
            case legacy::AnalyzerProgressState::skipped: return "skipped";
            case legacy::AnalyzerProgressState::disabled: return "disabled";
            case legacy::AnalyzerProgressState::failed: return "failed";
            case legacy::AnalyzerProgressState::pending:
            case legacy::AnalyzerProgressState::running: return {};
        }
        return {};
    }

    /// Explains one terminal analyzer row in the final analysis/start response.
    /// @param analyzer Analyzer snapshot retained when the response is assembled.
    /// @return Short stable outcome text suitable for event history.
    [[nodiscard]] static std::string progress_event_message(const legacy::AnalyzerProgressEntry& analyzer) {
        if (!analyzer.detail.empty())
            return analyzer.detail;
        switch (analyzer.state) {
            case legacy::AnalyzerProgressState::completed: return "Analyzer completed";
            case legacy::AnalyzerProgressState::skipped: return "No matching events reached this analyzer";
            case legacy::AnalyzerProgressState::disabled: return "Analyzer is disabled by the selected profile";
            case legacy::AnalyzerProgressState::failed: return "Analyzer failed; see the analysis diagnostic";
            case legacy::AnalyzerProgressState::pending:
            case legacy::AnalyzerProgressState::running: return "Analyzer did not reach a terminal state";
        }
        return "Analyzer did not reach a terminal state";
    }

    /// Builds the bounded JSON-RPC notification for one complete progress snapshot.
    /// @param progress Native progress snapshot produced by the project pipeline.
    /// @param operation_id Correlation identity shared with the analysis/start request.
    /// @param sequence Monotonic notification number scoped to the request.
    /// @param elapsed_microseconds Total steady-clock time since analysis/start entered the RPC service.
    /// @return JSON parameters for the analysis/progress notification.
    [[nodiscard]] static JsonValue make_progress_notification(const legacy::AnalysisProgressSnapshot& progress,
                                                              std::string operation_id, std::int64_t sequence,
                                                              std::int64_t elapsed_microseconds) {
        JsonValue::Array analyzers;
        analyzers.reserve(progress.analyzers.size());
        for (const auto& analyzer : progress.analyzers) {
            JsonValue::Object row{{"id", analyzer.id},
                                  {"name", analyzer.name},
                                  {"state", std::string{progress_state_name(analyzer.state)}},
                                  {"invocationCount", static_cast<std::int64_t>(analyzer.invocation_count)},
                                  {"elapsedMicroseconds", static_cast<std::int64_t>(analyzer.elapsed_microseconds)},
                                  {"inputEventCount", static_cast<std::int64_t>(analyzer.input_event_count)},
                                  {"inputAddressCount", static_cast<std::int64_t>(analyzer.input_address_count)},
                                  {"emittedEventCount", static_cast<std::int64_t>(analyzer.emitted_event_count)},
                                  {"entityDelta", make_progress_entity_delta(analyzer.entity_delta)}};
            if (!analyzer.detail.empty())
                row.emplace("detail", analyzer.detail);
            analyzers.emplace_back(std::move(row));
        }
        JsonValue::Object notification{
            {"operationId", std::move(operation_id)},
            {"sequence", sequence},
            {"phase", std::string{progress_phase_name(progress.phase)}},
            {"stage", progress.stage},
            {"message", progress.message},
            {"elapsedMicroseconds", elapsed_microseconds},
            {"analyzers", JsonValue{std::move(analyzers)}},
            {"completedAnalyzerCount", static_cast<std::int64_t>(progress.completed_analyzer_count)},
            {"totalAnalyzerCount", static_cast<std::int64_t>(progress.total_analyzer_count)},
        };
        if (progress.active_analyzer_id.has_value())
            notification.emplace("activeAnalyzerId", *progress.active_analyzer_id);
        if (progress.last_completed_analyzer_id.has_value())
            notification.emplace("lastCompletedAnalyzerId", *progress.last_completed_analyzer_id);
        return JsonValue{std::move(notification)};
    }

    /// Serializes only nonzero artifact-family deltas to keep repeated full snapshots compact.
    /// @param delta Net collection-size changes measured around analyzer callbacks.
    /// @return Sparse JSON object whose signed values distinguish growth from removal.
    [[nodiscard]] static JsonValue make_progress_entity_delta(const legacy::AnalyzerProgressEntityDelta& delta) {
        JsonValue::Object entity_delta;
        const auto add = [&entity_delta](std::string key, std::int64_t value) {
            if (value != 0)
                entity_delta.emplace(std::move(key), value);
        };
        add("instructions", delta.instructions);
        add("functions", delta.functions);
        add("references", delta.references);
        add("dataItems", delta.data_items);
        add("symbols", delta.symbols);
        add("stackVariables", delta.stack_variables);
        add("constants", delta.constants);
        add("bookmarks", delta.bookmarks);
        add("addressTables", delta.address_tables);
        add("embeddedMedia", delta.embedded_media);
        add("pdbSymbols", delta.pdb_symbols);
        add("pdbTypes", delta.pdb_types);
        add("dataArchives", delta.data_archives);
        add("externalEntries", delta.external_entries);
        add("strings", delta.strings);
        add("functionStartCandidates", delta.function_start_candidates);
        return JsonValue{std::move(entity_delta)};
    }

    /// Bounds and flattens an error before it is repeated in a progress notification.
    /// @param message Backend diagnostic text associated with the failed operation.
    /// @return Single-line message limited to 512 bytes.
    [[nodiscard]] static std::string bounded_progress_error(std::string_view message) {
        std::string bounded{message.substr(0U, 512U)};
        for (auto& character : bounded)
            if (character == '\r' || character == '\n')
                character = ' ';
        return bounded;
    }

    /// Creates one setting descriptor for the analyzer configuration dialog.
    /// @param id Stable identity of the item to look up or change.
    /// @param label Human-readable analyzer setting label.
    /// @param description Human-readable description associated with the setting or type.
    /// @param kind Analyzer-setting kind exposed to the client.
    /// @param default_value Default JSON value assigned to the analyzer setting.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] static JsonValue analyzer_setting(std::string id, std::string label, std::string description,
                                                    std::string kind, JsonValue default_value,
                                                    JsonValue::Array options = {}) {
        JsonValue::Object setting{{"id", std::move(id)},
                                  {"label", std::move(label)},
                                  {"description", std::move(description)},
                                  {"kind", std::move(kind)},
                                  {"defaultValue", std::move(default_value)}};
        if (!options.empty())
            setting.emplace("options", std::move(options));
        return JsonValue{std::move(setting)};
    }

    /// Creates one selectable registered analyzer descriptor and its settings.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param description Human-readable description associated with the setting or type.
    /// @param detail Additional diagnostic detail shown with the analyzer definition.
    /// @param default_enabled Whether the analyzer is enabled in a new project by default.
    /// @param settings Analyzer settings to serialize or expose to the caller.
    [[nodiscard]] static JsonValue analyzer_definition(std::string id, std::string name, std::string description,
                                                       std::string detail, bool default_enabled,
                                                       JsonValue::Array settings = {}) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"description", std::move(description)},
                       {"detail", std::move(detail)},
                       {"defaultEnabled", default_enabled},
                       {"settings", std::move(settings)}});
    }

    /// Returns the real built-in analyzer catalog; PE image parsing is a load step.
    [[nodiscard]] static JsonValue analysis_catalog() {
        return JsonValue::Array{
            analyzer_definition("aggressive-instruction-finder", "Aggressive Instruction Finder",
                                "Searches undefined executable memory for likely instruction starts.",
                                "Requires a sufficiently large known function set before searching.", false,
                                {analyzer_setting("minimumFunctions", "Minimum known functions",
                                                  "Begin aggressive discovery only after this many functions exist.",
                                                  "number", std::int64_t{20})}),
            analyzer_definition(
                "apply-data-archives", "Apply Data Archives",
                "Applies selected datatype archives to the loaded program.",
                "Enter archive paths separated by semicolons. This analyzer is opt-in.", false,
                {analyzer_setting("archivePaths", "Data archive paths",
                                  "Filesystem paths to datatype archives, separated by semicolons.", "text", ""),
                 analyzer_setting("applySourceLanguageArchives", "Apply processor archives",
                                  "Include datatype archives associated with the source language.", "checkbox", true)}),
            analyzer_definition(
                "ascii-strings", "ASCII Strings", "Finds and defines printable ASCII strings.",
                "String length, alignment, termination, and overlap policies are configurable.", true,
                {analyzer_setting("minimumLength", "Minimum string length", "Ignore shorter strings.", "number",
                                  std::int64_t{5}),
                 analyzer_setting("alignment", "String alignment", "Required start alignment.", "select", "1",
                                  {"1", "2", "4"}),
                 analyzer_setting("requireNullTermination", "Require null termination",
                                  "Only define strings with a null terminator.", "checkbox", true),
                 analyzer_setting("searchAccessibleMemory", "Search accessible memory",
                                  "Include readable, writable, or executable memory regions.", "checkbox", true),
                 analyzer_setting("allowMiddleReferences", "Allow references into strings",
                                  "Keep strings even when references target their interior.", "checkbox", true),
                 analyzer_setting("allowExistingSubstrings", "Allow existing data overlaps",
                                  "Permit string matches overlapping existing data.", "checkbox", true),
                 analyzer_setting("endAlignment", "String end alignment", "Required alignment for string terminators.",
                                  "number", std::int64_t{4}),
                 analyzer_setting("forceModelReload", "Reload string model",
                                  "Reload the configured string model before scanning.", "checkbox", false),
                 analyzer_setting("modelFile", "String model file", "Path to the string recognition model.", "text",
                                  "StringModel.sng"),
                 analyzer_setting("createOneTime", "Create one-time strings",
                                  "Create accepted strings only once per analysis run.", "checkbox", true)}),
            analyzer_definition(
                "call-convention-id", "Call Convention ID",
                "Identifies explicit calling-convention information in decompiler output.",
                "Only applies conventions emitted by the native decompiler.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition("call-fixup-installer", "Call-Fixup Installer",
                                "Applies known call-fixup behavior to matching external calls.",
                                "Uses the built-in call-fixup rules for the loaded processor.", true),
            analyzer_definition("constant-propagation", "Constant Propagation",
                                "Tracks stable values through instruction and p-code flow.",
                                "Provides value facts used by reference and address-table analyzers.", true),
            analyzer_definition(
                "condense-filler-bytes", "Condense Filler Bytes",
                "Identifies repeated filler bytes following analyzed functions.",
                "Automatically detects the dominant filler byte unless configured otherwise.", true,
                {analyzer_setting("minimumLength", "Minimum filler length", "Ignore shorter undefined filler runs.",
                                  "number", std::int64_t{1}),
                 analyzer_setting("autoDetect", "Detect filler byte automatically",
                                  "Choose the dominant adjacent byte value.", "checkbox", true),
                 analyzer_setting("fillerByte", "Filler byte", "Byte value used when auto-detection is off.", "number",
                                  std::int64_t{0})}),
            analyzer_definition(
                "create-address-tables", "Create Address Tables",
                "Discovers contiguous pointer tables in initialized image memory.",
                "Tables are opt-in because pointer-like data can produce false positives.", false,
                {analyzer_setting("minimumEntries", "Minimum table entries",
                                  "Require this many valid pointers in a table.", "number", std::int64_t{2}),
                 analyzer_setting("alignment", "Pointer alignment", "Required byte alignment for table starts.",
                                  "number", std::int64_t{4}),
                 analyzer_setting("autoLabel", "Label discovered tables",
                                  "Assign generated labels to recognized tables.", "checkbox", false),
                 analyzer_setting("relocationGuide", "Use relocations as guidance",
                                  "Prefer pointer candidates supported by relocations.", "checkbox", true),
                 analyzer_setting("pointerAlignment", "Pointer alignment",
                                  "Required alignment for table pointer values.", "number", std::int64_t{1}),
                 analyzer_setting("minimumPointerAddress", "Minimum pointer address",
                                  "Ignore pointers below this virtual address.", "number", std::int64_t{0x1024}),
                 analyzer_setting("maximumDistance", "Maximum table distance",
                                  "Maximum gap between candidate table entries.", "number", std::int64_t{0xffffff}),
                 analyzer_setting("allowOffcuts", "Allow pointer offcuts",
                                  "Accept pointers into the middle of known objects.", "checkbox", false)}),
            analyzer_definition("data-reference", "Data Reference", "Finds references from code to data objects.",
                                "Uses decoded operands, p-code, and known address facts.", true),
            analyzer_definition(
                "decompiler-parameter-id", "Decompiler Parameter ID",
                "Recovers parameter and return-value information from decompiler output.",
                "This additional decompiler pass is opt-in.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition(
                "decompiler-switch-analysis", "Decompiler Switch Analysis",
                "Recovers switch tables and case edges from decompiler flow.",
                "Switch recovery is opt-in and runs after initial disassembly.", false,
                {analyzer_setting("decompilerTimeoutMs", "Decompiler timeout (ms)",
                                  "Maximum time allowed for each decompiler request.", "number", std::int64_t{30000})}),
            analyzer_definition(
                "demangler-microsoft", "Microsoft Demangler", "Demangles Microsoft C++ symbol names and namespaces.",
                "Applies recognized names and supported function signatures.", true,
                {analyzer_setting("applyFunctionSignatures", "Apply function signatures",
                                  "Apply supported signatures recovered from mangled names.", "checkbox", true),
                 analyzer_setting("applyNamespaces", "Apply namespaces",
                                  "Create namespace hierarchy from qualified names.", "checkbox", true)}),
            analyzer_definition(
                "disassemble-entry-points", "Disassemble Entry Points",
                "Disassembles executable entry points and metadata-provided function starts.",
                "Seeds initial function discovery from PE metadata.", true,
                {analyzer_setting("respectExecuteFlag", "Restrict to executable regions",
                                  "Do not disassemble memory without the PE execute permission.", "checkbox", true),
                 analyzer_setting("maximumInstructions", "Maximum instructions",
                                  "Upper bound on instructions decoded in this analysis run.", "number",
                                  std::int64_t{100000})}),
            analyzer_definition("embedded-media", "Embedded Media",
                                "Finds validated embedded images, audio, and media payloads.",
                                "Only recognized and structurally valid media formats are materialized.", true),
            analyzer_definition("external-entry-references", "External Entry References",
                                "Resolves calls and references to imported or external entry points.",
                                "Uses the PE import table and external symbol model.", true),
            analyzer_definition(
                "function-id", "Function ID", "Matches function signatures against configured Function ID databases.",
                "Uses the available database set and conservative match limits.", true,
                {analyzer_setting("databasePaths", "Function ID database paths",
                                  "Semicolon-separated paths to signature databases.", "text", ""),
                 analyzer_setting("minimumInstructions", "Minimum instructions",
                                  "Skip shorter functions during fingerprinting.", "number", std::int64_t{10}),
                 analyzer_setting("maximumMatches", "Maximum candidate matches",
                                  "Limit ambiguous candidates returned per function.", "number", std::int64_t{3})}),
            analyzer_definition(
                "function-start-search", "Function Start Search",
                "Uses processor pattern files to find additional function boundaries.",
                "Post-analysis searches can be enabled independently.", true,
                {analyzer_setting("afterCode", "Search after code analysis",
                                  "Run a follow-up function-start pass after code is defined.", "checkbox", false),
                 analyzer_setting("afterData", "Search after data analysis",
                                  "Run a follow-up function-start pass after data is defined.", "checkbox", false),
                 analyzer_setting("patternRoot", "Processor pattern directory",
                                  "Optional directory containing function-start pattern files.", "text", "")}),
            analyzer_definition(
                "non-returning-functions", "Non-Returning Functions",
                "Identifies known and call-graph-inferred non-returning functions.",
                "Known-name and call-site discovery can be enabled independently.", true,
                {analyzer_setting("knownFunctions", "Mark known functions", "Use the built-in no-return function list.",
                                  "checkbox", true),
                 analyzer_setting("discoveredFunctions", "Discover from call sites",
                                  "Infer no-return behavior from repeated caller evidence.", "checkbox", true),
                 analyzer_setting("callSiteThreshold", "Minimum caller count",
                                  "Require this many distinct callers for inferred functions.", "number",
                                  std::int64_t{3}),
                 analyzer_setting("noReturnNamesFile", "No-return names file",
                                  "Optional file containing additional no-return function names.", "text", "")}),
            analyzer_definition(
                "pdb-universal", "PDB Universal", "Loads symbols and types from a PDB file.",
                "Provide a PDB path to enable this optional analyzer. Procedure RVAs can limit function creation.",
                false,
                {analyzer_setting("pdbPath", "PDB path", "Path to the PDB file to load.", "text", ""),
                 analyzer_setting("functionRvas", "Procedure RVAs",
                                  "Optional semicolon-separated PE-relative procedure addresses; empty imports all procedures.",
                                  "text", "")}),
            analyzer_definition("pdb-msdia", "PDB MSDIA", "Loads PDB records through Microsoft's DIA provider.",
                                "Requires a compatible DIA installation and an explicit PDB path.", false,
                                {analyzer_setting("pdbPath", "PDB path", "Path to the PDB file to load.", "text", "")}),
            analyzer_definition("reference", "Reference", "Creates control-flow and operand references.",
                                "Includes direct, indirect, and computed flow targets.", true),
            analyzer_definition("scalar-operand-references", "Scalar Operand References",
                                "Creates references for scalar operands that resolve to image addresses.",
                                "Uses propagated constants to avoid register-relative false positives.", true),
            analyzer_definition(
                "shared-return-calls", "Shared Return Calls",
                "Recognizes shared return sequences and call-return flow overrides.",
                "The default policy limits conversion to contiguous function bodies.", true,
                {analyzer_setting("contiguousOnly", "Require contiguous functions",
                                  "Only apply to functions with contiguous bodies.", "checkbox", true),
                 analyzer_setting("allowConditionalJumps", "Allow conditional jumps",
                                  "Consider conditional shared-return jump patterns.", "checkbox", false)}),
            analyzer_definition(
                "stack", "Stack", "Recovers stack frames, variables, and stack references.",
                "Optional stack parameters are disabled unless requested.", true,
                {analyzer_setting("createParameters", "Create stack parameters",
                                  "Treat positive stack offsets as function parameters.", "checkbox", false)}),
            analyzer_definition("subroutine-references", "Subroutine References",
                                "Follows control-flow calls and creates discovered function bodies.",
                                "Seeds reachable callees during automatic analysis.", true),
            analyzer_definition(
                "data-referenced-function-discovery", "Data Referenced Function Discovery",
                "Creates undefined functions for unowned executable code targeted by data references.",
                "Uses references from non-executable memory and the shared function-creation workflow to validate and build each body.",
                true),
            analyzer_definition("undefined-function-coverage", "Undefined Function Coverage",
                                "Creates low-confidence entries for indirect targets and decoded executable code without an owner.",
                                "Runs late; residual entries guarantee ownership only for already-decoded instructions.", true,
                                {analyzer_setting("requireEntryReference", "Require a reference at the entry",
                                                  "Create an inferred undefined function only when a reference targets the entry selected by its block model.",
                                                  "checkbox", true)}),
            analyzer_definition("variadic-function-signature-override", "Variadic Function Signature Override",
                                "Infers variadic call signatures from format strings.",
                                "Applies overrides only when a supported format string is validated.", false),
            analyzer_definition("windows-pe-x86-propagate-external-parameters", "Windows PE x86 External Parameters",
                                "Propagates parameter information to Windows PE x86 imports.",
                                "Applies only to supported x86 calling conventions and imports.", true),
            analyzer_definition("windows-resource-reference", "Windows Resource Reference",
                                "Connects references to strings and records in the PE resource section.",
                                "Requires a successfully parsed Windows resource directory.", true),
            analyzer_definition("x86-constant-reference", "x86 Constant Reference",
                                "Creates references for constant addresses used by x86 LEA instructions.",
                                "Runs only for x86 and x86-64 images.", true),
        };
    }

    /// Validates the request and maps selected analyzer settings to native options.
    /// The normal backend path keeps the legacy scheduler event budget at its unbounded default for large images.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] static legacy::AnalysisOptions selected_analysis_options(const JsonValue& params) {
        const auto* ids = params.find("analyzerIds");
        if (ids == nullptr || !ids->is_array() || ids->array().empty())
            throw RpcError{-32602, "analyzerIds must contain at least one analyzer"};
        const auto* all_settings = params.find("settings");
        if (all_settings != nullptr && !all_settings->is_object())
            throw RpcError{-32602, "settings must be an object keyed by analyzer ID"};

        legacy::AnalysisOptions options;
        options.aggressive_instruction_finder = false;
        options.apply_data_archives = false;
        options.ascii_strings = false;
        options.call_convention_id = false;
        options.call_fixup_installer = false;
        options.condense_filler_bytes = false;
        options.constant_propagation = false;
        options.create_address_tables = false;
        options.data_reference = false;
        options.decompiler_parameter_id = false;
        options.decompiler_switch_analysis = false;
        options.demangler_microsoft = false;
        options.disassemble_entry_points = false;
        options.embedded_media = false;
        options.external_entry_references = false;
        options.function_id = false;
        options.function_start_search = false;
        options.function_start_pre_search = false;
        options.function_start_after_code = false;
        options.function_start_after_data = false;
        options.undefined_function_coverage = false;
        options.known_non_returning_functions = false;
        options.discovered_non_returning_functions = false;
        options.pdb_universal = false;
        options.reference = false;
        options.scalar_operand_references = false;
        options.shared_return_calls = false;
        options.stack = false;
        options.subroutine_references = false;
        options.data_referenced_function_discovery = false;
        options.variadic_function_signature_override = false;
        options.windows_pe_x86_propagate_external_parameters = false;
        options.windows_resource_reference = false;
        options.x86_constant_reference = false;
        options.maximum_disassembly_instructions = 200000U;

        const auto catalog = analysis_catalog().array();
        std::set<std::string> selected_ids;
        for (const auto& item : ids->array()) {
            if (!item.is_string())
                throw RpcError{-32602, "analyzerIds must contain only strings"};
            const auto& id = item.string();
            const auto definition =
                std::ranges::find(catalog, id, [](const JsonValue& entry) { return entry.at("id").string(); });
            if (definition == catalog.end())
                throw RpcError{-32602, "Unsupported analyzer ID: " + id};
            selected_ids.insert(id);
        }

        for (const auto& id : selected_ids) {
            const JsonValue* settings = all_settings == nullptr ? nullptr : all_settings->find(id);
            if (settings != nullptr && !settings->is_object())
                throw RpcError{-32602, "Analyzer settings must be an object: " + id};
            const auto definition =
                std::ranges::find(catalog, id, [](const JsonValue& entry) { return entry.at("id").string(); });
            const auto& schema = definition->at("settings").array();
            if (settings != nullptr) {
                for (const auto& [key, value] : settings->object()) {
                    static_cast<void>(value);
                    if (std::ranges::none_of(schema,
                                             [&](const JsonValue& entry) { return entry.at("id").string() == key; }))
                        throw RpcError{-32602, "Unsupported setting '" + key + "' for analyzer '" + id + "'"};
                }
            }
            const auto value = [&](std::string_view key) -> const JsonValue* {
                return settings == nullptr ? nullptr : settings->find(key);
            };
            const auto boolean = [&](std::string_view key, bool fallback) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_boolean())
                    throw RpcError{-32602, "Analyzer setting must be boolean: " + std::string(key)};
                return setting->boolean();
            };
            const auto number = [&](std::string_view key, std::uint32_t fallback, std::uint32_t maximum = 0xffffffU) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_number() || setting->integer() < 0 ||
                    static_cast<std::uint64_t>(setting->integer()) > maximum)
                    throw RpcError{-32602,
                                   "Analyzer setting must be a bounded non-negative integer: " + std::string(key)};
                return static_cast<std::uint32_t>(setting->integer());
            };
            const auto address = [&](std::string_view key, std::uint64_t fallback) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_number() || setting->integer() < 0)
                    throw RpcError{-32602,
                                   "Analyzer address setting must be a non-negative integer: " + std::string(key)};
                return static_cast<std::uint64_t>(setting->integer());
            };
            const auto text = [&](std::string_view key, std::string fallback = {}) {
                const auto* setting = value(key);
                if (setting == nullptr)
                    return fallback;
                if (!setting->is_string())
                    throw RpcError{-32602, "Analyzer setting must be text: " + std::string(key)};
                return setting->string();
            };
            if (id == "aggressive-instruction-finder") {
                options.aggressive_instruction_finder = true;
                options.aggressive_minimum_functions = std::max(20U, number("minimumFunctions", 20U));
            } else if (id == "apply-data-archives") {
                options.apply_data_archives = true;
                options.apply_source_language_archives = boolean("applySourceLanguageArchives", true);
                std::stringstream paths{text("archivePaths")};
                for (std::string path; std::getline(paths, path, ';');)
                    if (!path.empty())
                        options.data_archive_paths.emplace_back(path);
            } else if (id == "ascii-strings") {
                options.ascii_strings = true;
                options.ascii_minimum_length = std::max(1U, number("minimumLength", 5U));
                const auto alignment = text("alignment");
                if (alignment != "" && alignment != "1" && alignment != "2" && alignment != "4")
                    throw RpcError{-32602, "Unsupported ASCII string alignment"};
                options.ascii_alignment = alignment == "2" ? 2U : alignment == "4" ? 4U : 1U;
                options.ascii_end_alignment = std::max(1U, number("endAlignment", 4U));
                options.ascii_require_null_termination = boolean("requireNullTermination", true);
                options.ascii_search_accessible_memory = boolean("searchAccessibleMemory", true);
                options.ascii_allow_middle_references = boolean("allowMiddleReferences", true);
                options.ascii_allow_existing_substrings = boolean("allowExistingSubstrings", true);
                options.ascii_force_model_reload = boolean("forceModelReload", false);
                options.ascii_model_file = text("modelFile", "StringModel.sng");
                options.ascii_create_one_time = boolean("createOneTime", true);
            } else if (id == "call-convention-id") {
                options.call_convention_id = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "call-fixup-installer")
                options.call_fixup_installer = true;
            else if (id == "constant-propagation")
                options.constant_propagation = true;
            else if (id == "condense-filler-bytes") {
                options.condense_filler_bytes = true;
                options.filler_minimum_length = std::max(1U, number("minimumLength", 1U));
                options.filler_auto_detect = boolean("autoDetect", true);
                options.filler_byte = static_cast<std::uint8_t>(number("fillerByte", 0U, 255U));
            } else if (id == "create-address-tables") {
                options.create_address_tables = true;
                options.address_table_minimum_entries = std::max(2U, number("minimumEntries", 2U));
                options.address_table_alignment = std::max(1U, number("alignment", 4U));
                options.address_table_auto_label = boolean("autoLabel", false);
                options.address_table_relocation_guide = boolean("relocationGuide", true);
                options.address_table_pointer_alignment = std::max(1U, number("pointerAlignment", 1U));
                options.address_table_minimum_pointer_address = address("minimumPointerAddress", 0x1024U);
                options.address_table_maximum_distance = std::max(1U, number("maximumDistance", 0xffffffU));
                options.address_table_allow_offcuts = boolean("allowOffcuts", false);
            } else if (id == "data-reference")
                options.data_reference = true;
            else if (id == "decompiler-parameter-id") {
                options.decompiler_parameter_id = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "decompiler-switch-analysis") {
                options.decompiler_switch_analysis = true;
                options.decompiler_timeout = std::chrono::milliseconds(number("decompilerTimeoutMs", 30000U));
            } else if (id == "demangler-microsoft") {
                options.demangler_microsoft = true;
                options.demangler_apply_function_signatures = boolean("applyFunctionSignatures", true);
                options.demangler_apply_namespaces = boolean("applyNamespaces", true);
            } else if (id == "disassemble-entry-points") {
                options.disassemble_entry_points = true;
                options.respect_execute_flag = boolean("respectExecuteFlag", true);
                options.maximum_disassembly_instructions = number("maximumInstructions", 100000U, 16000000U);
            } else if (id == "embedded-media")
                options.embedded_media = true;
            else if (id == "external-entry-references")
                options.external_entry_references = true;
            else if (id == "function-id") {
                options.function_id = true;
                options.function_id_minimum_instructions = number("minimumInstructions", 10U);
                options.function_id_maximum_matches = number("maximumMatches", 3U);
                std::stringstream paths{text("databasePaths")};
                for (std::string path; std::getline(paths, path, ';');)
                    if (!path.empty())
                        options.fid_database_paths.emplace_back(path);
            } else if (id == "function-start-search") {
                options.function_start_search = true;
                options.function_start_after_code = boolean("afterCode", false);
                options.function_start_after_data = boolean("afterData", false);
                options.pattern_root = text("patternRoot");
            } else if (id == "non-returning-functions") {
                options.known_non_returning_functions = boolean("knownFunctions", true);
                options.discovered_non_returning_functions = boolean("discoveredFunctions", true);
                options.non_return_threshold = number("callSiteThreshold", 3U);
                options.no_return_names_file = text("noReturnNamesFile");
            } else if (id == "pdb-universal") {
                options.pdb_universal = true;
                options.pdb_path = text("pdbPath");
                const auto rvas = text("functionRvas");
                std::size_t start{};
                // The setting is optional so an ordinary PDB analysis keeps importing every procedure as before.
                while (start < rvas.size()) {
                    const auto separator = rvas.find(';', start);
                    const auto end = separator == std::string::npos ? rvas.size() : separator;
                    const auto token = std::string_view{rvas}.substr(start, end - start);
                    std::size_t parsed{};
                    std::uint64_t rva{};
                    try {
                        rva = std::stoull(std::string{token}, &parsed, 0);
                    } catch (const std::exception&) {
                        throw RpcError{-32602, "PDB Universal functionRvas must contain valid PE-relative integers."};
                    }
                    if (token.empty() || parsed != token.size() || rva == 0U)
                        throw RpcError{-32602,
                                       "PDB Universal functionRvas must contain non-zero PE-relative integers."};
                    if (std::ranges::find(options.pdb_function_rvas, rva) == options.pdb_function_rvas.end())
                        options.pdb_function_rvas.push_back(rva);
                    if (separator == std::string::npos)
                        break;
                    start = separator + 1U;
                    if (start == rvas.size())
                        throw RpcError{-32602, "PDB Universal functionRvas cannot end with an empty value."};
                }
            } else if (id == "pdb-msdia") {
                options.pdb_msdia = true;
                options.pdb_path = text("pdbPath");
            } else if (id == "reference")
                options.reference = true;
            else if (id == "scalar-operand-references")
                options.scalar_operand_references = true;
            else if (id == "shared-return-calls") {
                options.shared_return_calls = true;
                options.shared_return_assume_contiguous_functions_only = boolean("contiguousOnly", true);
                options.shared_return_allow_conditional_jumps = boolean("allowConditionalJumps", false);
            } else if (id == "stack") {
                options.stack = true;
                options.create_stack_parameters = boolean("createParameters", false);
            } else if (id == "subroutine-references")
                options.subroutine_references = true;
            else if (id == "data-referenced-function-discovery")
                options.data_referenced_function_discovery = true;
            else if (id == "undefined-function-coverage") {
                options.undefined_function_coverage = true;
                options.undefined_function_require_entry_reference = boolean("requireEntryReference", true);
            } else if (id == "variadic-function-signature-override")
                options.variadic_function_signature_override = true;
            else if (id == "windows-pe-x86-propagate-external-parameters")
                options.windows_pe_x86_propagate_external_parameters = true;
            else if (id == "windows-resource-reference")
                options.windows_resource_reference = true;
            else if (id == "x86-constant-reference")
                options.x86_constant_reference = true;
        }
        if (selected_ids.contains("pdb-msdia") && selected_ids.contains("pdb-universal")) {
            const auto configured_pdb_path = [&](std::string_view id) {
                const auto* analyzer_settings = all_settings == nullptr ? nullptr : all_settings->find(id);
                const auto* path = analyzer_settings == nullptr ? nullptr : analyzer_settings->find("pdbPath");
                return path == nullptr ? std::string{} : path->string();
            };
            if (configured_pdb_path("pdb-msdia") != configured_pdb_path("pdb-universal"))
                throw RpcError{-32602, "Both PDB analyzers must use the same PDB path"};
        }
        return options;
    }
};

} // namespace recode::runtime::rpc::service
