// Module purpose: This read-only analyzer checks that project loading and disassembly produced usable function and
// instruction rows. It reports diagnostics for an empty materialization but does not claim unchanged input rows as
// newly affected entities, which keeps scheduler output metadata distinct from the query data it inspected.
export module recode.service.analyzers.entry_materialization;

import std;
import recode.core;
import recode.runtime.telemetry;

export namespace recode::services::analyzers {

namespace core = recode::core;
namespace telemetry = recode::runtime::telemetry;

/// Verifies that loader/disassembler materialization produced a coherent entry function.
class EntryMaterializationAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Returns scheduler metadata for the entry materialization invariant.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return core::contracts::AnalyzerDescriptor{
            "runtime.entry_materialization",
            "Entry Materialization",
            0,
            {"MemoryStateChanged", "ListingStateChanged", "FunctionStateChanged"},
            {},
            core::contracts::ExecutionMode::inline_mode,
            core::contracts::AnalysisScope::project,
            core::contracts::RunPolicy::incremental,
            core::contracts::ExecutionClass::read_only,
            false,
            false};
    }

    /// Checks current functions/instructions without proposing hidden mutations.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch,
            core::contracts::OperationContext context) override {
        telemetry::Span span{"analyzer.entry_materialization", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
        span.attribute("recode.analysis.revision", static_cast<std::int64_t>(snapshot.revision));
        span.attribute("recode.analysis.query_present", snapshot.query.has_value());
        span.attribute("recode.analysis.scope", "project");
        span.attribute("recode.analysis.output_entity_count", std::int64_t{0});
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        if (context.cancellation.stop_requested()) {
            span.attribute("recode.analysis.cancelled", true);
            span.result("cancelled");
            promise->set_value(std::unexpected(
                core::Error::make(core::DiagnosticCode::cancelled, "Entry materialization analysis was cancelled")));
        } else {
            core::contracts::AnalyzerResult result{snapshot.revision};
            const auto functions = snapshot.query ? snapshot.query->functions() : std::vector<core::FunctionSnapshot>{};
            const auto instructions =
                snapshot.query ? snapshot.query->instructions() : std::vector<core::Instruction>{};
            span.attribute("recode.analysis.function_count", static_cast<std::int64_t>(functions.size()));
            span.attribute("recode.analysis.instruction_count", static_cast<std::int64_t>(instructions.size()));
            span.attribute("recode.analysis.diagnostic_count", std::int64_t{0});
            span.attribute("recode.analysis.cancelled", false);
            if (!snapshot.query) {
                span.result("query_unavailable");
                span.attribute("recode.analysis.query_present", false);
                telemetry::log(telemetry::Severity::warning, "analyzer",
                               "Entry materialization cannot inspect project rows because the query is unavailable",
                               std::array{telemetry::Field{"recode.analysis.revision",
                                                           static_cast<std::int64_t>(snapshot.revision)},
                                          telemetry::Field{"recode.analysis.result", std::string{"query_unavailable"}}});
            } else if (functions.empty() || instructions.empty()) {
                result.diagnostics.push_back(
                    core::Diagnostic{core::Severity::warning,
                                     core::DiagnosticCode::parse_failure,
                                     "No materialized entry function or instructions are available",
                                     {},
                                     "Load a primary binary before running analysis."});
                span.attribute("recode.analysis.diagnostic_count", std::int64_t{1});
                span.attribute("recode.analysis.diagnostic_code", "parse_failure");
                span.result(functions.empty() ? "empty_functions" : "empty_instructions");
                telemetry::log(telemetry::Severity::warning, "analyzer",
                               "Entry materialization is empty; load a primary binary before analysis",
                               std::array{telemetry::Field{"recode.analysis.revision",
                                                           static_cast<std::int64_t>(snapshot.revision)},
                                          telemetry::Field{"recode.analysis.function_count",
                                                           static_cast<std::int64_t>(functions.size())},
                                          telemetry::Field{"recode.analysis.instruction_count",
                                                           static_cast<std::int64_t>(instructions.size())},
                                          telemetry::Field{"recode.analysis.diagnostic_code",
                                                           std::string{"parse_failure"}}});
            } else {
                span.result("materialized");
            }
            // This analyzer validates materialized rows but does not produce new entity facts; echoing the unchanged
            // function list as output would mislabel input data and bypass the typed dependency contract.
            promise->set_value(std::move(result));
        }
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{
            std::move(future), std::make_shared<core::contracts::OperationControl>()};
    }
};

} // namespace recode::services::analyzers
