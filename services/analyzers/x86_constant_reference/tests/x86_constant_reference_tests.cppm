module;

#include <gtest/gtest.h>

export module x86_constant_reference_tests;

import analyzer_test_support;
import analyzer_types;
import analyzer_x86_constant_reference;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies an LEA immediate becomes one DATA reference at the mapped image address.
TEST(X86ConstantReferenceAnalyzerTest, AddsLeaDataReference) {
    auto context = load_fixture("x86_constant_reference");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address instruction_address = executable->start;
    sleigh_runtime::Instruction instruction;
    instruction.address = instruction_address;
    instruction.length = 7;
    instruction.mnemonic = "LEA";
    instruction.operands = {{"rax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                            {"[0x3000]", sleigh_runtime::OperandKind::address, 0x3000U}};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    CancellationToken cancellation;
    X86ConstantReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_EQ(context.references().size(), 1U);
    EXPECT_EQ(context.references().front().source, instruction_address);
    EXPECT_EQ(context.references().front().target, context.image().optional_header().image_base + 0x3000U);
    EXPECT_EQ(context.references().front().kind, ReferenceKind::data);
}

/// Verifies small constants and non-LEA instructions are rejected without observable references.
TEST(X86ConstantReferenceAnalyzerTest, RejectsNonPointerCandidates) {
    auto context = load_fixture("x86_constant_reference");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start;
    instruction.length = 1;
    instruction.mnemonic = "MOV";
    instruction.operands = {{"eax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                            {"1", sleigh_runtime::OperandKind::immediate, 1U}};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    CancellationToken cancellation;
    X86ConstantReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.references().empty());
}

/// Verifies indexed fact lookup preserves reverse-append selection while excluding unstable and future facts.
TEST(X86ConstantReferenceAnalyzerTest, SelectsLatestEligibleStableRegisterFactByOriginalAppendOrder) {
    auto context = load_fixture("x86_constant_reference");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address instruction_address = executable->start + 0x30U;
    const Address earlier_fact_value = executable->start + 0x80U;
    const Address latest_eligible_fact_value = executable->start + 0x90U;
    const sleigh_runtime::Varnode output_register{"register", 0x10U, 8U};

    sleigh_runtime::Instruction instruction;
    instruction.address = instruction_address;
    instruction.length = 7U;
    instruction.mnemonic = "lea";
    instruction.operands = {{"rax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                            {"[0x3000]", sleigh_runtime::OperandKind::address, 0x3000U}};
    instruction.pcode.push_back(
        sleigh_runtime::PcodeOp{sleigh_runtime::PcodeOpcode::copy, output_register, {}});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    // The older appended observation has a later machine address, proving address order cannot replace append order.
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{instruction_address - 0x10U, output_register, earlier_fact_value, true, instruction_address}));
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{instruction_address - 0x20U, output_register, latest_eligible_fact_value, true,
                     instruction_address}));
    // An unstable observation is ignored even though its instruction precedes the LEA.
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{instruction_address - 0x25U, output_register, executable->start + 0xA0U, false,
                     instruction_address}));
    // The newest appended stable observation is ineligible because it comes after this LEA in instruction order.
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{instruction_address + 0x10U, output_register, executable->start + 0xA8U, true,
                     instruction_address}));

    CancellationToken cancellation;
    X86ConstantReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_EQ(context.references().size(), 1U);
    EXPECT_EQ(context.references().front().target, latest_eligible_fact_value);
}

} // namespace
} // namespace recode::analyzer::tests
