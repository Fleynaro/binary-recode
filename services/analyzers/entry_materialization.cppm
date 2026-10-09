// Module purpose: This read-only analyzer checks that project loading and disassembly produced usable function and
// instruction rows. It reports diagnostics for an empty materialization but does not claim unchanged input rows as
// newly affected entities, which keeps scheduler output metadata distinct from the query data it inspected.
export module recode.service.analyzers.entry_materialization;

import std;
import recode.core;

export namespace recode::services::analyzers {

namespace core = recode::core;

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
        // The analyzer's empty-input check depends on complete function and instruction membership, including absence.
        metadata.input_partitions = {
            {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v19:functions"},
            {core::contracts::AnalyzerPartitionKind::project_model, "project-model-enumeration.v112:instructions"}};
        metadata.semantic_version = "1";
        metadata.reusable_read_only = true;
        return metadata;
    }

    /// Checks current functions/instructions without proposing hidden mutations.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch,
            core::contracts::OperationContext context) override {
        const auto function_count =
            snapshot.query ? std::optional<std::size_t>{snapshot.query->functions().size()} : std::nullopt;
        const auto instruction_count =
            snapshot.query ? std::optional<std::size_t>{snapshot.query->instructions().size()} : std::nullopt;
        return make_task(evaluate(snapshot.revision, function_count, instruction_count, context.cancellation),
                         std::move(context.operation));
    }

    /// Checks only the scheduler-materialized collections declared by this analyzer.
    /// @param input Owning pinned input whose function and instruction pages were captured before dispatch.
    /// @param context Parent operation used to stop work that has already been cancelled.
    /// @return Ready task containing the invariant diagnostic, or a bounded input-contract error.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalyzerInput& input, core::contracts::OperationContext context) override {
        const auto function_count =
            input.project_model_collection_count(core::contracts::ProjectModelEnumerationKind::functions);
        const auto instruction_count =
            input.project_model_collection_count(core::contracts::ProjectModelEnumerationKind::instructions);
        if (!function_count || !instruction_count)
            return make_task(std::unexpected(core::Error::make(
                               core::DiagnosticCode::invalid_argument,
                               "Entry materialization input is missing a declared complete project-model collection")),
                             std::move(context.operation));
        auto result = evaluate(input.snapshot.revision, function_count, instruction_count, context.cancellation);
        if (result)
            for (const auto& partition : input.partitions)
                result->input_read_set.partitions.push_back(partition.read);
        return make_task(std::move(result), std::move(context.operation));
    }

private:
    /// Applies the entry materialization invariant to two complete collection counts.
    /// @param revision Revision pinned by the analyzer scheduler.
    /// @param function_count Stable number of functions, or no value when the source is unavailable.
    /// @param instruction_count Stable number of instructions, or no value when the source is unavailable.
    /// @param cancellation Stop token for the operation that owns this check.
    /// @return Complete diagnostic result or cancellation/input-contract failure.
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
        // The complete collection reads are attached even without output so future result-producing variants keep
        // absence sensitive to additions without claiming unchanged model rows as new facts.
        return result;
    }

    /// Wraps one already-evaluated result in the task shape required by scheduler consumers.
    /// @param result Ready analyzer value or diagnostic produced by the synchronous collection check.
    /// @param operation Control handle retained with the task for cancellation status inspection.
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
