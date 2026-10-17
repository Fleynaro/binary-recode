module;

#include <gtest/gtest.h>

export module constant_propagation_tests;

import analyzer_constant_propagation;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies p-code COPY and integer addition produce a stable constant fact.
TEST(AnalyzerPipelineTest, PropagatesPcodeArithmetic) {
    auto context = load_fixture("constant_propagation");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first_address = executable->start;
    context.options().seed_provider_functions = false;
    sleigh_runtime::Instruction first;
    first.address = first_address;
    first.length = 1;
    first.pcode.push_back(sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy,
                                                  sleigh_runtime::Varnode{"register", 0, 8},
                                                  {sleigh_runtime::Varnode{"const", 7, 8}},
                                                  std::nullopt});
    sleigh_runtime::Instruction second;
    second.address = first_address + 1;
    second.length = 1;
    second.pcode.push_back(
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add,
                                sleigh_runtime::Varnode{"register", 0, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 3, 8}},
                                std::nullopt});
    sleigh_runtime::Instruction third;
    third.address = first_address + 2;
    third.length = 1;
    third.pcode.push_back(sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_negate,
                                                  sleigh_runtime::Varnode{"register", 8, 8},
                                                  {sleigh_runtime::Varnode{"const", 0x0f, 8}},
                                                  std::nullopt});
    sleigh_runtime::Instruction fourth;
    fourth.address = first_address + 3;
    fourth.length = 1;
    fourth.pcode.push_back(
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_left,
                                sleigh_runtime::Varnode{"register", 16, 8},
                                {sleigh_runtime::Varnode{"const", 1, 8}, sleigh_runtime::Varnode{"const", 64, 8}},
                                std::nullopt});
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(second)));
    ASSERT_TRUE(context.define_instruction(std::move(third)));
    ASSERT_TRUE(context.define_instruction(std::move(fourth)));
    ASSERT_TRUE(context.create_function(first_address));
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{first_address});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [](const ConstantFact& fact) { return fact.value == 10; }));
    EXPECT_TRUE(
        std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [](const ConstantFact& fact) {
            return fact.location.offset == 8 && fact.value == ~std::uint64_t{0x0f};
        }));
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [](const ConstantFact& fact) { return fact.location.offset == 16 && fact.value == 0; }));
}

/// Verifies an unknown write clears a prior register fact instead of allowing
/// a stale value to produce a false downstream constant.
TEST(AnalyzerPipelineTest, UnknownWriteInvalidatesPreviousConstant) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    const auto make_instruction = [](Address address, sleigh_runtime::PcodeOp operation) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
        instruction.pcode.push_back(std::move(operation));
        return instruction;
    };
    ASSERT_TRUE(context.define_instruction(
        make_instruction(entry, sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy,
                                                        sleigh_runtime::Varnode{"register", 0, 8},
                                                        {sleigh_runtime::Varnode{"const", 7, 8}},
                                                        std::nullopt})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 1U,
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_div,
                                sleigh_runtime::Varnode{"register", 0, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 0, 8}},
                                std::nullopt})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 2U,
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add,
                                sleigh_runtime::Varnode{"register", 8, 8},
                                {sleigh_runtime::Varnode{"register", 0, 8}, sleigh_runtime::Varnode{"const", 1, 8}},
                                std::nullopt})));
    ASSERT_TRUE(context.create_function(entry));
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{entry});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(
        std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
            return fact.instruction == entry && fact.location.offset == 0 && fact.value == 7;
        }));
    EXPECT_FALSE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                             [](const ConstantFact& fact) { return fact.location.offset == 8 && fact.value == 8; }));
}

/// Verifies a code-added event propagates constants only through the function that owns its address. The second
/// function is deliberately valid and has a different constant so this assertion catches accidental whole-program
/// rescans while preserving positive propagation evidence for the changed function.
TEST(ConstantPropagationAnalyzer, LimitsCodeAddedEventsToTheirOwningFunction) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    context.options().constant_propagation = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address selected_entry = executable->start + 0x200U;
    const Address unrelated_entry = executable->start + 0x400U;
    /// Builds a terminal one-instruction function body with one known output fact for scope verification.
    /// @param address Entry address of the synthetic instruction in the fixture's executable region.
    /// @param value Constant written to the output register, distinct between the selected and unrelated functions.
    /// @return One instruction whose p-code exposes the requested constant to the analyzer.
    const auto make_constant_instruction = [](Address address, std::uint64_t value) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
        instruction.pcode.push_back(sleigh_runtime::PcodeOp{
            sleigh_runtime::PcodeOpcode::copy,
            sleigh_runtime::Varnode{"register", 0, 8},
            {sleigh_runtime::Varnode{"const", value, 8}},
            std::nullopt});
        return instruction;
    };
    ASSERT_TRUE(context.define_instruction(make_constant_instruction(selected_entry, 0x31U)));
    ASSERT_TRUE(context.define_instruction(make_constant_instruction(unrelated_entry, 0x72U)));
    ASSERT_TRUE(context.create_function(selected_entry));
    ASSERT_TRUE(context.create_function(unrelated_entry));

    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array<AnalysisEvent, 1> changed_code{
        AnalysisEvent{.kind = EventKind::code_added, .addresses = {selected_entry}}};
    analyzer.analyze(context, changed_code, cancellation);

    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                            [&](const ConstantFact& fact) {
                                return fact.function_entry == selected_entry && fact.value == 0x31U;
                            }));
    EXPECT_FALSE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(),
                             [&](const ConstantFact& fact) { return fact.function_entry == unrelated_entry; }));
}

/// Reproduces Ghidra's stack-preserving XCHG p-code sequence and verifies a computed tail-jump is materialized.
/// The CALLOTHER lock markers have no output and must preserve RBP; the stack slot then carries the LEA target through
/// RSP adjustments until BRANCHIND consumes it. This catches both call-clobber and symbolic-stack omissions.
TEST(ConstantPropagationAnalyzer, ResolvesIndirectTailJumpThroughCallOtherAndStackSlot) {
    auto context = load_fixture("constant_propagation");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const auto rsp = context.register_storage("RSP");
    const auto rbp = context.register_storage("RBP");
    ASSERT_TRUE(rsp.has_value());
    ASSERT_TRUE(rbp.has_value());

    const Address entry = executable->start + 0x20U;
    const Address target = executable->start + 0x80U;
    ASSERT_TRUE(context.executable_region(target));
    ASSERT_FALSE(context.is_external_iat_address(target));
    /// Builds one hand-authored decoded instruction so the regression can isolate Sleigh p-code state transitions.
    /// @param address Virtual address assigned to this one-byte instruction in the fixture's executable section.
    /// @param operations Ordered p-code operations whose register, stack, and flow semantics are under test.
    /// @param flow Instruction-level flow category and fallthrough contract consumed by function-body construction.
    /// @return A decoded instruction record ready for insertion into AnalysisContext.
    const auto make_instruction = [](Address address, std::vector<sleigh_runtime::PcodeOp> operations,
                                     sleigh_runtime::FlowInfo flow) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = std::move(flow);
        instruction.pcode = std::move(operations);
        return instruction;
    };

    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry, {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rbp,
                                        {sleigh_runtime::Varnode{"const", target, 8U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode old_register{"unique", 0x100U, 8U};
    const sleigh_runtime::Varnode exchanged_register{"unique", 0x108U, 8U};
    const sleigh_runtime::Varnode exchange_target{"unique", 0x110U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 1U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::call_other, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x11U, 4U}}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, old_register,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, *rsp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, exchanged_register, {old_register}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, exchange_target, {*rbp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::store, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, *rsp, exchange_target},
                                 std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rbp, {exchanged_register}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::call_other, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0x12U, 4U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode adjusted_stack{"unique", 0x118U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 2U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add, adjusted_stack,
                                 {sleigh_runtime::Varnode{"const", 8U, 8U}, *rsp}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, *rsp, {adjusted_stack}, std::nullopt}},
        {sleigh_runtime::FlowKind::none, std::nullopt, true, false})));
    const sleigh_runtime::Varnode jump_slot{"unique", 0x120U, 8U};
    const sleigh_runtime::Varnode jump_target{"unique", 0x128U, 8U};
    ASSERT_TRUE(context.define_instruction(make_instruction(
        entry + 3U,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::int_add, jump_slot,
                                 {sleigh_runtime::Varnode{"const", std::uint64_t{0xfffffffffffffff8ULL}, 8U}, *rsp},
                                 std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::load, jump_target,
                                 {sleigh_runtime::Varnode{"const", 0x1B1U, 4U}, jump_slot}, std::nullopt},
         sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::branch_ind, std::nullopt, {jump_target}, std::nullopt}},
        {sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, false})));
    ASSERT_TRUE(context.define_instruction(make_instruction(
        target,
        {sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::return_op, std::nullopt,
                                 {sleigh_runtime::Varnode{"const", 0U, 8U}}, std::nullopt}},
        {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true})));
    ASSERT_TRUE(context.create_function(entry));
    ASSERT_TRUE(context.create_function(target));

    context.options().constant_propagation = true;
    ConstantPropagationAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
        return fact.instruction == entry + 1U && fact.value == target;
    }));
    EXPECT_TRUE(std::any_of(context.constant_facts().begin(), context.constant_facts().end(), [&](const ConstantFact& fact) {
        return fact.instruction == entry + 3U && fact.value == target;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == entry + 3U && reference.target == target &&
               reference.kind == ReferenceKind::computed_jump;
    }));
}

} // namespace
} // namespace recode::analyzer::tests
