// Module purpose: Provides the deterministic IAnalyzer test double used to drive AnalysisScheduler boundary cases.
// Keeping this class in one module lets focused scheduler tests configure completion, cancellation, and exception shapes.
module;

export module recode.runtime.tests.fixed_result_analyzer;

import recode.core;
import std;

export namespace recode::runtime::tests {
/// Supplies a deterministic synchronous analyzer result so scheduler contracts can be tested without a service.
class FixedResultAnalyzer final : public core::contracts::IAnalyzer {
public:
    /// Creates an analyzer with fixed metadata and a prebuilt result.
    /// @param descriptor Stable trigger, priority, and scope metadata used by the registry.
    /// @param result Typed result or error returned when the scheduler requests analysis.
    /// @param before_return Optional fixture hook used to trigger a runtime state change before returning.
    /// @param throw_on_call Whether to throw from the synchronous service boundary.
    FixedResultAnalyzer(core::contracts::AnalyzerDescriptor descriptor,
                        core::Result<core::contracts::AnalyzerResult> result,
                        std::function<void()> before_return = {}, bool throw_on_call = false)
        : descriptor_(std::move(descriptor)), result_(std::move(result)), before_return_(std::move(before_return)),
          throw_on_call_(throw_on_call) {}

    /// Returns the exact descriptor registered for this fixture analyzer.
    /// @return Immutable scheduling metadata for this test double.
    [[nodiscard]] core::contracts::AnalyzerDescriptor descriptor() const override {
        return descriptor_;
    }

    /// Returns the configured result synchronously after the optional fixture hook runs.
    /// @param snapshot Pinned project view supplied to the analyzer; its revision is already captured in the result.
    /// @param event_batch Trigger batch supplied by the scheduler; this fixture does not inspect its payloads.
    /// @param context Parent operation whose cancellation state remains runtime-owned.
    /// @return Configured typed result or error.
    [[nodiscard]] core::Result<core::contracts::AnalyzerResult>
    analyze(const core::contracts::AnalysisSnapshot& snapshot, core::events::EventBatch event_batch,
            core::contracts::OperationContext context) override {
        static_cast<void>(snapshot);
        static_cast<void>(event_batch);
        static_cast<void>(context);
        if (throw_on_call_)
            throw std::runtime_error("fixture analyzer synchronous exception");
        if (before_return_)
            before_return_();
        return result_;
    }

private:
    /// Descriptor whose stable ID and priority determine this fixture's registry slot.
    core::contracts::AnalyzerDescriptor descriptor_;
    /// Result returned for every scheduler invocation of this deterministic analyzer.
    core::Result<core::contracts::AnalyzerResult> result_;
    /// Optional test hook that changes runtime-owned state before the candidate result returns.
    std::function<void()> before_return_;
    /// Test switch that throws synchronously from the analyzer service boundary.
    bool throw_on_call_{};
};

/// Creates one complete typed partition token for a scheduler contract test.
/// @param stable_key Stable fixture partition identity used for deterministic fingerprinting.
} // namespace recode::runtime::tests
