module;

#include <gtest/gtest.h>

// Module purpose: This module checks Windows resource reference creation against exact source and payload addresses
// recorded by Ghidra. Its PE fixture includes unrelated constants so the analyzer must select the configured API
// argument instead of scanning nearby values.
export module windows_resource_reference_tests;

import analyzer_disassemble_entry_points;
import analyzer_reference;
import analyzer_windows_resource_reference;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies each LoadStringW call uses its second argument and targets Ghidra's UTF-16 payload address.
TEST(WindowsResourceReferenceAnalyzerTest, ResolvesStringTableReferences) {
    auto context = load_fixture("windows_resource_reference");
    context.options().seed_provider_functions = false;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    CancellationToken cancellation;
    ReferenceAnalyzer references;
    references.analyze(context, {}, cancellation);
    // The fact carries a valid ID but belongs to unrelated R10 storage near the first call.
    // The old function-wide scan consumed it before checking the actual API argument in RDX.
    ASSERT_TRUE(context.add_constant_fact(
        ConstantFact{0x14000102bULL, sleigh_runtime::Varnode{"register", 0x90U, 4U}, 102U, true, 0x140001000ULL}));
    WindowsResourceReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto resource_references =
        std::count_if(context.references().begin(), context.references().end(), [](const Reference& reference) {
            return reference.kind == ReferenceKind::data && reference.analysis_source &&
                   ((reference.source == 0x14000102cULL && reference.target == 0x1400051daULL) ||
                    (reference.source == 0x14000104aULL && reference.target == 0x140005212ULL));
        });
    EXPECT_EQ(resource_references, 2U);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.source == 0x14000102cULL && reference.target == 0x1400051daULL;
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.source == 0x14000104aULL && reference.target == 0x140005212ULL;
    }));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.analysis_source && reference.target == 0x1400051d8ULL;
    }));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return (reference.source == 0x14000102cULL && reference.target == 0x140005212ULL) ||
               (reference.source == 0x14000104aULL && reference.target == 0x1400051daULL);
    }));
}

/// Verifies immediate arithmetic and straight-line copies recover an API resource ID while a control-flow join blocks
/// guessing.
TEST(WindowsResourceReferenceAnalyzerTest, FollowsRegisterCopiesAndStopsAtBranches) {
    auto context = load_fixture("windows_resource_reference");
    context.options().seed_provider_functions = false;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    const auto api =
        std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                     [](const ExternalSymbol& symbol) { return symbol.name.find("LoadStringW") != std::string::npos; });
    ASSERT_NE(api, context.external_symbols().end());
    ASSERT_FALSE(context.instructions().empty());
    Address cursor = context.instructions().rbegin()->first + 0x10U;
    const auto executable = std::find_if(context.image().memory_regions().begin(),
                                         context.image().memory_regions().end(), [&](const pe::MemoryRegion& region) {
                                             return region.executable && cursor >= region.start &&
                                                    cursor - region.start < region.size &&
                                                    region.size - (cursor - region.start) >= 0x20U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    // The first call's second argument is computed in EAX and copied into EDX; 32-bit writes zero-extend on x64.
    sleigh_runtime::Instruction load_id;
    load_id.address = cursor;
    load_id.length = 2U;
    load_id.mnemonic = "MOV";
    load_id.assembly = "mov eax, 100";
    load_id.operands = {{"eax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                        {"100", sleigh_runtime::OperandKind::immediate, 100U}};
    ASSERT_TRUE(context.define_instruction(std::move(load_id)));
    sleigh_runtime::Instruction adjust_id;
    adjust_id.address = cursor + 2U;
    adjust_id.length = 2U;
    adjust_id.mnemonic = "ADD";
    adjust_id.assembly = "add eax, 2";
    adjust_id.operands = {{"eax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                          {"2", sleigh_runtime::OperandKind::immediate, 2U}};
    ASSERT_TRUE(context.define_instruction(std::move(adjust_id)));
    sleigh_runtime::Instruction reduce_id;
    reduce_id.address = cursor + 4U;
    reduce_id.length = 2U;
    reduce_id.mnemonic = "SUB";
    reduce_id.assembly = "sub eax, 1";
    reduce_id.operands = {{"eax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                          {"1", sleigh_runtime::OperandKind::immediate, 1U}};
    ASSERT_TRUE(context.define_instruction(std::move(reduce_id)));
    sleigh_runtime::Instruction copy_id;
    copy_id.address = cursor + 6U;
    copy_id.length = 2U;
    copy_id.mnemonic = "MOV";
    copy_id.assembly = "mov edx, eax";
    copy_id.operands = {{"edx", sleigh_runtime::OperandKind::register_value, std::nullopt},
                        {"eax", sleigh_runtime::OperandKind::register_value, std::nullopt}};
    ASSERT_TRUE(context.define_instruction(std::move(copy_id)));
    sleigh_runtime::Instruction copied_call;
    copied_call.address = cursor + 8U;
    copied_call.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(copied_call)));
    ASSERT_TRUE(context.add_reference(Reference{cursor + 8U, api->iat_address, ReferenceKind::external, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));

    // The second call has the same apparent value, but an intervening branch makes the prior definition ambiguous.
    cursor += 12U;
    sleigh_runtime::Instruction load_other_id;
    load_other_id.address = cursor;
    load_other_id.length = 2U;
    load_other_id.mnemonic = "MOV";
    load_other_id.assembly = "mov eax, 102";
    load_other_id.operands = {{"eax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                              {"102", sleigh_runtime::OperandKind::immediate, 102U}};
    ASSERT_TRUE(context.define_instruction(std::move(load_other_id)));
    sleigh_runtime::Instruction branch;
    branch.address = cursor + 2U;
    branch.length = 2U;
    branch.flow.kind = sleigh_runtime::FlowKind::conditional_branch;
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    sleigh_runtime::Instruction copy_other_id;
    copy_other_id.address = cursor + 4U;
    copy_other_id.length = 2U;
    copy_other_id.mnemonic = "MOV";
    copy_other_id.assembly = "mov edx, eax";
    copy_other_id.operands = {{"edx", sleigh_runtime::OperandKind::register_value, std::nullopt},
                              {"eax", sleigh_runtime::OperandKind::register_value, std::nullopt}};
    ASSERT_TRUE(context.define_instruction(std::move(copy_other_id)));
    sleigh_runtime::Instruction joined_call;
    joined_call.address = cursor + 6U;
    joined_call.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(joined_call)));
    ASSERT_TRUE(context.add_reference(Reference{cursor + 6U, api->iat_address, ReferenceKind::external, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));

    CancellationToken cancellation;
    WindowsResourceReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == cursor - 4U && reference.target == 0x1400051daULL &&
               reference.kind == ReferenceKind::data;
    }));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == cursor + 6U && reference.kind == ReferenceKind::data;
    }));
}

/// Verifies the one-time analyzer remains disabled when its option is false.
TEST(WindowsResourceReferenceAnalyzerTest, HonorsDisableOption) {
    auto context = load_fixture("windows_resource_reference");
    context.options().windows_resource_reference = false;
    CancellationToken cancellation;
    WindowsResourceReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.references().empty());
}

} // namespace
} // namespace recode::analyzer::tests
