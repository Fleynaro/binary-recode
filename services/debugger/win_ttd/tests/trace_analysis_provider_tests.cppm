// Module purpose: Verifies that the Win TTD adapter streams raw executed instruction addresses through the provider
// contract, honors request bounds/cancellation, and leaves statistics interpretation to its consumer.
module;

#include <gtest/gtest.h>

export module recode.services.debugger.win_ttd.trace_analysis.tests;

import std;
import recode.core.contracts.operation;
import recode.core.contracts.trace_analysis;
import recode.core.diagnostics;
import recode.service.debugger.win_ttd.trace_analysis;

namespace recode::services::debugger::win_ttd::tests {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Counts provider batches and checks every raw PC against the broad fixture range.
class CountingInstructionSink final : public contracts::ITraceInstructionBatchSink {
public:
    [[nodiscard]] core::Result<void> on_batch(std::span<const std::uint64_t> addresses) override {
        if (addresses.size() > 16'384U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD provider exceeded the requested batch size"));
        for (const auto address : addresses) {
            if (address == std::numeric_limits<std::uint64_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "TTD provider emitted an address outside the test filter"));
        }
        events.fetch_add(static_cast<std::uint64_t>(addresses.size()), std::memory_order_relaxed);
        batches.fetch_add(1U, std::memory_order_relaxed);
        return {};
    }

    std::atomic<std::uint64_t> events{};
    std::atomic<std::uint64_t> batches{};
};

[[nodiscard]] std::filesystem::path trace_fixture() {
    return "services/debugger/win_ttd/tests/data/debugger_debuggee.run";
}

TEST(WinTtdTraceInstructionProvider, StreamsRawExecutedAddressesInBoundedBatches) {
    WinTtdTraceInstructionProvider provider;
    CountingInstructionSink sink;
    contracts::TraceInstructionScanRequest request;
    request.trace = trace_fixture();
    request.ranges = {{0U, std::numeric_limits<std::uint64_t>::max()}};
    request.maximum_batch_instructions = 16'384U;

    const auto result = provider.enumerate(std::move(request), {}, sink);
    if (!result && result.error().code == core::DiagnosticCode::unsupported)
        GTEST_SKIP() << result.error().message;

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_GT(sink.batches.load(std::memory_order_relaxed), 0U);
    EXPECT_GT(sink.events.load(std::memory_order_relaxed), 0U);
    EXPECT_EQ(result->executed_instructions, sink.events.load(std::memory_order_relaxed));
    EXPECT_GT(result->analyzed_segments, 0U);
}

TEST(WinTtdTraceInstructionProvider, ReusesReplaySessionOpenedForImageBaseResolution) {
    WinTtdTraceInstructionProvider provider;
    const auto trace = trace_fixture();
    const auto image = std::filesystem::current_path() /
                       "services/debugger/win_ttd/tests/data/debugger_debuggee.exe";
    const auto runtime_base = provider.resolve_image_base(
        contracts::TraceImageResolutionRequest{trace, image, 0x140000000ULL}, {});
    if (!runtime_base && runtime_base.error().code == core::DiagnosticCode::unsupported)
        GTEST_SKIP() << runtime_base.error().message;

    ASSERT_TRUE(runtime_base) << runtime_base.error().message;
    CountingInstructionSink sink;
    contracts::TraceInstructionScanRequest request;
    request.trace = trace;
    request.ranges = {{*runtime_base, std::numeric_limits<std::uint64_t>::max()}};
    request.maximum_batch_instructions = 16'384U;
    const auto result = provider.enumerate(std::move(request), {}, sink);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_GT(sink.batches.load(std::memory_order_relaxed), 0U);
    EXPECT_GT(sink.events.load(std::memory_order_relaxed), 0U);
    EXPECT_EQ(result->executed_instructions, sink.events.load(std::memory_order_relaxed));
}

TEST(WinTtdTraceInstructionProvider, RejectsUnfilteredScansAndHonorsPreflightCancellation) {
    WinTtdTraceInstructionProvider provider;
    CountingInstructionSink sink;
    contracts::TraceInstructionScanRequest request;
    request.trace = trace_fixture();
    const auto no_filter = provider.enumerate(request, {}, sink);
    ASSERT_FALSE(no_filter);
    EXPECT_EQ(no_filter.error().code, core::DiagnosticCode::invalid_argument);

    request.ranges = {{0U, std::numeric_limits<std::uint64_t>::max()}};
    contracts::OperationContext context;
    context.cancellation = contracts::CancellationQuery([] { return true; });
    const auto cancelled = provider.enumerate(std::move(request), std::move(context), sink);
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, core::DiagnosticCode::cancelled);
    EXPECT_EQ(sink.events.load(std::memory_order_relaxed), 0U);
}

} // namespace recode::services::debugger::win_ttd::tests
