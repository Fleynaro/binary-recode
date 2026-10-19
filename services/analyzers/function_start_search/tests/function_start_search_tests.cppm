module;

#include <gtest/gtest.h>

export module function_start_search_tests;

import analyzer_disassemble_entry_points;
import analyzer_function_start_search;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies the pattern phase creates both independent positive candidates while
/// preserving the two already-defined compiler-generated negative candidates. A retained candidate from the earlier
/// pre-search phase is injected to ensure it cannot suppress the ordinary x64 Windows corpus scan.
TEST(AnalyzerPipelineTest, PatternSearchCreatesPositiveCandidate) {
    auto context = load_fixture("function_start_search");
    for (const Address existing : {0x140001000ULL, 0x140001080ULL, 0x140001100ULL}) {
        ASSERT_TRUE(context.create_function(existing));
    }
    // The pre-search phase and ordinary search use independent Ghidra pattern corpora but share delayed candidate
    // state. This harmless existing-entry candidate reproduces a nonempty pre-search result before main scanning.
    ASSERT_TRUE(context.mark_potential_function_start(0x140001100ULL, 999U));
    auto& options = context.options();
    options.disassemble_entry_points = true;
    options.pattern_root = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_start_search" / "data" / "patterns";
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPostAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartDataPostAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the function-start Ghidra Delta rows for both raw patterns.
    EXPECT_TRUE(context.functions().contains(0x140005003));
    EXPECT_TRUE(context.functions().contains(0x140005013));
    // Disassemble Entry Points also promotes the two exported byte-array addresses at 0x140005000 and 0x140005010;
    // those are separate from the two marked Function Start addresses three bytes into each array.
    EXPECT_TRUE(context.functions().contains(0x140005000));
    EXPECT_TRUE(context.functions().contains(0x140005010));
    EXPECT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().contains(0x140001080));
    EXPECT_EQ(context.functions().size(), 7U);
    EXPECT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Function Start Search"; }),
              2U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == 0x140005003 && bookmark.category == "Function Start Search";
    }));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
        return bookmark.address == 0x140005013 && bookmark.category == "Function Start Search";
    }));
}

/// Verifies Function Start Search preserves Ghidra's one-byte function when a decoded candidate would cross an
/// already-defined instruction owned by the function immediately after it. The fixture encodes a REX prefix at the
/// candidate address and the remaining MOV bytes at the existing function entry, so accepting the alternate decode
/// would create an impossible overlapping Listing instruction.
TEST(FunctionStartSearchAnalyzerTest, KeepsOneBytePlaceholderWhenCandidateDecodeOverlapsNextFunction) {
    auto context = load_shared_fixture("body_ranges");
    const auto owner_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_overlap_owner"; });
    ASSERT_NE(owner_export, context.image().exported_symbols().end());
    const Address owner_entry = owner_export->address_va;
    ASSERT_GT(owner_entry, 0U);
    const Address candidate_entry = owner_entry - 1U;

    // The owner establishes Listing code at the candidate instruction's second byte, matching the GTA5 differential.
    ASSERT_TRUE(context.create_function(owner_entry, "body_overlap_owner"));
    const auto alternate_decode = context.decode(candidate_entry);
    ASSERT_TRUE(alternate_decode.has_value()) << alternate_decode.error().message;
    ASSERT_EQ(alternate_decode->length, 5U);
    ASSERT_TRUE(context.instructions().contains(owner_entry));
    ASSERT_FALSE(context.instructions().contains(candidate_entry));
    EXPECT_FALSE(context.disassemble(candidate_entry));
    ASSERT_FALSE(context.instructions().contains(candidate_entry));
    ASSERT_TRUE(context.mark_potential_function_start(candidate_entry, 999U));

    // Invoke the main pass directly so only the seeded candidate is materialized; no unrelated fixture patterns run.
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const Function* candidate = context.function_at(candidate_entry);
    ASSERT_NE(candidate, nullptr);
    EXPECT_EQ(candidate->body_ranges, (std::vector<AddressRange>{{candidate_entry, candidate_entry}}));
    EXPECT_TRUE(candidate->instruction_starts.empty());
    EXPECT_FALSE(context.instructions().contains(candidate_entry));
    EXPECT_TRUE(context.instructions().contains(owner_entry));
}

} // namespace
} // namespace recode::analyzer::tests
