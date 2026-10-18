module;

#include <gtest/gtest.h>

export module ascii_strings_tests;

import analyzer_ascii_strings;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies the checked-in ASCII fixture creates both terminated strings and preserves negatives.
TEST(AsciiStringsAnalyzerTest, CreatesExpectedTerminatedStrings) {
    auto context = load_fixture("ascii_strings");
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_EQ(context.strings().size(), 2U);
    EXPECT_EQ(context.strings()[0].address, 0x140002000ULL);
    EXPECT_EQ(context.strings()[0].size, 44U);
    EXPECT_EQ(context.strings()[0].value, "The quick brown fox jumps over the lazy dog");
    EXPECT_EQ(context.strings()[1].address, 0x140002030ULL);
    // The default four-byte end alignment consumes the three zero padding bytes after the terminator.
    EXPECT_EQ(context.strings()[1].size, 56U);
    EXPECT_EQ(context.strings()[1].value, "Ghidra ASCII string analysis discovers readable data");
    EXPECT_FALSE(std::any_of(context.strings().begin(), context.strings().end(),
                             [](const StringRecord& item) { return item.address == 0x14000202cULL; }));
}

/// Verifies the late whole-image string pass preserves a function body already decoded from the same PE fixture.
TEST(AsciiStringsAnalyzerTest, StringDiscoveryDoesNotChangeExistingFunctionBody) {
    auto context = load_fixture("ascii_strings");
    const auto entry_symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& symbol) { return symbol.name && *symbol.name == "ascii_strings_entry"; });
    ASSERT_NE(entry_symbol, context.image().exported_symbols().end());
    const Address entry = entry_symbol->address_va;
    ASSERT_TRUE(context.create_function(entry, "ascii_strings_entry", "fixture"));
    const Function* before = context.function_at(entry);
    ASSERT_NE(before, nullptr);
    const auto original_body = before->body;
    const auto original_body_ranges = before->body_ranges;
    const auto original_instruction_starts = before->instruction_starts;

    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const Function* after = context.function_at(entry);
    ASSERT_NE(after, nullptr);
    EXPECT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(after->body, original_body);
    EXPECT_EQ(after->body_ranges, original_body_ranges);
    EXPECT_EQ(after->instruction_starts, original_instruction_starts);
    EXPECT_EQ(context.strings().size(), 2U);
}

/// Verifies a whole-memory scan publishes bounded byte progress and terminates at the eligible memory total.
TEST(AsciiStringsAnalyzerTest, ReportsInitializedMemoryScanProgress) {
    auto context = load_fixture("ascii_strings");
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_GE(progress.size(), 2U);
    EXPECT_EQ(progress.front().analyzer, "ASCII Strings");
    EXPECT_EQ(progress.front().phase, "scanning initialized string regions");
    EXPECT_EQ(progress.front().completed, 0U);
    EXPECT_GT(progress.front().total, 0U);
    EXPECT_EQ(progress.back().completed, progress.back().total);
}

/// Verifies a completed immutable-image scan is reused when later events only add listing data.
TEST(AsciiStringsAnalyzerTest, ReusesCompletedScanForLaterDataEvents) {
    auto context = load_fixture("ascii_strings");
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    CancellationToken cancellation;
    AsciiStringsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_EQ(context.strings().size(), 2U);

    // A data event changes listing ownership but cannot make the immutable PE byte scan discover another candidate.
    AnalysisEvent data_event;
    data_event.kind = EventKind::data_added;
    data_event.addresses.push_back(context.strings().front().address);
    progress.clear();
    analyzer.analyze(context, std::span<const AnalysisEvent>{&data_event, 1U}, cancellation);

    ASSERT_EQ(progress.size(), 1U);
    EXPECT_EQ(progress.front().phase, "reusing completed initialized string scan");
    EXPECT_EQ(progress.front().completed, progress.front().total);
    EXPECT_EQ(context.strings().size(), 2U);
}

/// Verifies the public contract retains the original option defaults and late priority.
TEST(AsciiStringsAnalyzerTest, PreservesDefaultOptionsAndPriority) {
    const auto descriptor = AsciiStringsAnalyzer{}.descriptor();
    EXPECT_EQ(descriptor.name, "ASCII Strings");
    EXPECT_EQ(descriptor.priority, 905);
    EXPECT_TRUE(AnalysisOptions{}.ascii_strings);
    EXPECT_EQ(AnalysisOptions{}.ascii_minimum_length, 5U);
    EXPECT_TRUE(AnalysisOptions{}.ascii_require_null_termination);
}

} // namespace
} // namespace recode::analyzer::tests
