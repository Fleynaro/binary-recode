// Module purpose: Verifies PSM span memory sampling stays bounded and labels process-wide measurements precisely.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.tests.process_memory_sampler;

import recode.observability.telemetry;
import recode.runtime.program_analysis.process_memory_sampler;
import std;

namespace recode::runtime::project::tests {

namespace telemetry = recode::observability::telemetry;
namespace program_analysis = recode::runtime::program_analysis;

TEST(ProgramAnalysisProcessMemoryBudget, RuntimeProjectionBudgetCoversSparseTwoHundredThousandFixtureEstimate) {
    constexpr std::uint64_t measured_sparse_fixture_projection_bytes{866466144U};
    EXPECT_GT(program_analysis::runtime_psm_maximum_graph_projection_bytes, measured_sparse_fixture_projection_bytes)
        << "The runtime must not publish an avoidable partial PSM for the measured sparse 200k fixture";
    EXPECT_LT(program_analysis::runtime_psm_maximum_graph_projection_bytes,
              program_analysis::runtime_psm_maximum_private_growth_bytes)
        << "The projection admission budget remains subordinate to the cooperative process-growth envelope";
    EXPECT_EQ(program_analysis::runtime_psm_maximum_graph_projection_bytes, 1536ULL * 1024ULL * 1024ULL);

    telemetry::SpanCaptureScope capture{"program_analysis.test.psm_build_policy"};
    {
        telemetry::Span span{"program_analysis.test.psm_build_policy", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        program_analysis::annotate_runtime_psm_build_limits(span);
        span.result("observed");
    }
    const auto spans = capture.snapshot_spans();
    ASSERT_EQ(spans.size(), 1U);
    const auto read_policy_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(spans.front().attributes, key, &telemetry::Field::key);
        if (attribute == spans.front().attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&attribute->value))
            return *value;
        return std::nullopt;
    };
    const auto expect_policy_attribute = [&](std::string_view key, std::uint64_t expected) {
        const auto actual = read_policy_attribute(key);
        ASSERT_TRUE(actual.has_value()) << "Missing PSM build policy span attribute: " << key;
        EXPECT_EQ(*actual, static_cast<std::int64_t>(expected));
    };
    expect_policy_attribute("recode.program_analysis.psm_build.maximum_functions",
                            program_analysis::runtime_psm_maximum_functions);
    expect_policy_attribute("recode.program_analysis.psm_build.maximum_graph_projection_bytes",
                            program_analysis::runtime_psm_maximum_graph_projection_bytes);
    expect_policy_attribute("recode.program_analysis.psm_build.minimum_available_physical_reserve_bytes",
                            program_analysis::runtime_psm_minimum_available_physical_reserve_bytes);
    expect_policy_attribute("recode.program_analysis.psm_build.maximum_occurrences",
                            program_analysis::runtime_psm_maximum_occurrences);
    expect_policy_attribute("recode.program_analysis.psm_build.maximum_work_items",
                            program_analysis::runtime_psm_maximum_work_items);
}

TEST(ProgramAnalysisProcessMemoryBudget, CancelsOnlyAfterConfiguredGrowthAndKeepsPeakObservedBytes) {
    program_analysis::ProcessPsmMemoryBudget budget{1024U};
    EXPECT_FALSE(budget.has_baseline());
    EXPECT_FALSE(budget.observe({4096U, 8192U}));
    EXPECT_TRUE(budget.has_baseline());
    EXPECT_EQ(budget.peak_growth_bytes(), 0U);

    EXPECT_FALSE(budget.observe({6144U, 9216U}));
    EXPECT_EQ(budget.peak_growth_bytes(), 1024U);
    EXPECT_FALSE(budget.observe({5120U, 8704U}));
    EXPECT_EQ(budget.peak_growth_bytes(), 1024U)
        << "A later drop in process memory must not erase the sampled high-water mark";

    EXPECT_TRUE(budget.observe({7168U, 9217U}));
    EXPECT_TRUE(budget.exceeded());
    EXPECT_EQ(budget.peak_growth_bytes(), 1025U);
    EXPECT_TRUE(budget.observe({8192U, 10000U}))
        << "Once the process crosses the envelope the PSM stage remains cancelled even if a later sample changes";
}

TEST(ProgramAnalysisProcessMemoryBudget, ZeroLimitKeepsObservationOnlyMode) {
    program_analysis::ProcessPsmMemoryBudget budget;
    EXPECT_FALSE(budget.observe({2048U, 4096U}));
    EXPECT_FALSE(budget.observe({8192U, 1ULL << 40U}));
    EXPECT_EQ(budget.maximum_growth_bytes(), 0U);
    EXPECT_EQ(budget.peak_growth_bytes(), (1ULL << 40U) - 4096U);
    EXPECT_FALSE(budget.exceeded());
}

TEST(ProgramAnalysisProcessMemoryBudget, ReducesGrowthLimitWithHostHeadroomAndStopsAtReserve) {
    constexpr std::uint64_t mib{1024U * 1024U};
    program_analysis::ProcessPsmMemoryBudget budget{4U * mib, 2U * mib};

    EXPECT_FALSE(budget.observe({4096U, 8U * mib, 10U * mib}));
    EXPECT_FALSE(budget.observe({4096U, 11U * mib, 5U * mib}))
        << "A 3 MiB process growth remains within the 3 MiB left after reserving 2 MiB";
    EXPECT_EQ(budget.peak_growth_bytes(), 3U * mib);
    EXPECT_EQ(budget.minimum_available_physical_bytes(), 5U * mib);
    EXPECT_EQ(budget.minimum_effective_growth_limit_bytes(), 3U * mib);

    EXPECT_TRUE(budget.observe({4096U, 11U * mib, 2U * mib - 1U}))
        << "The sampled process growth must stop when host headroom leaves less budget than it already consumes";
    EXPECT_TRUE(budget.exceeded()) << "Crossing the configured physical-memory reserve is sticky for this build";
    EXPECT_EQ(budget.minimum_available_physical_bytes(), 2U * mib - 1U);
    EXPECT_EQ(budget.minimum_effective_growth_limit_bytes(), 0U);
}

TEST(ProgramAnalysisProcessMemoryBudget, SeparatesFixedGrowthLimitFromAdaptiveHostPressure) {
    constexpr std::uint64_t mib{1024U * 1024U};
    program_analysis::ProcessPsmMemoryBudget fixed_limit{4U * mib, 2U * mib};
    EXPECT_FALSE(fixed_limit.observe({4096U, 8U * mib, 12U * mib}));
    EXPECT_TRUE(fixed_limit.observe({4096U, 12U * mib + 1U, 12U * mib}));
    EXPECT_TRUE(fixed_limit.hard_growth_limit_exceeded())
        << "Crossing the fixed process-growth ceiling is repeatable for the same build and must not retry forever";

    program_analysis::ProcessPsmMemoryBudget host_pressure{4U * mib, 2U * mib};
    EXPECT_FALSE(host_pressure.observe({4096U, 8U * mib, 6U * mib}));
    EXPECT_TRUE(host_pressure.observe({4096U, 11U * mib, 4U * mib}));
    EXPECT_FALSE(host_pressure.hard_growth_limit_exceeded())
        << "A lower adaptive ceiling caused by available host memory remains eligible for a delayed retry";
    EXPECT_EQ(host_pressure.peak_growth_bytes(), 3U * mib);
}

TEST(ProgramAnalysisProcessMemoryBudget, KeepsMonotonicPerStageSampledGrowthHighWaterMarks) {
    program_analysis::ProcessPsmMemoryStagePeaks peaks;
    peaks.observe(program_analysis::ProcessPsmMemoryStage::admission, 2U * 1024U * 1024U, 10U * 1024U * 1024U);
    peaks.observe(program_analysis::ProcessPsmMemoryStage::query_index, 8U * 1024U * 1024U, 20U * 1024U * 1024U);
    peaks.observe(program_analysis::ProcessPsmMemoryStage::query_index, 3U * 1024U * 1024U, 18U * 1024U * 1024U);
    peaks.observe(program_analysis::ProcessPsmMemoryStage::bundle_publication, 5U * 1024U * 1024U,
                  25U * 1024U * 1024U);

    EXPECT_EQ(peaks.peak_growth_bytes(program_analysis::ProcessPsmMemoryStage::admission), 2U * 1024U * 1024U);
    EXPECT_EQ(peaks.peak_growth_bytes(program_analysis::ProcessPsmMemoryStage::query_index), 8U * 1024U * 1024U);
    EXPECT_EQ(peaks.peak_growth_bytes(program_analysis::ProcessPsmMemoryStage::bundle_publication),
              5U * 1024U * 1024U);
    EXPECT_EQ(peaks.peak_growth_bytes(program_analysis::ProcessPsmMemoryStage::source_manifest), 0U);
    EXPECT_EQ(peaks.peak_working_set_bytes(program_analysis::ProcessPsmMemoryStage::admission), 10U * 1024U * 1024U);
    EXPECT_EQ(peaks.peak_working_set_bytes(program_analysis::ProcessPsmMemoryStage::query_index), 20U * 1024U * 1024U)
        << "A later lower process sample must not erase the phase's sampled working-set high-water mark";
    EXPECT_EQ(peaks.peak_working_set_bytes(program_analysis::ProcessPsmMemoryStage::bundle_publication),
              25U * 1024U * 1024U);
    EXPECT_EQ(peaks.peak_working_set_bytes(program_analysis::ProcessPsmMemoryStage::source_manifest), 0U);
}

TEST(ProgramAnalysisProcessMemorySampler, RecordsProcessWidePsmStageCountersOnTheOwningSpan) {
    telemetry::SpanCaptureScope capture{"program_analysis.test.process_memory_sampler"};
    {
        telemetry::Span span{"program_analysis.test.process_memory_sampler", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        program_analysis::ProcessMemorySpanSampler sampler{span, std::chrono::milliseconds{10}, 1024U * 1024U};
        sampler.set_stage(program_analysis::ProcessPsmMemoryStage::source_manifest);
        sampler.set_stage(program_analysis::ProcessPsmMemoryStage::semantic_build_and_snapshot);
        sampler.set_stage(program_analysis::ProcessPsmMemoryStage::query_index);
        sampler.sample_now();
        sampler.set_stage(program_analysis::ProcessPsmMemoryStage::bundle_publication);
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
        span.result("observed");
    }

    const auto spans = capture.snapshot_spans();
    ASSERT_EQ(spans.size(), 1U);
    const auto& attributes = spans.front().attributes;
    const auto find = [&](std::string_view key) { return std::ranges::find(attributes, key, &telemetry::Field::key); };
    const auto scope = find("recode.program_analysis.process_memory.scope");
    const auto available = find("recode.program_analysis.process_memory.available");
    const auto sample_count = find("recode.program_analysis.process_memory.sample_count");
    const auto interval = find("recode.program_analysis.process_memory.sample_interval_ms");
    const auto peak_working_set = find("recode.program_analysis.process_memory.peak_sampled_working_set_bytes");
    const auto peak_private = find("recode.program_analysis.process_memory.peak_sampled_private_bytes");
    const auto budget_enforced = find("recode.program_analysis.process_memory.budget_enforced");
    const auto budget_exceeded = find("recode.program_analysis.process_memory.budget_exceeded");
    const auto maximum_growth = find("recode.program_analysis.process_memory.maximum_private_growth_bytes");
    const auto peak_growth = find("recode.program_analysis.process_memory.peak_private_growth_bytes");
    const auto reserve = find("recode.program_analysis.process_memory.minimum_available_physical_reserve_bytes");
    const auto minimum_available = find("recode.program_analysis.process_memory.minimum_available_physical_bytes");
    const auto minimum_growth_limit =
        find("recode.program_analysis.process_memory.minimum_effective_growth_limit_bytes");
    const auto headroom_available = find("recode.program_analysis.process_memory.host_headroom_available");
    ASSERT_NE(scope, attributes.end());
    ASSERT_NE(available, attributes.end());
    ASSERT_NE(sample_count, attributes.end());
    ASSERT_NE(interval, attributes.end());
    ASSERT_NE(peak_working_set, attributes.end());
    ASSERT_NE(peak_private, attributes.end());
    ASSERT_NE(budget_enforced, attributes.end());
    ASSERT_NE(budget_exceeded, attributes.end());
    ASSERT_NE(maximum_growth, attributes.end());
    ASSERT_NE(peak_growth, attributes.end());
    ASSERT_NE(reserve, attributes.end());
    ASSERT_NE(minimum_available, attributes.end());
    ASSERT_NE(minimum_growth_limit, attributes.end());
    ASSERT_NE(headroom_available, attributes.end());
    for (const auto stage : program_analysis::process_psm_memory_stage_names) {
        const auto stage_peak = std::ranges::find(
            attributes, "recode.program_analysis.process_memory.stage_peak_growth_bytes." + std::string{stage},
            &telemetry::Field::key);
        ASSERT_NE(stage_peak, attributes.end()) << "Missing sampled memory high-water for PSM stage " << stage;
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(stage_peak->value));
        EXPECT_GE(std::get<std::int64_t>(stage_peak->value), 0);

        const auto stage_working_set = std::ranges::find(
            attributes,
            "recode.program_analysis.process_memory.stage_peak_working_set_bytes." + std::string{stage},
            &telemetry::Field::key);
        ASSERT_NE(stage_working_set, attributes.end())
            << "Missing process working-set high-water for PSM stage " << stage;
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(stage_working_set->value));
        EXPECT_GE(std::get<std::int64_t>(stage_working_set->value), 0);
    }
    ASSERT_TRUE(std::holds_alternative<std::string>(scope->value));
    EXPECT_EQ(std::get<std::string>(scope->value), "backend_process_during_psm_stage");
    ASSERT_TRUE(std::holds_alternative<bool>(available->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(sample_count->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(interval->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(peak_working_set->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(peak_private->value));
    ASSERT_TRUE(std::holds_alternative<bool>(budget_enforced->value));
    ASSERT_TRUE(std::holds_alternative<bool>(budget_exceeded->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(maximum_growth->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(peak_growth->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(reserve->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(minimum_available->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(minimum_growth_limit->value));
    ASSERT_TRUE(std::holds_alternative<bool>(headroom_available->value));
    EXPECT_EQ(std::get<std::int64_t>(interval->value), 10);
    EXPECT_GE(std::get<std::int64_t>(sample_count->value), 0);
    EXPECT_GE(std::get<std::int64_t>(peak_working_set->value), 0);
    EXPECT_GE(std::get<std::int64_t>(peak_private->value), 0);
    EXPECT_EQ(std::get<std::int64_t>(maximum_growth->value), 1024 * 1024);
    EXPECT_GE(std::get<std::int64_t>(peak_growth->value), 0);
    EXPECT_EQ(std::get<std::int64_t>(reserve->value), 0)
        << "This sampler fixture uses the explicit default policy without a host reserve";
    EXPECT_FALSE(std::get<bool>(budget_exceeded->value));
#if defined(_WIN32)
    EXPECT_TRUE(std::get<bool>(available->value));
    EXPECT_TRUE(std::get<bool>(budget_enforced->value));
    EXPECT_TRUE(std::get<bool>(headroom_available->value));
    EXPECT_GE(std::get<std::int64_t>(sample_count->value), 2);
#else
    EXPECT_FALSE(std::get<bool>(available->value));
    EXPECT_FALSE(std::get<bool>(budget_enforced->value));
    EXPECT_FALSE(std::get<bool>(headroom_available->value));
    EXPECT_EQ(std::get<std::int64_t>(sample_count->value), 0);
#endif
}

/// Verifies a build checkpoint can sample immediately without waiting for the background timer.
TEST(ProgramAnalysisProcessMemorySampler, SynchronousCheckpointSampleAdvancesTheCounter) {
    if (!program_analysis::sample_current_process_memory())
        GTEST_SKIP() << "The current host does not expose process memory counters";

    telemetry::SpanCaptureScope capture{"program_analysis.test.process_memory_checkpoint_sample"};
    {
        telemetry::Span span{"program_analysis.test.process_memory_checkpoint_sample",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal, "program_analysis"};
        program_analysis::ProcessMemorySpanSampler sampler{span, std::chrono::milliseconds{1000}, 1024U * 1024U};
        const auto baseline_samples = sampler.sample_count();
        ASSERT_GT(baseline_samples, 0U);
        sampler.sample_now();
        EXPECT_GT(sampler.sample_count(), baseline_samples)
            << "A synchronous checkpoint must capture a fresh process sample before returning";
        span.result("checkpoint_sampled");
    }

    const auto spans = capture.snapshot_spans();
    ASSERT_EQ(spans.size(), 1U);
    const auto& attributes = spans.front().attributes;
    const auto sample_count =
        std::ranges::find(attributes, "recode.program_analysis.process_memory.sample_count", &telemetry::Field::key);
    ASSERT_NE(sample_count, attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(sample_count->value));
    EXPECT_GE(std::get<std::int64_t>(sample_count->value), 2);
}

} // namespace recode::runtime::project::tests
