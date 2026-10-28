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

/// Verifies an explicit DefaultDataType unit at a function boundary can be sampled and replaced by alignment data.
TEST(CondenseFillerBytesIntegrationTest, ConsumesExplicitUndefinedDataAtTheFillerBoundary) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    constexpr Address filler_address = 0x1400002B9ULL;
    const auto filler = context.image().read_byte(filler_address);
    ASSERT_TRUE(filler.has_value());
    ASSERT_TRUE(context.add_data(DataObject{filler_address, 1U, "undefined"}));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = false;
    context.options().filler_byte = *filler;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto alignment = context.data().find(filler_address);
    ASSERT_NE(alignment, context.data().end());
    EXPECT_EQ(alignment->second.type, "alignment");
    EXPECT_TRUE(alignment->second.alignment);
    EXPECT_EQ(alignment->second.size, 1U);
}

/// Verifies Undefined8DataType is defined in Ghidra and must not be sampled or replaced as virtual undefined Data.
TEST(CondenseFillerBytesIntegrationTest, PreservesDefinedUndefined8DataAtTheFillerBoundary) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    constexpr Address filler_address = 0x1400002B9ULL;
    constexpr std::uint32_t defined_datatype_size = 8U;
    ASSERT_TRUE(context.add_data(DataObject{filler_address, defined_datatype_size, "undefined8"}));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto retained = context.data().find(filler_address);
    ASSERT_NE(retained, context.data().end());
    EXPECT_EQ(retained->second.type, "undefined8");
    EXPECT_EQ(retained->second.size, defined_datatype_size);
    EXPECT_FALSE(retained->second.alignment);
}

/// Verifies explicit pointer Data is defined and cannot be sampled or overwritten as undefined filler.
TEST(CondenseFillerBytesIntegrationTest, PreservesDefinedPointerAtTheFillerBoundary) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    constexpr Address filler_address = 0x1400002B9ULL;
    constexpr std::uint32_t pointer_size = 8U;
    ASSERT_TRUE(context.add_data(DataObject{filler_address, pointer_size, "pointer"}));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto pointer = context.data().find(filler_address);
    ASSERT_NE(pointer, context.data().end());
    EXPECT_EQ(pointer->second.type, "pointer");
    EXPECT_EQ(pointer->second.size, pointer_size);
    EXPECT_FALSE(pointer->second.alignment);
}

/// Verifies an existing AlignmentDataType is defined and cannot become an Auto filler observation.
TEST(CondenseFillerBytesIntegrationTest, DoesNotResampleExistingAlignmentAsUndefined) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(seed_function_ending_at_fixture_boundary(context));
    constexpr Address filler_address = 0x1400002B9ULL;
    ASSERT_TRUE(context.add_alignment_data(DataObject{filler_address, 1U, "alignment", "", false, true, false}));
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto alignment = context.data().find(filler_address);
    ASSERT_NE(alignment, context.data().end());
    EXPECT_EQ(alignment->second.type, "alignment");
    EXPECT_TRUE(alignment->second.alignment);
    EXPECT_EQ(std::ranges::count_if(context.data(), [](const auto& entry) {
                  return entry.second.alignment;
              }), 1U);
}

/// Verifies a second Java-equivalent Auto pass selects the remaining boundary byte after first-pass winners become defined.
TEST(CondenseFillerBytesIntegrationTest, AutoReselectsAmongRemainingUndefinedBoundaries) {
    auto context = load_fixture("condense_filler_bytes");
    ASSERT_TRUE(context.functions().empty()) << "the fixture must have no preexisting functions";

    // Choose real initialized executable bytes but isolate each one-byte filler run with defined data after it.
    const auto data_covers = [&](Address address) {
        const auto next = context.data().upper_bound(address);
        if (next == context.data().begin()) {
            return false;
        }
        const auto& previous = *std::prev(next);
        return previous.second.size != 0U && address - previous.first < previous.second.size;
    };
    const auto separated = [](Address left, Address right) {
        return left < right ? right - left >= 4U : left - right >= 4U;
    };
    std::map<std::uint8_t, std::vector<Address>> candidates_by_value;
    for (const auto& region : context.image().memory_regions()) {
        if (!region.initialized || !region.executable || region.size < 4U) {
            continue;
        }
        const Address region_end = region.start + region.size - 1U;
        for (Address boundary = region.start + 1U; boundary < region_end; ++boundary) {
            const Address body_byte = boundary - 1U;
            const Address run_end = boundary + 1U;
            if (context.instruction_range_overlaps(body_byte, run_end) || data_covers(body_byte) ||
                data_covers(boundary) || data_covers(run_end)) {
                continue;
            }
            const auto value = context.image().read_byte(boundary);
            if (!value) {
                continue;
            }
            auto& addresses = candidates_by_value[static_cast<std::uint8_t>(*value)];
            if (addresses.empty() || separated(addresses.back(), boundary)) {
                addresses.push_back(boundary);
            }
        }
    }

    std::optional<std::array<Address, 3>> boundaries;
    std::uint8_t majority_value{};
    std::uint8_t remaining_value{};
    for (const auto& [majority, majority_addresses] : candidates_by_value) {
        if (majority_addresses.size() < 2U) {
            continue;
        }
        for (std::size_t first = 0U; first < majority_addresses.size() && !boundaries; ++first) {
            for (std::size_t second = first + 1U; second < majority_addresses.size() && !boundaries; ++second) {
                if (!separated(majority_addresses[first], majority_addresses[second])) {
                    continue;
                }
                for (const auto& [remaining, remaining_addresses] : candidates_by_value) {
                    if (remaining == majority) {
                        continue;
                    }
                    const auto third = std::find_if(remaining_addresses.begin(), remaining_addresses.end(),
                                                    [&](Address candidate) {
                                                        return separated(candidate, majority_addresses[first]) &&
                                                               separated(candidate, majority_addresses[second]);
                                                    });
                    if (third != remaining_addresses.end()) {
                        boundaries = std::array{majority_addresses[first], majority_addresses[second], *third};
                        majority_value = majority;
                        remaining_value = remaining;
                        break;
                    }
                }
            }
        }
        if (boundaries) {
            break;
        }
    }
    ASSERT_TRUE(boundaries.has_value()) << "fixture executable bytes must provide a 2-to-1 distinct sample set";

    // Synthetic RET code units make each chosen address an exact function-end boundary; the byte map remains fixture data.
    for (const Address boundary : *boundaries) {
        sleigh_runtime::Instruction instruction;
        instruction.address = boundary - 1U;
        instruction.length = 1U;
        instruction.mnemonic = "RET";
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
        ASSERT_TRUE(context.create_function(boundary - 1U));
        ASSERT_TRUE(context.add_data(DataObject{boundary + 1U, 1U, "byte"}));
    }
    ASSERT_EQ(context.functions().size(), 3U);
    context.options().condense_filler_bytes = true;
    context.options().filler_auto_detect = true;
    context.options().filler_minimum_length = 1U;

    CancellationToken cancellation;
    CondenseFillerBytesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.data().at((*boundaries)[0]).type, "alignment");
    EXPECT_EQ(context.data().at((*boundaries)[1]).type, "alignment");
    EXPECT_EQ(context.data().find((*boundaries)[2]), context.data().end());

    // The previous AlignmentDataType is defined, so Auto recalculates from the remaining raw boundary.
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.data().at((*boundaries)[0]).type, "alignment");
    EXPECT_EQ(context.data().at((*boundaries)[1]).type, "alignment");
    EXPECT_EQ(context.data().at((*boundaries)[2]).type, "alignment");
    EXPECT_NE(majority_value, remaining_value);
}

} // namespace
} // namespace recode::analyzer::tests
