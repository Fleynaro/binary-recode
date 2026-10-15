// Module purpose: Provides the deterministic IAnalyzer test double used to drive AnalysisScheduler boundary cases.
// Keeping this class in one module lets focused scheduler tests configure completion, cancellation, and exception shapes.
module;

export module recode.runtime.tests.fixed_result_analyzer;

import recode.core;
import std;

export namespace recode::runtime::tests {
/// Supplies a deterministic analyzer result so scheduler contracts can be tested without a service implementation.
class FixedResultAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates an analyzer with fixed metadata and a prebuilt asynchronous result.
    /// @param descriptor Stable trigger, priority, and scope metadata used by the registry.
    /// @param result Typed result or error returned when the scheduler requests analysis.
    /// @param cancel_during_analysis Whether to cancel the parent operation immediately before returning the result.
    /// @param return_invalid_task Whether to return a default task instead of a valid shared future.
    /// @param throw_from_task Whether to set an exception on the shared future before returning it.
    /// @param throw_before_task Whether to throw synchronously before returning any task.
    FixedResultAnalyzer(core::contracts::AnalyzerDescriptor descriptor,
                        core::Result<core::contracts::AnalyzerResult> result, bool cancel_during_analysis = false,
                        bool return_invalid_task = false, bool throw_from_task = false, bool throw_before_task = false)
        : descriptor_(std::move(descriptor)), result_(std::move(result)),
          cancel_during_analysis_(cancel_during_analysis), return_invalid_task_(return_invalid_task),
          throw_from_task_(throw_from_task), throw_before_task_(throw_before_task) {}

    /// Returns the exact descriptor registered for this fixture analyzer.
    /// @return Immutable scheduling metadata for this test double.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return descriptor_;
    }

    /// Returns the configured result through a ready shared task, optionally cancelling its parent first.
    /// @param snapshot Pinned project view supplied to the analyzer; its revision is already captured in the result.
    /// @param event_batch Trigger batch supplied by the scheduler; this fixture does not inspect its payloads.
    /// @param context Parent operation used to exercise scheduler cancellation handling.
    /// @return Ready task containing the configured typed result or error.
    [[nodiscard]] core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        if (throw_before_task_)
            throw std::runtime_error("fixture analyzer entry exception");
        if (cancel_during_analysis_ && context.operation)
            context.operation->request_cancel();
        // These controlled task shapes exercise runtime boundary failures without throwing from fixture setup.
        if (return_invalid_task_)
            return {};
        auto promise = std::make_shared<std::promise<core::Result<core::contracts::AnalyzerResult>>>();
        auto future = promise->get_future().share();
        if (throw_from_task_)
            promise->set_exception(std::make_exception_ptr(std::runtime_error("fixture task exception")));
        else
            promise->set_value(result_);
        return core::contracts::Task<core::Result<core::contracts::AnalyzerResult>>{std::move(future),
                                                                                    std::move(context.operation)};
    }

private:
    /// Descriptor whose stable ID and priority determine this fixture's registry slot.
    core::contracts::AnalyzerDescriptor descriptor_;
    /// Result returned for every scheduler invocation of this deterministic analyzer.
    core::Result<core::contracts::AnalyzerResult> result_;
    /// Test switch for cancellation after the work has produced a candidate result.
    bool cancel_during_analysis_{};
    /// Test switch that returns a task with no future or operation control.
    bool return_invalid_task_{};
    /// Test switch that makes the ready future rethrow when the scheduler reads it.
    bool throw_from_task_{};
    /// Test switch that throws synchronously from the analyzer service boundary.
    bool throw_before_task_{};
};

/// Creates one complete typed partition token for a scheduler contract test.
/// @param stable_key Stable fixture partition identity used for deterministic fingerprinting.
} // namespace recode::runtime::tests
