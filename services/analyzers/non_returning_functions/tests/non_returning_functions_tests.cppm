module;

#include <gtest/gtest.h>

export module non_returning_functions_tests;

import analyzer_disassemble_entry_points;
import analyzer_call_fixup_installer;
import analyzer_non_returning_functions;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Builds a one-byte instruction with explicit flow so boundary-depth tests do not depend on compiler layout.
/// @param address Program address assigned to the synthetic instruction.
/// @param kind Control-flow category to expose through the analysis listing.
/// @param target Optional direct flow destination for calls or branches.
/// @param has_fallthrough Whether sequential flow continues after this instruction.
/// @param terminal Whether this instruction terminates the current basic block.
/// @return An instruction record input ready for `AnalysisContext::define_instruction`.
[[nodiscard]] sleigh_runtime::Instruction synthetic_instruction(Address address, sleigh_runtime::FlowKind kind,
                                                                std::optional<Address> target, bool has_fallthrough,
                                                                bool terminal) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.length = 1;
    instruction.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8}} : std::nullopt,
                        has_fallthrough, terminal};
    return instruction;
}

/// Verifies known PE no-return names create the target function and bookmark.
TEST(AnalyzerPipelineTest, KnownNoReturnFunctionsAreMarked) {
    auto context = load_fixture("non_returning_functions_known");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the known-no-return Ghidra Delta: both exact and normalized
    // underscore spellings are marked, while the entry remains returning.
    ASSERT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().at(0x140001000).no_return);
    ASSERT_TRUE(context.functions().contains(0x140001014));
    EXPECT_TRUE(context.functions().at(0x140001014).no_return);
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Non-Returning Function"; }),
              2U);
    EXPECT_TRUE(std::all_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return (pair.first == 0x140001000 || pair.first == 0x140001014) || !pair.second.no_return;
    }));
}

/// Verifies three independent post-call indicators mark a discovered no-return target.
TEST(AnalyzerPipelineTest, DiscoversNoReturnFromCallEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = true;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = true;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<NonReturningFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the discovered-no-return Ghidra Delta: four call sites to
    // the marked target are repaired, although only three carry INT3 evidence.
    ASSERT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().at(0x140001000).no_return);
    EXPECT_FALSE(context.functions().at(0x140001080).no_return);
    EXPECT_EQ(
        std::count_if(context.references().begin(), context.references().end(),
                      [](const Reference& reference) { return reference.flow_override == FlowOverride::call_return; }),
        4);
    EXPECT_TRUE(std::all_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.target != 0x140001000 || reference.flow_override == FlowOverride::call_return;
    }));
}

/// Verifies the discovered phase respects the independent known-name option
/// instead of silently marking known symbols when discovery is enabled.
TEST(AnalyzerPipelineTest, KnownNoReturnOptionIsIndependent) {
    auto context = load_fixture("non_returning_functions_known");
    context.options() = {};
    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<NonReturningFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_FALSE(context.functions().contains(0x140001000));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Non-Returning Function"; }));
}

/// Verifies discovered evidence follows the decoded fall-through chain beyond the old 256-instruction cutoff.
TEST(AnalyzerPipelineTest, DiscoversNoReturnFromIndicatorBeyondFormerScanLimit) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address call = 0x140010100;
    constexpr std::size_t intervening_instructions = 300;

    // Synthetic records isolate scan depth from disassembler scheduling while retaining the production analyzer path.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "long_scan_target"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.add_reference(
        Reference{call, target, ReferenceKind::unconditional_call, std::nullopt, call + 5, FlowOverride::none, false}));

    for (std::size_t index = 0; index < intervening_instructions; ++index) {
        const Address address = call + 5 + index;
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)))
            << "failed to define fall-through instruction " << index;
    }
    const Address indicator = call + 5 + intervening_instructions;
    auto breakpoint = synthetic_instruction(indicator, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
    breakpoint.mnemonic = "INT3";
    breakpoint.assembly = "int3";
    ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The far indicator is valid evidence in Ghidra's unbounded listing walk and must still repair its call edge.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_TRUE(context.function_at(target)->no_return);
    ASSERT_EQ(context.references().size(), 1U);
    EXPECT_EQ(context.references().front().flow_override, FlowOverride::call_return);
}

/// Verifies fall-through call-fixup metadata takes precedence over otherwise sufficient no-return evidence.
TEST(AnalyzerPipelineTest, DoesNotOverrideFallthroughCallFixupWithNoReturnEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = true;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = true;
    options.non_return_threshold = 1;
    options.call_fixup_installer = true;

    // Three real fixture callers contain post-call INT3 evidence, so an unprotected target would exceed this threshold.
    AutoAnalysisManager listing_manager(context);
    listing_manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    listing_manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(listing_manager.analyze().completed);

    // Apply fixup metadata after the fixture functions exist, then run discovery against that exact input state.
    constexpr Address target = 0x140001000;
    ASSERT_NE(context.function_at(target), nullptr);
    const std::string target_name = context.function_at(target)->name;
    CallFixupInstallerAnalyzer fixup_installer({CallFixupRule{target_name, "fixture_fallthrough_fixup", false, true}});
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    fixup_installer.analyze(context, {}, cancellation);
    ASSERT_EQ(context.function_at(target)->call_fixup_name, std::optional<std::string>{"fixture_fallthrough_fixup"});
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(target);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->call_fixup_name, std::optional<std::string>{"fixture_fallthrough_fixup"});
    EXPECT_TRUE(function->call_fixup_fallthrough);
    EXPECT_FALSE(function->no_return);
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.target == target && reference.flow_override == FlowOverride::call_return;
    }));
}

} // namespace
} // namespace recode::analyzer::tests
