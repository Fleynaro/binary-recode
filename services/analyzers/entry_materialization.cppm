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
        auto metadata = core::contracts::AnalyzerDescriptor{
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
        // Complete membership dependencies make absence sensitive to additions of either functions or instructions.
        metadata.input_partitions = {
            {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v19:functions"},
            {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v112:instructions"}};
        metadata.semantic_version = "1";
        metadata.reusable_read_only = true;
        return metadata;
    }

    /// Checks snapshot-visible functions/instructions for older scheduler callers.
    /// @param snapshot Revisioned query view supplied by a compatible scheduler adapter.
    /// @param events Trigger events; the invariant is project-scoped and inspects complete rows instead.
    /// @param context Parent operation, including cancellation and lifetime control retained by the returned task.
    /// @return Ready task containing the invariant result or a bounded unavailable-input error.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch events,
            core::contracts::OperationContext context) override {
        static_cast<void>(events);
        telemetry::Span span{"analyzer.entry_materialization", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
        span.attribute("recode.analysis.revision", static_cast<std::int64_t>(snapshot.revision.value));
        span.attribute("recode.analysis.scope", "project");
        const auto function_count = snapshot.query
                                        ? std::optional<std::size_t>{snapshot.query->functions().size()}
                                        : std::nullopt;
        const auto instruction_count = snapshot.query
                                           ? std::optional<std::size_t>{snapshot.query->instructions().size()}
                                           : std::nullopt;
        auto result = evaluate(snapshot.revision, function_count, instruction_count, context.cancellation);
        record_observation(span, snapshot.query != nullptr, function_count, instruction_count,
                           context.cancellation.stop_requested(), result);
        return make_task(std::move(result), std::move(context.operation));
    }

    /// Checks only scheduler-materialized collections declared by the typed input contract.
    /// @param input Owning pinned input whose function and instruction collections were captured before dispatch.
    /// @param context Parent operation used to cancel work and retain task lifetime.
    /// @return Ready task containing the invariant diagnostic or an input-contract error.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalyzerInput& input, core::contracts::OperationContext context) override {
        telemetry::Span span{"analyzer.entry_materialization", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analyzer"};
        span.attribute("recode.analysis.revision", static_cast<std::int64_t>(input.snapshot.revision.value));
        span.attribute("recode.analysis.scope", "project");
        const auto function_count =
            input.project_model_collection_count(core::contracts::ProjectModelEnumerationKind::functions);
        const auto instruction_count =
            input.project_model_collection_count(core::contracts::ProjectModelEnumerationKind::instructions);
        core::Result<core::contracts::AnalyzerResult> result =
            !function_count || !instruction_count
                ? core::Result<core::contracts::AnalyzerResult>{std::unexpected(core::Error::make(
                      core::DiagnosticCode::invalid_argument,
                      "Entry materialization input is missing a declared complete project-model collection"))}
                : evaluate(input.snapshot.revision, function_count, instruction_count, context.cancellation);
        if (result) {
            // Preserve the scheduler's typed read set so cached empty-state diagnostics are invalidated by additions.
            for (const auto& partition : input.partitions)
                result->input_read_set.partitions.push_back(partition.read);
        }
        record_observation(span, true, function_count, instruction_count,
                           context.cancellation.stop_requested(), result);
        return make_task(std::move(result), std::move(context.operation));
    }

private:
    /// Applies the entry materialization invariant to two complete collection counts.
    /// @param revision Revision pinned by the analyzer scheduler.
    /// @param function_count Stable number of functions, or no value when its source is unavailable.
    /// @param instruction_count Stable number of instructions, or no value when its source is unavailable.
    /// @param cancellation Stop token for the operation that owns this check.
    /// @return Complete diagnostic result or a cancellation/input-source error.
    [[nodiscard]] static core::Result<core::contracts::AnalyzerResult>
    evaluate(core::Revision revision, std::optional<std::size_t> function_count,
             std::optional<std::size_t> instruction_count, core::contracts::CancellationToken cancellation) {
        if (cancellation.stop_requested())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::cancelled, "Entry materialization analysis was cancelled"));
        if (!function_count || !instruction_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Entry materialization project-model input is unavailable",
                "Run analysis with a pinned project query that can enumerate functions and instructions."));
        core::contracts::AnalyzerResult result{revision};
        if (*function_count == 0U || *instruction_count == 0U)
            result.diagnostics.push_back(core::Diagnostic{
                core::Severity::warning, core::DiagnosticCode::parse_failure,
                "No materialized entry function or instructions are available", {},
                "Load a primary binary before running analysis."});
        return result;
    }

    /// Adds bounded outcome attributes and a warning when this invariant cannot inspect useful rows.
    /// @param span Active analyzer span receiving counts, diagnostics, and result category.
    /// @param query_present Whether the legacy query source exists; typed inputs provide their own collection status.
    /// @param function_count Complete function count when available.
    /// @param instruction_count Complete instruction count when available.
    /// @param cancelled Whether the parent operation has requested cancellation.
    /// @param result Evaluation result whose diagnostics are summarized without exposing raw request contents.
    static void record_observation(telemetry::Span& span, bool query_present,
                                   std::optional<std::size_t> function_count,
                                   std::optional<std::size_t> instruction_count, bool cancelled,
                                   const core::Result<core::contracts::AnalyzerResult>& result) {
        span.attribute("recode.analysis.query_present", query_present);
        span.attribute("recode.analysis.function_count_available", function_count.has_value());
        span.attribute("recode.analysis.instruction_count_available", instruction_count.has_value());
        span.attribute("recode.analysis.function_count",
                       static_cast<std::int64_t>(function_count.value_or(0U)));
        span.attribute("recode.analysis.instruction_count",
                       static_cast<std::int64_t>(instruction_count.value_or(0U)));
        span.attribute("recode.analysis.output_entity_count", std::int64_t{0});
        span.attribute("recode.analysis.diagnostic_count",
                       static_cast<std::int64_t>(result ? result->diagnostics.size() : 0U));
        span.attribute("recode.analysis.cancelled", cancelled);
        if (cancelled) {
            span.result("cancelled");
            return;
        }
        if (!result) {
            const auto category = !query_present ? "query_unavailable" : "input_contract_invalid";
            span.fail("Entry materialization could not evaluate the declared input");
            span.result(category);
            telemetry::log(telemetry::Severity::warning, "analyzer",
                           "Entry materialization could not inspect complete project rows",
                           std::array{telemetry::Field{"recode.analysis.result", std::string{category}},
                                      telemetry::Field{"recode.analysis.function_count_available",
                                                       function_count.has_value()},
                                      telemetry::Field{"recode.analysis.instruction_count_available",
                                                       instruction_count.has_value()}});
            return;
        }
        if (result->diagnostics.empty()) {
            span.result("materialized");
            return;
        }
        span.attribute("recode.analysis.diagnostic_code", "parse_failure");
        const auto category = function_count.value_or(0U) == 0U ? "empty_functions" : "empty_instructions";
        span.result(category);
        telemetry::log(telemetry::Severity::warning, "analyzer",
                       "Entry materialization is empty; load a primary binary before analysis",
                       std::array{telemetry::Field{"recode.analysis.result", std::string{category}},
                                  telemetry::Field{"recode.analysis.function_count",
                                                   static_cast<std::int64_t>(function_count.value_or(0U))},
                                  telemetry::Field{"recode.analysis.instruction_count",
                                                   static_cast<std::int64_t>(instruction_count.value_or(0U))},
                                  telemetry::Field{"recode.analysis.diagnostic_code",
                                                   std::string{"parse_failure"}}});
    }

    /// Wraps one synchronous result in the task type required by scheduler consumers.
    /// @param result Ready analyzer value or diagnostic produced by the invariant check.
    /// @param operation Parent control handle retained with the task for cancellation inspection.
    /// @return A valid immediately-ready analyzer task.
    [[nodiscard]] static core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    make_task(core::Result<core::contracts::AnalyzerResult> result,
              std::shared_ptr<core::contracts::OperationControl> operation) {
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        promise->set_value(std::move(result));
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{std::move(future),
                                                                                    std::move(operation)};
    }
};

} // namespace recode::services::analyzers
