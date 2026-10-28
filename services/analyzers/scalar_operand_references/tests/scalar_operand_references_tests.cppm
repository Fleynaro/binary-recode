// Module purpose: Verifies scalar operand references preserve mapping, offcut, duplicate, and analyzer-event contracts.
// Fixture-backed cases exercise the production analyzer pipeline while synthetic records isolate edge conditions
// that are difficult to produce from ordinary non-overlapping disassembly.
module;

#include <gtest/gtest.h>

export module scalar_operand_references_tests;

import analyzer_constant_propagation;
import analyzer_disassemble_entry_points;
import analyzer_scalar_operand_references;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies scalar and p-code reference analyzers retain both positive and negative controls.
TEST(AnalyzerPipelineTest, ScalarReferencesOnlyUseMappedLargeValues) {
    auto context = load_fixture("scalar_operand_references");
    auto& options = context.options();
    options.disassemble_entry_points = true;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ScalarOperandReferencesAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    const auto scalar =
        std::count_if(context.references().begin(), context.references().end(),
                      [](const Reference& reference) { return reference.kind == ReferenceKind::scalar; });
    EXPECT_EQ(scalar, 3);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::scalar && reference.source == 0x140001000 &&
               reference.target == 0x140003000 && reference.operand_index == 1U;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::scalar && reference.source == 0x140001014 &&
               reference.target == 0x140001000 && reference.operand_index == 1U;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::scalar && reference.source == 0x140001040 &&
               reference.target == 0x140002000 && reference.operand_index == 1U;
    }));
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.kind == ReferenceKind::scalar &&
               (reference.source == 0x140001028 || reference.source == 0x140001034 || reference.source == 0x140001054 ||
                reference.source == 0x1400010D3);
    }));
}

/// Verifies a small scalar that only becomes mapped after PE RVA rebasing is not treated as a Ghidra address.
TEST(ScalarOperandReferencesIntegrationTest, DoesNotRebaseUnrelocatedScalarAsPeRva) {
    // The shared PE maps RVA 0xCCCC at image-base + 0xCCCC, but Ghidra's scalar analyzer tries scalar 0xCCCC as an
    // address in each program address space and does not invent an image-relative relocation.
    const auto image_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    auto context = AnalysisContext(std::move(*image), "x86-64.sla");
    context.options() = {};
    context.options().scalar_operand_references = true;
    constexpr std::uint64_t scalar = 0xCCCCU;
    const auto rebased_target = context.image().rva_to_va(static_cast<pe::Rva>(scalar));
    ASSERT_TRUE(rebased_target.has_value());
    ASSERT_TRUE(context.image().find_memory_region(*rebased_target));
    EXPECT_FALSE(context.image().find_memory_region(scalar));

    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start + 0x300U;
    instruction.length = 1U;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"0xcccc", sleigh_runtime::OperandKind::immediate, scalar});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ScalarOperandReferencesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == executable->start + 0x300U && reference.target == *rebased_target &&
               reference.kind == ReferenceKind::scalar;
    })) << "a raw scalar is only an address if its value maps directly in an address space";
}

/// Verifies any existing relation on an operand suppresses scalar speculation even when its destination differs.
TEST(AnalyzerPipelineTest, PreservesExistingOperandReference) {
    auto context = load_fixture("scalar_operand_references");
    context.options() = {};
    context.options().scalar_operand_references = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x300U;
    constexpr Address existing_target = 0x140002000ULL;
    constexpr Address scalar_target = 0x140003000ULL;
    ASSERT_TRUE(context.image().find_memory_region(existing_target));
    ASSERT_TRUE(context.image().find_memory_region(scalar_target));
    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 1;
    instruction.operands.push_back(
        sleigh_runtime::Operand{"0x140003000", sleigh_runtime::OperandKind::immediate, scalar_target});
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.add_reference(
        Reference{source, existing_target, ReferenceKind::data, 0, std::nullopt, FlowOverride::none, false}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ScalarOperandReferencesAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{source});
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == scalar_target &&
               reference.kind == ReferenceKind::scalar;
    })) << "Ghidra suppresses scalar speculation whenever the operand already has any reference";
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == existing_target &&
               reference.kind == ReferenceKind::data && reference.operand_index == 0U;
    })) << "the existing different-target operand reference remains intact";
}

/// Verifies a scalar target remains rejected when a synthetic overlapping code unit covers its exact instruction start.
TEST(AnalyzerPipelineTest, RejectsTargetCoveredByEarlierOverlappingInstruction) {
    auto context = load_fixture("scalar_operand_references");
    context.options() = {};
    context.options().scalar_operand_references = true;
    constexpr Address target = 0x140003000ULL;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_TRUE(context.image().find_memory_region(target));

    // define_instruction is also used by adapters and tests; unlike ordinary disassembly it can represent overlapping
    // code units, so offcut acceleration must retain the old search's any-containing-record result.
    sleigh_runtime::Instruction overlapping;
    overlapping.address = target - 2U;
    overlapping.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(overlapping)));
    sleigh_runtime::Instruction exact_target;
    exact_target.address = target;
    exact_target.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(exact_target)));

    const Address source = executable->start + 0x300U;
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 1U;
    source_instruction.operands.push_back(
        sleigh_runtime::Operand{"0x140003000", sleigh_runtime::OperandKind::immediate, target});
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));

    ScalarOperandReferencesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.kind == ReferenceKind::scalar;
    }));
}

/// Verifies the analyzer processes only instructions named by each code-added batch.
TEST(ScalarOperandReferencesIntegrationTest, HonorsCodeAddedEventScope)
{
    auto context = load_fixture("scalar_operand_references");
    context.options() = {};
    context.options().scalar_operand_references = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    constexpr Address target = 0x140003000ULL;
    ASSERT_TRUE(context.image().find_memory_region(target));
    const Address source = executable->start + 0x300U;
    const Address unrelated_source = executable->start + 0x320U;
    for (const Address address : {source, unrelated_source}) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.operands.push_back(
            sleigh_runtime::Operand{"0x140003000", sleigh_runtime::OperandKind::immediate, target});
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    }

    ScalarOperandReferencesAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array unrelated_event{AnalysisEvent{EventKind::code_added, {unrelated_source}}};
    analyzer.analyze(context, unrelated_event, cancellation);
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(),
                             [source](const Reference& reference) { return reference.source == source; }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                           [unrelated_source](const Reference& reference) {
                               return reference.source == unrelated_source && reference.kind == ReferenceKind::scalar;
                           }));

    const std::array changed_event{AnalysisEvent{EventKind::code_added, {source}}};
    analyzer.analyze(context, changed_event, cancellation);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(),
                            [source](const Reference& reference) {
                                return reference.source == source && reference.kind == ReferenceKind::scalar;
                            }));
}
} // namespace
} // namespace recode::analyzer::tests
