// Module purpose: Checks Ghidra-inspired filler selection, minimum-run, conflict, idempotence, and exact fixture-range
// behavior through the public analyzer contract.

module;

#include <gtest/gtest.h>

export module condense_filler_bytes_tests;

import analyzer_condense_filler_bytes;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies Auto mode uses the most frequent sample when functions have distinct boundary filler values.
TEST(CondenseFillerBytesRulesTest, SelectsTheMajorityAcrossDistinctFillerSamples) {
    const std::array<std::uint8_t, 7> samples{0x90U, 0xCCU, 0x90U, 0x00U, 0xCCU, 0x90U, 0x90U};

    EXPECT_EQ(CondenseFillerBytesAnalyzer::most_frequent_filler(samples), std::optional<std::uint8_t>{0x90U});
    EXPECT_FALSE(CondenseFillerBytesAnalyzer::most_frequent_filler({}).has_value());
}

/// Verifies native scheduling matches Ghidra's byte-analyzer event sources and cannot recursively react to its own data.
TEST(CondenseFillerBytesRulesTest, UsesOnlyMemoryAndExternalAdditionTriggers) {
    const auto descriptor = CondenseFillerBytesAnalyzer{}.descriptor();

    ASSERT_EQ(descriptor.triggers.size(), 2U);
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::memory_added));
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::external_added));
}

/// Materializes executable fixture code without making an analyzer responsible for PE/Sleigh setup.
void materialize_executable(AnalysisContext& context) {
    for (const auto& region : context.image().memory_regions()) {
        if (!region.executable || region.size == 0U) {
            continue;
        }
        for (Address address = region.start, end = region.start + region.size - 1U;; ++address) {
            static_cast<void>(context.disassemble(address));
            if (address == end) {
                break;
            }
        }
    }
}

/// Seeds the runtime function whose last byte precedes the fixture's expected one-byte filler.
bool seed_function_ending_at_fixture_boundary(AnalysisContext& context) {
    constexpr Address filler_address = 0x1400002B9ULL;
    const Address last_instruction = filler_address - 1U;
    if (!context.instructions().contains(last_instruction)) {
        sleigh_runtime::Instruction instruction;
        instruction.address = last_instruction;
        instruction.length = 1U;
        instruction.mnemonic = "RET";
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        static_cast<void>(context.define_instruction(std::move(instruction)));
    }
    return context.function_at(last_instruction) != nullptr || context.create_function(last_instruction);
}

/// Verifies Auto mode selects the dominant linker filler and creates the exact fixture alignment row.
TEST(CondenseFillerBytesIntegrationTest, CondensesTheExpectedFixtureBoundary) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // Sampling covers every current function; materialization tracks only selected boundary candidates and must finish
    // after the full candidate set has been considered.
    ASSERT_GE(progress.size(), 4U);
    EXPECT_EQ(progress.front().phase, "sampling function boundary bytes");
    EXPECT_EQ(progress.front().completed, 0U);
    EXPECT_EQ(progress.back().phase, "materializing selected filler runs");
    EXPECT_EQ(progress.back().completed, progress.back().total);
    EXPECT_EQ(progress.back().functions_examined, progress.front().total);

    const auto alignment = context.data().find(0x1400002B9ULL);
    ASSERT_NE(alignment, context.data().end());
    EXPECT_EQ(alignment->second.type, "alignment");
    EXPECT_EQ(alignment->second.size, 1U);
    EXPECT_TRUE(alignment->second.alignment);

    // Reanalysis must treat the new alignment unit as defined instead of creating overlapping data.
    const auto data_count_after_first_run = context.data().size();
    analyzer.analyze(context, {}, cancellation);
    EXPECT_EQ(context.data().size(), data_count_after_first_run);
    EXPECT_EQ(context.data().at(0x1400002B9ULL).size, 1U);
}

/// Verifies an explicit byte that matches the observed undefined boundary is selected without Auto mode.
TEST(CondenseFillerBytesIntegrationTest, HonorsMatchingExplicitFillerSelection) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    const auto filler = context.image().read_byte(0x1400002B9ULL);
    ASSERT_TRUE(filler.has_value());
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = false;
    context.options().filler_byte = *filler;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.data().find(0x1400002B9ULL), context.data().end());
    EXPECT_EQ(context.data().at(0x1400002B9ULL).type, "alignment");
}

/// Verifies a matching filler sample is still ignored when its undefined run is shorter than the configured minimum.
TEST(CondenseFillerBytesIntegrationTest, HonorsMinimumRunLengthForMatchingFiller) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    const auto filler = context.image().read_byte(0x1400002B9ULL);
    ASSERT_TRUE(filler.has_value());
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = false;
    context.options().filler_byte = *filler;
    context.options().filler_minimum_length = 2U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.data().find(0x1400002B9ULL), context.data().end());
}

/// Verifies an existing data code unit at the function boundary is preserved and excluded from filler sampling.
TEST(CondenseFillerBytesIntegrationTest, PreservesDefinedDataAtTheFillerBoundary) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    ASSERT_TRUE(context.add_data(DataObject{0x1400002B9ULL, 1U, "byte"}));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.data().find(0x1400002B9ULL), context.data().end());
    EXPECT_EQ(context.data().at(0x1400002B9ULL).type, "byte");
    EXPECT_FALSE(context.data().at(0x1400002B9ULL).alignment);
}

} // namespace
} // namespace recode::analyzer::tests
