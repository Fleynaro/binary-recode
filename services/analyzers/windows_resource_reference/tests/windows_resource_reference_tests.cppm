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

    std::string call_diagnostics;
    for (const auto& [address, record] : context.instructions()) {
        if (record.instruction.flow.kind == sleigh_runtime::FlowKind::indirect_call) {
            call_diagnostics += std::format(" call=0x{:X}/asm={} ", address, record.instruction.assembly);
        }
    }
    for (const auto& reference : context.references()) {
        call_diagnostics += std::format(" ref=0x{:X}->0x{:X}/kind={}/access={} ", reference.source,
                                        reference.target, static_cast<unsigned>(reference.kind),
                                        static_cast<unsigned>(reference.access));
    }

    const auto resource_references =
        std::count_if(context.references().begin(), context.references().end(), [](const Reference& reference) {
            return reference.kind == ReferenceKind::data && reference.analysis_source &&
                   ((reference.source == 0x14000102cULL && reference.target == 0x1400051daULL) ||
                    (reference.source == 0x14000104aULL && reference.target == 0x140005212ULL));
        });
    EXPECT_EQ(resource_references, 2U) << call_diagnostics;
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

/// Verifies the analyzer evaluates MSVC's x64 LEA resource-ID form and preserves full-width values across arithmetic.
TEST(WindowsResourceReferenceAnalyzerTest, FollowsLeaResourceIdsWithoutTruncatingFullWidthBases) {
    auto context = load_fixture("windows_resource_reference");
    context.options().seed_provider_functions = false;
    context.options().create_analysis_bookmarks = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    const auto api =
        std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                     [](const ExternalSymbol& symbol) { return symbol.name.find("LoadStringW") != std::string::npos; });
    ASSERT_NE(api, context.external_symbols().end());

    Address cursor = context.instructions().rbegin()->first + 0x10U;
    const auto executable = std::find_if(context.image().memory_regions().begin(),
                                         context.image().memory_regions().end(), [&](const pe::MemoryRegion& region) {
                                             return region.executable && cursor >= region.start &&
                                                    cursor - region.start < region.size &&
                                                    region.size - (cursor - region.start) >= 0x40U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    // The aggregate fixture uses this R9-based LEA form, whose 32-bit destination zero-extends the resource ID.
    sleigh_runtime::Instruction load_base;
    load_base.address = cursor;
    load_base.length = 2U;
    load_base.mnemonic = "MOV";
    load_base.assembly = "mov r9d, 0x40";
    load_base.operands = {{"r9d", sleigh_runtime::OperandKind::register_value, std::nullopt},
                          {"0x40", sleigh_runtime::OperandKind::immediate, 0x40U}};
    ASSERT_TRUE(context.define_instruction(std::move(load_base)));
    sleigh_runtime::Instruction calculate_id;
    calculate_id.address = cursor + 2U;
    calculate_id.length = 4U;
    calculate_id.mnemonic = "LEA";
    calculate_id.assembly = "lea edx, [r9 + 0x25]";
    calculate_id.operands = {{"edx", sleigh_runtime::OperandKind::register_value, std::nullopt},
                             {"[r9 + 0x25]", sleigh_runtime::OperandKind::memory, std::nullopt}};
    ASSERT_TRUE(context.define_instruction(std::move(calculate_id)));
    sleigh_runtime::Instruction lea_call;
    lea_call.address = cursor + 6U;
    lea_call.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(lea_call)));
    ASSERT_TRUE(context.add_reference(Reference{cursor + 6U, api->iat_address, ReferenceKind::external, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));

    // A later 64-bit computation must not alias the low resource ID after full-width arithmetic.
    sleigh_runtime::Instruction load_wide_base;
    load_wide_base.address = cursor + 8U;
    load_wide_base.length = 10U;
    load_wide_base.mnemonic = "MOV";
    load_wide_base.assembly = "mov rax, 0x100000000";
    load_wide_base.operands = {{"rax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                               {"0x100000000", sleigh_runtime::OperandKind::immediate, 0x1'0000'0000ULL}};
    ASSERT_TRUE(context.define_instruction(std::move(load_wide_base)));
    sleigh_runtime::Instruction add_wide_id;
    add_wide_id.address = cursor + 18U;
    add_wide_id.length = 4U;
    add_wide_id.mnemonic = "ADD";
    add_wide_id.assembly = "add rax, 0x65";
    add_wide_id.operands = {{"rax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                            {"0x65", sleigh_runtime::OperandKind::immediate, 0x65U}};
    ASSERT_TRUE(context.define_instruction(std::move(add_wide_id)));
    sleigh_runtime::Instruction copy_wide_id;
    copy_wide_id.address = cursor + 22U;
    copy_wide_id.length = 3U;
    copy_wide_id.mnemonic = "MOV";
    copy_wide_id.assembly = "mov rdx, rax";
    copy_wide_id.operands = {{"rdx", sleigh_runtime::OperandKind::register_value, std::nullopt},
                             {"rax", sleigh_runtime::OperandKind::register_value, std::nullopt}};
    ASSERT_TRUE(context.define_instruction(std::move(copy_wide_id)));
    sleigh_runtime::Instruction wide_call;
    wide_call.address = cursor + 25U;
    wide_call.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(wide_call)));
    ASSERT_TRUE(context.add_reference(Reference{cursor + 25U, api->iat_address, ReferenceKind::external, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));

    // Reading EAX after a wide RAX write must retain only the low dword before passing the ID in EDX.
    sleigh_runtime::Instruction load_wide_source;
    load_wide_source.address = cursor + 28U;
    load_wide_source.length = 10U;
    load_wide_source.mnemonic = "MOV";
    load_wide_source.assembly = "mov rax, 0x100000065";
    load_wide_source.operands = {{"rax", sleigh_runtime::OperandKind::register_value, std::nullopt},
                                 {"0x100000065", sleigh_runtime::OperandKind::immediate, 0x1'0000'0065ULL}};
    ASSERT_TRUE(context.define_instruction(std::move(load_wide_source)));
    sleigh_runtime::Instruction copy_low_dword;
    copy_low_dword.address = cursor + 38U;
    copy_low_dword.length = 2U;
    copy_low_dword.mnemonic = "MOV";
    copy_low_dword.assembly = "mov edx, eax";
    copy_low_dword.operands = {{"edx", sleigh_runtime::OperandKind::register_value, std::nullopt},
                               {"eax", sleigh_runtime::OperandKind::register_value, std::nullopt}};
    ASSERT_TRUE(context.define_instruction(std::move(copy_low_dword)));
    sleigh_runtime::Instruction narrow_call;
    narrow_call.address = cursor + 40U;
    narrow_call.length = 1U;
    ASSERT_TRUE(context.define_instruction(std::move(narrow_call)));
    ASSERT_TRUE(context.add_reference(Reference{cursor + 40U, api->iat_address, ReferenceKind::external, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));

    CancellationToken cancellation;
    WindowsResourceReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == cursor + 6U && reference.target == 0x1400051daULL &&
               reference.kind == ReferenceKind::data && reference.analysis_source;
    }));
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == cursor + 25U && reference.kind == ReferenceKind::data && reference.analysis_source;
    }));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == cursor + 6U && bookmark.category == "WindowsResourceReference";
    }));
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == cursor + 25U && bookmark.category == "WindowsResourceReference";
    }));
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == cursor + 40U && reference.target == 0x1400051daULL &&
               reference.kind == ReferenceKind::data && reference.analysis_source;
    }));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == cursor + 40U && bookmark.category == "WindowsResourceReference";
    }));
}

/// Verifies the one-time analyzer remains disabled when its option is false.
TEST(WindowsResourceReferenceAnalyzerTest, HonorsDisableOption) {
    auto context = load_fixture("windows_resource_reference");
    // PE import setup can seed references before this one-time analyzer runs, so the disabled contract is no mutation.
    const auto initial_reference_count = context.references().size();
    context.options().windows_resource_reference = false;
    CancellationToken cancellation;
    WindowsResourceReferenceAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_EQ(context.references().size(), initial_reference_count);
}

} // namespace
} // namespace recode::analyzer::tests
