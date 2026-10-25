module;

#include <gtest/gtest.h>

export module stack_tests;

import analyzer_stack;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies stack analysis consumes real PE/Sleigh operands and reports golden local names.
TEST(AnalyzerPipelineTest, FindsStackVariablesAndReferences) {
    auto context = load_fixture("stack");
    // Match run_ghidra.py's code-only fixture setup without invoking EntryPointAnalyzer's separate body-repair pass.
    prepare_fixture_listing(context);
    auto& options = context.options();
    options.function_start_search = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<StackAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the stack Ghidra Delta stack-variable rows.
    EXPECT_TRUE(std::any_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return std::any_of(pair.second.stack_variables.begin(), pair.second.stack_variables.end(),
                           [](const StackVariable& variable) { return variable.name == "local_res10"; });
    }));
    EXPECT_TRUE(std::any_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return std::any_of(pair.second.stack_variables.begin(), pair.second.stack_variables.end(),
                           [](const StackVariable& variable) { return variable.name == "local_res8"; });
    }));
    const auto stack_variable_count =
        std::accumulate(context.functions().begin(), context.functions().end(), std::size_t{0},
                        [](std::size_t count, const auto& pair) { return count + pair.second.stack_variables.size(); });
    EXPECT_EQ(stack_variable_count, 6U);
    const auto stack_reference_count =
        std::count_if(context.references().begin(), context.references().end(),
                      [](const Reference& reference) { return reference.kind == ReferenceKind::stack; });
    EXPECT_EQ(stack_reference_count, 14);
    const std::array<std::pair<Address, std::int64_t>, 11> expected_stack{{{0x140001003, 0x10},
                                                                           {0x140001007, 0x10},
                                                                           {0x14000100E, 0x18},
                                                                           {0x140001012, 0x8},
                                                                           {0x140001016, 0x10},
                                                                           {0x14000101E, 0x20},
                                                                           {0x140001029, 0x18},
                                                                           {0x140001035, 0x20},
                                                                           {0x14000103A, 0x8},
                                                                           {0x14000103F, 0x18},
                                                                           {0x140001049, 0x10}}};
    for (const auto& [source, offset] : expected_stack) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                                [&](const Reference& reference) {
                                    return reference.kind == ReferenceKind::stack && reference.source == source &&
                                           reference.stack_offset == offset;
                                }))
            << "missing stack reference at source 0x" << std::hex << source << " offset 0x" << offset;
    }
    const auto& worker = context.functions().at(0x140001000);
    ASSERT_EQ(worker.stack_variables.size(), 4U);
    for (const auto& variable : worker.stack_variables) {
        const auto expected_size = variable.offset == 0x8 ? 1U : variable.offset == 0x20 ? 8U : 4U;
        EXPECT_EQ(variable.size, expected_size);
        EXPECT_FALSE(variable.parameter);
    }

    // Ghidra's test_stack.md shows that PUSH RBX shifts the RSP-relative stack
    // references by eight bytes even though the function never establishes RBP.
    const auto& saved_register_worker = context.functions().at(0x140001090);
    ASSERT_EQ(saved_register_worker.stack_variables.size(), 2U);
    const std::array<std::pair<Address, std::int64_t>, 3> expected_saved_register_stack{{
        {0x140001097, -0x18},
        {0x14000109B, -0x18},
        {0x1400010A4, -0x10},
    }};
    for (const auto& [source, offset] : expected_saved_register_stack) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                                [&](const Reference& reference) {
                                    return reference.kind == ReferenceKind::stack && reference.source == source &&
                                           reference.stack_offset == offset;
                                }))
            << "missing saved-register stack reference at source 0x" << std::hex << source << " offset 0x" << offset;
    }
}

} // namespace
} // namespace recode::analyzer::tests
