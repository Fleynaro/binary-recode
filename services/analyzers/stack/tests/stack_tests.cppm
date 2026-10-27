module;

#include <gtest/gtest.h>

export module stack_tests;

import analyzer_stack;
import analyzer_call_fixup_installer;
import analyzer_subroutine_references;
import analyzer_test_support;
import sleigh_runtime;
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
    options.call_fixup_rules = {CallFixupRule{"__chkstk", "alloca_probe", false, true}};
    const auto chkstk_call_instruction = context.instructions().find(0x14000110A);
    ASSERT_NE(chkstk_call_instruction, context.instructions().end());
    ASSERT_TRUE(chkstk_call_instruction->second.instruction.flow.target.has_value());
    const Address chkstk_target_entry = chkstk_call_instruction->second.instruction.flow.target->offset;
    if (context.function_at(chkstk_target_entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(chkstk_target_entry, "__chkstk"));
    }
    ASSERT_TRUE(context.set_function_name(chkstk_target_entry, "__chkstk"));
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>());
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
    EXPECT_EQ(stack_variable_count, 18U);
    const auto stack_reference_count =
        std::count_if(context.references().begin(), context.references().end(),
                      [](const Reference& reference) { return reference.kind == ReferenceKind::stack; });
    EXPECT_EQ(stack_reference_count, 32);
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
    EXPECT_TRUE(std::any_of(saved_register_worker.stack_variables.begin(), saved_register_worker.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x10 && variable.name == "local_10";
                            }));
    EXPECT_TRUE(std::any_of(saved_register_worker.stack_variables.begin(), saved_register_worker.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x18 && variable.name == "local_18";
                            }));
    const std::array<std::pair<Address, std::int64_t>, 4> expected_saved_register_stack{{
        {0x140001097, -0x18},
        {0x14000109B, -0x18},
        {0x1400010A9, -0x10},
        {0x1400010B2, -0x10},
    }};
    for (const auto& [source, offset] : expected_saved_register_stack) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                                [&](const Reference& reference) {
                                    return reference.kind == ReferenceKind::stack && reference.source == source &&
                                           reference.stack_offset == offset;
                                }))
            << "missing saved-register stack reference at source 0x" << std::hex << source << " offset 0x" << offset;
    }

    const std::array<std::pair<Address, std::int64_t>, 6> expected_overlapping_stack_references{{
        {0x1400010C2, -0x8},
        {0x1400010C6, -0x9},
        {0x1400010CA, -0x9},
        {0x1400010CE, -0x18},
        {0x1400010D3, -0x20},
        {0x1400010D8, -0x20},
    }};
    for (const auto& [source, offset] : expected_overlapping_stack_references) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                                [&](const Reference& reference) {
                                    return reference.kind == ReferenceKind::stack && reference.source == source &&
                                           reference.stack_offset == offset;
                                }))
            << "missing overlapping stack reference at source 0x" << std::hex << source << " offset 0x" << offset;
    }

    // Ghidra's NewFunctionStackAnalysisCmd.accumulateVariable() combines
    // intersecting accesses into one storage range. A byte at -8 and a dword
    // at -9 therefore produce one [-9, -6] stack variable, not two overlapping
    // native records.
    const auto& overlap_worker = context.functions().at(0x1400010BE);
    ASSERT_EQ(overlap_worker.stack_variables.size(), 3U);
    EXPECT_TRUE(std::any_of(overlap_worker.stack_variables.begin(), overlap_worker.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -9 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(overlap_worker.stack_variables.begin(), overlap_worker.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -24 && variable.size == 1U;
                            }));
    EXPECT_TRUE(std::any_of(overlap_worker.stack_variables.begin(), overlap_worker.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -32 && variable.size == 4U;
                            }));

    // On Windows x64, RSP+0x28 is the first stack-passed argument. Ghidra
    // still emits a stack reference with stack-parameter creation disabled,
    // but NewFunctionStackAnalysisCmd.accumulateVariable() does not add a
    // variable for that parameter range.
    constexpr Address stack_parameter_candidate_entry = 0x1400010E0;
    const auto stack_parameter_function = context.functions().find(stack_parameter_candidate_entry);
    ASSERT_NE(stack_parameter_function, context.functions().end());
    for (const auto& ref : context.references()) {
        if (ref.source != stack_parameter_candidate_entry || ref.kind != ReferenceKind::stack)
            continue;
        EXPECT_EQ(ref.stack_offset, 0x28);
    }
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == stack_parameter_candidate_entry &&
               ref.stack_offset == 0x28;
    }));
    EXPECT_FALSE(std::any_of(stack_parameter_function->second.stack_variables.begin(),
                             stack_parameter_function->second.stack_variables.end(),
                             [](const StackVariable& variable) { return variable.offset >= 0x28; }));

    // Ghidra propagates the immediate through EAX/RAX when modeling a
    // register-sized dynamic frame adjustment.
    constexpr Address stack_probe_entry = 0x1400010F5;
    constexpr Address stack_probe_access = 0x1400010FD;
    const auto stack_probe_function = context.functions().find(stack_probe_entry);
    ASSERT_NE(stack_probe_function, context.functions().end());
    EXPECT_TRUE(std::any_of(stack_probe_function->second.stack_variables.begin(),
                            stack_probe_function->second.stack_variables.end(), [](const StackVariable& variable) {
                                return variable.offset == -0xF8 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == stack_probe_access &&
               ref.stack_offset == -0xF8;
    }));

    // Ghidra's x64 compiler spec replaces a call to __chkstk with the
    // stack-neutral alloca_probe payload. That call preserves RAX, allowing
    // the subsequent SUB RSP,RAX to resolve the local at -0xF8.
    constexpr Address chkstk_probe_entry = 0x140001105;
    constexpr Address chkstk_probe_access = 0x140001112;
    const auto chkstk_probe_function = context.functions().find(chkstk_probe_entry);
    ASSERT_NE(chkstk_probe_function, context.functions().end());
    EXPECT_TRUE(std::any_of(chkstk_probe_function->second.stack_variables.begin(),
                            chkstk_probe_function->second.stack_variables.end(), [](const StackVariable& variable) {
                                return variable.offset == -0xF8 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == chkstk_probe_access &&
               ref.stack_offset == -0xF8;
    }));

    // Ghidra carries the register-sized allocation through alloca_probe and
    // accounts for the three saved nonvolatile registers before the access.
    // The byte at [RSP+0x41] therefore lands at Stack[-0x1427].
    constexpr Address large_chkstk_probe_entry = 0x14000111A;
    constexpr Address large_chkstk_probe_access = 0x140001135;
    const auto large_chkstk_probe_function = context.functions().find(large_chkstk_probe_entry);
    ASSERT_NE(large_chkstk_probe_function, context.functions().end());
    EXPECT_TRUE(std::any_of(large_chkstk_probe_function->second.stack_variables.begin(),
                            large_chkstk_probe_function->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x1427 && variable.size == 1U;
                            }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == large_chkstk_probe_access &&
               ref.stack_offset == -0x1427;
    }));

    // At the join, Ghidra retains stack-relative candidates from both paths:
    // RBX is either RSP+0x40 or RSP+0x41 when the same byte store executes.
    constexpr Address dynamic_alias_join_entry = 0x140001147;
    const auto dynamic_alias_join_function = context.functions().find(dynamic_alias_join_entry);
    ASSERT_NE(dynamic_alias_join_function, context.functions().end());
    EXPECT_TRUE(std::any_of(dynamic_alias_join_function->second.stack_variables.begin(),
                            dynamic_alias_join_function->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x1410 && variable.size == 1U;
                            }));
    EXPECT_TRUE(std::any_of(dynamic_alias_join_function->second.stack_variables.begin(),
                            dynamic_alias_join_function->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x140F && variable.size == 1U;
                            }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == 0x140001154 && ref.stack_offset == -0x1410;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == 0x140001160 && ref.stack_offset == -0x140F;
    }));
    const auto* chkstk_target = context.function_at(chkstk_target_entry);
    ASSERT_NE(chkstk_target, nullptr);
    EXPECT_EQ(chkstk_target->name, "__chkstk");
    EXPECT_EQ(chkstk_target->call_fixup_name, "alloca_probe");

    // Ghidra visits the fallback branch first, keeps RCX=-16 at the unvisited
    // join, then injects alloca_probe (RSP += 8) without killing RCX. The
    // following dynamic SUB therefore maps the address-taken local to -0x28.
    const auto rcx_chkstk_call = std::ranges::find_if(dynamic_alias_join_function->second.instruction_starts,
                                                        [&](Address address) {
        const auto instruction = context.instructions().find(address);
        return instruction != context.instructions().end() &&
               instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::call &&
               instruction->second.instruction.flow.target.has_value() &&
               instruction->second.instruction.flow.target->offset != chkstk_target_entry;
    });
    ASSERT_NE(rcx_chkstk_call, dynamic_alias_join_function->second.instruction_starts.end());
    const auto& rcx_call_instruction = context.instructions().at(*rcx_chkstk_call).instruction;
    const auto rcx_chkstk = context.functions().find(rcx_call_instruction.flow.target->offset);
    ASSERT_NE(rcx_chkstk, context.functions().end());
    EXPECT_TRUE(std::any_of(rcx_chkstk->second.stack_variables.begin(), rcx_chkstk->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x28 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(rcx_chkstk->second.stack_variables.begin(), rcx_chkstk->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x38 && variable.size == 1U;
                            }));
    const std::array<std::pair<Address, std::int64_t>, 3> expected_dynamic_frame_references{{
        {0x14000117A, -0x38},
        {0x14000119C, -0x28},
        {0x1400011A1, -0x28},
    }};
    for (const auto& [source, offset] : expected_dynamic_frame_references) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
            return reference.kind == ReferenceKind::stack && reference.source == source &&
                   reference.stack_offset == offset;
        })) << "missing dynamic-frame stack reference at source 0x" << std::hex << source << " offset 0x" << offset;
    }
}

/// Keeps linear address-order scanning from carrying an epilogue's state into a separate branch target.
TEST(AnalyzerPipelineTest, FollowsStackPointerStatePerControlFlowPath) {
    auto context = load_fixture("stack", "test_stack_path.exe");
    prepare_fixture_listing(context);
    context.options().create_stack_parameters = false;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    constexpr Address candidate_entry = 0x140001020;
    const auto candidate = context.functions().find(candidate_entry);
    ASSERT_NE(candidate, context.functions().end());
    ASSERT_GT(candidate->second.instruction_starts.size(), 8U);
    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(std::any_of(candidate->second.stack_variables.begin(), candidate->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x1c && variable.size == 4U;
                            }));
    EXPECT_FALSE(std::any_of(candidate->second.stack_variables.begin(), candidate->second.stack_variables.end(),
                             [](const StackVariable& variable) { return variable.offset == -4; }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.stack_offset == -0x1c;
    }));

    // Ghidra's test_stack_path.md records both slots accessed through RAX in
    // the first iteration of stack_loop_candidate's loop, even though RAX is
    // incremented before the back edge makes its merged value unknown.
    constexpr Address loop_candidate_entry = 0x140001050;
    const auto loop_candidate = context.functions().find(loop_candidate_entry);
    ASSERT_NE(loop_candidate, context.functions().end());
    EXPECT_TRUE(std::any_of(loop_candidate->second.stack_variables.begin(), loop_candidate->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x20 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(loop_candidate->second.stack_variables.begin(), loop_candidate->second.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x1c && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001054 &&
               reference.stack_offset == -0x20;
    }));

    // NewFunctionStackAnalysisCmd.accumulateVariable returns when the first
    // overlapping variable already has the current access width, even when
    // the new access begins at a different offset. Preserve that observed slot
    // shape while retaining both stack references.
    constexpr Address equal_width_overlap_entry = 0x140001080;
    const auto equal_width_overlap = context.functions().find(equal_width_overlap_entry);
    ASSERT_NE(equal_width_overlap, context.functions().end());
    EXPECT_TRUE(std::any_of(equal_width_overlap->second.stack_variables.begin(),
                            equal_width_overlap->second.stack_variables.end(), [](const StackVariable& variable) {
                                return variable.offset == -0x18 && variable.size == 4U;
                            }));
    EXPECT_FALSE(std::any_of(equal_width_overlap->second.stack_variables.begin(),
                             equal_width_overlap->second.stack_variables.end(), [](const StackVariable& variable) {
                                 return variable.offset == -0x1A && variable.size == 6U;
                             }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001084 &&
               reference.stack_offset == -0x18;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001088 &&
               reference.stack_offset == -0x1A;
    }));
}

/// Compares a loop-carried stack alias at both its initial and advanced access.
TEST(AnalyzerPipelineTest, TracksLoopCarriedStackAlias) {
    auto context = load_fixture("stack", "test_stack_loop_alias.exe");
    prepare_fixture_listing(context);
    context.options().create_stack_parameters = false;

    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_loop_carried_alias_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));
    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001004 &&
               reference.stack_offset == -0x20;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x14000101A &&
               reference.stack_offset == -0x1E;
    }));
    const auto& loop_function = context.functions().at(entry);
    EXPECT_TRUE(std::any_of(loop_function.stack_variables.begin(), loop_function.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x20 && variable.size == 1U;
                            }));
    EXPECT_TRUE(std::any_of(loop_function.stack_variables.begin(), loop_function.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x1E && variable.size == 1U;
                            }));
}

/// Keeps Ghidra's first stack offset for a static reference revisited by a loop.
TEST(AnalyzerPipelineTest, RetainsFirstObservedOffsetForRepeatedLoopReference) {
    auto context = load_fixture("stack", "test_stack_loop_repeated_reference.exe");
    prepare_fixture_listing(context);
    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_loop_repeated_reference_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));

    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x14000100E &&
               reference.stack_offset == -0x20;
    }));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x14000100E &&
               reference.stack_offset == -0x1E;
    }));
}

/// Preserves the call p-code stack decrement when the Ghidra call-fixup replaces CALL itself.
TEST(AnalyzerPipelineTest, AppliesSecurityCookieCallFixupStackEffect) {
    auto context = load_fixture("stack", "test_stack_call_residual.exe");
    prepare_fixture_listing(context);
    context.options().create_stack_parameters = false;
    context.options().call_fixup_rules = {CallFixupRule{"__security_check_cookie", "security_check_cookie", false,
                                                         true}};

    constexpr Address caller_entry = 0x140001000;
    constexpr Address check_cookie_entry = 0x140001020;
    if (context.function_at(caller_entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(caller_entry, "stack_probe_call_residual_candidate"));
    }
    if (context.function_at(check_cookie_entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(check_cookie_entry, "__security_check_cookie"));
    }
    ASSERT_TRUE(context.set_function_name(check_cookie_entry, "__security_check_cookie"));
    ASSERT_TRUE(context.rebuild_function_body(caller_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>());
    manager.register_analyzer(std::make_unique<StackAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    ASSERT_EQ(context.functions().at(check_cookie_entry).call_fixup_name.value_or(""), "security_check_cookie");
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001009 &&
               reference.stack_offset == -0x28;
    }));
}

/// Matches Ghidra's signed int32 narrowing when a dynamic RSP offset exceeds 32 bits.
TEST(AnalyzerPipelineTest, NarrowsWrappedDynamicStackOffsetsLikeGhidra) {
    auto context = load_fixture("stack", "test_stack_wrap32.exe");
    prepare_fixture_listing(context);
    context.options().create_stack_parameters = false;
    context.options().call_fixup_rules = {CallFixupRule{"__chkstk", "alloca_probe", false, true}};

    constexpr Address caller_entry = 0x140001000;
    constexpr Address chkstk_entry = 0x140001030;
    if (context.function_at(caller_entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(caller_entry, "stack_probe_wrapped_stack_offset_candidate"));
    }
    if (context.function_at(chkstk_entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(chkstk_entry, "__chkstk"));
    }
    ASSERT_TRUE(context.set_function_name(chkstk_entry, "__chkstk"));
    ASSERT_TRUE(context.rebuild_function_body(caller_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>());
    manager.register_analyzer(std::make_unique<StackAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const auto& function = context.functions().at(caller_entry);
    EXPECT_TRUE(std::any_of(function.stack_variables.begin(), function.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == 0x20 && variable.size == 4U;
                            }));
    EXPECT_TRUE(std::any_of(function.stack_variables.begin(), function.stack_variables.end(),
                            [](const StackVariable& variable) {
                                return variable.offset == -0x8 && variable.size == 4U;
                            }));
    const std::array<std::pair<Address, std::int64_t>, 3> expected_stack{{
        {0x140001016, 0x20}, {0x14000101B, 0x20}, {0x140001021, -0x8}}};
    for (const auto& [source, offset] : expected_stack) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& ref) {
            return ref.kind == ReferenceKind::stack && ref.source == source && ref.stack_offset == offset;
        })) << "missing Ghidra stack reference at 0x" << std::hex << source << " offset 0x" << offset;
    }
}

/// Uses the first fallthrough path's dynamic RSP value at a join, as Ghidra does.
TEST(AnalyzerPipelineTest, VisitsFallthroughStackStateBeforeConditionalJoin) {
    auto context = load_fixture("stack", "test_stack_branch_dynamic_offset.exe");
    prepare_fixture_listing(context);
    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_branch_dynamic_offset_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));

    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::stack && reference.source == 0x140001018 &&
               reference.stack_offset == -0x8;
    })) << "Ghidra's fallthrough-first path reaches the join with RSP offset -0x30";
}

/// Preserves RDI stack aliases across calls under the Windows x64 ABI.
TEST(AnalyzerPipelineTest, PreservesNonvolatileRdiStackAliasAcrossCall) {
    auto context = load_fixture("stack", "test_stack_preserved_nonvolatile.exe");
    prepare_fixture_listing(context);
    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_preserved_nonvolatile_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));

    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const std::array<std::pair<Address, std::int64_t>, 4> post_call_sources{{
        {0x140001013, -0x30}, {0x140001017, -0x30}, {0x140001019, -0x18}, {0x14000101D, -0x18}}};
    for (const auto& [source, offset] : post_call_sources) {
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& ref) {
            return ref.kind == ReferenceKind::stack && ref.source == source && ref.stack_offset == offset;
        })) << "missing preserved nonvolatile-register stack alias reference at 0x" << std::hex << source;
    }
}

/// Finds SIMD stack stores through an alias created by LEA.
TEST(AnalyzerPipelineTest, FindsVectorStoreThroughStackAddressAlias) {
    auto context = load_fixture("stack", "test_stack_vector_alias.exe");
    prepare_fixture_listing(context);
    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_vector_alias_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));

    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == 0x140001004 && ref.stack_offset == -0x20;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == 0x140001009 && ref.stack_offset == -0x30;
    }));
    EXPECT_TRUE(std::any_of(context.functions().at(entry).stack_variables.begin(),
                            context.functions().at(entry).stack_variables.end(), [](const StackVariable& variable) {
                                return variable.offset == -0x30 && variable.size == 16U;
                            }));
}

TEST(AnalyzerPipelineTest, ZeroExtendsSubregisterConstantIntoStackAddressAlias) {
    auto context = load_fixture("stack", "test_stack_subregister_constant.exe");
    prepare_fixture_listing(context);
    constexpr Address entry = 0x140001000;
    if (context.function_at(entry) == nullptr) {
        ASSERT_TRUE(context.create_function_placeholder(entry, "stack_probe_subregister_stack_alias_candidate"));
    }
    ASSERT_TRUE(context.rebuild_function_body(entry));

    StackAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& ref) {
        return ref.kind == ReferenceKind::stack && ref.source == 0x140001018 && ref.stack_offset == -0x70;
    }));
    EXPECT_TRUE(std::any_of(context.functions().at(entry).stack_variables.begin(),
                            context.functions().at(entry).stack_variables.end(), [](const StackVariable& variable) {
                                return variable.offset == -0x70 && variable.size == 16U;
                            }));
}

} // namespace
} // namespace recode::analyzer::tests
