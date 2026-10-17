module;

#include <gtest/gtest.h>

export module aggressive_instruction_finder_tests;

import analyzer_aggressive_instruction_finder;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Seeds the twenty-four repeated function starts while leaving the candidate bytes undefined.
void seed_repeated_functions(AnalysisContext& context) {
    for (std::uint64_t index = 0; index < 24U; ++index) {
        const Address entry = 0x140001000ULL + index * 0x20U;
        static_cast<void>(context.disassemble_flow(entry));
        ASSERT_TRUE(context.create_function(entry));
    }
}

/// Verifies the repeated-start hash rediscovers the undefined candidate and emits only its bookmark.
TEST(AggressiveInstructionFinderIntegrationTest, FindsUndefinedRepeatedStartCandidate) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);
    const auto function_count_before = context.functions().size();

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.functions().size(), function_count_before);
    EXPECT_TRUE(context.instructions().contains(0x1400013D0ULL));
    ASSERT_EQ(
        std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                      [](const Bookmark& bookmark) { return bookmark.category == "Aggressive Instruction Finder"; }),
        1U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == 0x1400013D0ULL && bookmark.comment == "Found code";
    }));
}

/// Verifies Ghidra's function-start hash retains fixed instruction bytes and ignores masked operand bits.
TEST(AggressiveInstructionFinderIntegrationTest, UsesMaskedInstructionBytesForStartSignatures) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    seed_repeated_functions(context);
    const auto& instruction = context.instructions().at(0x140001000ULL).instruction;
    ASSERT_FALSE(instruction.bytes.empty());

    const auto original_signature = AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(instruction);
    auto fixed_bit_variant = instruction;
    std::size_t fixed_byte_index = 0U;
    std::uint8_t fixed_bit = 0x01U;
    if (instruction.instruction_mask.size() == instruction.bytes.size()) {
        const auto fixed = std::ranges::find_if(instruction.instruction_mask, [](std::uint8_t mask) {
            return mask != 0U;
        });
        ASSERT_NE(fixed, instruction.instruction_mask.end());
        fixed_byte_index = static_cast<std::size_t>(fixed - instruction.instruction_mask.begin());
        fixed_bit = static_cast<std::uint8_t>(*fixed & static_cast<std::uint8_t>(~(*fixed - 1U)));
    }
    fixed_bit_variant.bytes[fixed_byte_index] ^= fixed_bit;
    EXPECT_NE(original_signature, AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(fixed_bit_variant));

    if (instruction.instruction_mask.size() == instruction.bytes.size()) {
        const auto ignored = std::ranges::find(instruction.instruction_mask, 0U);
        if (ignored != instruction.instruction_mask.end()) {
            auto ignored_bit_variant = instruction;
            const auto index = static_cast<std::size_t>(ignored - instruction.instruction_mask.begin());
            ignored_bit_variant.bytes[index] ^= 0x01U;
            EXPECT_EQ(original_signature,
                      AggressiveInstructionFinderAnalyzer::masked_instruction_bytes(ignored_bit_variant));
        }
    }
}

/// Verifies a residual scan resumes only when its own disassembly emits the one-time follow-up event.
TEST(AggressiveInstructionFinderIntegrationTest, ResumesOnlyForItsScheduledCodeAddition) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    // Observe committed code additions because the manager-owned pending-event queue is intentionally private.
    std::vector<Address> scheduled_code_addresses;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::code_added) {
            scheduled_code_addresses.push_back(mutation.address);
        }
    });

    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Aggressive Instruction Finder") {
            progress.push_back(snapshot);
        }
    });
    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_EQ(progress.size(), 1U);
    ASSERT_TRUE(context.instructions().contains(0x1400013D0ULL));

    ASSERT_FALSE(scheduled_code_addresses.empty());
    const std::array unrelated_events{AnalysisEvent{.kind = EventKind::code_added,
                                                     .addresses = {0x140001000ULL}}};
    analyzer.analyze(context, unrelated_events, cancellation);
    EXPECT_EQ(progress.size(), 1U);

    const std::array scheduled_events{AnalysisEvent{.kind = EventKind::code_added,
                                                     .addresses = scheduled_code_addresses}};
    analyzer.analyze(context, scheduled_events, cancellation);
    ASSERT_EQ(progress.size(), 2U);
    EXPECT_GT(progress.back().completed, progress.front().completed);
}

/// Verifies that a valid pseudo-flow candidate is rejected when an unlisted instruction range overlaps defined data.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsCandidateWhosePseudoFlowIntersectsDefinedData) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    seed_repeated_functions(context);

    constexpr Address candidate_entry = 0x1400013D0ULL;
    const auto first = context.decode(candidate_entry);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_GT(first->length, 0U);
    const Address overlapped_instruction = candidate_entry + first->length;
    const auto second = context.decode(overlapped_instruction);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    ASSERT_GT(second->length, 0U);
    ASSERT_FALSE(context.instructions().contains(overlapped_instruction));
    ASSERT_TRUE(context.add_data(
        DataObject{overlapped_instruction, static_cast<std::uint32_t>(second->length), "test_defined_data"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(candidate_entry));
}

/// Verifies that a mapped terminal jump is still validated but does not satisfy Ghidra's adds-information gate.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsTerminalJumpAsAdditionalInformation) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr Address terminal_candidate = 0x1400013B0ULL;
    const auto region = context.image().find_memory_region(terminal_candidate);
    ASSERT_TRUE(region.has_value());
    constexpr std::uint64_t terminal_candidate_size = 29U;
    const Address trailing_data = terminal_candidate + terminal_candidate_size;
    ASSERT_LT(trailing_data, region->start + region->size);
    const auto trailing_size = region->start + region->size - trailing_data;
    ASSERT_LE(trailing_size, std::numeric_limits<std::uint32_t>::max());
    ASSERT_TRUE(context.add_data(DataObject{trailing_data, static_cast<std::uint32_t>(trailing_size),
                                            "test_skip_later_code"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(terminal_candidate));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == terminal_candidate && bookmark.category == "Aggressive Instruction Finder";
    }));
}

/// Verifies Ghidra's weak-flow gate: a fourfold-repeated start needs mapped nonterminal flow evidence.
TEST(AggressiveInstructionFinderIntegrationTest, RejectsWeaklyRepeatedCandidateWithoutAdditionalInformation) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    context.options().create_analysis_bookmarks = true;
    seed_repeated_functions(context);

    constexpr Address no_information_entry = 0x140001300ULL;
    constexpr Address informative_candidate_entry = 0x1400013B0ULL;
    const auto remaining_region = context.image().find_memory_region(informative_candidate_entry);
    ASSERT_TRUE(remaining_region.has_value());
    ASSERT_GE(remaining_region->start + remaining_region->size, informative_candidate_entry);
    const std::uint64_t remaining_size =
        remaining_region->start + remaining_region->size - informative_candidate_entry;
    ASSERT_GT(remaining_size, 0U);
    ASSERT_LE(remaining_size, std::numeric_limits<std::uint32_t>::max());
    ASSERT_TRUE(context.add_data(DataObject{informative_candidate_entry, static_cast<std::uint32_t>(remaining_size),
                                            "test_skip_later_code"}));

    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.instructions().contains(no_information_entry));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == no_information_entry && bookmark.category == "Aggressive Instruction Finder";
    }));
}
/// Verifies the Java minimum-function safety guard suppresses the heuristic on a small program.
TEST(AggressiveInstructionFinderIntegrationTest, RequiresTwentyKnownFunctions) {
    auto context = load_fixture("aggressive_instruction_finder");
    context.options().seed_provider_functions = false;
    context.options().aggressive_instruction_finder = true;
    for (std::uint64_t index = 0; index < 4U; ++index) {
        const Address entry = 0x140001000ULL + index * 0x20U;
        static_cast<void>(context.disassemble_flow(entry));
        ASSERT_TRUE(context.create_function(entry));
    }
    CancellationToken cancellation;
    AggressiveInstructionFinderAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.bookmarks().empty());
    EXPECT_FALSE(context.instructions().contains(0x140001300ULL));
}

} // namespace
} // namespace recode::analyzer::tests
