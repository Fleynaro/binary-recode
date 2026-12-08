// Module purpose: Covers deterministic, compileability-first MASM rendering from bounded analysis snapshots.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.masm_materialization;

import recode.core;
import recode.source_materialization.masm;
import recode.source_materialization.masm.data_sections;
import recode.source_materialization.msvc_name_mangler;
import std;

namespace recode::services::source_materialization::tests {
namespace masm = recode::source_materialization::masm;

namespace {

[[nodiscard]] masm::Input mixed_input() {
    masm::Input input;
    input.implementation_relative_path = "functions/alpha/alpha.cpp";
    masm::Function function;
    function.entity_id = "fn.alpha";
    function.display_name = "alpha";
    function.msvc_link_name = "?alpha@@YAHXZ";
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions.push_back(
        {entry, {0xB8U, 0x2AU, 0x00U, 0x00U, 0x00U}, "MOV EAX, 2Ah", std::nullopt, {}});
    function.instructions.push_back(
        {core::Address{entry.space, 0x140001005U}, {0x74U, 0xF9U}, "JZ 140001000h", entry, {}});
    function.instructions.push_back(
        {core::Address{entry.space, 0x140001007U}, {0xE8U, 0x00U, 0x00U, 0x00U, 0x00U}, "CALL 140001100h",
         std::nullopt,
         {{core::Address{entry.space, 0x140001100U}, masm::ReferenceKind::function, "ns::beta", "?beta@@YAXXZ"}}});
    function.instructions.push_back(
        {core::Address{entry.space, 0x14000100CU}, {0x8BU, 0x0DU, 0x00U, 0x00U, 0x00U, 0x00U},
         "MOV ECX, DWORD PTR [140003000h]", std::nullopt,
         {{core::Address{entry.space, 0x140003000U}, masm::ReferenceKind::global, "ns::g_health", "?g_health@@3HA"}}});
    function.instructions.push_back(
        {core::Address{entry.space, 0x140001012U}, {0xC3U}, "RET", std::nullopt, {}});
    input.functions.push_back(std::move(function));

    return input;
}

TEST(MasmMaterialization, ConvertsCapturedListingRowsAndIndexesInstructions) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address local_target{entry.space, entry.offset + 2U};
    const core::Address outside_target{entry.space, entry.offset + 0x100U};
    core::FunctionSnapshot selected;
    selected.key = core::FunctionKey{core::EntityId{"fn.capture"}, entry};
    selected.body.add({entry, local_target});

    masm::Input input;
    input.implementation_relative_path = "functions/capture.cpp";
    masm::Function function;
    function.entity_id = "fn.capture";
    input.functions.push_back(std::move(function));
    masm::InstructionLocationIndex locations;
    std::vector<core::Address> reference_addresses;
    const masm::MaterializationService service;

    core::contracts::ListingQueryRecord prefixed;
    prefixed.instruction.key.address = entry;
    prefixed.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    prefixed.instruction.mnemonic = "MOV";
    prefixed.instruction.assembly = "EAX, 1";
    prefixed.instruction.flow.target = local_target;
    const auto first = service.append_listing_instruction(
        input, std::array{selected}, 0U, prefixed, locations, reference_addresses);
    ASSERT_TRUE(first) << first.error().message;

    core::contracts::ListingQueryRecord already_prefixed;
    already_prefixed.instruction.key.address = local_target;
    already_prefixed.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    already_prefixed.instruction.mnemonic = "MOV";
    already_prefixed.instruction.assembly = "mov ECX, 2";
    already_prefixed.instruction.flow.target = outside_target;
    const auto second = service.append_listing_instruction(
        input, std::array{selected}, 0U, already_prefixed, locations, reference_addresses);
    ASSERT_TRUE(second) << second.error().message;

    ASSERT_EQ(input.functions.front().instructions.size(), 2U);
    EXPECT_EQ(input.functions.front().instructions[0].assembly, "MOV EAX, 1");
    EXPECT_EQ(input.functions.front().instructions[0].branch_target, local_target);
    EXPECT_EQ(input.functions.front().instructions[1].assembly, "mov ECX, 2");
    EXPECT_FALSE(input.functions.front().instructions[1].branch_target.has_value());
    ASSERT_EQ(locations.size(), 2U);
    EXPECT_EQ(locations.at(entry), (std::vector<std::pair<std::size_t, std::size_t>>{{0U, 0U}}));
    EXPECT_EQ(reference_addresses, (std::vector<core::Address>{entry, local_target}));
}

TEST(MasmMaterializationService, FindsMissingInstructionBytesOnlyInsideOneFunctionBodyRange) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::FunctionSnapshot selected;
    selected.key = core::FunctionKey{core::EntityId{"fn.layout"}, entry};
    selected.body.add({entry, core::Address{entry.space, entry.offset + 5U}});

    masm::Input input;
    input.implementation_relative_path = "functions/layout/layout.cpp";
    masm::Function function;
    function.entity_id = "fn.layout";
    function.instructions = {
        {entry, {0x55U, 0x48U}, "PUSH RBP", std::nullopt, {}},
        {{entry.space, entry.offset + 5U}, {0xC3U}, "RET", std::nullopt, {}},
    };
    input.functions.push_back(std::move(function));

    const auto gaps = masm::MaterializationService::find_instruction_gaps(input, std::array{selected});

    ASSERT_EQ(gaps.size(), 1U);
    EXPECT_EQ(gaps.front().function_index, 0U);
    EXPECT_EQ(gaps.front().start, (core::Address{entry.space, entry.offset + 2U}));
    EXPECT_EQ(gaps.front().end_exclusive, (core::Address{entry.space, entry.offset + 5U}));

    selected.body = {};
    selected.body.add({entry, core::Address{entry.space, entry.offset + 1U}});
    selected.body.add({core::Address{entry.space, entry.offset + 5U},
                       core::Address{entry.space, entry.offset + 5U}});
    EXPECT_TRUE(masm::MaterializationService::find_instruction_gaps(input, std::array{selected}).empty());
}

TEST(MasmMaterializationService, FindsRuntimePaddingAfterSingleCapturedInstruction) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t delta) { return core::Address{entry.space, entry.offset + delta}; };
    core::FunctionSnapshot selected;
    selected.key = core::FunctionKey{core::EntityId{"fn.runtime_padding"}, entry};
    selected.body.add({entry, at(2U)});

    masm::Input input;
    input.implementation_relative_path = "functions/runtime_padding.cpp";
    masm::Function function;
    function.entity_id = "fn.runtime_padding";
    function.instructions = {{entry, {0x48U, 0x89U}, "MOV RAX, RCX", std::nullopt, {}}};
    function.runtime_code_intervals = {{entry, at(3U)}};
    input.functions.push_back(std::move(function));

    const auto gaps = masm::MaterializationService::find_instruction_gaps(input, std::array{selected});

    ASSERT_EQ(gaps.size(), 1U);
    EXPECT_EQ(gaps.front().start, at(2U));
    EXPECT_EQ(gaps.front().end_exclusive, at(3U));
}

TEST(MasmMaterializationService, ExcludesSelectedInlineDataFromRuntimeInstructionGaps) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t delta) { return core::Address{entry.space, entry.offset + delta}; };
    core::FunctionSnapshot selected;
    selected.key = core::FunctionKey{core::EntityId{"fn.inline_data"}, entry};
    selected.body.add({entry, at(4U)});

    masm::Input input;
    masm::Function function;
    function.entity_id = "fn.inline_data";
    function.instructions = {{entry, {0x90U}, "NOP", {}, {}}, {at(4U), {0xC3U}, "RET", {}, {}}};
    function.runtime_code_intervals = {{entry, at(5U)}};
    function.embedded_data = {{at(2U), {0x38U, 0xFFU}}};
    input.functions.push_back(std::move(function));

    const auto gaps = masm::MaterializationService::find_instruction_gaps(input, std::array{selected});

    ASSERT_EQ(gaps.size(), 1U);
    EXPECT_EQ(gaps.front().start, at(1U));
    EXPECT_EQ(gaps.front().end_exclusive, at(2U));
}

TEST(MasmMaterializationService, UsesUnalignedVectorMovesForStackMemoryOperandsOnlyWhenRequested) {
    auto input = mixed_input();
    auto& instructions = input.functions.front().instructions;
    const auto space = instructions.front().address.space;
    instructions.insert(instructions.end() - 1,
        {masm::Instruction{{space, 0x140001012U}, {0x0FU, 0x28U, 0x45U, 0xE0U},
                           "MOVAPS XMM0, XMMWORD PTR [RBP-20h]", std::nullopt, {}},
         masm::Instruction{{space, 0x140001016U}, {0x0FU, 0x28U, 0x57U, 0x20U},
                           "MOVAPS XMM2, XMMWORD PTR [RDI+20h]", std::nullopt, {}},
         masm::Instruction{{space, 0x14000101AU}, {0x0FU, 0x28U, 0xC8U},
                           "MOVAPS XMM1, XMM0", std::nullopt, {}}});
    instructions.back().address.offset = 0x14000101DU;

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("MOVAPS XMM0, XMMWORD PTR [RBP-20h]"), std::string::npos);
    EXPECT_EQ(output->content.find("MOVUPS XMM0"), std::string::npos);
    input.relax_stack_alignment = true;
    const auto relaxed = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(relaxed);
    EXPECT_NE(relaxed->content.find("MOVUPS XMM0, XMMWORD PTR [RBP-20h]"), std::string::npos);
    EXPECT_NE(relaxed->content.find("MOVAPS XMM2, XMMWORD PTR [RDI+20h]"), std::string::npos);
    EXPECT_NE(relaxed->content.find("MOVAPS XMM1, XMM0"), std::string::npos);
}

TEST(MasmMaterializationService, PreservesDecodedByteLengthForNopPadding) {
    struct NopEncoding final {
        std::vector<std::uint8_t> bytes;
        std::string_view assembly;
        std::string_view expected_db;
    };
    const std::array encodings{
        NopEncoding{{0x90U}, "NOP", "DB 90h"},
        NopEncoding{{0x0FU, 0x1FU, 0x00U}, "NOP DWORD PTR [RAX]", "DB 0Fh,1Fh,00h"},
        NopEncoding{{0x0FU, 0x1FU, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U},
                    "NOP DWORD PTR [RAX]", "DB 0Fh,1Fh,80h,00h,00h,00h,00h"},
        NopEncoding{{0x66U, 0x0FU, 0x1FU, 0x84U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U},
                    "NOP WORD PTR [RAX+RAX]", "DB 66h,0Fh,1Fh,84h,00h,00h,00h,00h,00h"},
    };
    const core::AddressSpaceId ram{"ram"};
    const masm::MaterializationService service;

    for (const auto& encoding : encodings) {
        masm::Input input;
        input.implementation_relative_path = "functions/nop_padding/nop_padding.cpp";
        masm::Function function;
        function.entity_id = "fn.nop_padding";
        function.display_name = "nop_padding";
        function.msvc_link_name = "?nop_padding@@YAXXZ";
        const core::Address entry{ram, 0x140001000U};
        function.instructions = {
            {entry, encoding.bytes, std::string{encoding.assembly}, std::nullopt, {}},
            {{ram, entry.offset + encoding.bytes.size()}, {0xC3U}, "RET", std::nullopt, {}},
        };
        input.functions.push_back(std::move(function));

        const auto output = service.materialize(input);

        ASSERT_TRUE(output) << output.error().message;
        EXPECT_NE(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH MACRO"), std::string::npos);
        const auto emitted_nop = output->content.find(encoding.expected_db);
        ASSERT_NE(emitted_nop, std::string::npos) << output->content;
        const auto following_instruction = output->content.find(
            "L_ram_" + std::format("{:x}", entry.offset + encoding.bytes.size()) + ":\nRET", emitted_nop);
        EXPECT_NE(following_instruction, std::string::npos);
        EXPECT_EQ(output->content.find("NOP DWORD PTR"), std::string::npos);
    }
}

TEST(MasmMaterializationService, GuardsAssemblerRelaxationAndRedundantPrefixLengths) {
    auto input = mixed_input();
    auto& function = input.functions.front();
    const auto space = function.instructions.front().address.space;
    function.instructions = {
        {{space, 0x140001000U}, {0x40U, 0x55U}, "PUSH RBP", std::nullopt, {}},
        {{space, 0x140001002U}, {0x0FU, 0x87U, 0x02U, 0x00U, 0x00U, 0x00U}, "JA 140001008h",
         core::Address{space, 0x140001008U}, {}},
        {{space, 0x140001008U}, {0xC3U}, "RET", std::nullopt, {}},
    };

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("PUSH RBP\nRECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001000, 2"),
              std::string::npos);
    EXPECT_NE(output->content.find("JA NEAR PTR L_ram_140001008\n"), std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001002, 6"),
              std::string::npos);
}

TEST(MasmMaterializationService, PreservesNearBranchWidthForCrossFunctionTargets) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address source{ram, 0x140001000U};
    const core::Address conditional_target{ram, 0x140002000U};
    const core::Address jump_target{ram, 0x140003000U};
    masm::Input input;
    input.implementation_relative_path = "functions/branch_widths.cpp";

    masm::Function function;
    function.entity_id = "fn.branch_widths";
    function.display_name = "branch_widths";
    function.msvc_link_name = "?branch_widths@@YAXXZ";
    function.instructions = {
        {source, {0x0FU, 0x85U, 0xFAU, 0x0FU, 0x00U, 0x00U}, "JNZ 140002000h", conditional_target,
         {{conditional_target, masm::ReferenceKind::function, "fn.conditional_target",
           "?conditional_target@@YAXXZ"}}},
        {{ram, source.offset + 6U}, {0xE9U, 0xFAU, 0x1FU, 0x00U, 0x00U}, "JMP 140003000h", jump_target,
         {{jump_target, masm::ReferenceKind::function, "fn.jump_target", "?jump_target@@YAXXZ"}}},
        {{ram, source.offset + 11U}, {0xC3U}, "RET", std::nullopt, {}},
    };
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("JNZ NEAR PTR ?conditional_target@@YAXXZ\n"), std::string::npos);
    EXPECT_NE(output->content.find("JMP NEAR PTR ?jump_target@@YAXXZ\n"), std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001000, 6"),
              std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001006, 5"),
              std::string::npos);
}

TEST(MasmMaterializationService, WidensShortBranchesToSeparatelyLinkedSymbols) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address source{ram, 0x140001000U};
    const core::Address jump_target{ram, 0x140002000U};
    const core::Address conditional_target{ram, 0x140003000U};
    masm::Input input;
    input.implementation_relative_path = "functions/short_external_branches.cpp";

    masm::Function function;
    function.entity_id = "fn.short_external_branches";
    function.display_name = "short_external_branches";
    function.msvc_link_name = "?short_external_branches@@YAXXZ";
    function.instructions = {
        {source, {0xEBU, 0xFEU}, "JMP 140002000h", std::nullopt,
         {{jump_target, masm::ReferenceKind::function, "fn.jump_target", "?jump_target@@YAXXZ"}}},
        {{ram, source.offset + 2U}, {0x75U, 0xFEU}, "JNZ 140003000h", std::nullopt,
         {{conditional_target, masm::ReferenceKind::function, "fn.conditional_target",
           "?conditional_target@@YAXXZ"}}},
        {{ram, source.offset + 4U}, {0xC3U}, "RET", std::nullopt, {}},
    };
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("JMP NEAR PTR ?jump_target@@YAXXZ\n"), std::string::npos);
    EXPECT_NE(output->content.find("JNZ NEAR PTR ?conditional_target@@YAXXZ\n"), std::string::npos);
    EXPECT_EQ(output->widened_branch_count, 2U);
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_TRUE(output->compile_ready);
    input.non_strict_errors = false;
    const auto strict = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(strict);
    EXPECT_FALSE(strict->compile_ready);
    EXPECT_EQ(strict->widened_branch_count, 2U);
    EXPECT_NE(strict->content.find(".ERR <Original short branch widened"), std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001000, 2"),
              std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001002, 2"),
              std::string::npos);
}

TEST(MasmMaterializationService, PreservesExactUnwindOperationBoundariesWithoutPadding) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t delta) { return core::Address{start.space, start.offset + delta}; };
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    input.implementation_relative_path = "functions/unwind_layout.cpp";
    masm::Function function;
    function.entity_id = "fn.unwind";
    function.display_name = "unwind";
    function.msvc_link_name = "?unwind@@YAXXZ";
    function.instructions = {
        {at(0U), {0x40U, 0x53U}, "PUSH RBX", {}, {}},
        {at(2U), {0x48U, 0x83U, 0xECU, 0x20U}, "SUB RSP, 20h", {}, {}},
        {at(6U), {0xC3U}, "RET", {}, {}}};
    function.unwind_layout_constraints = {{start, at(6U), {2U, 6U}}};
    input.functions.push_back(function);
    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    EXPECT_FALSE(output->has_unwind_layout_errors);
    EXPECT_NE(output->content.find("; Unwind-protected instruction encoded from captured bytes: PUSH RBX\nDB 40h,53h\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("; Unwind-protected instruction encoded from captured bytes: SUB RSP, 20h\n"
                                   "DB 48h,83h,0ECh,20h\n"), std::string::npos);
    EXPECT_EQ(output->content.find(".ERRNZ ($ - L_ram_140001000)"), std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001002"), std::string::npos);
    EXPECT_NE(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001006"), std::string::npos);

    input.functions.front().unwind_layout_constraints.front().operation_end_offsets = {3U};
    const auto bad_offset = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(bad_offset);
    EXPECT_TRUE(bad_offset->has_unwind_layout_errors);
    EXPECT_FALSE(bad_offset->compile_ready);
    EXPECT_NE(bad_offset->content.find(".ERR <Unwind layout does not match"), std::string::npos);
}

TEST(MasmMaterializationService, KeepsRelocationBearingUnwindInstructionsSymbolicAndLengthChecked) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address global{start.space, 0x140002000U};
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    input.implementation_relative_path = "functions/unwind_relocation.cpp";
    masm::Function function;
    function.entity_id = "fn.unwind_relocation";
    function.display_name = "unwind_relocation";
    function.msvc_link_name = "?unwind_relocation@@YAXXZ";
    function.instructions = {
        {start, {0x48U, 0x8BU, 0x05U, 0x00U, 0x00U, 0x00U, 0x00U},
         "MOV RAX, QWORD PTR [?global@@3_KA]", {},
         {{global, masm::ReferenceKind::global, "global", "?global@@3_KA"}}},
        {{start.space, start.offset + 7U}, {0xC3U}, "RET", {}, {}}};
    function.unwind_layout_constraints = {{start, {start.space, start.offset + 7U}, {7U}}};
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("MOV RAX, QWORD PTR [?global@@3_KA]"), std::string::npos);
    EXPECT_NE(output->content.find(".ERRNZ ($ - L_ram_140001000) - 7\n"), std::string::npos);
    EXPECT_EQ(output->content.find("Unwind-protected instruction encoded from captured bytes"), std::string::npos);
}

TEST(MasmMaterializationService, PreservesIndirectUnwindControlTransferBytesButKeepsDirectTargetsSymbolic) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t delta) { return core::Address{start.space, start.offset + delta}; };
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    input.implementation_relative_path = "functions/unwind_indirect_control.cpp";
    masm::Function indirect;
    indirect.entity_id = "fn.unwind_indirect";
    indirect.display_name = "unwind_indirect";
    indirect.msvc_link_name = "?unwind_indirect@@YAXXZ";
    indirect.instructions = {
        {start, {0x48U, 0xFFU, 0x20U}, "JMP qword ptr [RAX]", {}, {}},
        {at(3U), {0xC3U}, "RET", {}, {}}};
    indirect.unwind_layout_constraints = {{start, at(3U), {3U}}};
    input.functions.push_back(std::move(indirect));

    masm::Function direct;
    direct.entity_id = "fn.unwind_direct";
    direct.display_name = "unwind_direct";
    direct.msvc_link_name = "?unwind_direct@@YAXXZ";
    direct.instructions = {
        {at(0x10U), {0xE9U, 0x00U, 0x00U, 0x00U, 0x00U}, "JMP 140001015h", at(0x15U),
         {{at(0x15U), masm::ReferenceKind::local_label, {}, {}}}},
        {at(0x15U), {0xC3U}, "RET", {}, {}}};
    direct.unwind_layout_constraints = {{at(0x10U), at(0x15U), {5U}}};
    input.functions.push_back(std::move(direct));

    masm::Function indirect_call;
    indirect_call.entity_id = "fn.unwind_indirect_call";
    indirect_call.display_name = "unwind_indirect_call";
    indirect_call.msvc_link_name = "?unwind_indirect_call@@YAXXZ";
    indirect_call.instructions = {
        {at(0x20U), {0x48U, 0xFFU, 0x10U}, "CALL qword ptr [RAX]", {}, {}},
        {at(0x23U), {0xC3U}, "RET", {}, {}}};
    indirect_call.unwind_layout_constraints = {{at(0x20U), at(0x23U), {3U}}};
    input.functions.push_back(std::move(indirect_call));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("; Unwind-protected instruction encoded from captured bytes: JMP qword ptr [RAX]\n"
                                  "DB 48h,0FFh,20h\n"), std::string::npos);
    EXPECT_NE(output->content.find("JMP NEAR PTR L_ram_140001015\n"), std::string::npos);
    EXPECT_EQ(output->content.find("Unwind-protected instruction encoded from captured bytes: JMP L_ram_140001015"),
              std::string::npos);
    EXPECT_NE(output->content.find("; Unwind-protected instruction encoded from captured bytes: CALL qword ptr [RAX]\n"
                                  "DB 48h,0FFh,10h\n"), std::string::npos);
}

TEST(MasmMaterializationService, DoesNotEmitOriginalUnwindBytesForQualifiedPositionDependentOperands) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto check = [&](std::string assembly, std::vector<std::uint8_t> bytes) {
        SCOPED_TRACE(assembly);
        masm::Input input;
        input.preferred_image_base = 0x140000000U;
        input.implementation_relative_path = "functions/unwind_qualified_operands.cpp";
        masm::Function function;
        function.entity_id = "fn.unwind_qualified";
        function.display_name = "unwind_qualified";
        function.msvc_link_name = "?unwind_qualified@@YAXXZ";
        const core::Address end{start.space, start.offset + bytes.size()};
        function.instructions = {{start, std::move(bytes), std::move(assembly), {}, {}}};
        function.unwind_layout_constraints = {{start, end, {}}};
        input.functions.push_back(std::move(function));
        const auto output = masm::MaterializationService{}.materialize(input);
        ASSERT_TRUE(output);
        EXPECT_EQ(output->content.find("Unwind-protected instruction encoded from captured bytes"), std::string::npos);
        EXPECT_NE(output->content.find(".ERRNZ ($ - L_ram_140001000)"), std::string::npos);
    };
    check("MOV RAX, QWORD PTR [RIP+20h]", {0x48U, 0x8BU, 0x05U, 0x20U, 0U, 0U, 0U});
    check("CALL QWORD PTR [RIP+20h]", {0xFFU, 0x15U, 0x20U, 0U, 0U, 0U});
    check("MOV RAX, QWORD PTR [140002000h]", {0x48U, 0x8BU, 0x05U, 0U, 0U, 0U, 0U});
    check("MOV RAX, 140002000h   ; image address", {0x48U, 0xB8U, 0U, 0x20U, 0U, 0x40U, 1U, 0U, 0U, 0U});
    check("JMPQ 140001010h", {0xE9U, 0x0BU, 0U, 0U, 0U});
}

TEST(MasmMaterializationService, RequiresCompleteRuntimeIntervalEvenWithoutUnwindOperations) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t delta) { return core::Address{entry.space, entry.offset + delta}; };
    masm::Input input;
    input.implementation_relative_path = "functions/runtime_interval.cpp";
    masm::Function function;
    function.entity_id = "fn.interval";
    function.display_name = "interval";
    function.msvc_link_name = "?interval@@YAXXZ";
    // The PE interval starts inside the Listing function and ends before its last instruction.
    // Both boundary labels are representable even when the middle instruction is absent.
    function.instructions = {
        {at(0U), {0x90U}, "NOP", {}, {}},
        {at(1U), {0x90U}, "NOP", {}, {}},
        {at(2U), {0x90U}, "NOP", {}, {}},
        {at(3U), {0x90U}, "NOP", {}, {}},
        {at(4U), {0xC3U}, "RET", {}, {}}};
    function.code_start_boundaries = {at(1U)};
    function.code_end_boundaries = {at(4U)};
    function.runtime_code_intervals = {{at(1U), at(4U)}};
    input.functions.push_back(function);

    const auto complete = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(complete);
    EXPECT_TRUE(complete->compile_ready);
    EXPECT_FALSE(complete->has_unwind_layout_errors);
    EXPECT_NE(complete->content.find(masm::function_code_start_link_name(
        function.msvc_link_name, at(1U)) + "::\n"), std::string::npos);
    EXPECT_NE(complete->content.find(masm::function_code_end_link_name(
        function.msvc_link_name, at(4U)) + "::\n"), std::string::npos);
    EXPECT_EQ(complete->content.find(".ERRNZ ($ - L_ram_140001002) - 1"), std::string::npos);

    // Address membership is identical after a permutation, but the actual emitted code is not.
    std::swap(input.functions.front().instructions[1U], input.functions.front().instructions[2U]);
    const auto reordered = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(reordered);
    EXPECT_TRUE(reordered->has_unwind_layout_errors);
    EXPECT_FALSE(reordered->compile_ready);
    EXPECT_NE(reordered->content.find(".ERR <Runtime-function instructions are not in nonoverlapping emission order"),
              std::string::npos);
    std::swap(input.functions.front().instructions[1U], input.functions.front().instructions[2U]);

    input.functions.front().instructions.erase(input.functions.front().instructions.begin() + 2U);
    const auto incomplete = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(incomplete);
    EXPECT_TRUE(incomplete->has_unwind_layout_errors);
    EXPECT_FALSE(incomplete->compile_ready);
    EXPECT_NE(incomplete->content.find(".ERR <Runtime-function interval is not completely captured"), std::string::npos);
}

TEST(MasmMaterializationService, EmitsSelectedInlineDataAtOriginalRuntimeOffset) {
    auto input = mixed_input();
    auto& function = input.functions.front();
    const auto& last = function.instructions.back();
    const core::Address data_address{last.address.space, last.address.offset + last.bytes.size()};
    const core::Address end{data_address.space, data_address.offset + 4U};
    function.embedded_data = {{data_address, {0x8AU, 0xFEU, 0x1AU, 0x00U}}};
    function.runtime_code_intervals = {{function.instructions.front().address, end}};
    function.code_end_boundaries = {end};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_FALSE(output->has_unwind_layout_errors);
    EXPECT_TRUE(output->compile_ready);
    const auto ret = output->content.find("RET\n");
    const auto data = output->content.find("DB 8Ah,0FEh,1Ah,00h");
    const auto end_symbol = output->content.find(masm::function_code_end_link_name(
        function.msvc_link_name, end) + "::\n");
    EXPECT_NE(ret, std::string::npos);
    EXPECT_NE(data, std::string::npos);
    EXPECT_NE(end_symbol, std::string::npos);
    EXPECT_LT(ret, data);
    EXPECT_LT(data, end_symbol);
    EXPECT_EQ(output->content.find("Runtime-function interval is not completely captured"), std::string::npos);

    function.unwind_layout_constraints = {{function.instructions.front().address, end, {}}};
    const auto invalid_unwind = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(invalid_unwind);
    EXPECT_TRUE(invalid_unwind->has_unwind_layout_errors);
    EXPECT_FALSE(invalid_unwind->compile_ready);
}

TEST(MasmMaterializationService, RejectsBranchGrowthInsideProtectedUnwindRangeEvenInNonStrictMode) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{start.space, 0x140002000U};
    masm::Input input;
    input.implementation_relative_path = "functions/unwind_branch.cpp";
    input.non_strict_errors = true;
    masm::Function function;
    function.entity_id = "fn.unwind";
    function.display_name = "unwind";
    function.msvc_link_name = "?unwind@@YAXXZ";
    function.instructions = {{start, {0xEBU, 0U}, "JMP 140002000h", {},
        {{target, masm::ReferenceKind::function, "target", "?target@@YAXXZ"}}}};
    function.unwind_layout_constraints = {{start, {start.space, start.offset + 2U}, {}}};
    input.functions.push_back(function);
    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    EXPECT_EQ(output->widened_branch_count, 1U);
    EXPECT_TRUE(output->has_unwind_layout_errors);
    EXPECT_FALSE(output->compile_ready);
    EXPECT_NE(output->content.find(".ERR <Branch relaxation changes a protected unwind instruction>"),
              std::string::npos);
}

TEST(MasmMaterializationService, ExportsExclusiveCodeEndAfterRelaxedInstructionBeforeNextProcedure) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address start{ram, 0x140001000U};
    const core::Address end{ram, start.offset + 2U};
    const core::Address external{ram, 0x140002000U};
    masm::Input input;
    input.implementation_relative_path = "functions/code_boundaries.cpp";
    masm::Function first;
    first.entity_id = "fn.first";
    first.display_name = "first";
    first.msvc_link_name = "?first@@YAXXZ";
    first.instructions = {{start, {0xEBU, 0U}, "JMP 140002000h", {},
        {{external, masm::ReferenceKind::function, "external", "?external@@YAXXZ"}}}};
    first.code_end_boundaries = {end};
    first.code_start_boundaries = {start};
    masm::Function second;
    second.entity_id = "fn.second";
    second.display_name = "second";
    second.msvc_link_name = "?second@@YAXXZ";
    second.instructions = {{end, {0xC3U}, "RET", {}, {}}};
    input.functions = {first, second};

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output);
    const auto name = masm::function_code_end_link_name(first.msvc_link_name, end);
    EXPECT_NE(output->content.find("PUBLIC " + name + "\n"), std::string::npos);
    const auto start_name = masm::function_code_start_link_name(first.msvc_link_name, start);
    EXPECT_NE(output->content.find("PUBLIC " + start_name + "\n"), std::string::npos);
    const auto start_label = output->content.find(start_name + "::\n");
    ASSERT_NE(start_label, std::string::npos);
    const auto jump = output->content.find("JMP NEAR PTR ?external@@YAXXZ\n");
    const auto label = output->content.find(name + "::\n");
    const auto next = output->content.find("?second@@YAXXZ PROC");
    ASSERT_NE(jump, std::string::npos);
    ASSERT_NE(label, std::string::npos);
    ASSERT_NE(next, std::string::npos);
    EXPECT_LT(start_label, jump);
    EXPECT_LT(jump, label);
    EXPECT_LT(label, next);
    EXPECT_EQ(output->widened_branch_count, 1U);

    // No actual instruction ends at an interior byte. Do not manufacture a public label.
    input.functions.front().code_end_boundaries = {{ram, start.offset + 1U}};
    const auto missing = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(missing);
    EXPECT_TRUE(missing->has_materialization_errors);
    EXPECT_EQ(missing->content.find("PUBLIC " + masm::function_code_end_link_name(
        first.msvc_link_name, input.functions.front().code_end_boundaries.front())), std::string::npos);
}

TEST(MasmMaterializationService, RelaxesLocalShortBranchesAfterInterveningBranchGrowth) {
    const core::AddressSpaceId ram{"ram"};
    const auto make_nop = [&](std::uint64_t address) {
        return masm::Instruction{{ram, address}, {0x90U}, "NOP", std::nullopt, {}};
    };
    const auto make_input = [&](bool forward_edge) {
        masm::Input input;
        input.implementation_relative_path = "functions/branch_relaxation.cpp";
        masm::Function function;
        function.entity_id = forward_edge ? "fn.forward_relaxation" : "fn.backward_relaxation";
        function.display_name = function.entity_id;
        function.msvc_link_name = forward_edge ? "?forward_relaxation@@YAXXZ" : "?backward_relaxation@@YAXXZ";

        const auto widening_branch = [&](std::uint64_t address) {
            return masm::Instruction{{ram, address}, {0x76U, 0x00U}, "JBE 140002000h",
                core::Address{ram, 0x140002000U},
                {{core::Address{ram, 0x140002000U}, masm::ReferenceKind::function,
                  "fn.external_target", "?external_target@@YAXXZ"}}};
        };

        if (forward_edge) {
            const core::Address target{ram, 0x140001080U};
            function.instructions.push_back(
                {{ram, 0x140001000U}, {0x76U, 0x7EU}, "JBE 140001080h", target, {}});
            for (std::uint64_t address{0x140001002U}; address < target.offset;) {
                if (address == 0x140001070U) {
                    function.instructions.push_back(widening_branch(address));
                    address += 2U;
                } else {
                    function.instructions.push_back(make_nop(address));
                    ++address;
                }
            }
            function.instructions.push_back({target, {0xC3U}, "RET", std::nullopt, {}});
        } else {
            const core::Address target{ram, 0x140001002U};
            for (std::uint64_t address{0x140001000U}; address < 0x140001080U;) {
                if (address == 0x140001040U) {
                    function.instructions.push_back(widening_branch(address));
                    address += 2U;
                } else {
                    function.instructions.push_back(make_nop(address));
                    ++address;
                }
            }
            function.instructions.push_back(
                {{ram, 0x140001080U}, {0x76U, 0x80U}, "JBE 140001002h", target, {}});
        }
        input.functions.push_back(std::move(function));
        return input;
    };

    const auto forward = masm::MaterializationService{}.materialize(make_input(true));
    ASSERT_TRUE(forward) << forward.error().message;
    EXPECT_NE(forward->content.find("JBE NEAR PTR L_ram_140001080\n"), std::string::npos);
    EXPECT_EQ(forward->widened_branch_count, 2U);

    const auto backward = masm::MaterializationService{}.materialize(make_input(false));
    ASSERT_TRUE(backward) << backward.error().message;
    EXPECT_NE(backward->content.find("JBE NEAR PTR L_ram_140001002\n"), std::string::npos);
    EXPECT_EQ(backward->widened_branch_count, 2U);
}

TEST(MasmMaterialization, RejectsUnknownInstructionTextInsteadOfEmittingInvalidMasm) {
    auto input = mixed_input();
    input.functions.front().instructions.front().assembly = "UNKNOWN";

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_FALSE(output);
    EXPECT_NE(output.error().message.find("UNKNOWN instruction text"), std::string::npos);
    EXPECT_NE(output.error().message.find("0x140001000"), std::string::npos);
}

TEST(MasmMaterialization, EmitsAddressBackedGlobalDefinitionsAsLinkableData) {
    masm::Input input;
    input.implementation_relative_path = "globals/text/switchD/default.cpp";
    input.global_definitions.push_back({core::Address{core::AddressSpaceId{"ram"}, 0x140003000U},
                                        "?switchdata@@3HA", {0xACU, 0xC3U, 0x03U, 0x00U}, 4U, false});

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("recode_masm_global_rdata SEGMENT ALIGN(16) READ ALIAS(\".rdata\") 'CONST'"),
              std::string::npos);
    EXPECT_NE(output->content.find("PUBLIC ?switchdata@@3HA\n?switchdata@@3HA LABEL BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("DB 0ACh,0C3h,03h,00h"), std::string::npos);
    EXPECT_NE(output->content.find("recode_masm_global_rdata ENDS"), std::string::npos);
}

TEST(MasmMaterialization, RelocatesAbsoluteLeaToAnInstructionInTheSameProcedure) {
    auto input = mixed_input();
    auto& address_taken_instruction = input.functions.front().instructions[3U];
    address_taken_instruction.assembly = "LEA RDX, [140001012h]";
    address_taken_instruction.references.clear();

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("LEA RDX, [L_ram_140001012]"), std::string::npos);
    EXPECT_EQ(output->content.find("LEA RDX, [140001012h]"), std::string::npos);
}

TEST(MasmMaterialization, AppliesPersistedFunctionLinkageByStableIdentity) {
    auto input = mixed_input();
    input.functions.front().msvc_link_name.clear();
    core::SourceMaterializationFunctionLinkage linkage;
    linkage.function_id = "fn.alpha";
    linkage.qualified_name = "alpha";
    linkage.link_name = "?alpha@@YAHXZ";
    const std::array linkages{linkage};

    const auto applied = masm::MaterializationService{}.apply_function_linkages(input, linkages);

    ASSERT_TRUE(applied) << applied.error().message;
    EXPECT_EQ(input.functions.front().msvc_link_name, "?alpha@@YAHXZ");
}

TEST(MasmMaterialization, RejectsMissingPersistedFunctionLinkage) {
    auto input = mixed_input();
    input.functions.front().msvc_link_name.clear();
    const std::vector<core::SourceMaterializationFunctionLinkage> linkages;

    const auto applied = masm::MaterializationService{}.apply_function_linkages(input, linkages);

    ASSERT_FALSE(applied);
    EXPECT_NE(applied.error().message.find("Resolved structured MASM linkage is missing for function fn.alpha"),
              std::string::npos);
}

TEST(MasmMaterialization, RejectsEmptyOrDuplicatePersistedFunctionLinkages) {
    auto input = mixed_input();
    input.functions.front().msvc_link_name.clear();
    core::SourceMaterializationFunctionLinkage unresolved;
    unresolved.function_id = "fn.alpha";
    unresolved.diagnostic = "unsupported ABI signature";
    const std::array unresolved_linkages{unresolved};
    const auto unresolved_result =
        masm::MaterializationService{}.apply_function_linkages(input, unresolved_linkages);
    ASSERT_FALSE(unresolved_result);
    EXPECT_NE(unresolved_result.error().message.find("unsupported ABI signature"), std::string::npos);

    const std::array duplicate_linkages{unresolved, unresolved};
    const auto duplicate_result =
        masm::MaterializationService{}.apply_function_linkages(input, duplicate_linkages);
    ASSERT_FALSE(duplicate_result);
    EXPECT_NE(duplicate_result.error().message.find("duplicate function identity"), std::string::npos);
}

TEST(MasmMaterializationService, RendersErrorDirectivesConsistentlyForStrictness) {
    EXPECT_EQ(masm::assembler_error_directive("unresolved target at 0x14001234", true),
              ";.ERR <unresolved target at 0x14001234>\n");
    EXPECT_EQ(masm::assembler_error_directive("unresolved target at 0x14001234", false),
              ".ERR <unresolved target at 0x14001234>\n");
}

TEST(MasmMaterializationService, AttachesUnresolvedReferencesWithoutInventingAFunction) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address source{ram, 0x140001000U};
    const core::Address local_target{ram, 0x140001008U};
    const core::Address missing_target{ram, 0x140002000U};
    masm::Input input;
    input.implementation_relative_path = "functions/references.cpp";
    masm::Function function;
    input.non_strict_errors = false;
    function.entity_id = "fn.references";
    function.msvc_link_name = "?references@@YAXXZ";
    function.instructions = {
        {source, {0xE8U}, "CALL 140002000h", {}, {}},
        {{ram, 0x140001010U}, {0xEBU}, "JMP 140001008h", local_target, {}},
        {local_target, {0xC3U}, "RET", {}, {}},
    };
    input.functions.push_back(std::move(function));
    masm::InstructionLocationIndex locations;
    locations[source].emplace_back(0U, 0U);
    locations[{ram, 0x140001010U}].emplace_back(0U, 1U);
    locations[local_target].emplace_back(0U, 2U);

    const std::array bindings{
        masm::InstructionReferenceBinding{
            .source_address = source,
            .reference = {missing_target, masm::ReferenceKind::function, "missing::function", {}},
        },
        masm::InstructionReferenceBinding{
            .source_address = {ram, 0x140001010U},
            .reference = {local_target, masm::ReferenceKind::function, "fn.references", {}},
            .local_branch = true,
        },
    };

    masm::MaterializationService::order_captured_instructions(input, locations);
    const auto result = masm::MaterializationService{}.attach_instruction_references(input, locations, bindings);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(result->attached_reference_count, 2U);
    EXPECT_EQ(result->local_branch_count, 1U);
    ASSERT_EQ(input.functions.size(), 1U);
    const auto& captured = input.functions.front();
    ASSERT_EQ(captured.instructions.size(), 3U);
    EXPECT_EQ(captured.instructions[0].address, source);
    EXPECT_EQ(captured.instructions[1].address, local_target);
    EXPECT_EQ(captured.instructions[2].address.offset, 0x140001010U);
    ASSERT_EQ(captured.instructions[0].references.size(), 1U);
    EXPECT_TRUE(captured.instructions[0].references.front().link_name.empty());
    ASSERT_EQ(captured.instructions[2].references.size(), 1U);
    EXPECT_EQ(captured.instructions[2].references.front().kind, masm::ReferenceKind::local_label);
    const auto rendered = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(rendered) << rendered.error().message;
    EXPECT_FALSE(rendered->compile_ready);
    EXPECT_NE(rendered->content.find(".ERR <Unresolved MASM reference at 0x140001000 to 0x140002000>"),
              std::string::npos);
    EXPECT_EQ(rendered->content.find("PROC PRIVATE"), std::string::npos);
}

TEST(MasmMaterializationService, TreatsDirectBranchAsLocalOnlyWhenTargetIsInTheSameFunction) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address source{ram, 0x140001000U};
    const core::Address target{ram, 0x140002000U};
    masm::Input input;
    masm::Function source_function;
    source_function.entity_id = "fn.source";
    source_function.instructions.push_back({source, {0xe9U}, "JMP 140002000h", target, {}});
    input.functions.push_back(std::move(source_function));
    masm::Function target_function;
    target_function.entity_id = "fn.target";
    target_function.instructions.push_back({target, {0xc3U}, "RET", {}, {}});
    input.functions.push_back(std::move(target_function));

    masm::InstructionLocationIndex locations;
    locations[source].emplace_back(0U, 0U);
    locations[target].emplace_back(1U, 0U);

    EXPECT_FALSE(masm::MaterializationService::is_local_branch_target(input, locations, source, target));

    input.functions.front().instructions.push_back({target, {0xc3U}, "RET", {}, {}});
    locations[target].emplace_back(0U, 1U);
    EXPECT_TRUE(masm::MaterializationService::is_local_branch_target(input, locations, source, target));
}

TEST(MasmMaterializationService, ExportsCapturedCrossProcedureBranchTargets) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address source{ram, 0x140001000U};
    const core::Address target{ram, source.offset + 0x81U};
    masm::Input input;
    input.implementation_relative_path = "functions/cross-proc-branch.cpp";
    masm::Function source_function;
    source_function.entity_id = "fn.source";
    source_function.msvc_link_name = "?source@@YAXXZ";
    source_function.instructions.push_back({source, {0xebU, 0x7fU}, "JMP 140001081h", target, {}});
    source_function.instructions.front().references.push_back(
        {target, masm::ReferenceKind::local_label, {}, {}});
    input.functions.push_back(std::move(source_function));

    masm::Function filler_function;
    filler_function.entity_id = "fn.filler";
    filler_function.msvc_link_name = "?filler@@YAXXZ";
    for (std::uint64_t index{}; index < 200U; ++index)
        filler_function.instructions.push_back(
            {{ram, 0x140002000U + index}, {0x90U}, "NOP", std::nullopt, {}});
    filler_function.instructions.push_back({{ram, 0x1400020C8U}, {0xC3U}, "RET", std::nullopt, {}});
    input.functions.push_back(std::move(filler_function));

    masm::Function target_function;
    target_function.entity_id = "fn.target";
    target_function.msvc_link_name = "__recode_target";
    target_function.public_definition = false;
    target_function.instructions.push_back({target, {0xc3U}, "RET", {}, {}});
    input.functions.push_back(std::move(target_function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    const std::string target_label{"L_ram_140001081"};
    EXPECT_NE(output->content.find(target_label + "::"), std::string::npos);
    EXPECT_NE(output->content.find("JMP NEAR PTR " + target_label), std::string::npos);
    EXPECT_EQ(output->content.find("JMP SHORT " + target_label), std::string::npos);
    EXPECT_EQ(output->content.find("RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001000, 2"),
              std::string::npos);
    EXPECT_EQ(output->content.find("JMP 140002000h"), std::string::npos);
    EXPECT_NE(output->content.find("__recode_target PROC PRIVATE"), std::string::npos);
    EXPECT_EQ(output->content.find(".ERR <Unresolved MASM reference at 0x140001000 to 0x140002000>"),
              std::string::npos);
    EXPECT_TRUE(output->compile_ready);
}

TEST(MasmMaterializationService, RejectsStaleInstructionReferenceLocations) {
    const core::Address source{core::AddressSpaceId{"ram"}, 0x140001000U};
    masm::Input input;
    input.implementation_relative_path = "functions/references.cpp";
    masm::Function function;
    function.entity_id = "fn.references";
    function.instructions.push_back({source, {0xC3U}, "RET", {}, {}});
    input.functions.push_back(std::move(function));
    masm::InstructionLocationIndex locations;
    locations[source].emplace_back(0U, 1U);
    const std::array bindings{masm::InstructionReferenceBinding{
        .source_address = source,
        .reference = {source, masm::ReferenceKind::global, "global", "?global@@3HA"},
    }};

    const auto result = masm::MaterializationService{}.attach_instruction_references(input, locations, bindings);

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::conflict);
}

TEST(MasmMaterialization, PreservesProcedureLinkageWhenAnExternalFunctionAddressIsAlsoTaken) {
    auto input = mixed_input();
    auto& instructions = input.functions.front().instructions;
    const auto target = instructions[2U].references.front().target;
    instructions[3U].assembly = "LEA RAX, [140001100h]";
    instructions[3U].references = {{target, masm::ReferenceKind::global, "beta", "?beta@@YAXXZ"}};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("EXTERN ?beta@@YAXXZ:PROC"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN ?beta@@YAXXZ:BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("LEA RAX, [?beta@@YAXXZ]"), std::string::npos);
}

TEST(MasmMaterialization, EmitsFunctionAndReferencesCppGlobalWithoutDefiningIt) {
    const auto output = masm::MaterializationService{}.materialize(mixed_input());

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relative_path, "functions/alpha/alpha.asm");
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->instruction_count, 5U);
    EXPECT_NE(output->content.find("PUBLIC ?alpha@@YAHXZ"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN ?beta@@YAXXZ:PROC"), std::string::npos);
    EXPECT_NE(output->content.find("L_ram_140001000:"), std::string::npos);
    EXPECT_EQ(output->content.find("branch target"), std::string::npos);
    EXPECT_EQ(output->content.find("unresolved reference"), std::string::npos);
    EXPECT_NE(output->content.find("JZ SHORT L_ram_140001000"), std::string::npos);
    EXPECT_EQ(output->widened_branch_count, 0U);
    EXPECT_NE(output->content.find("CALL ?beta@@YAXXZ"), std::string::npos);
    EXPECT_NE(output->content.find("MOV ECX, DWORD PTR [?g_health@@3HA]"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN ?g_health@@3HA:BYTE"), std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC ?g_health@@3HA"), std::string::npos);
    EXPECT_EQ(output->content.find("?g_health@@3HA LABEL BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("MOV EAX, 2Ah"), std::string::npos);
    EXPECT_NE(output->content.find("RET\n"), std::string::npos);
    EXPECT_NE(output->content.find(
                  "; ns::beta\nCALL ?beta@@YAXXZ\nRECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001007, 5\n\n"),
              std::string::npos);
    EXPECT_NE(output->content.find(
                  "; ns::g_health\nMOV ECX, DWORD PTR [?g_health@@3HA]\n"
                  "RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_14000100c, 6\n\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("=> ?beta@@YAXXZ"), std::string::npos);
    EXPECT_EQ(output->content.find("=> ?g_health@@3HA"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN ?beta@@YAXXZ:PROC\nEXTERN ?g_health@@3HA:BYTE\n\n\n\n; Generated MASM companion"),
              std::string::npos);
    const auto function_begin = output->content.find("?alpha@@YAHXZ PROC\n");
    const auto function_end = output->content.find("?alpha@@YAHXZ ENDP\n", function_begin);
    ASSERT_NE(function_begin, std::string::npos);
    ASSERT_NE(function_end, std::string::npos);
    EXPECT_EQ(output->content.substr(function_begin, function_end - function_begin).find("DB "),
              std::string::npos);
    EXPECT_EQ(output->content.find("INCLUDE"), std::string::npos);
}

/// Recursive direct calls need no external symbol or named Listing edge to reach the procedure's own label.
/// The same resolved flow target on an indirect call must not change how the address is loaded from memory.
TEST(MasmMaterialization, LowersDirectRecursiveCallWithoutRewritingAnIndirectOperand) {
    auto input = mixed_input();
    auto& instructions = input.functions.front().instructions;
    instructions[2U].branch_target = instructions.front().address;
    instructions[2U].assembly = "CALL 0x140001000";
    instructions[2U].references.clear();
    instructions[3U].branch_target = instructions.front().address;
    instructions[3U].assembly = "CALL QWORD PTR [RAX]";
    instructions[3U].references.clear();

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("CALL L_ram_140001000\n"), std::string::npos);
    EXPECT_NE(output->content.find("CALL QWORD PTR [RAX]\n"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN"), std::string::npos);
}

TEST(MasmMaterialization, RelocatesDirectTailJumpToResolvedFunctionSymbol) {
    auto input = mixed_input();
    auto& jump = input.functions.front().instructions[1U];
    const core::Address target{jump.address.space, 0x140001100U};
    jump.bytes = {0xE9U, 0U, 0U, 0U, 0U};
    jump.assembly = "JMP 140001100h";
    jump.branch_target = target;
    jump.references = {{target, masm::ReferenceKind::function, "ns::beta", "?beta@@YAXXZ"}};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("JMP NEAR PTR ?beta@@YAXXZ"), std::string::npos);
    EXPECT_EQ(output->content.find("JMP 140001100h"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN ?beta@@YAXXZ:PROC"), std::string::npos);
}

TEST(MasmMaterialization, PreservesHighByteRegistersWhileNormalizingHexLiterals) {
    auto input = mixed_input();
    auto& instructions = input.functions.front().instructions;
    instructions[0U].assembly = "TEST AH, AH";
    instructions[1U].assembly = "TEST BH, BH";
    instructions[2U].assembly = "TEST CH, CH";
    instructions[3U].assembly = "TEST DH, DH";
    instructions[4U].assembly = "TEST AL, f8h";
    instructions.push_back({{instructions.front().address.space, instructions.back().address.offset + 1U},
                            {0xC3U}, "RET", std::nullopt, {}});

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("TEST AH, AH\n"), std::string::npos);
    EXPECT_NE(output->content.find("TEST BH, BH\n"), std::string::npos);
    EXPECT_NE(output->content.find("TEST CH, CH\n"), std::string::npos);
    EXPECT_NE(output->content.find("TEST DH, DH\n"), std::string::npos);
    EXPECT_NE(output->content.find("TEST AL, 0f8h\n"), std::string::npos);
    EXPECT_EQ(output->content.find("TEST 0Ah, 0Ah"), std::string::npos);
}

/// An indexed edge into a mapped section can name the region even without a covering global. Preserve
/// the actual indirect load and leave a same-value immediate or register expression untouched.
TEST(MasmMaterialization, UsesSectionAnchorOnlyForTheExactBracketedAddress) {
    auto input = mixed_input();
    auto& instructions = input.functions.front().instructions;
    const masm::ResolvedReference pointer_slot{{core::AddressSpaceId{"ram"}, 0x14001a0a0U},
        masm::ReferenceKind::section_offset, "pointer slot", "recode_rdata_start", 0xa0U};
    instructions[2U].assembly = "MOV R10, qword ptr [0x14001a0a0]";
    instructions[2U].references = {pointer_slot};
    instructions[3U].assembly = "MOV RAX, 0x14001a0a0";
    instructions[3U].references = {pointer_slot};
    instructions[4U].assembly = "MOV RAX, qword ptr [RBX + 0x14001a0a0]";
    instructions[4U].references = {pointer_slot};

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("EXTERN recode_rdata_start:BYTE\n"), std::string::npos);
    EXPECT_NE(output->content.find("MOV R10, qword ptr [recode_rdata_start + 0a0h]"), std::string::npos);
    EXPECT_NE(output->content.find("MOV RAX, 14001A0A0h"), std::string::npos);
    EXPECT_NE(output->content.find("MOV RAX, qword ptr [RBX + 14001A0A0h]"), std::string::npos);
}

TEST(MasmMaterialization, EmitsACompilableEmptyCompanionForGlobalOnlyCppFiles) {
    masm::Input input;
    input.implementation_relative_path = "globals/default.cpp";

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->relative_path, "globals/default.asm");
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find(".code\n"), std::string::npos);
    EXPECT_NE(output->content.find("END\n"), std::string::npos);
    EXPECT_EQ(output->content.find(".data"), std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC"), std::string::npos);
}

/// Confirms a fixed-width data read from a `.text` address is copied as bytes instead of remaining an image VA.
TEST(MasmMaterialization, CopiesFixedReadBytesFromExecutableSectionIntoPrivateData) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[3U];
    const core::Address text_data{instruction.address.space, 0x140001080U};
    instruction.assembly = "MOV EAX, DWORD PTR [140001080h]";
    instruction.references = {{text_data, masm::ReferenceKind::local_data, "fixed read from .text",
                               "L_text_ram_140001080"}};
    input.read_only_data.push_back({text_data, "L_text_ram_140001080", {0x29U, 0x17U, 0x07U, 0x09U}, 4U});

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("MOV EAX, DWORD PTR [L_text_ram_140001080]"), std::string::npos);
    EXPECT_NE(output->content.find("recode_masm_rdata SEGMENT ALIGN(16) READ ALIAS(\".rdata\") 'CONST'"),
              std::string::npos);
    EXPECT_NE(output->content.find("L_text_ram_140001080 LABEL BYTE\nDB 29h,17h,07h,09h\n"), std::string::npos);
    EXPECT_EQ(output->content.find("DB 29h,17h,07h,09h,00h"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN L_text_ram_140001080"), std::string::npos);
    EXPECT_EQ(output->content.find("__ImageBase +"), std::string::npos);
}

TEST(MasmMaterialization, UsesOneGlobalSymbolInInstructionsAndRelocatedData) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[3U];
    const core::Address vtable{instruction.address.space, 0x140003400U};
    instruction.assembly = "LEA RAX, [140003400h]";
    const masm::ResolvedReference global{vtable, masm::ReferenceKind::global, "vtable",
                                         "?vftable@@3PEAXEA", 0x0U};
    instruction.references = {global};
    masm::ReadOnlyData holder{core::Address{instruction.address.space, 0x140003500U}, "L_rdata_ram_140003500",
                              std::vector<std::uint8_t>(8U), 8U};
    holder.relocations.push_back(
        {0U, 8U, masm::MemoryRelocationEncoding::pointer,
         global});
    input.read_only_data.push_back(std::move(holder));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_TRUE(output->diagnostics.empty());
    EXPECT_NE(output->content.find("EXTERN ?vftable@@3PEAXEA:BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("LEA RAX, [?vftable@@3PEAXEA]"), std::string::npos);
    EXPECT_NE(output->content.find("L_rdata_ram_140003500 LABEL BYTE\nDQ OFFSET ?vftable@@3PEAXEA\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("L_rdata_ram_140003400"), std::string::npos);
    EXPECT_NE(output->content.find("recode_masm_rdata SEGMENT"), std::string::npos);
    EXPECT_EQ(output->content.find("DB 1 DUP (0)"), std::string::npos);
}

/// Checks a dynamic copied array keeps its exact byte extent while replacing embedded VA, RVA, and section offsets.
TEST(MasmMaterialization, PreservesCopiedArrayExtentAndRelocatesEmbeddedAddressFields) {
    auto input = mixed_input();
    const core::AddressSpaceId ram{"ram"};
    masm::ReadOnlyData array{core::Address{ram, 0x140003100U}, "L_rdata_ram_140003100",
                             {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                              0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U,
                              0xA0U, 0xA1U, 0xA2U, 0xA3U, 0xA4U, 0xA5U, 0xA6U, 0xA7U},
                             8U};
    array.relocations = {
        {0U, 8U, masm::MemoryRelocationEncoding::pointer,
         {core::Address{ram, 0x140004000U}, masm::ReferenceKind::global, "target global", "?g_target@@3HA", 4U}},
        {8U, 4U, masm::MemoryRelocationEncoding::image_relative,
         {core::Address{ram, 0x140005000U}, masm::ReferenceKind::function, "target function", "?target@@YAXXZ"}},
        {12U, 4U, masm::MemoryRelocationEncoding::section_relative,
         {core::Address{ram, 0x140006020U}, masm::ReferenceKind::section_offset,
          "mapped section target", "recode_text_start", 0x20U}},
    };
    input.read_only_data.push_back(std::move(array));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("L_rdata_ram_140003100 LABEL BYTE\n"
                                   "; Warning: Exact generated global not found; using the nearest generated global plus offset.\n"
                                   "DQ OFFSET ?g_target@@3HA + 04h\n"
                                   "DD IMAGEREL ?target@@YAXXZ\n"
                                   "; Warning: No generated global was found; using the mapped section start plus offset.\n"
                                   "DD SECTIONREL recode_text_start + 020h\n"
                                   "DB 0A0h,0A1h,0A2h,0A3h,0A4h,0A5h,0A6h,0A7h\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("DQ 0h,0h"), std::string::npos);
    EXPECT_NE(output->content.find("recode_masm_rdata ENDS\n"), std::string::npos);
}

/// Ensures an address field without a linker identity reserves its size as zero rather than retaining stale image bytes.
/// Ensures an unrelocatable copied pointer triggers an assembler error while retaining its captured bytes for diagnosis.
TEST(MasmMaterialization, RetainsAndDiagnosesUnresolvedCopiedAddressFieldBytes) {
    auto input = mixed_input();
    input.non_strict_errors = false;
    const core::AddressSpaceId ram{"ram"};
    masm::ReadOnlyData copy{core::Address{ram, 0x140003200U}, "L_rdata_ram_140003200",
                            {0xDEU, 0xADU, 0xBEU, 0xEFU, 0x11U, 0x22U, 0x33U, 0x44U}, 8U};
    copy.relocations.push_back(
        {0U, 8U, masm::MemoryRelocationEncoding::pointer,
         {core::Address{ram, 0xDEADBEEF11223344U}, masm::ReferenceKind::external,
          "unresolved copied pointer", {}}});
    input.read_only_data.push_back(std::move(copy));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_FALSE(output->compile_ready);
    EXPECT_NE(output->content.find("L_rdata_ram_140003200 LABEL BYTE\n"), std::string::npos);
    EXPECT_EQ(output->content.find("DB 8 DUP (0)"), std::string::npos);
    EXPECT_NE(output->content.find(".ERR <Unresolved copied address field at 0x140003200>\n"),
              std::string::npos);
    EXPECT_NE(output->content.find("DB 0DEh,0ADh,0BEh,0EFh,11h,22h,33h,44h"), std::string::npos);
}

TEST(MasmMaterialization, UsesOneInteriorGlobalAddressInInstructionsAndRelocatedData) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[3U];
    const core::Address address{instruction.address.space, 0x140003438U};
    instruction.assembly = "LEA RAX, [140003438h]";
    const masm::ResolvedReference global{address, masm::ReferenceKind::global, "vtable",
                                         "?vftable@@3PEAXEA", 0x38U};
    instruction.references = {global};
    masm::ReadOnlyData holder{core::Address{instruction.address.space, 0x140003500U}, "L_rdata_ram_140003500",
                              std::vector<std::uint8_t>(8U), 8U};
    holder.relocations.push_back(
        {0U, 8U, masm::MemoryRelocationEncoding::pointer,
         global});
    input.read_only_data.push_back(std::move(holder));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("LEA RAX, [?vftable@@3PEAXEA + 38h]"), std::string::npos);
    const auto warning = output->content.find("Warning: Exact generated global not found; using the nearest generated global plus offset.");
    const auto lea = output->content.find("LEA RAX, [?vftable@@3PEAXEA + 38h]");
    ASSERT_NE(warning, std::string::npos);
    ASSERT_NE(lea, std::string::npos);
    EXPECT_LT(warning, lea);
    EXPECT_NE(output->content.find("EXTERN ?vftable@@3PEAXEA:BYTE"), std::string::npos);
    EXPECT_EQ(output->content.find("L_rdata_ram_140003438 LABEL BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("; Warning: Exact generated global not found; using the nearest generated global plus offset.\n"
                                  "DQ OFFSET ?vftable@@3PEAXEA + 038h"), std::string::npos);
}

TEST(MasmMaterialization, UsesMappedSectionStartWhenNoGeneratedGlobalOwnsAddress) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[3U];
    const core::Address target{instruction.address.space, 0x140003420U};
    instruction.assembly = "MOV DWORD PTR [140003420h], EAX";
    instruction.references = {{target, masm::ReferenceKind::section_offset, "mapped data",
                               "recode_rdata_start", 0x420U}};
    auto& address_only = input.functions.front().instructions[4U];
    address_only.assembly = "LEA RAX, [140003420h]";
    address_only.references = instruction.references;

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("; Warning: No generated global was found; using the mapped section start plus offset."),
              std::string::npos);
    EXPECT_NE(output->content.find("MOV DWORD PTR [recode_rdata_start + 420h], EAX"),
              std::string::npos);
    EXPECT_NE(output->content.find("LEA RAX, [recode_rdata_start + 420h]"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN recode_rdata_start:BYTE"), std::string::npos);
}

TEST(MasmMaterialization, WarnsWhenAddressOnlyFallbackUsesSectionStart) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[3U];
    const core::Address section_start{instruction.address.space, 0x140003000U};
    instruction.assembly = "LEA RAX, [140003000h]";
    instruction.references = {{section_start, masm::ReferenceKind::section_offset, "mapped section start",
                               "recode_rdata_start", 0U}};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    const auto warning = output->content.find(
        "; Warning: No generated global was found; using the mapped section start plus offset.");
    const auto lea = output->content.find("LEA RAX, [recode_rdata_start]");
    ASSERT_NE(warning, std::string::npos) << output->content;
    ASSERT_NE(lea, std::string::npos) << output->content;
    EXPECT_LT(warning, lea);
}

TEST(MasmMaterialization, UsesImageRelativeLocalReadOnlyLabelForImageBaseIndexedOperand) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& anchor = input.functions.front().instructions.front();
    anchor.bytes = {0x4CU, 0x8DU, 0x05U, 0x00U, 0x00U, 0x00U, 0x00U};
    anchor.assembly = "LEA R8, [140000000h]";
    anchor.references.push_back({core::Address{anchor.address.space, 0x140000000U},
                                 masm::ReferenceKind::global, "image base", ""});
    auto& indexed = input.functions.front().instructions[1U];
    indexed.bytes = {0x4CU, 0x8BU, 0x84U, 0xF8U, 0x20U, 0x30U, 0x00U, 0x00U};
    indexed.assembly = "MOV RAX, QWORD PTR [R8 + R13*8h + 3020h]";
    indexed.references = {{core::Address{indexed.address.space, 0x140003020U},
                           masm::ReferenceKind::local_data, "__xmm_fixture_constant",
                           "L_rdata_ram_140003020"}};
    input.read_only_data.push_back({core::Address{indexed.address.space, 0x140003020U},
                                    "L_rdata_ram_140003020", {0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U}, 8U});

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("MOV RAX, QWORD PTR [R8 + R13*8h + IMAGEREL L_rdata_ram_140003020]"),
              std::string::npos);
    EXPECT_EQ(output->content.find("R13*8h + 3020h"), std::string::npos);
}

TEST(MasmMaterialization, ReusesResolvedImageBaseReferenceForRepeatedIndexedAccesses) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    function.instructions.clear();
    const core::AddressSpaceId ram{"ram"};
    const core::Address entry{ram, 0x140001000U};
    const core::Address section_target{ram, 0x14029E8E0U};
    const core::Address branch_target{ram, entry.offset + 14U};
    function.instructions = {
        {entry, {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U}, "LEA R10, [140000000h]", std::nullopt,
         {{core::Address{ram, 0x140000000U}, masm::ReferenceKind::global, "image base", "__ImageBase"}}},
        {core::Address{ram, entry.offset + 7U}, {0x4AU, 0x83U, 0x3CU, 0xCAU, 0U},
         "CMP QWORD PTR [R10 + RCX*8h + 29E8E0h], 0", std::nullopt,
         {{section_target, masm::ReferenceKind::section_offset, "mapped data",
           "recode_data_virtual_start", 0x166E0U}}},
        {core::Address{ram, entry.offset + 12U}, {0x75U, 0U}, "JNZ 14000100Eh", branch_target, {}},
        {branch_target, {0x4DU, 0x89U, 0x1CU, 0xCAU},
         "MOV QWORD PTR [R10 + RCX*8h + 29E8E0h], R11", std::nullopt, {}},
        {core::Address{ram, entry.offset + 18U}, {0xC3U}, "RET", std::nullopt, {}},
    };

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->propagated_image_base_reference_count, 1U);
    EXPECT_NE(output->content.find("CMP QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_virtual_start + 166e0h], 0"),
              std::string::npos);
    EXPECT_NE(output->content.find("MOV QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_virtual_start + 166e0h], R11"),
              std::string::npos);
}

TEST(MasmMaterialization, RepairsRepeatedImageBaseOperandsWithUnresolvedProjectedReferences) {
    auto input = mixed_input();
    input.non_strict_errors = false;
    input.preferred_image_base = 0x140000000U;
    auto& instructions = input.functions.front().instructions;
    const auto space = instructions.front().address.space;
    const core::Address image_base{space, input.preferred_image_base};
    const core::Address first_table{space, input.preferred_image_base + 0x3300U};
    const core::Address second_table{space, input.preferred_image_base + 0x3500U};
    const masm::ResolvedReference first_owner{
        first_table, masm::ReferenceKind::section_offset, "first table", "recode_data_start", 0x300U};
    const masm::ResolvedReference second_owner{
        second_table, masm::ReferenceKind::section_offset, "second table", "recode_data_start", 0x500U};

    instructions = {
        {{space, 0x140001000U}, {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U},
         "LEA R10, [140000000h]", {}, {{image_base, masm::ReferenceKind::global, "image base", "__ImageBase"}}},
        {{space, 0x140001007U}, {0x4AU, 0x83U, 0xBCU, 0xCAU, 0U, 0x33U, 0U, 0U, 0U},
         "CMP QWORD PTR [R10 + RCX*8h + 3300h], 0", {}, {first_owner}},
        {{space, 0x140001010U}, {0x4AU, 0x83U, 0xBCU, 0xCAU, 0U, 0x35U, 0U, 0U, 0U},
         "CMP QWORD PTR [R10 + RCX*8h + 3500h], 0", {}, {second_owner}},
        {{space, 0x140001019U}, {0x4DU, 0x89U, 0x9CU, 0xC2U, 0U, 0x33U, 0U, 0U},
         "MOV QWORD PTR [R10 + RAX*8h + 3300h], R11", {},
         {{first_table, masm::ReferenceKind::global, "unresolved projected global", {}}}},
        {{space, 0x140001021U}, {0x4DU, 0x89U, 0x9CU, 0xCAU, 0U, 0x35U, 0U, 0U},
         "MOV QWORD PTR [R10 + RCX*8h + 3500h], R11", {},
         {{second_table, masm::ReferenceKind::external, "analysis-only target", "raw_name"}}},
        {{space, 0x140001029U}, {0xC3U}, "RET", {}, {}},
    };

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->propagated_image_base_reference_count, 2U);
    EXPECT_NE(output->content.find("MOV QWORD PTR [R10 + RAX*8h + IMAGEREL recode_data_start + 300h], R11"),
              std::string::npos);
    EXPECT_NE(output->content.find("MOV QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_start + 500h], R11"),
              std::string::npos);
    EXPECT_EQ(output->content.find(".ERR <Unresolved MASM reference"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN raw_name"), std::string::npos);
}

TEST(MasmMaterialization, StopsImageBaseReferencePropagationAfterBaseRegisterClobber) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    function.instructions.clear();
    const core::AddressSpaceId ram{"ram"};
    const core::Address entry{ram, 0x140001000U};
    const core::Address target{ram, 0x14029E8E0U};
    function.instructions = {
        {entry, {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U}, "LEA R10, [140000000h]", std::nullopt,
         {{core::Address{ram, 0x140000000U}, masm::ReferenceKind::global, "image base", "__ImageBase"}}},
        {core::Address{ram, entry.offset + 7U}, {0x4AU, 0x83U, 0x3CU, 0xCAU, 0U},
         "CMP QWORD PTR [R10 + RCX*8h + 29E8E0h], 0", std::nullopt,
         {{target, masm::ReferenceKind::section_offset, "mapped data", "recode_data_virtual_start", 0x166E0U}}},
        {core::Address{ram, entry.offset + 12U}, {0x4CU, 0x8B, 0xD0U}, "MOV R10, RAX", std::nullopt, {}},
        {core::Address{ram, entry.offset + 15U}, {0x4DU, 0x89U, 0x1CU, 0xCAU},
         "MOV QWORD PTR [R10 + RCX*8h + 29E8E0h], R11", std::nullopt, {}},
        {core::Address{ram, entry.offset + 19U}, {0xC3U}, "RET", std::nullopt, {}},
    };

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->propagated_image_base_reference_count, 0U);
    EXPECT_NE(output->content.find("MOV QWORD PTR [R10 + RCX*8h + 29E8E0h], R11"), std::string::npos);
    EXPECT_EQ(output->content.find("MOV QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_virtual_start"),
              std::string::npos);
}

TEST(MasmMaterialization, StopsImageBaseReferencePropagationAcrossUnknownCall) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    function.instructions.clear();
    const core::AddressSpaceId ram{"ram"};
    const core::Address entry{ram, 0x140001000U};
    const core::Address target{ram, 0x14029E8E0U};
    const core::Address call_target{ram, entry.offset + 22U};
    function.instructions = {
        {entry, {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U}, "LEA R10, [140000000h]", std::nullopt,
         {{core::Address{ram, 0x140000000U}, masm::ReferenceKind::global, "image base", "__ImageBase"}}},
        {core::Address{ram, entry.offset + 7U}, {0x4AU, 0x83U, 0x3CU, 0xCAU, 0U},
         "CMP QWORD PTR [R10 + RCX*8h + 29E8E0h], 0", std::nullopt,
         {{target, masm::ReferenceKind::section_offset, "mapped data", "recode_data_virtual_start", 0x166E0U}}},
        {core::Address{ram, entry.offset + 12U}, {0xE8U, 0U, 0U, 0U, 0U}, "CALL 140001016h", call_target, {}},
        {core::Address{ram, entry.offset + 17U}, {0x4DU, 0x89U, 0x1CU, 0xCAU},
         "MOV QWORD PTR [R10 + RCX*8h + 29E8E0h], R11", std::nullopt, {}},
        {core::Address{ram, entry.offset + 21U}, {0xC3U}, "RET", std::nullopt, {}},
        {call_target, {0xC3U}, "RET", std::nullopt, {}},
    };

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->propagated_image_base_reference_count, 0U);
    EXPECT_NE(output->content.find("CALL L_ram_140001016"), std::string::npos);
    EXPECT_NE(output->content.find("CMP QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_virtual_start"),
              std::string::npos);
    EXPECT_NE(output->content.find("MOV QWORD PTR [R10 + RCX*8h + 29E8E0h], R11"), std::string::npos);
    EXPECT_EQ(output->content.find("MOV QWORD PTR [R10 + RCX*8h + IMAGEREL recode_data_virtual_start"),
              std::string::npos);
}

TEST(MasmMaterialization, RelocatesReferencedImageBaseAndGlobalInteriorWithoutChangingInstructionCount) {
    auto image_base_input = mixed_input();
    image_base_input.preferred_image_base = 0x140000000U;
    auto& anchor = image_base_input.functions.front().instructions.front();
    anchor.bytes = {0x4CU, 0x8DU, 0x05U, 0x00U, 0x00U, 0x00U, 0x00U};
    anchor.assembly = "LEA R8, [140000000h]";
    anchor.references.push_back(
        {core::Address{anchor.address.space, 0x140000000U}, masm::ReferenceKind::global, "image base", ""});

    auto& interior = image_base_input.functions.front().instructions[3U];
    interior.assembly = "MOV ECX, DWORD PTR [140003002h]";
    interior.references.front().target = core::Address{interior.address.space, 0x140003002U};
    interior.references.front().addend = 2U;
    const auto output = masm::MaterializationService{}.materialize(image_base_input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->instruction_count, 5U);
    EXPECT_NE(output->content.find("EXTERN __ImageBase:BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("LEA R8, [__ImageBase]"), std::string::npos);
    EXPECT_NE(output->content.find("MOV ECX, DWORD PTR [?g_health@@3HA + 2h]"), std::string::npos);
}

TEST(MasmMaterialization, NeverUsesImageBaseRvaForReferencedGlobalWithoutAUsableLinkerName) {
    masm::Input input;
    input.implementation_relative_path = "functions/unnamed_data.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.unnamed_data";
    function.display_name = "unnamed_data";
    function.msvc_link_name = "?unnamed_data@@YAHXZ";
    const core::Address instruction_address{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions.push_back(
        {instruction_address, {0x8BU, 0x04U, 0x25U, 0U, 0U, 0U, 0U},
         "MOV EAX, DWORD PTR [140003000h]", std::nullopt,
         {{core::Address{instruction_address.space, 0x140003000U}, masm::ReferenceKind::global,
           "unresolved image data", ""}}});
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->instruction_count, 1U);
    EXPECT_EQ(output->content.find("__ImageBase +"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN __ImageBase:BYTE"), std::string::npos);
    EXPECT_NE(output->content.find("MOV EAX, DWORD PTR [140003000h]"), std::string::npos);
    EXPECT_NE(output->content.find(";.ERR <Unresolved MASM reference at 0x140001000 to 0x140003000>"),
              std::string::npos);
    EXPECT_FALSE(output->diagnostics.empty());
}

/// Keeps the memset recovery case's indexed image-relative dispatch and manual local labels relocatable after a branch.
TEST(MasmMaterialization, EmitsImageRelativeIndexedManualLabelTableAfterConditionalBranch) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    auto& anchor = function.instructions.front();
    anchor.bytes = {0x4CU, 0x8DU, 0x05U, 0x00U, 0x00U, 0x00U, 0x00U};
    anchor.assembly = "LEA R8, [140000000h]";
    anchor.references.push_back(
        {core::Address{anchor.address.space, 0x140000000U}, masm::ReferenceKind::global, "image base", ""});

    auto& indexed = function.instructions[3U];
    const core::Address table_address{indexed.address.space, 0x140003000U};
    indexed.assembly = "MOV EAX, DWORD PTR [R8 + R13*4h + 3000h]";
    indexed.references = {{table_address, masm::ReferenceKind::local_data, "switch table",
                           "_recode_jt_ram_140003000"}};
    input.read_only_data.push_back(
        {table_address, "_recode_jt_ram_140003000", std::vector<std::uint8_t>(8U, 0U), 4U,
         {{0U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[2U].address, masm::ReferenceKind::local_label, {}, {}}},
          {4U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[4U].address, masm::ReferenceKind::local_label, {}, {}}}},
         true});

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("MOV EAX, DWORD PTR [R8 + R13*4h + IMAGEREL _recode_jt_ram_140003000]"),
              std::string::npos);
    EXPECT_NE(output->content.find("DD IMAGEREL L_ram_140001007"), std::string::npos);
    EXPECT_NE(output->content.find("DD IMAGEREL L_ram_140001012"), std::string::npos);
    const auto table_label = output->content.find("_recode_jt_ram_140003000 LABEL DWORD");
    const auto procedure_end = output->content.find("?alpha@@YAHXZ ENDP");
    const auto data_segment = output->content.find("recode_masm_rdata SEGMENT");
    ASSERT_NE(table_label, std::string::npos);
    ASSERT_NE(procedure_end, std::string::npos);
    ASSERT_NE(data_segment, std::string::npos);
    EXPECT_LT(procedure_end, data_segment);
    EXPECT_LT(data_segment, table_label);
    EXPECT_EQ(output->content.find("_recode_jt_ram_140003000 LABEL DWORD\n", procedure_end), table_label);
}

/// Keeps a verified local dispatch table usable when Listing also names its original C++ global.
TEST(MasmMaterialization, DiagnosesDiscoveredSwitchStorageThatCannotBeEmitted) {
    auto input = mixed_input();
    auto& load = input.functions.front().instructions.front();
    load.assembly = "MOV EAX, DWORD PTR [R10+RCX*4+3000h]";
    input.preferred_image_base = 0x140000000U;
    input.required_switch_tables.emplace(load.address, core::Address{load.address.space, 0x140003000U});

    for (const bool non_strict : {false, true}) {
        input.non_strict_errors = non_strict;
        const auto output = masm::MaterializationService{}.materialize(input);
        ASSERT_TRUE(output) << output.error().message;
        EXPECT_EQ(output->compile_ready, non_strict);
        EXPECT_NE(output->content.find(non_strict ? ";.ERR <Unresolved switch table"
                                                  : "\n.ERR <Unresolved switch table"), std::string::npos);
        EXPECT_NE(output->content.find("ram:0x140003000 for dispatch load ram:0x140001000"),
                  std::string::npos);
    }
}

TEST(MasmMaterialization, BindsSwitchTableReferenceToCapturedTableInsteadOfCppGlobal) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    auto& anchor = function.instructions.front();
    anchor.assembly = "LEA R8, [140000000h]";
    anchor.references.push_back(
        {core::Address{anchor.address.space, 0x140000000U}, masm::ReferenceKind::global, "image base", ""});

    auto& indexed = function.instructions[3U];
    const core::Address table_address{indexed.address.space, 0x140003000U};
    constexpr std::string_view original_global{"?switchdata@@3IA"};
    indexed.assembly = "MOV EAX, DWORD PTR [R8 + R13*4h + 3000h]";
    indexed.references = {{table_address, masm::ReferenceKind::global, "switch table",
                           std::string{original_global}}};
    input.read_only_data.push_back(
        {table_address, "_recode_jt_ram_140003000", std::vector<std::uint8_t>(8U, 0U), 4U,
         {{0U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[2U].address, masm::ReferenceKind::local_label, {}, {}}},
          {4U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[4U].address, masm::ReferenceKind::local_label, {}, {}}}},
         true});

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_NE(output->content.find("[R8 + R13*4h + IMAGEREL _recode_jt_ram_140003000]"), std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN " + std::string{original_global}), std::string::npos);
    EXPECT_NE(output->content.find("_recode_jt_ram_140003000 LABEL DWORD"), std::string::npos);
}

TEST(MasmMaterialization, BindsInteriorSwitchTableReferenceToCapturedTableOffset) {
    auto input = mixed_input();
    input.preferred_image_base = 0x140000000U;
    auto& function = input.functions.front();
    auto& anchor = function.instructions.front();
    anchor.assembly = "LEA R8, [140000000h]";
    anchor.references.push_back(
        {core::Address{anchor.address.space, 0x140000000U}, masm::ReferenceKind::global, "image base", ""});

    auto& indexed = function.instructions[3U];
    const core::Address table_address{indexed.address.space, 0x140003000U};
    const core::Address interior_address{indexed.address.space, table_address.offset + 4U};
    constexpr std::string_view original_global{"?switchdata@@3IA"};
    indexed.assembly = "MOV EAX, DWORD PTR [R8 + R13*4h + 3004h]";
    indexed.references = {{interior_address, masm::ReferenceKind::global, "switch table interior",
                           std::string{original_global}, 4U}};
    input.read_only_data.push_back(
        {table_address, "_recode_jt_ram_140003000", std::vector<std::uint8_t>(8U, 0U), 4U,
         {{0U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[2U].address, masm::ReferenceKind::local_label, {}, {}}},
          {4U, 4U, masm::MemoryRelocationEncoding::image_relative,
           {function.instructions[4U].address, masm::ReferenceKind::local_label, {}, {}}}},
         true});

    const auto output = masm::MaterializationService{}.materialize(input);
    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_EQ(output->switch_table_reference_count, 1U);
    EXPECT_NE(output->content.find(
                  "[R8 + R13*4h + IMAGEREL _recode_jt_ram_140003000 + 4h]"),
              std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN " + std::string{original_global}), std::string::npos);
}

TEST(MasmMaterialization, HashesLongMsvcNamesWithoutLinkerAliases) {
    auto input = mixed_input();
    auto long_definition = std::string{"?"} + std::string(300U, 'd') + "@@YAXXZ";
    auto long_reference = std::string{"?"} + std::string(300U, 'r') + "@@YAXXZ";
    input.functions.front().msvc_link_name = long_definition;
    input.functions.front().instructions[2U].references.front().link_name = long_reference;

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    const auto public_position = output->content.find("PUBLIC recode_masm_");
    ASSERT_NE(public_position, std::string::npos);
    const auto public_end = output->content.find('\n', public_position);
    const auto definition_alias = output->content.substr(public_position + 7U, public_end - public_position - 7U);
    EXPECT_LE(definition_alias.size(), 32U);
    EXPECT_EQ(output->content.find("PUBLIC " + long_definition), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN recode_masm_"), std::string::npos);
    EXPECT_NE(output->content.find("CALL recode_masm_"), std::string::npos);
    EXPECT_EQ(output->content.find(".drectve SEGMENT INFO"), std::string::npos);
    EXPECT_EQ(output->content.find("alternatename"), std::string::npos);
}

TEST(MasmMaterialization, WritesEachReferenceAnnotationOnItsOwnBoundedLine) {
    auto input = mixed_input();
    auto& references = input.functions.front().instructions[2U].references;
    for (std::uint64_t index{1U}; index <= 24U; ++index) {
        references.push_back({core::Address{core::AddressSpaceId{"ram"}, 0x140002000U + index},
                              masm::ReferenceKind::function, "external_target", "?external_target@@YAXXZ"});
    }

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    std::size_t maximum_line_length{};
    std::size_t begin{};
    while (begin < output->content.size()) {
        const auto end = output->content.find('\n', begin);
        maximum_line_length = std::max(maximum_line_length,
            (end == std::string::npos ? output->content.size() : end) - begin);
        if (end == std::string::npos)
            break;
        begin = end + 1U;
    }
    EXPECT_LE(maximum_line_length, 512U);
    EXPECT_NE(output->content.find(
                  "; external_target\n; ns::beta\nCALL ?beta@@YAXXZ\n"
                  "RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001007, 5\n\n"),
              std::string::npos);
}

/// A computed call may have both a static analysis flow edge and a real memory operand. Only the pointer
/// backing the operand should appear in COFF, and its indirect call must not turn into a direct call.
TEST(MasmMaterialization, DeclaresOnlyReferencesUsedByActualOperands) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[2U];
    instruction.assembly = "CALL QWORD PTR [0x140001ABC]";
    instruction.references.push_back({core::Address{instruction.address.space, 0x140001ABCU},
                                      masm::ReferenceKind::global, "callback", "?callback@@3P6AXXZEA"});

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("CALL QWORD PTR [?callback@@3P6AXXZEA]"), std::string::npos);
    EXPECT_NE(output->content.find("EXTERN ?callback@@3P6AXXZEA:BYTE"), std::string::npos);
    EXPECT_NE(output->content.find(
                  "; ns::beta\nCALL QWORD PTR [?callback@@3P6AXXZEA]\n"
                  "RECODE_MASM_PRESERVE_INSTRUCTION_LENGTH L_ram_140001007, 5\n\n"),
              std::string::npos);
    EXPECT_EQ(output->content.find("EXTERN ?beta@@YAXXZ"), std::string::npos);
}

/// Imported function IAT cells use the undecorated linker symbol and pointer-width EXTERN declaration.
TEST(MasmMaterialization, EmitsIndirectDllCallThroughQwordImportAddress) {
    auto input = mixed_input();
    auto& instruction = input.functions.front().instructions[2U];
    instruction.assembly = "CALL QWORD PTR [140001ABCh]";
    instruction.references = {{core::Address{instruction.address.space, 0x140001ABCU},
                               masm::ReferenceKind::import_pointer, "GetTickCount", "__imp_GetTickCount"}};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("EXTERN __imp_GetTickCount:QWORD\n"), std::string::npos);
    EXPECT_NE(output->content.find("CALL QWORD PTR [__imp_GetTickCount]"), std::string::npos);
    EXPECT_EQ(output->content.find("?__imp_GetTickCount"), std::string::npos);
}

TEST(MasmMaterialization, KeepsBranchesOutsideTheCapturedFunctionAsNumericOperands) {
    auto input = mixed_input();
    const core::Address external_target{core::AddressSpaceId{"ram"}, 0x140002000U};
    input.functions.front().instructions[1U].branch_target = external_target;
    input.functions.front().instructions[1U].assembly = "JZ 140002000h";

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_EQ(output->content.find("JZ L_ram_140002000"), std::string::npos);
    EXPECT_NE(output->content.find("JZ 140002000h"), std::string::npos);
}

TEST(MasmMaterialization, EmitsListingMnemonicsAndConvertsListingNumericSyntax) {
    auto input = mixed_input();
    input.functions.front().instructions[0U].assembly = "MOV qword ptr [RSP + 0xf8], RBX";
    input.functions.front().instructions[0U].bytes = {0x48U, 0x89U, 0x5CU, 0x24U, 0x08U};
    input.functions.front().instructions[1U].assembly = "JZ 0x140001000";
    input.functions.front().instructions[2U].assembly = "CALL 0x140001100";
    input.functions.front().instructions[3U].assembly = "MOV ECX, DWORD PTR [0x140003000]";

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("MOV qword ptr [RSP + 0F8h], RBX"), std::string::npos);
    EXPECT_NE(output->content.find("JZ SHORT L_ram_140001000"), std::string::npos);
    EXPECT_EQ(output->widened_branch_count, 0U);
    EXPECT_NE(output->content.find("CALL ?beta@@YAXXZ"), std::string::npos);
    EXPECT_NE(output->content.find("MOV ECX, DWORD PTR [?g_health@@3HA]"), std::string::npos);
    EXPECT_EQ(output->content.find("; MOV qword ptr"), std::string::npos);
}

TEST(MasmMaterialization, KeepsCapturedPrivateFunctionsLocalToTheAssemblyUnit) {
    auto input = mixed_input();
    constexpr std::string_view stub_link_name{"?__recode_local_function_ram_140002000@@YAXXZ"};
    masm::Function stub;
    stub.entity_id = "masm.local.function.ram:140002000";
    stub.display_name = "unresolved target";
    stub.msvc_link_name = stub_link_name;
    stub.public_definition = false;
    stub.instructions = {{core::Address{core::AddressSpaceId{"ram"}, 0x140002000U}, {0xC3U}, "RET",
                          std::nullopt, {}}};
    input.functions.push_back(stub);

    const auto unused_output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(unused_output) << unused_output.error().message;
    EXPECT_EQ(unused_output->content.find("?__recode_local_function_ram_140002000@@YAXXZ PROC PRIVATE"),
              std::string::npos);
    EXPECT_EQ(unused_output->content.find("PUBLIC ?__recode_local_function_ram_140002000@@YAXXZ"),
              std::string::npos);

    auto& caller = input.functions.front();
    const core::Address target{core::AddressSpaceId{"ram"}, 0x140002000U};
    caller.instructions.push_back({core::Address{target.space, 0x140001013U}, {0xE8U, 0U, 0U, 0U, 0U},
                                   "CALL 140002000h", std::nullopt,
                                   {{target, masm::ReferenceKind::function, "unresolved target",
                                     std::string{stub_link_name}}}});
    const auto used_output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(used_output) << used_output.error().message;
    EXPECT_NE(used_output->content.find("CALL ?__recode_local_function_ram_140002000@@YAXXZ"),
              std::string::npos);
    EXPECT_NE(used_output->content.find("?__recode_local_function_ram_140002000@@YAXXZ PROC PRIVATE\n"),
              std::string::npos);
    EXPECT_EQ(used_output->content.find("PUBLIC ?__recode_local_function_ram_140002000@@YAXXZ"),
              std::string::npos);
    EXPECT_EQ(used_output->content.find("__recode_local_data"), std::string::npos);
}

TEST(MasmMaterialization, EmitsRequestedPrivateFunctionBodiesWithoutMakingThemPublic) {
    masm::Input input;
    input.implementation_relative_path = "functions/assembly_only/FUN_140001000.cpp";
    masm::Function function;
    function.entity_id = "fn.assembly_only";
    function.display_name = "FUN_140001000";
    function.msvc_link_name = "__recode_function_140001000";
    function.public_definition = false;
    function.emit_private_definition = true;
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions = {
        {entry, {0xB8U, 0x2AU, 0x00U, 0x00U, 0x00U}, "MOV EAX, 2Ah", std::nullopt, {}},
        {{entry.space, entry.offset + 5U}, {0xC3U}, "RET", std::nullopt, {}},
    };
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("__recode_function_140001000 PROC PRIVATE\n"), std::string::npos);
    EXPECT_NE(output->content.find("MOV EAX, 2Ah"), std::string::npos);
    EXPECT_NE(output->content.find("RET"), std::string::npos);
    EXPECT_EQ(output->content.find("PUBLIC __recode_function_140001000"), std::string::npos);
}

TEST(MasmMaterialization, ConvertsGhidraLockAndRepeatMnemonicSuffixesToMasmPrefixes) {
    auto input = mixed_input();
    input.functions.front().instructions = {
        {core::Address{core::AddressSpaceId{"ram"}, 0x140001000U}, {0xF0U, 0xFFU, 0x00U},
         "INC.LOCK DWORD PTR [RAX]", std::nullopt, {}},
        {core::Address{core::AddressSpaceId{"ram"}, 0x140001003U}, {0xF3U, 0xA4U}, "MOVSB.REP", std::nullopt, {}},
        {core::Address{core::AddressSpaceId{"ram"}, 0x140001005U}, {0xF3U, 0xAAU}, "STOSB.REP RDI", std::nullopt,
         {}}};

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("LOCK INC DWORD PTR [RAX]"), std::string::npos);
    EXPECT_NE(output->content.find("REP MOVSB"), std::string::npos);
    EXPECT_NE(output->content.find("REP STOSB\n"), std::string::npos);
    EXPECT_EQ(output->content.find("REP STOSB RDI"), std::string::npos);
}

/// Ensures a missing decoded body is a hard assembly error instead of being replaced by a fabricated NOP.
TEST(MasmMaterialization, EmitsAssemblyErrorForAnInstructionWithoutDecodedListingText) {
    auto input = mixed_input();
    input.non_strict_errors = false;
    input.functions.front().instructions[0U].assembly.clear();

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("L_ram_140001000:\n.ERR <Missing decoded instruction text at 0x140001000>\n\n"),
              std::string::npos);
    EXPECT_FALSE(output->compile_ready);
    EXPECT_FALSE(output->diagnostics.empty());
    const auto function_begin = output->content.find("?alpha@@YAHXZ PROC\n");
    const auto function_end = output->content.find("?alpha@@YAHXZ ENDP\n", function_begin);
    ASSERT_NE(function_begin, std::string::npos);
    ASSERT_NE(function_end, std::string::npos);
    EXPECT_EQ(output->content.substr(function_begin, function_end - function_begin).find("DB "),
              std::string::npos);
}

TEST(MasmMaterialization, DiagnosesAnEmptyCapturedBodyWithoutReturningToTheCaller) {
    auto input = mixed_input();
    input.functions.front().instructions.clear();
    input.non_strict_errors = false;

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_FALSE(output->compile_ready);
    EXPECT_NE(output->content.find("?alpha@@YAHXZ PROC\n.ERR <Missing decoded body"), std::string::npos);
    EXPECT_NE(output->content.find("\nUD2\n?alpha@@YAHXZ ENDP"), std::string::npos);
    EXPECT_EQ(output->instruction_count, 1U);
}

TEST(MasmMaterialization, RejectsMissingDecoratedFunctionIdentity) {
    auto input = mixed_input();
    input.functions.front().msvc_link_name.clear();
    EXPECT_FALSE(masm::MaterializationService{}.materialize(input));
}

/// Ensures an address reference without a linker identity fails assembly at the originating instruction.
TEST(MasmMaterialization, MarksUnresolvedReferencesWithoutDiscardingTheCapturedBody) {
    auto input = mixed_input();
    input.non_strict_errors = false;
    input.functions.front().instructions[2U].references.front().link_name.clear();

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_FALSE(output->compile_ready);
    ASSERT_FALSE(output->diagnostics.empty());
    EXPECT_NE(output->content.find(".ERR <Unresolved MASM reference at 0x140001007 to 0x140001100>"),
              std::string::npos);
    EXPECT_NE(output->content.find("MOV EAX, 2Ah"), std::string::npos);
}

TEST(MasmMaterialization, CommentsUnresolvedReferenceErrorsByDefault) {
    auto input = mixed_input();
    input.functions.front().instructions[2U].references.front().link_name.clear();

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_TRUE(output->has_materialization_errors);
    EXPECT_NE(output->content.find(";.ERR <Unresolved MASM reference at 0x140001007 to 0x140001100>"),
              std::string::npos);
    EXPECT_FALSE(output->diagnostics.empty());
}

TEST(MasmMaterialization, DoesNotTreatRegisterDerivedMemoryReferencesAsRelocations) {
    auto input = mixed_input();
    input.non_strict_errors = false;
    auto& instruction = input.functions.front().instructions[2U];
    instruction.assembly = "MOV RCX, QWORD PTR [RCX - 8h]";
    instruction.references.front().kind = masm::ReferenceKind::global;
    instruction.references.front().link_name.clear();

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_TRUE(output->compile_ready);
    EXPECT_FALSE(output->has_materialization_errors);
    EXPECT_NE(output->content.find("MOV RCX, QWORD PTR [RCX - 8h]"), std::string::npos);
    EXPECT_EQ(output->content.find(".ERR <Unresolved MASM reference"), std::string::npos);
}

TEST(MasmMaterialization, DoesNotInventDataForUnresolvedReferenceBesideStackOperand) {
    masm::Input input;
    input.implementation_relative_path = "functions/stack_store.cpp";
    masm::Function function;
    function.entity_id = "fn.stack_store";
    function.display_name = "stack_store";
    function.msvc_link_name = "?stack_store@@YAXXZ";
    const core::Address instruction_address{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions.push_back(
        {instruction_address, {0xC7U, 0x44U, 0x24U, 0x38U, 0x08U, 0U, 0U, 0U},
         "MOV dword ptr [RSP + 38h], 8h", std::nullopt,
         {{core::Address{instruction_address.space, 0x140003000U}, masm::ReferenceKind::global,
           "", ""}}});
    input.functions.push_back(std::move(function));

    const auto output = masm::MaterializationService{}.materialize(input);

    ASSERT_TRUE(output) << output.error().message;
    EXPECT_NE(output->content.find("MOV dword ptr [RSP + 38h], 8h"), std::string::npos);
    EXPECT_EQ(output->content.find(".data"), std::string::npos);
    EXPECT_EQ(output->content.find("__recode_local_data"), std::string::npos);
}

TEST(MasmMaterialization, EnforcesPerFileOutputBudget) {
    auto input = mixed_input();
    input.maximum_output_bytes = 16U;
    const auto output = masm::MaterializationService{}.materialize(input);
    EXPECT_FALSE(output);
    EXPECT_EQ(output.error().code, core::DiagnosticCode::resource_unavailable);
}

// These names are the COFF definitions emitted by Clang's x86_64-pc-windows-msvc target for
// the same template aliases. Equal storage width does not imply an equal decorated C++ type.
TEST(MsvcNameMangler, EncodesOpaqueByteObjectsAndTheirNameSubstitutions) {
    const std::array types{
        core::DataTypeDescriptor{.id = "type.undefined4", .name = "undefined4",
                                 .kind = core::DataTypeKind::unknown, .size = 4U},
        core::DataTypeDescriptor{.id = "type.undefined8", .name = "undefined8",
                                 .kind = core::DataTypeKind::unknown, .size = 8U}};
    const auto g4 = masm::MsvcNameMangler{}.global("g4", types[0].id, types);
    ASSERT_TRUE(g4);
    EXPECT_EQ(*g4, "?g4@@3U?$unknown_bytes@$03@re@@A");
    const auto g8 = masm::MsvcNameMangler{}.global("g8", types[1].id, types);
    ASSERT_TRUE(g8);
    EXPECT_EQ(*g8, "?g8@@3U?$unknown_bytes@$07@re@@A");
    const auto namespaced = masm::MsvcNameMangler{}.global("re::g", types[0].id, types);
    ASSERT_TRUE(namespaced);
    EXPECT_EQ(*namespaced, "?g@re@@3U?$unknown_bytes@$03@1@A");
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{types[0].id};
    signature.parameters = {{"x", core::DataTypeId{types[0].id}},
                            {"y", core::DataTypeId{types[0].id}},
                            {"z", core::DataTypeId{types[1].id}},
                            {"p", core::DataTypeId{"undefined4*"}}};
    const auto function = masm::MsvcNameMangler{}.function("f", &signature, types);
    ASSERT_TRUE(function);
    EXPECT_EQ(*function, "?f@@YA?AU?$unknown_bytes@$03@re@@U12@0U?$unknown_bytes@$07@2@PEAU12@@Z");
}

TEST(MsvcNameMangler, MatchesTheMSVCX64FreeFunctionPointerMethodAndGlobalSpellings) {
    std::vector<core::DataTypeDescriptor> types;
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;
    types.push_back(void_type);
    core::DataTypeDescriptor int_type;
    int_type.id = "type.int4";
    int_type.name = "int";
    int_type.kind = core::DataTypeKind::signed_integer;
    int_type.size = 4U;
    int_type.signed_value = true;
    types.push_back(int_type);
    core::DataTypeDescriptor int_pointer;
    int_pointer.id = "type.int4.pointer";
    int_pointer.name = "int*";
    int_pointer.kind = core::DataTypeKind::pointer;
    int_pointer.size = 8U;
    int_pointer.element_type = "type.int4";
    types.push_back(int_pointer);

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.int4"};
    signature.parameters.push_back({"value", core::DataTypeId{"type.int4"}});
    const auto free_function = masm::MsvcNameMangler{}.function("n::one", &signature, types);
    ASSERT_TRUE(free_function) << free_function.error().message;
    EXPECT_EQ(*free_function, "?one@n@@YAHH@Z");

    core::FunctionSignature recovered_transient_signature;
    recovered_transient_signature.return_type = core::DataTypeId{"type.void"};
    recovered_transient_signature.parameters.push_back(
        {"value", core::DataTypeId{"undefined8*"}});
    const auto transient_pointer =
        masm::MsvcNameMangler{}.function("n::pointer", &recovered_transient_signature, types);
    ASSERT_TRUE(transient_pointer) << transient_pointer.error().message;
    EXPECT_EQ(*transient_pointer, "?pointer@n@@YAXPEAU?$unknown_bytes@$07@re@@@Z");

    core::FunctionSignature recovered_unsigned_long_pointer;
    recovered_unsigned_long_pointer.return_type = core::DataTypeId{"ulong*"};
    const auto doserrno = masm::MsvcNameMangler{}.function(
        "__doserrno", &recovered_unsigned_long_pointer, types);
    ASSERT_TRUE(doserrno) << doserrno.error().message;
    EXPECT_EQ(*doserrno, "?__doserrno@@YAPEAKXZ");

    signature.parameters.front().type = core::DataTypeId{"type.int4.pointer"};
    const auto pointer_function = masm::MsvcNameMangler{}.function("n::ptr", &signature, types);
    ASSERT_TRUE(pointer_function) << pointer_function.error().message;
    EXPECT_EQ(*pointer_function, "?ptr@n@@YAHPEAH@Z");

    signature.parameters.clear();
    signature.this_call = true;
    const auto method = masm::MsvcNameMangler{}.function("n::S::method", &signature, types);
    ASSERT_TRUE(method) << method.error().message;
    EXPECT_EQ(*method, "?method@S@n@@YAHXZ");

    const auto global = masm::MsvcNameMangler{}.global("n::g", "type.int4", types);
    ASSERT_TRUE(global) << global.error().message;
    EXPECT_EQ(*global, "?g@n@@3HA");
    const auto unknown_signature = masm::MsvcNameMangler{}.function("n::unknown", nullptr, types);
    ASSERT_TRUE(unknown_signature) << unknown_signature.error().message;
    EXPECT_EQ(*unknown_signature, "?unknown@n@@YAXXZ");
}

TEST(MasmReferenceResolver, TreatsImportedLabelsAsImportAddressTableSymbols) {
    core::Symbol imported_label;
    imported_label.id = core::EntityId{"Symbols:import-label"};
    imported_label.name = "heap_graph_published";
    imported_label.kind = core::SymbolKind::label;
    imported_label.source = core::SymbolSource::import;

    EXPECT_TRUE(masm::references::is_import_symbol(imported_label));
    const auto label_link_name = masm::references::import_symbol_link_name(imported_label);
    ASSERT_TRUE(label_link_name);
    EXPECT_EQ(*label_link_name, "__imp_heap_graph_published");

    imported_label.name = "__imp_heap_graph_published";
    const auto decorated_link_name = masm::references::import_symbol_link_name(imported_label);
    ASSERT_TRUE(decorated_link_name);
    EXPECT_EQ(*decorated_link_name, "__imp_heap_graph_published");

    imported_label.source = core::SymbolSource::analysis;
    EXPECT_FALSE(masm::references::is_import_symbol(imported_label));
    EXPECT_FALSE(masm::references::import_symbol_link_name(imported_label));

    imported_label.kind = core::SymbolKind::data;
    imported_label.name = "vftable";
    imported_label.source = core::SymbolSource::import;
    EXPECT_FALSE(masm::references::is_import_symbol(imported_label));
    EXPECT_FALSE(masm::references::import_symbol_link_name(imported_label));

    imported_label.name = "__imp__tls_index";
    EXPECT_TRUE(masm::references::is_import_symbol(imported_label));
    const auto explicit_import_link_name = masm::references::import_symbol_link_name(imported_label);
    ASSERT_TRUE(explicit_import_link_name);
    EXPECT_EQ(*explicit_import_link_name, "__imp__tls_index");

    imported_label.kind = core::SymbolKind::external;
    imported_label.name = "WriteFile";
    const auto external_import_link_name = masm::references::import_symbol_link_name(imported_label);
    ASSERT_TRUE(external_import_link_name);
    EXPECT_EQ(*external_import_link_name, "__imp_WriteFile");
}

TEST(MsvcNameMangler, ResolvesRecoveredBuiltinAliasesAndPdbVoidPointerForFunctionParameters) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;

    const auto opaque_alias = [](std::string name) {
        core::DataTypeDescriptor type;
        type.id = "type.analysis.signature.opaque." + name;
        type.name = std::move(name);
        type.source_name = type.name;
        type.kind = core::DataTypeKind::unknown;
        return type;
    };
    const std::array types{void_type, opaque_alias("int8_"), opaque_alias("uint1_"),
                           opaque_alias("uint4_")};
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    signature.parameters.push_back({"value", core::DataTypeId{types[1].id}});
    auto name = masm::MsvcNameMangler{}.function("consume_int64", &signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?consume_int64@@YAX_J@Z");

    signature.parameters.front().type = core::DataTypeId{types[2].id};
    name = masm::MsvcNameMangler{}.function("consume_uint8", &signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?consume_uint8@@YAXE@Z");

    signature.parameters.front().type = core::DataTypeId{types[3].id};
    name = masm::MsvcNameMangler{}.function("consume_uint32", &signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?consume_uint32@@YAXI@Z");

    signature.parameters.front().type = core::DataTypeId{"type.pdb.primitive.void_pointer"};
    name = masm::MsvcNameMangler{}.function("consume_pvoid", &signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?consume_pvoid@@YAXPEAX@Z");
}

TEST(MsvcNameMangler, PreservesPdbVoidPointerIdentityWhenItsDescriptorHasAStoragePointee) {
    core::DataTypeDescriptor unsigned64;
    unsigned64.id = "type.uint8";
    unsigned64.name = "uint8";
    unsigned64.kind = core::DataTypeKind::unsigned_integer;
    unsigned64.size = 8U;

    core::DataTypeDescriptor pdb_void_pointer;
    pdb_void_pointer.id = "type.pdb.primitive.void_pointer";
    pdb_void_pointer.name = "PdbVoidPointer";
    pdb_void_pointer.kind = core::DataTypeKind::pointer;
    pdb_void_pointer.size = 8U;
    // Imported PDB closures can retain a storage placeholder as the element descriptor. The stable CodeView ID
    // still denotes `void*`, which must match the generated C++ declaration's MSVC decoration.
    pdb_void_pointer.element_type = unsigned64.id;

    core::DataTypeDescriptor pdb_void_pointer_pointer;
    pdb_void_pointer_pointer.id = "type.pdb.primitive.void_pointer*";
    pdb_void_pointer_pointer.name = "PdbVoidPointer*";
    pdb_void_pointer_pointer.kind = core::DataTypeKind::pointer;
    pdb_void_pointer_pointer.size = 8U;
    pdb_void_pointer_pointer.element_type = pdb_void_pointer.id;

    const std::array types{unsigned64, pdb_void_pointer, pdb_void_pointer_pointer};
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{pdb_void_pointer.id};
    signature.parameters.push_back({"value", core::DataTypeId{pdb_void_pointer.id}});
    signature.parameters.push_back({"storage", core::DataTypeId{pdb_void_pointer_pointer.id}});

    const auto decorated = masm::MsvcNameMangler{}.function("pdb_void_pointer_identity", &signature, types);
    ASSERT_TRUE(decorated) << decorated.error().message;
    EXPECT_EQ(*decorated, "?pdb_void_pointer_identity@@YAPEAXPEAXPEAPEAX@Z");
}

TEST(MsvcNameMangler, MatchesCppEmissionForOpaqueGzfVoidPointers) {
    core::DataTypeDescriptor undefined64;
    undefined64.id = "type.undefined8";
    undefined64.name = "undefined8";
    undefined64.kind = core::DataTypeKind::unknown;
    undefined64.size = 8U;

    core::DataTypeDescriptor opaque_pointer;
    opaque_pointer.id = "ghidra.type.288230376151711805";
    opaque_pointer.name = "ghidra_type_288230376151711805";
    opaque_pointer.kind = core::DataTypeKind::pointer;
    opaque_pointer.element_type = undefined64.id;
    // Imported GZF pointer descriptors can omit the pointer width and point at an opaque undefined8 row.
    // TypeRendering emits this shape as `void_t*`; MASM must decorate the same ABI as PEAX.
    opaque_pointer.source_archive = "ghidra.gzf";

    const std::array types{undefined64, opaque_pointer};
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{opaque_pointer.id};
    signature.parameters.push_back({"value", core::DataTypeId{opaque_pointer.id}});

    const auto decorated = masm::MsvcNameMangler{}.function("opaque_gzf_pointer", &signature, types);
    ASSERT_TRUE(decorated) << decorated.error().message;
    EXPECT_EQ(*decorated, "?opaque_gzf_pointer@@YAPEAXPEAX@Z");
}

TEST(MsvcNameMangler, EncodesFixedAndEmptyVariadicParameterLists) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    signature.parameters.push_back({"value", core::DataTypeId{"type.pdb.primitive.void_pointer"}});
    signature.variadic = true;
    const std::array types{void_type};

    const auto fixed_and_variadic = masm::MsvcNameMangler{}.function("vArgs", &signature, types);
    ASSERT_TRUE(fixed_and_variadic) << fixed_and_variadic.error().message;
    EXPECT_EQ(*fixed_and_variadic, "?vArgs@@YAXPEAXZZ");

    signature.parameters.clear();
    const auto variadic_only = masm::MsvcNameMangler{}.function("vArgsOnly", &signature, types);
    ASSERT_TRUE(variadic_only) << variadic_only.error().message;
    EXPECT_EQ(*variadic_only, "?vArgsOnly@@YAXZZ");
}

TEST(MsvcNameMangler, PreservesGhidraWindowsUnsignedLongForCxxGlobalLinkage) {
    core::DataTypeDescriptor type;
    type.id = "ghidra:uint4:ulong";
    type.name = "uint4";
    type.source_name = "ulong";
    type.kind = core::DataTypeKind::unsigned_integer;
    type.size = 4U;
    type.source_archive = "ghidra.gzf";

    const std::array types{type};
    const auto name = masm::MsvcNameMangler{}.global("MoveSmallXmm", type.id, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?MoveSmallXmm@@3KA");
}

TEST(MsvcNameMangler, EncodesPointerToTypedefFunctionAsMSVCFunctionPointer) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;
    core::DataTypeDescriptor integer_type;
    integer_type.id = "type.int4";
    integer_type.name = "int";
    integer_type.kind = core::DataTypeKind::signed_integer;
    integer_type.size = 4U;
    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "type.void.pointer";
    void_pointer.name = "void*";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.element_type = void_type.id;

    core::DataTypeFunctionSignature comparator_signature;
    comparator_signature.return_type = integer_type.id;
    core::DataTypeParameter left_parameter;
    left_parameter.name = "left";
    left_parameter.type_id = void_pointer.id;
    comparator_signature.parameters.push_back(std::move(left_parameter));
    core::DataTypeParameter right_parameter;
    right_parameter.name = "right";
    right_parameter.type_id = void_pointer.id;
    comparator_signature.parameters.push_back(std::move(right_parameter));
    core::DataTypeDescriptor comparator_function;
    comparator_function.id = "type.comparator.function";
    comparator_function.name = "__cdecl_int_void_ptr_void_ptr";
    // Some imported descriptors retain the callable payload even when their generic kind is unavailable.
    comparator_function.kind = core::DataTypeKind::unknown;
    comparator_function.function_signature = std::move(comparator_signature);
    core::DataTypeDescriptor comparator_alias;
    comparator_alias.id = "type.comparator.alias";
    comparator_alias.name = "comparator";
    comparator_alias.kind = core::DataTypeKind::typedef_type;
    comparator_alias.element_type = comparator_function.id;
    core::DataTypeDescriptor comparator_pointer;
    comparator_pointer.id = "type.comparator.pointer";
    comparator_pointer.name = "comparator*";
    comparator_pointer.kind = core::DataTypeKind::pointer;
    comparator_pointer.element_type = comparator_function.id;

    const std::array types{void_type, integer_type, void_pointer, comparator_function, comparator_alias,
                           comparator_pointer};
    core::FunctionSignature qsort_signature;
    qsort_signature.return_type = core::DataTypeId{void_type.id};
    qsort_signature.parameters.push_back({"base", core::DataTypeId{void_pointer.id}});
    qsort_signature.parameters.push_back({"count", core::DataTypeId{"uint8"}});
    qsort_signature.parameters.push_back({"width", core::DataTypeId{"uint8"}});
    qsort_signature.parameters.push_back({"compare", core::DataTypeId{comparator_pointer.id}});

    const auto name = masm::MsvcNameMangler{}.function("qsort", &qsort_signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?qsort@@YAXPEAX_K1P6AH00@Z@Z");
}

TEST(MsvcNameMangler, UsesWindowsWcharSpellingPreservedByGhidraForGlobalArrays) {
    core::DataTypeDescriptor wchar_type;
    wchar_type.id = "ghidra:wchar_t";
    wchar_type.name = "wchar_t_";
    wchar_type.source_name = "wchar_t_";
    wchar_type.kind = core::DataTypeKind::unsigned_integer;
    wchar_type.size = 2U;
    wchar_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor array_type;
    array_type.id = "ghidra:wchar_t[1]";
    array_type.name = "wchar_t_[1]";
    array_type.kind = core::DataTypeKind::array;
    array_type.size = 2U;
    array_type.element_type = wchar_type.id;

    const std::array types{wchar_type, array_type};
    const auto name = masm::MsvcNameMangler{}.global("acrt::wide_c_locale_string", array_type.id, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?wide_c_locale_string@acrt@@3PA_WA");
    const std::array<std::uint64_t, 1U> one_element{1U};
    const masm::MsvcGlobalDeclarator wchar_array{"wchar_t", one_element, false, 0U};
    const auto declaration_name = masm::MsvcNameMangler{}.global(
        "acrt::wide_c_locale_string", "missing-type", types, wchar_array);
    ASSERT_TRUE(declaration_name) << declaration_name.error().message;
    EXPECT_EQ(*declaration_name, "?wide_c_locale_string@acrt@@3PA_WA");

    const auto declaration_overrides_recovered_width = masm::MsvcNameMangler{}.global(
        "wide_c_locale_string", array_type.id, types, wchar_array);
    ASSERT_TRUE(declaration_overrides_recovered_width) << declaration_overrides_recovered_width.error().message;
    EXPECT_EQ(*declaration_overrides_recovered_width, "?wide_c_locale_string@@3PA_WA");

    auto incorrectly_recovered_wchar = wchar_type;
    incorrectly_recovered_wchar.id = "ghidra:unknown-unsigned-16";
    incorrectly_recovered_wchar.name = "uint2";
    incorrectly_recovered_wchar.source_name = "uint2";
    auto incorrectly_recovered_array = array_type;
    incorrectly_recovered_array.id = "ghidra:unknown-unsigned-16[1]";
    incorrectly_recovered_array.element_type = incorrectly_recovered_wchar.id;
    const std::array inaccurate_types{incorrectly_recovered_wchar, incorrectly_recovered_array};
    const auto declaration_overrides_inaccurate_type = masm::MsvcNameMangler{}.global(
        "wide_c_locale_string", incorrectly_recovered_array.id, inaccurate_types, wchar_array);
    ASSERT_TRUE(declaration_overrides_inaccurate_type) << declaration_overrides_inaccurate_type.error().message;
    EXPECT_EQ(*declaration_overrides_inaccurate_type, "?wide_c_locale_string@@3PA_WA");
}

TEST(MsvcNameMangler, UsesWindowsWcharAbiForUnknownTypeWithRecoveredWcharSpelling) {
    core::DataTypeDescriptor wchar_type;
    wchar_type.id = "ghidra:unknown-wchar";
    wchar_type.name = "uint2";
    wchar_type.source_name = "wchar_t";
    wchar_type.kind = core::DataTypeKind::unknown;
    wchar_type.size = 2U;

    core::DataTypeDescriptor pointer_type;
    pointer_type.id = "ghidra:unknown-wchar-pointer";
    pointer_type.name = "uint2_pointer";
    pointer_type.kind = core::DataTypeKind::pointer;
    pointer_type.size = 8U;
    pointer_type.element_type = wchar_type.id;

    core::DataTypeDescriptor array_type;
    array_type.id = "ghidra:unknown-wchar-pointer-array";
    array_type.name = "uint2_pointer_array";
    array_type.kind = core::DataTypeKind::array;
    array_type.size = 8U;
    array_type.element_type = pointer_type.id;

    const std::array types{wchar_type, pointer_type, array_type};
    const auto name = masm::MsvcNameMangler{}.global("module_names_", array_type.id, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?module_names_@@3PAPEA_WA");
}

/// The emitted definition and annotation both contain the variable's short name. The ABI must be derived
/// from the declarator only, and the new namespace fragment must be spelled out rather than self-referenced.
TEST(MsvcNameMangler, EncodesNamespacedEnumGlobalFromTypedDeclaratorFacts) {
    core::DataTypeDescriptor enum_type;
    enum_type.id = "crt.app_type";
    enum_type.name = "app_type";
    enum_type.namespace_name = "crt";
    enum_type.kind = core::DataTypeKind::enumeration;
    enum_type.size = 4U;

    const std::array types{enum_type};
    const masm::MsvcGlobalDeclarator emitted_enum{"crt::app_type", {}, false, 0U};
    const auto name = masm::MsvcNameMangler{}.global("acrt::app_type", enum_type.id, types, emitted_enum);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?app_type@acrt@@3W40crt@@A");
}

TEST(MsvcNameMangler, ReusesFunctionScopesForNamespacedAggregateParameters) {
    std::vector<core::DataTypeDescriptor> types;
    const auto add_type = [&types](std::string id, std::string name, core::DataTypeKind kind,
                                   std::uint32_t size = 0U, std::string element_type = {},
                                   std::string name_space = {}) -> auto& {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.namespace_name = std::move(name_space);
        type.kind = kind;
        type.size = size;
        type.element_type = std::move(element_type);
        types.push_back(std::move(type));
        return types.back();
    };
    add_type("void", "void", core::DataTypeKind::void_type);
    add_type("u32", "uint4", core::DataTypeKind::unsigned_integer, 4U);
    add_type("i8", "int1", core::DataTypeKind::signed_integer, 1U);
    add_type("void_ptr", "void_t*", core::DataTypeKind::pointer, 8U, "void");
    add_type("i8_ptr", "int1*", core::DataTypeKind::pointer, 8U, "i8");
    add_type("asset", "Asset_", core::DataTypeKind::structure, 8U, {}, "engine");
    add_type("asset_ptr", "Asset_*", core::DataTypeKind::pointer, 8U, "asset");
    add_type("script_asset", "ScriptAsset_", core::DataTypeKind::structure, 8U, {}, "engine");
    add_type("script_asset_ptr", "ScriptAsset_*", core::DataTypeKind::pointer, 8U, "script_asset");
    add_type("texture_asset", "TextureAsset_", core::DataTypeKind::structure, 8U, {}, "engine");
    add_type("texture_asset_ptr", "TextureAsset_*", core::DataTypeKind::pointer, 8U, "texture_asset");
    add_type("std_exception", "exception_", core::DataTypeKind::structure, 8U, {}, "std");
    add_type("std_exception_ptr", "exception_*", core::DataTypeKind::pointer, 8U, "std_exception");
    add_type("bad_exception", "exception_", core::DataTypeKind::structure, 8U, {}, "std::bad");
    add_type("bad_exception_ptr", "exception_*", core::DataTypeKind::pointer, 8U, "bad_exception");
    add_type("type_info", "info_", core::DataTypeKind::structure, 8U, {}, "type");
    add_type("type_info_ptr", "info_*", core::DataTypeKind::pointer, 8U, "type_info");

    const auto function_name = [&](std::string_view qualified_name, std::string return_type,
                                   std::initializer_list<std::string_view> parameter_types) {
        core::FunctionSignature signature;
        signature.return_type = core::DataTypeId{std::move(return_type)};
        for (const auto type : parameter_types)
            signature.parameters.push_back({"param", core::DataTypeId{std::string(type)}});
        return masm::MsvcNameMangler{}.function(qualified_name, &signature, types);
    };

    const auto asset_size = function_name("engine::Asset::size", "u32", {"asset_ptr"});
    ASSERT_TRUE(asset_size) << asset_size.error().message;
    EXPECT_EQ(*asset_size, "?size@Asset@engine@@YAIPEAUAsset_@2@@Z");

    const auto texture_size = function_name("engine::TextureAsset::size", "u32", {"texture_asset_ptr"});
    ASSERT_TRUE(texture_size) << texture_size.error().message;
    EXPECT_EQ(*texture_size, "?size@TextureAsset@engine@@YAIPEAUTextureAsset_@2@@Z");

    const auto bad_exception_destructor = function_name(
        "std_::bad::exception::scalar_deleting_destructor", "void_ptr", {"bad_exception_ptr", "u32"});
    ASSERT_TRUE(bad_exception_destructor) << bad_exception_destructor.error().message;
    EXPECT_EQ(*bad_exception_destructor,
              "?scalar_deleting_destructor@exception@bad@std_@@YAPEAXPEAUexception_@23@I@Z");

    const auto exception_what = function_name("std_::exception::what", "i8_ptr", {"std_exception_ptr"});
    ASSERT_TRUE(exception_what) << exception_what.error().message;
    EXPECT_EQ(*exception_what, "?what@exception@std_@@YAPEACPEAUexception_@2@@Z");

    const auto info_destructor = function_name(
        "type::info::scalar_deleting_destructor", "void_ptr", {"type_info_ptr", "u32"});
    ASSERT_TRUE(info_destructor) << info_destructor.error().message;
    EXPECT_EQ(*info_destructor, "?scalar_deleting_destructor@info@type@@YAPEAXPEAUinfo_@2@I@Z");
}

TEST(MsvcNameMangler, EncodesTransientAggregateNamesAgainstFunctionScopes) {
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"uint4"};
    signature.parameters = {{"this_", core::DataTypeId{"engine::Asset_*"}}};
    const auto asset_size = masm::MsvcNameMangler{}.function("engine::Asset::size", &signature, {});
    ASSERT_TRUE(asset_size) << asset_size.error().message;
    EXPECT_EQ(*asset_size, "?size@Asset@engine@@YAIPEAUAsset_@2@@Z");

    core::FunctionSignature exception_what;
    exception_what.return_type = core::DataTypeId{"int1*"};
    exception_what.parameters = {{"this_", core::DataTypeId{"std_::exception_*"}}};
    const auto decorated = masm::MsvcNameMangler{}.function("std_::exception::what", &exception_what, {});
    ASSERT_TRUE(decorated) << decorated.error().message;
    EXPECT_EQ(*decorated, "?what@exception@std_@@YAPEACPEAUexception_@2@@Z");
}

TEST(MsvcNameMangler, MatchesMSVCNestedFunctionPointerAndGlobalArrayDecorations) {
    std::vector<core::DataTypeDescriptor> types;
    const auto add_type = [&types](std::string id, std::string name, core::DataTypeKind kind,
                                   std::uint32_t size = 0U, std::string element_type = {}) -> auto& {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.element_type = std::move(element_type);
        types.push_back(std::move(type));
        return types.back();
    };

    add_type("void", "void", core::DataTypeKind::void_type);
    add_type("int", "int", core::DataTypeKind::signed_integer, 4U);
    add_type("u8", "unsigned char", core::DataTypeKind::unsigned_integer, 1U);
    add_type("u64", "unsigned long long", core::DataTypeKind::unsigned_integer, 8U);
    add_type("void_ptr", "void*", core::DataTypeKind::pointer, 8U, "void");
    auto& void_function = add_type("void_function", "VoidFn", core::DataTypeKind::function_definition);
    void_function.function_signature = core::DataTypeFunctionSignature{.return_type = "void"};
    add_type("void_function_ptr", "VoidFn*", core::DataTypeKind::pointer, 8U, "void_function");
    add_type("void_function_ptr_ptr", "VoidFn**", core::DataTypeKind::pointer, 8U, "void_function_ptr");
    auto& comparator = add_type("comparator", "Comparator", core::DataTypeKind::function_definition);
    comparator.function_signature = core::DataTypeFunctionSignature{
        .return_type = "int",
        .parameters = {{.type_id = "void_ptr"}, {.type_id = "void_ptr"}},
        .calling_convention = "cdecl"};
    add_type("comparator_ptr", "Comparator*", core::DataTypeKind::pointer, 8U, "comparator");
    auto& handler = add_type("handler", "Handler", core::DataTypeKind::function_definition);
    handler.function_signature = core::DataTypeFunctionSignature{
        .return_type = "int", .parameters = {{.type_id = "u64"}}, .calling_convention = "cdecl"};
    add_type("handler_ptr", "Handler*", core::DataTypeKind::pointer, 8U, "handler");

    core::FunctionSignature qsort;
    qsort.return_type = core::DataTypeId{"void"};
    qsort.parameters = {{"base", core::DataTypeId{"void_ptr"}},
                        {"width", core::DataTypeId{"u8"}},
                        {"count", core::DataTypeId{"u8"}},
                        {"compare", core::DataTypeId{"comparator_ptr"}}};
    const auto qsort_name = masm::MsvcNameMangler{}.function("qsort", &qsort, types);
    ASSERT_TRUE(qsort_name) << qsort_name.error().message;
    EXPECT_EQ(*qsort_name, "?qsort@@YAXPEAXEEP6AH00@Z@Z");

    core::FunctionSignature initterm;
    initterm.return_type = core::DataTypeId{"void"};
    initterm.parameters = {{"first", core::DataTypeId{"void_function_ptr_ptr"}},
                           {"last", core::DataTypeId{"void_function_ptr_ptr"}}};
    const auto initterm_name = masm::MsvcNameMangler{}.function("_initterm", &initterm, types);
    ASSERT_TRUE(initterm_name) << initterm_name.error().message;
    EXPECT_EQ(*initterm_name, "?_initterm@@YAXPEAP6AXXZ0@Z");

    core::FunctionSignature handler_result;
    handler_result.return_type = core::DataTypeId{"handler_ptr"};
    const auto handler_name = masm::MsvcNameMangler{}.function("_query_new_handler", &handler_result, types);
    ASSERT_TRUE(handler_name) << handler_name.error().message;
    EXPECT_EQ(*handler_name, "?_query_new_handler@@YAP6AH_K@ZXZ");

    const std::array<std::uint64_t, 1U> single_element{1U};
    const masm::MsvcGlobalDeclarator byte_array_declarator{"uint1", single_element, false, 0U};
    const auto byte_array = masm::MsvcNameMangler{}.global(
        "Rsrc_Menu_12d_409", "unknown", types, byte_array_declarator);
    ASSERT_TRUE(byte_array) << byte_array.error().message;
    EXPECT_EQ(*byte_array, "?Rsrc_Menu_12d_409@@3PAEA");

    const masm::MsvcGlobalDeclarator integer_pointer_declarator{"int", {}, false, 1U};
    const auto integer_pointer = masm::MsvcNameMangler{}.global("n::p", "unknown", types,
                                                                integer_pointer_declarator);
    ASSERT_TRUE(integer_pointer) << integer_pointer.error().message;
    EXPECT_EQ(*integer_pointer, "?p@n@@3PEAHEA");

    const masm::MsvcGlobalDeclarator standard_byte_pointer_declarator{"std::uint8_t", {}, false, 1U};
    const auto standard_byte_pointer = masm::MsvcNameMangler{}.global(
        "engine_callbacks", "unknown", types, standard_byte_pointer_declarator);
    ASSERT_TRUE(standard_byte_pointer) << standard_byte_pointer.error().message;
    EXPECT_EQ(*standard_byte_pointer, "?engine_callbacks@@3PEAEEA");

    const masm::MsvcGlobalDeclarator empty_string_declarator{"char", single_element, true, 0U};
    const auto empty_string = masm::MsvcNameMangler{}.global(
        "Rsrc_StringTable_7_409", "unknown", types, empty_string_declarator);
    ASSERT_TRUE(empty_string) << empty_string.error().message;
    EXPECT_EQ(*empty_string, "?Rsrc_StringTable_7_409@@3QBDB");

    const std::array<std::uint64_t, 2U> large_array_extents{1U, 257U};
    const masm::MsvcGlobalDeclarator large_byte_array_declarator{"uint1", large_array_extents, false, 0U};
    const auto large_byte_array = masm::MsvcNameMangler{}.global(
        "_mbctypes", "unknown", types, large_byte_array_declarator);
    ASSERT_TRUE(large_byte_array) << large_byte_array.error().message;
    EXPECT_EQ(*large_byte_array, "?_mbctypes@@3PAY0BAB@EA");
}

// These aggregate return and parameter forms were compiled for x86_64-pc-windows-msvc to verify that
// return qualifiers, aggregate-name substitutions, and complete parameter substitutions stay independent.
TEST(MsvcNameMangler, EncodesAggregateReturnsAndCompleteParameterBackReferences) {
    std::vector<core::DataTypeDescriptor> types;
    // This builder keeps all referenced type identities explicit so the test isolates encoding, not type recovery.
    const auto add_type = [&types](std::string id, std::string name, core::DataTypeKind kind,
                                   std::uint32_t size = 0U, std::string element_type = {}) -> auto& {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.element_type = std::move(element_type);
        types.push_back(std::move(type));
        return types.back();
    };
    add_type("record", "S", core::DataTypeKind::structure, 4U);
    add_type("record_ptr", "S*", core::DataTypeKind::pointer, 8U, "record");

    core::FunctionSignature aggregate_value;
    aggregate_value.return_type = core::DataTypeId{"record"};
    aggregate_value.parameters = {{"first", core::DataTypeId{"record"}},
                                  {"second", core::DataTypeId{"record"}}};
    const auto value_name = masm::MsvcNameMangler{}.function("value_two", &aggregate_value, types);
    ASSERT_TRUE(value_name) << value_name.error().message;
    EXPECT_EQ(*value_name, "?value_two@@YA?AUS@@U1@0@Z");

    core::FunctionSignature aggregate_pointers;
    aggregate_pointers.return_type = core::DataTypeId{"record"};
    aggregate_pointers.parameters = {{"first", core::DataTypeId{"record_ptr"}},
                                     {"second", core::DataTypeId{"record_ptr"}}};
    const auto pointer_name = masm::MsvcNameMangler{}.function("returns_and_args", &aggregate_pointers, types);
    ASSERT_TRUE(pointer_name) << pointer_name.error().message;
    EXPECT_EQ(*pointer_name, "?returns_and_args@@YA?AUS@@PEAU1@0@Z");

    core::FunctionSignature pointer_return;
    pointer_return.return_type = core::DataTypeId{"record_ptr"};
    pointer_return.parameters = {{"first", core::DataTypeId{"record_ptr"}},
                                 {"second", core::DataTypeId{"record_ptr"}}};
    const auto pointer_return_name = masm::MsvcNameMangler{}.function("pointer_two", &pointer_return, types);
    ASSERT_TRUE(pointer_return_name) << pointer_return_name.error().message;
    EXPECT_EQ(*pointer_return_name, "?pointer_two@@YAPEAUS@@PEAU1@0@Z");
}

TEST(MsvcNameMangler, EncodesPointerToArraySignaturesAndUnknownVoidPointerPointees) {
    core::DataTypeDescriptor byte_type;
    byte_type.id = "type.byte";
    byte_type.name = "undefined1";
    byte_type.kind = core::DataTypeKind::unknown;
    byte_type.size = 1U;

    core::DataTypeDescriptor array_type;
    array_type.id = "type.byte[32]";
    array_type.name = "undefined1[32]";
    array_type.kind = core::DataTypeKind::array;
    array_type.size = 32U;
    array_type.element_count = 32U;
    array_type.element_type = byte_type.id;

    core::DataTypeDescriptor array_pointer_type;
    array_pointer_type.id = "type.byte(*)[32]";
    array_pointer_type.name = "undefined1 (*)[32]";
    array_pointer_type.kind = core::DataTypeKind::pointer;
    array_pointer_type.size = 8U;
    array_pointer_type.element_type = array_type.id;

    core::DataTypeDescriptor transient_void;
    transient_void.id = "type.void";
    transient_void.name = "void";
    transient_void.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "ghidra.type.0*";
    void_pointer.name = "unknown*";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.size = 8U;
    void_pointer.element_type = "ghidra.type.0";

    core::DataTypeDescriptor void_pointer_pointer;
    void_pointer_pointer.id = "ghidra.type.0**";
    void_pointer_pointer.name = "unknown**";
    void_pointer_pointer.kind = core::DataTypeKind::pointer;
    void_pointer_pointer.size = 8U;
    void_pointer_pointer.element_type = void_pointer.id;

    // The real Ghidra migration omits a descriptor row for ghidra.type.0; a pointer-to-pointer signature must still
    // encode its terminal void identity through the canonical fallback.
    const std::array types{byte_type, array_type, array_pointer_type, transient_void, void_pointer,
                           void_pointer_pointer};
    core::FunctionSignature array_copy;
    array_copy.return_type = core::DataTypeId{array_pointer_type.id};
    array_copy.parameters.push_back({"source", core::DataTypeId{array_pointer_type.id}});
    const auto array_name = masm::MsvcNameMangler{}.function("copy", &array_copy, types);
    ASSERT_TRUE(array_name) << array_name.error().message;
    EXPECT_EQ(*array_name, "?copy@@YAPEAU?$array@U?$unknown_bytes@$00@re@@$0CA@@re@@PEAU12@@Z");
    array_copy.return_type = core::DataTypeId{transient_void.id};
    array_copy.parameters.push_back({"other", core::DataTypeId{array_pointer_type.id}});
    const auto repeated = masm::MsvcNameMangler{}.function("r", &array_copy, types);
    ASSERT_TRUE(repeated);
    EXPECT_EQ(*repeated, "?r@@YAXPEAU?$array@U?$unknown_bytes@$00@re@@$0CA@@re@@0@Z");

    core::FunctionSignature pointer_update;
    pointer_update.return_type = core::DataTypeId{"type.void"};
    pointer_update.parameters.push_back({"context", core::DataTypeId{"type.pdb.primitive.void_pointer*"}});
    const auto pointer_name = masm::MsvcNameMangler{}.function("update", &pointer_update, types);
    ASSERT_TRUE(pointer_name) << pointer_name.error().message;
    EXPECT_EQ(*pointer_name, "?update@@YAXPEAPEAX@Z");

    pointer_update.parameters.front().type = core::DataTypeId{void_pointer_pointer.id};
    const auto unknown_pointer_name = masm::MsvcNameMangler{}.function("update", &pointer_update, types);
    ASSERT_TRUE(unknown_pointer_name) << unknown_pointer_name.error().message;
    EXPECT_EQ(*unknown_pointer_name, "?update@@YAXPEAPEAX@Z");
}

TEST(MsvcNameMangler, EncodesTransientQualifiedTypedefPointersFromProjectDescriptors) {
    core::DataTypeDescriptor unsigned_long;
    unsigned_long.id = "ghidra.type.129";
    unsigned_long.name = "ulong";
    unsigned_long.kind = core::DataTypeKind::unsigned_integer;
    unsigned_long.size = 4U;

    core::DataTypeDescriptor dword;
    dword.id = "ghidra.type.360287970189639690";
    dword.name = "DWORD";
    dword.namespace_name = "WinDef_h";
    dword.kind = core::DataTypeKind::typedef_type;
    dword.element_type = unsigned_long.id;

    core::DataTypeDescriptor dword_pointer;
    dword_pointer.id = "ghidra.type.288230376151711760";
    dword_pointer.name = "DWORD*";
    dword_pointer.namespace_name = "WinDef_h";
    dword_pointer.source_name = "::WinDef_h::DWORD";
    dword_pointer.kind = core::DataTypeKind::pointer;
    dword_pointer.element_type = dword.id;

    // The pointer's recovered source_name can equal the typedef's spelling. The exact qualified typedef identity
    // must win so the emitted pointer uses the primitive ABI code (`PEAK`) instead of an aggregate tag.
    const std::array types{unsigned_long, dword, dword_pointer};
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"::WinDef_h::DWORD*"};
    signature.parameters = {{"param_1", core::DataTypeId{"::WinDef_h::DWORD*"}},
                            {"param_2", core::DataTypeId{"uint4"}},
                            {"param_3", core::DataTypeId{"int1*"}},
                            {"param_4", core::DataTypeId{"uint8"}}};

    const auto decorated = masm::MsvcNameMangler{}.function("FUN_14000a650", &signature, types);
    ASSERT_TRUE(decorated) << decorated.error().message;
    EXPECT_EQ(*decorated, "?FUN_14000a650@@YAPEAKPEAKIPEAC_K@Z");
}

// The nested callback signature reuses aggregate pointers already seen by the outer function, as MSVC's
// parameter substitution stream spans the entire decorated function type rather than restarting recursively.
TEST(MsvcNameMangler, SharesParameterBackReferencesWithNestedFunctionPointerArguments) {
    std::vector<core::DataTypeDescriptor> types;
    // This builder creates the outer and nested signature types with stable, deliberately repeated identities.
    const auto add_type = [&types](std::string id, std::string name, core::DataTypeKind kind,
                                   std::uint32_t size = 0U, std::string element_type = {}) -> auto& {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.element_type = std::move(element_type);
        types.push_back(std::move(type));
        return types.back();
    };
    add_type("void", "void", core::DataTypeKind::void_type);
    add_type("int", "int", core::DataTypeKind::signed_integer, 4U);
    add_type("record", "S", core::DataTypeKind::structure, 4U);
    add_type("record_ptr", "S*", core::DataTypeKind::pointer, 8U, "record");
    add_type("other_record", "T", core::DataTypeKind::structure, 4U);
    add_type("other_record_ptr", "T*", core::DataTypeKind::pointer, 8U, "other_record");

    core::DataTypeDescriptor callback_type;
    callback_type.id = "callback";
    callback_type.name = "Callback";
    callback_type.kind = core::DataTypeKind::function_definition;
    callback_type.function_signature = core::DataTypeFunctionSignature{
        .return_type = "int",
        .parameters = {{.type_id = "record_ptr"}, {.type_id = "record_ptr"}},
        .calling_convention = "cdecl"};
    types.push_back(callback_type);
    add_type("callback_ptr", "Callback*", core::DataTypeKind::pointer, 8U, "callback");

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void"};
    signature.parameters = {{"first", core::DataTypeId{"record_ptr"}},
                            {"second", core::DataTypeId{"other_record_ptr"}},
                            {"callback", core::DataTypeId{"callback_ptr"}}};
    const auto name = masm::MsvcNameMangler{}.function("nested", &signature, types);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?nested@@YAXPEAUS@@PEAUT@@P6AH00@Z@Z");
}

// The emitted type identity comes from the same typed declarator facts as the generated source, while the
// canonical descriptor remains authoritative for aggregate kind; the archive's shorter name is a different ABI.
TEST(MsvcNameMangler, UsesEmittedAggregateSpellingForGlobalsWithoutChangingCanonicalTag) {
    core::DataTypeDescriptor state_type;
    state_type.id = "crt.mbstatet";
    state_type.name = "_Mbstatet";
    state_type.kind = core::DataTypeKind::structure;
    state_type.size = 16U;
    const std::array types{state_type};

    const masm::MsvcGlobalDeclarator state_declarator{"_Mbstatet_", {}, false, 0U};
    const auto name = masm::MsvcNameMangler{}.global("internal_pst", state_type.id, types, state_declarator);
    ASSERT_TRUE(name) << name.error().message;
    EXPECT_EQ(*name, "?internal_pst@@3U_Mbstatet_@@A");
}

TEST(MasmCapturePolicy, CanonicalizesEveryArchitecturalGeneralPurposeRegisterAlias) {
    for (const auto name : {"RAX", "EAX", "AX", "AL", "AH", " al "})
        EXPECT_EQ(masm::canonical_gpr_register(name), "RAX");
    for (const auto name : {"RBP", "EBP", "BP", "BPL"})
        EXPECT_EQ(masm::canonical_gpr_register(name), "RBP");
    for (const auto name : {"RSP", "ESP", "SP", "SPL"})
        EXPECT_EQ(masm::canonical_gpr_register(name), "RSP");
    for (const auto name : {"RDI", "EDI", "DI", "DIL"})
        EXPECT_EQ(masm::canonical_gpr_register(name), "RDI");
    for (const auto name : {"R10", "R10D", "R10W", "R10B"})
        EXPECT_EQ(masm::canonical_gpr_register(name), "R10");
    EXPECT_FALSE(masm::gpr_alias("XMM0"));
    EXPECT_FALSE(masm::gpr_alias("R16"));
    ASSERT_TRUE(masm::gpr_alias("AH"));
    EXPECT_EQ(masm::gpr_alias("AH")->width, 1U);
    EXPECT_EQ(masm::gpr_alias("EAX")->width, 4U);
}

TEST(MasmCapturePolicy, ModelsExplicitAndImplicitIntegerMultiplyRegisterWrites) {
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "IMUL R11, RDX", {}, {}}), masm::register_mask("R11"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "IMUL R11, RDX, 101h", {}, {}}), masm::register_mask("R11"));
    EXPECT_EQ(masm::zero_extended_gpr_write_mask({{}, {}, "IMUL R11D, EDX", {}, {}}),
              masm::register_mask("R11"));
    for (const auto operation : {"IMUL RCX", "MUL R8", "DIV DWORD PTR [RSP+20h]", "IDIV RDX"})
        EXPECT_EQ(masm::gpr_write_mask({{}, {}, operation, {}, {}}),
                  static_cast<masm::GprMask>(masm::register_mask("RAX") | masm::register_mask("RDX")))
            << operation;
}

TEST(MasmCapturePolicy, ModelsBitTestAndModifyRegisterDestinations) {
    for (const auto operation : {"BTS R14D, 7", "BTR R14D, 7", "BTC R14D, 7"}) {
        SCOPED_TRACE(operation);
        EXPECT_EQ(masm::gpr_write_mask({{}, {}, operation, {}, {}}), masm::register_mask("R14"));
        EXPECT_EQ(masm::zero_extended_gpr_write_mask({{}, {}, operation, {}, {}}), masm::register_mask("R14"));
    }
    for (const auto operation : {"BTS QWORD PTR [RAX], RCX", "BTR DWORD PTR [R15+10h], EDX",
                                 "BTC BYTE PTR [RSP+20h], EAX"}) {
        SCOPED_TRACE(operation);
        EXPECT_EQ(masm::gpr_write_mask({{}, {}, operation, {}, {}}), 0U);
        EXPECT_EQ(masm::zero_extended_gpr_write_mask({{}, {}, operation, {}, {}}), 0U);
    }
}

TEST(MasmCapturePolicy, ModelsImplicitAccumulatorSignExtensionRegisterWrites) {
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CDQE", {}, {}}), masm::register_mask("RAX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CWDE", {}, {}}), masm::register_mask("RAX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CBW", {}, {}}), masm::register_mask("RAX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CQO", {}, {}}), masm::register_mask("RDX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CDQ", {}, {}}), masm::register_mask("RDX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "CWD", {}, {}}), masm::register_mask("RDX"));
}

TEST(MasmCapturePolicy, SharesArchitecturalWriteAndZeroExtensionEffects) {
    const auto rax = masm::register_mask("RAX");
    const auto rdx = masm::register_mask("RDX");
    const auto rsp = masm::register_mask("RSP");
    const auto r15 = masm::register_mask("R15");
    const auto pop = masm::gpr_effects({{}, {}, "POP R15", {}, {}});
    EXPECT_EQ(pop.writes, static_cast<masm::GprMask>(rsp | r15));
    EXPECT_EQ(pop.zero_extends, 0U);
    EXPECT_EQ(masm::gpr_effects({{}, {}, "POP QWORD PTR [RAX]", {}, {}}).writes, rsp);
    EXPECT_EQ(masm::gpr_effects({{}, {}, "CWDE", {}, {}}).zero_extends, rax);
    EXPECT_EQ(masm::gpr_effects({{}, {}, "CDQ", {}, {}}).zero_extends, rdx);
    EXPECT_EQ(masm::gpr_effects({{}, {}, "CDQE", {}, {}}).zero_extends, 0U);
    EXPECT_EQ(masm::gpr_effects({{}, {}, "VZEROUPPER", {}, {}}).writes, 0U);
    for (const auto assembly : {"MOV EAX, EBX", "BTS R14D, 7", "XCHG EAX, ECX",
                                "IMUL R11D, EDX, 2", "MOV AX, BX", "CDQ", "POP R15",
                                "CALL RAX", "UNKNOWN"}) {
        SCOPED_TRACE(assembly);
        const masm::Instruction instruction{{}, {}, assembly, {}, {}};
        const auto effects = masm::gpr_effects(instruction);
        EXPECT_EQ(effects.zero_extends & ~effects.writes, 0U);
        EXPECT_EQ(effects.writes, masm::gpr_write_mask(instruction));
        EXPECT_EQ(effects.zero_extends, masm::zero_extended_gpr_write_mask(instruction));
    }
}

TEST(MasmCapturePolicy, ModelsCallerSavedRegistersAcrossCalls) {
    const auto caller_saved = static_cast<masm::GprMask>(
        masm::register_mask("RAX") | masm::register_mask("RCX") | masm::register_mask("RDX") |
        masm::register_mask("R8") | masm::register_mask("R9") | masm::register_mask("R10") |
        masm::register_mask("R11"));
    for (const auto operation : {"CALL RAX", "CALL QWORD PTR [R15]", "CALLQ RAX"}) {
        const auto writes = masm::gpr_write_mask({{}, {}, operation, {}, {}});
        EXPECT_EQ(writes, caller_saved) << operation;
        EXPECT_EQ(writes & masm::register_mask("R15"), 0U) << operation;
        EXPECT_NE(writes & masm::register_mask("R10"), 0U) << operation;
    }
}

TEST(MasmMaterializationService, PreservesCalleeSavedImageBaseAcrossCalls) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    const core::AddressSpaceId ram{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{ram, offset}; };
    masm::Function function;
    function.instructions = {
        {address(0x140001000U), {0x4CU, 0x8DU, 0x3DU, 0xF9U, 0xEFU, 0xFFU, 0xFFU},
         "LEA R15, [0x140000000]", {}, {}},
        {address(0x140001007U), {0xFFU, 0xD0U}, "CALL RAX", {}, {}},
        {address(0x140001009U), {0xB8U, 1U, 0U, 0U, 0U}, "MOV EAX, 1", {}, {}},
        {address(0x14000100EU), {0x41U, 0x8BU, 0x8CU, 0x87U, 0U, 0x20U, 0U, 0U},
         "MOV ECX, DWORD PTR [R15 + RAX*4h + 2000h]", {}, {}},
        {address(0x140001016U), {0x4CU, 0x01U, 0xF9U}, "ADD RCX, R15", {}, {}},
        {address(0x140001019U), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);

    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, address(0x14000100EU));
    EXPECT_EQ(candidates.front().table, address(0x140002000U));
    EXPECT_EQ(candidates.front().dispatch, address(0x140001019U));
}

TEST(MasmCapturePolicy, RecognizesOnlyProvenX64ImageRelativeSwitchTableSequence) {
    const core::Address load_address{core::AddressSpaceId{"ram"}, 0x140001000U};
    const masm::Instruction load{load_address,
        {0x8BU, 0x04U, 0x8DU, 0x00U, 0x30U, 0x00U, 0x00U},
        "MOV EAX, DWORD PTR [R10+RCX*4+3000h]", {}, {}};
    const masm::Instruction add{{load_address.space, load_address.offset + load.bytes.size()},
        {0x4CU, 0x01U, 0xD0U}, "ADD RAX, R10", {}, {}};
    const masm::Instruction jump{{add.address.space, add.address.offset + add.bytes.size()},
        {0x41U, 0xFFU, 0xE2U}, "JMPRAX", {}, {}};

    const auto selected = masm::resolve_switch_table_base(load, add, jump, 0x140000000U);
    ASSERT_TRUE(selected);
    EXPECT_EQ(selected->address, (core::Address{load_address.space, 0x140003000U}));
    EXPECT_EQ(selected->image_base_register, "R10");

    auto wrong_register = add;
    wrong_register.assembly = "ADD RAX, R11";
    EXPECT_FALSE(masm::resolve_switch_table_base(load, wrong_register, jump, 0x140000000U));

    auto absolute_table = load;
    absolute_table.assembly = "MOV EAX, DWORD PTR [R10+RCX*4+140003000h]";
    EXPECT_FALSE(masm::resolve_switch_table_base(absolute_table, add, jump, 0x140000000U));

    auto wrong_stride = load;
    wrong_stride.assembly = "MOV EAX, DWORD PTR [R10+RCX*8+3000h]";
    EXPECT_FALSE(masm::resolve_switch_table_base(wrong_stride, add, jump, 0x140000000U));

}

TEST(MasmMaterializationService, SelectsSwitchDispatchesFromCapturedInstructionAndReferenceIndexes) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.switch";
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions = {
        {entry, {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U}, "LEA R10, [140000000h]", {}, {}},
        {{entry.space, 0x140001007U}, {0x8BU, 0x04U, 0x8DU, 0x00U, 0x30U, 0x00U, 0x00U},
         "MOV EAX, DWORD PTR [R10+RCX*4+3000h]", {}, {}},
        {{entry.space, 0x14000100EU}, {0x4CU, 0x01U, 0xD0U}, "ADD RAX, R10", {}, {}},
        {{entry.space, 0x140001011U}, {0x41U, 0xFFU, 0xE2U}, "JMPRAX", {}, {}},
    };
    input.functions.push_back(function);
    ASSERT_TRUE(masm::memory_operand(input.functions.front().instructions.front().assembly,
                                     input.preferred_image_base, 0U));
    ASSERT_TRUE(masm::resolve_switch_table_base(input.functions.front().instructions[1U],
                                                input.functions.front().instructions[2U],
                                                input.functions.front().instructions[3U],
                                                input.preferred_image_base));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < function.instructions.size(); ++index)
        locations[function.instructions[index].address].emplace_back(0U, index);
    masm::ReferenceAddressIndex references;
    core::Reference dispatch;
    dispatch.source = function.instructions.back().address;
    dispatch.target = core::Address{entry.space, 0x140004000U};
    dispatch.kind = core::ReferenceKind::computed_jump;
    references[dispatch.source].push_back(dispatch);

    const auto selected = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, references);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected.front().function_index, 0U);
    EXPECT_EQ(selected.front().load, function.instructions[1U].address);
    EXPECT_EQ(selected.front().table, (core::Address{entry.space, 0x140003000U}));
    EXPECT_EQ(selected.front().allowed, (std::set<core::Address>{*dispatch.target}));

    // Computed-jump xrefs are optional evidence: projects that omit indirect-branch targets must still reach
    // bounded table-byte and destination validation for this structurally proven sequence.
    const auto unindexed = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(unindexed.size(), 1U);
    EXPECT_EQ(unindexed.front().table, selected.front().table);
    EXPECT_TRUE(unindexed.front().allowed.empty());

    input.functions.front().instructions.front().assembly = "LEA R10, [__ImageBase]";
    input.functions.front().instructions.front().references.push_back(
        {core::Address{entry.space, input.preferred_image_base}, masm::ReferenceKind::global,
         "__ImageBase", "__ImageBase", 0U});
    const auto symbol_anchored = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, references);
    ASSERT_EQ(symbol_anchored.size(), 1U);
    EXPECT_EQ(symbol_anchored.front().table, selected.front().table);

    // A prior anchor is not proof that the base survives an intervening write.
    for (const auto clobber : {"MOV R10B, AL", "XOR R10D, R10D", "CALL RAX"}) {
        SCOPED_TRACE(clobber);
        auto modified = function;
        for (std::size_t i = 1U; i < modified.instructions.size(); ++i)
            modified.instructions[i].address.offset += 3U;
        modified.instructions.insert(modified.instructions.begin() + 1U,
            masm::Instruction{{entry.space, entry.offset + 7U}, {0x90U, 0x90U, 0x90U}, clobber, {}, {}});
        masm::Input clobbered = input;
        clobbered.functions.front() = std::move(modified);
        masm::InstructionLocationIndex clobbered_locations;
        for (std::size_t i{}; i < clobbered.functions.front().instructions.size(); ++i)
            clobbered_locations[clobbered.functions.front().instructions[i].address].emplace_back(0U, i);
        EXPECT_TRUE(masm::MaterializationService{}.detect_switch_table_dispatches(
            clobbered, clobbered_locations, {}).empty());
    }

    function.instructions[2U].assembly = "ADD RAX, R11";
    input.functions.front() = std::move(function);
    EXPECT_TRUE(masm::MaterializationService{}.detect_switch_table_dispatches(
                    input, locations, references).empty());
}

/// Confirms that the same guarded RVA dispatch is recognized whether Listing prints its displacement numerically or
/// binds the encoded field to a decorated `IMAGEREL` symbol before switch analysis.
TEST(MasmMaterializationService, RecognizesNumericAndSymbolicSwitchDisplacementsAfterGuardAndPadding) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    const core::AddressSpaceId ram{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{ram, offset}; };
    function.instructions = {
        {address(0x1401eeb56U), {0x4CU, 0x8DU, 0x15U, 0U, 0U, 0U, 0U},
         "LEA R10, [140000000h]", {}, {}},
        {address(0x1401eeb5dU), {0x0FU, 0xB6U, 0xD2U}, "MOVZX EDX, DL", {}, {}},
        {address(0x1401eeb60U), {0x49U, 0xBBU, 1U, 1U, 1U, 1U, 1U, 1U, 1U, 1U},
         "MOV R11, 101010101010101h", {}, {}},
        {address(0x1401eeb6aU), {0x4CU, 0x0FU, 0xAFU, 0xDAU}, "IMUL R11, RDX", {}, {}},
        {address(0x1401eeb6eU), {0x66U, 0x49U, 0x0FU, 0x6EU, 0xC3U}, "MOVQ XMM0, R11", {}, {}},
        {address(0x1401eeb73U), {0x49U, 0x83U, 0xF8U, 0x0FU}, "CMP R8, 0Fh", {}, {}},
        {address(0x1401eeb77U), {0x0FU, 0x87U, 0x83U, 0U, 0U, 0U}, "JA NEAR PTR 1401eec00h",
         address(0x1401eec00U), {}},
        {address(0x1401eeb7dU), {0x0FU, 0x1FU, 0U}, "NOP DWORD PTR [RAX]", {}, {}},
        {address(0x1401eeb80U), {0x4CU, 0x01U, 0xC1U}, "ADD RCX, R8", {}, {}},
        {address(0x1401eeb83U), {0x47U, 0x8BU, 0x8CU, 0x82U, 0xC0U, 0xF6U, 0x2DU, 0U},
         "MOV R9D, DWORD PTR [R10 + R8*4h + 2DF6C0h]", {}, {}},
        {address(0x1401eeb8bU), {0x4DU, 0x01U, 0xD1U}, "ADD R9, R10", {}, {}},
        {address(0x1401eeb8eU), {0x41U, 0xFFU, 0xE1U}, "JMP R9", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);

    ASSERT_TRUE(masm::parse_rva_table_load(input.functions.front().instructions[9U], input.preferred_image_base));
    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, address(0x1401eeb83U));
    EXPECT_EQ(candidates.front().table, address(0x1402df6c0U));
    EXPECT_EQ(candidates.front().slot_count, 16U);

    // Re-decompilation may resolve the same encoded displacement to a source symbol before MASM policy inspects it.
    input.functions.front().instructions[9U].assembly =
        "MOV R9D, DWORD PTR [R10 + R8*4h + IMAGEREL ?dispatch_table@@3IA]";
    const auto symbolic_candidates = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, {});
    ASSERT_EQ(symbolic_candidates.size(), 1U);
    EXPECT_EQ(symbolic_candidates.front().load, address(0x1401eeb83U));
    EXPECT_EQ(symbolic_candidates.front().table, address(0x1402df6c0U));
    EXPECT_EQ(symbolic_candidates.front().slot_count, 16U);
}

/// Replays the disassembly shape where the Listing has replaced a PE-relative table displacement with its symbol;
/// the raw disp32 and verified destination chain must still identify the table independently of its symbol name.
TEST(MasmMaterializationService, RecognizesNumericAndSymbolizedTableInImageBaseDispatchSequence) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    const core::AddressSpaceId ram{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{ram, offset}; };
    masm::Function function;
    function.instructions = {
        {address(0x14002bb12U), {0x4CU, 0x8DU, 0x3DU, 0xE7U, 0x44U, 0xFDU, 0xFFU},
         "LEA R15, [0x140000000]", {}, {}},
        {address(0x14002bb19U), {0x0FU, 0x1FU, 0x80U, 0U, 0U, 0U, 0U},
         "NOP DWORD PTR [RAX]", {}, {}},
        {address(0x14002bb20U), {0x48U, 0x63U, 0x46U, 0x40U}, "MOVSXD RAX, DWORD PTR [RSI + 40h]", {}, {}},
        {address(0x14002bb24U), {0x83U, 0xF8U, 0x10U}, "CMP EAX, 10h", {}, {}},
        {address(0x14002bb27U), {0x0FU, 0x87U, 0U, 0U, 0U, 0U}, "JA NEAR PTR 14002ca1eh",
         address(0x14002ca1eU), {}},
        {address(0x14002bb2dU), {0x41U, 0x8BU, 0x8CU, 0x87U, 0x50U, 0xCCU, 0x02U, 0U},
         "MOV ECX, DWORD PTR [R15 + RAX*0x4 + 0x2cc50]",
         {}, {}},
        {address(0x14002bb35U), {0x4CU, 0x01U, 0xF9U}, "ADD RCX, R15", {}, {}},
        {address(0x14002bb38U), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
    const auto load = input.functions.front().instructions[5U];
    const auto parsed = masm::parse_rva_table_load(load, input.preferred_image_base);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->table.address, address(0x14002cc50U));
    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, address(0x14002bb2dU));
    EXPECT_EQ(candidates.front().table, address(0x14002cc50U));
    EXPECT_EQ(candidates.front().dispatch, address(0x14002bb38U));

    // Some Listing representations bind the same encoded disp32 to a MASM IMAGEREL symbol.
    input.functions.front().instructions[5U].assembly =
        "MOV ECX, DWORD PTR [R15 + RAX*4h + IMAGEREL ?switchdataD_14002cc50@n_14002bb38@switchD@@3IA]";
    const auto symbolized_candidates = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, {});
    ASSERT_EQ(symbolized_candidates.size(), 1U);
    EXPECT_EQ(symbolized_candidates.front().table, address(0x14002cc50U));

    // RPC Listing keeps Ghidra's C-style numeric spelling before the MASM renderer normalizes literals.
    input.functions.front().instructions[5U].assembly =
        "MOV ECX, dword ptr [R15 + RAX*0x4 + 0x2cc50]";
    const auto listing_candidates = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, {});
    ASSERT_EQ(listing_candidates.size(), 1U);
    EXPECT_EQ(listing_candidates.front().table, address(0x14002cc50U));
}

TEST(MasmMaterializationService, ResolvesDispatchBeforeConnectingComputedCaseBackedges) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    const core::AddressSpaceId space{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{space, offset}; };
    masm::Function function;
    function.instructions = {
        {address(0x140001000U), {0x4CU, 0x8DU, 0x3DU, 0U, 0U, 0U, 0U},
         "LEA R15, [140000000h]", {}, {}},
        {address(0x140001007U), {0x41U, 0x8BU, 0x8CU, 0x87U, 0U, 0x30U, 0U, 0U},
         "MOV ECX, DWORD PTR [R15 + RAX*4h + 3000h]", {}, {}},
        {address(0x14000100FU), {0x49U, 0x03U, 0xCFU}, "ADD RCX, R15", {}, {}},
        {address(0x140001012U), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
        // This computed-jump case modifies another register and loops to the dispatcher. Before its table is
        // resolved, the case has no captured predecessor. Once connected, its known destination write must retain
        // the callee-saved image-base fact through the backedge.
        {address(0x140001100U), {0x41U, 0x0FU, 0xBAU, 0xEEU, 0x07U}, "BTS R14D, 7", {}, {}},
        {address(0x140001105U), {0xE9U, 0U, 0U, 0U, 0U}, "JMP 140001007h", address(0x140001007U), {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);

    const masm::MaterializationService service;
    auto candidates = service.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, address(0x140003000U));

    ASSERT_TRUE(candidates.front().dispatch);
    input.verified_dispatch_targets.emplace(*candidates.front().dispatch,
                                           std::vector<core::Address>{address(0x140001100U)});
    candidates = service.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, address(0x140003000U));
}

TEST(MasmMaterializationService, RecognizesTwoStageRvaSwitchAfterByteLookupAndDefaultBranch) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    const core::AddressSpaceId ram{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{ram, offset}; };
    function.instructions = {
        {address(0x14003c2d8U), {0x8BU, 0x43U, 0x14U}, "MOV EAX, dword ptr [RBX + 14h]", {}, {}},
        {address(0x14003c2dbU), {0xFFU, 0xC0U}, "INC EAX", {}, {}},
        {address(0x14003c2ddU), {0x83U, 0xF8U, 0x7EU}, "CMP EAX, 7Eh", {}, {}},
        {address(0x14003c2e0U), {0x0FU, 0x87U, 0xCDU, 0U, 0U, 0U}, "JA NEAR PTR 14003c3b3h",
         address(0x14003c3b3U), {}},
        {address(0x14003c2e6U), {0x48U, 0x8DU, 0x15U, 0U, 0U, 0U, 0U},
         "LEA RDX, [140000000h]", {}, {}},
        {address(0x14003c2edU), {0x48U, 0x98U}, "CDQE", {}, {}},
        {address(0x14003c2efU), {0x0FU, 0xB6U, 0x84U, 0x02U, 0x68U, 0xC4U, 0x03U, 0U},
         "MOVZX EAX, byte ptr [RDX + RAX*1h + 3c468h]", {}, {}},
        {address(0x14003c2f7U), {0x8BU, 0x8CU, 0x82U, 0x34U, 0xC4U, 0x03U, 0U},
         "MOV ECX, dword ptr [RDX + RAX*4h + 3c434h]", {}, {}},
        {address(0x14003c2feU), {0x48U, 0x03U, 0xCAU}, "ADD RCX, RDX", {}, {}},
        {address(0x14003c301U), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);

    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, address(0x14003c2f7U));
    EXPECT_EQ(candidates.front().table, address(0x14003c434U));
}

TEST(MasmMaterializationService, DiscoversNestedRvaDispatchAfterValidatedCaseTargetsConnectItsBlock) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    const core::AddressSpaceId ram{"ram"};
    const auto address = [&](std::uint64_t offset) { return core::Address{ram, offset}; };
    masm::Function function;
    function.instructions = {
        {address(0x140001000U), {0x48U, 0x8DU, 0x35U, 0U, 0U, 0U, 0U},
         "LEA RSI, [140000000h]", {}, {}},
        {address(0x140001007U), {0x41U, 0x0FU, 0xB6U, 0x10U}, "MOVZX EDX, BYTE PTR [R8]", {}, {}},
        {address(0x14000100BU), {0x83U, 0xFAU, 0x09U}, "CMP EDX, 9", {}, {}},
        {address(0x14000100EU), {0x77U, 0x35U}, "JA 140001045h", address(0x140001045U), {}},
        {address(0x140001010U), {0x48U, 0x63U, 0xC2U}, "MOVSXD RAX, EDX", {}, {}},
        {address(0x140001013U), {0x8BU, 0x8CU, 0x86U, 0xC8U, 0x0FU, 0x07U, 0U},
         "MOV ECX, DWORD PTR [RSI + RAX*4h + 70fc8h]", {}, {}},
        {address(0x14000101AU), {0x48U, 0x03U, 0xCEU}, "ADD RCX, RSI", {}, {}},
        {address(0x14000101DU), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);

    const masm::MaterializationService service;
    std::set<masm::SwitchTableDispatchIdentity> discovered;
    auto candidates = service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered);
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, address(0x140070FC8U));
    ASSERT_TRUE(candidates.front().dispatch);

    input.verified_dispatch_targets[*candidates.front().dispatch] = {address(0x14000101FU)};
    // Model the bounded gap decoder discovering a previously uncaptured case block only after its
    // destination was validated from the first table.
    auto& instructions = input.functions.front().instructions;
    instructions.insert(instructions.end(), {
        {address(0x14000101FU), {0x83U, 0xFAU, 0x09U}, "CMP EDX, 9", {}, {}},
        {address(0x140001022U), {0x77U, 0x21U}, "JA 140001045h", address(0x140001045U), {}},
        {address(0x140001024U), {0x8BU, 0x8CU, 0x96U, 0xF0U, 0x0FU, 0x07U, 0U},
         "MOV ECX, DWORD PTR [RSI + RDX*4h + 70ff0h]", {}, {}},
        {address(0x14000102BU), {0x48U, 0x03U, 0xCEU}, "ADD RCX, RSI", {}, {}},
        {address(0x14000102EU), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    });
    service.order_captured_instructions(input, locations);
    candidates = service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered);
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, address(0x140001024U));
    EXPECT_EQ(candidates.front().table, address(0x140070FF0U));
}

// A byte selector can index a smaller RVA table through a different register. Recover the second table even when
// its load overwrites the addressing base, but only when the following straight-line path reloads the full VA.
TEST(MasmMaterializationService, RecognizesEquivalentRvaDispatchDataFlow) {
    const auto discover = [](const std::vector<std::string>& suffix) {
        masm::Input input;
        input.preferred_image_base = 0x140000000U;
        masm::Function function;
        const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
        function.instructions = {
            {entry, {0x4CU, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U}, "LEA R9, [140000000h]", {}, {}},
            {{entry.space, entry.offset + 7U}, {0x41U, 0x8BU, 0x84U, 0x89U, 0U, 0x30U, 0U, 0U},
             "MOV EAX, DWORD PTR [R9+RCX*4+3000h]", {}, {}},
        };
        auto offset = entry.offset + 15U;
        for (const auto& instruction : suffix) {
            // These tests isolate normalized Listing semantics, not decoder byte equivalence.
            function.instructions.push_back({{entry.space, offset}, {0x90U}, instruction, {}, {}});
            ++offset;
        }
        input.functions.push_back(std::move(function));
        masm::InstructionLocationIndex locations;
        for (std::size_t i{}; i < input.functions.front().instructions.size(); ++i)
            locations[input.functions.front().instructions[i].address].emplace_back(0U, i);
        return masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    };
    for (const auto& sequence : std::vector<std::vector<std::string>>{
             {"MOV EDX, EAX", "ADD RDX, R9", "JMP RDX"},
             {"MOV R11, RAX", "XOR EDX, EDX", "LEA R10, [R11+R9]", "MOV R8, R10", "JMP R8"},
             {"ADD R9, RAX", "JMP R9"},
             {"LEA RAX, [R9+RAX]", "NOP", "JMP RAX"},
             {"MOV R10, R9", "ADD RAX, R10", "JMP RAX"}}) {
        const auto candidates = discover(sequence);
        ASSERT_EQ(candidates.size(), 1U);
        EXPECT_EQ(candidates.front().table.offset, 0x140003000U);
    }
    for (const auto& sequence : std::vector<std::vector<std::string>>{
             {"MOV EDX, EAX", "XOR EDX, EDX", "ADD RDX, R9", "JMP RDX"},
             {"ADD RAX, R9", "MOV AL, 0", "JMP RAX"},
             {"ADD RAX, R9", "MOV EAX, EAX", "JMP RAX"},
             {"LEA RAX, [R9+RAX+1]", "JMP RAX"},
             {"ADD RAX, R9", "CALL RDX", "JMP RAX"}})
        EXPECT_TRUE(discover(sequence).empty());
}

/// Verifies that vector/FPU instructions preserve unrelated GPR facts while explicit GPR extraction still kills its
/// destination. This is required when an image-base register survives SIMD save/restore code around a switch.
TEST(MasmMaterializationService, PreservesImageBaseAcrossVectorInstructions) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.switch.vector_interlude";
    const core::AddressSpaceId space{"ram"};
    auto cursor = 0x140001000U;
    auto append = [&](std::vector<std::uint8_t> bytes, std::string assembly) {
        function.instructions.push_back({core::Address{space, cursor}, std::move(bytes), std::move(assembly), {}, {}});
        cursor += function.instructions.back().bytes.size();
    };

    masm::Instruction image_base{core::Address{space, cursor}, {0x48U, 0x8DU, 0x35U, 0U, 0U, 0U, 0U},
                                 "LEA RSI, [__ImageBase]", {}, {}};
    image_base.references.push_back({core::Address{space, input.preferred_image_base}, masm::ReferenceKind::global,
                                     "__ImageBase", "__ImageBase", 0U});
    function.instructions.push_back(std::move(image_base));
    cursor += 7U;
    append({0x0FU, 0x28U, 0x04U, 0x24U}, "MOVAPS XMM0, XMMWORD PTR [RSP]");
    append({0x0FU, 0x57U, 0xC9U}, "XORPS XMM1, XMM1");
    append({0xF3U, 0x0FU, 0x7FU, 0x4CU, 0x24U, 0x20U},
           "MOVDQU XMMWORD PTR [RSP + 20h], XMM1");
    append({0x8BU, 0x8CU, 0x96U, 0U, 0x30U, 0U, 0U},
           "MOV ECX, DWORD PTR [RSI + RDX*4h + 3000h]");
    append({0x48U, 0x03U, 0xCEU}, "ADD RCX, RSI");
    append({0xFFU, 0xE1U}, "JMP RCX");
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, (core::Address{space, 0x140003000U}));

    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "PMOVMSKB EAX, XMM0", {}, {}}), masm::register_mask("RAX"));
    EXPECT_EQ(masm::gpr_write_mask({{}, {}, "MOVDQU XMMWORD PTR [RSP + 20h], XMM1", {}, {}}), 0U);
}

TEST(MasmMaterializationService, DetectsSwitchDispatchWithIndependentImageBaseReload) {
    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    masm::Function function;
    function.entity_id = "fn.remapped_switch";
    function.instructions = {
        {entry, {0x83U, 0xFAU, 0x20U}, "CMP EDX, 20h", {}, {}},
        {{entry.space, entry.offset + 3U}, {0x77U, 0x3BU}, "JA 140001040h",
         core::Address{entry.space, entry.offset + 0x40U}, {}},
        {{entry.space, entry.offset + 5U}, {0x48U, 0x8DU, 0x0DU, 0xF4U, 0xEFU, 0xFFU, 0xFFU},
         "LEA RCX, [140000000h]", {}, {}},
        {{entry.space, entry.offset + 12U}, {0x0FU, 0xB6U, 0x84U, 0x11U, 0x20U, 0x30U, 0U, 0U},
         "MOVZX EAX, BYTE PTR [RCX+RDX*1+3020h]", {}, {}},
        {{entry.space, entry.offset + 20U}, {0x8BU, 0x8CU, 0x81U, 0U, 0x30U, 0U, 0U},
         "MOV ECX, DWORD PTR [RCX+RAX*4+3000h]", {}, {}},
        {{entry.space, entry.offset + 27U}, {0x90U}, "NOP", {}, {}},
        {{entry.space, entry.offset + 28U}, {0x48U, 0x8DU, 0x05U, 0xDDU, 0xEFU, 0xFFU, 0xFFU},
         "LEA RAX, [140000000h]", {}, {}},
        {{entry.space, entry.offset + 35U}, {0x48U, 0x03U, 0xC8U}, "ADD RCX, RAX", {}, {}},
        {{entry.space, entry.offset + 38U}, {0x90U}, "NOP", {}, {}},
        {{entry.space, entry.offset + 39U}, {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(function);
    const auto discover = [&] {
        masm::InstructionLocationIndex locations;
        for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
            locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
        return masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    };

    const auto candidates = discover();
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().load, function.instructions[4U].address);
    EXPECT_EQ(candidates.front().table, (core::Address{entry.space, 0x140003000U}));
    EXPECT_TRUE(candidates.front().uses_reloaded_image_base);
    EXPECT_FALSE(candidates.front().slot_count); // The outer byte-map guard does not bound the DWORD index.

    auto& instructions = input.functions.front().instructions;
    instructions[6U].assembly = "LEA RAX, [__ImageBase]";
    instructions[6U].references.push_back({{entry.space, input.preferred_image_base}, masm::ReferenceKind::global,
                                           "__ImageBase", "__ImageBase", 0U});
    EXPECT_EQ(discover().size(), 1U);

    // Even with an xref to the image base, these instructions do not establish the surviving 64-bit ADD input.
    for (const auto reload : {"LEA EAX, [__ImageBase]", "LEA RAX, [RDX+140000000h]",
                               "LEA RDX, [__ImageBase]", "MOV RAX, RDX"}) {
        SCOPED_TRACE(reload);
        instructions[6U].assembly = reload;
        EXPECT_TRUE(discover().empty());
    }

    instructions = function.instructions;
    instructions[5U].assembly = "LEA RCX, [140000000h]";
    EXPECT_TRUE(discover().empty()) << "A reload into RCX loses the table entry.";
    instructions = function.instructions;
    ++instructions[6U].address.offset;
    EXPECT_TRUE(discover().empty()) << "The matcher must not step over an uncovered byte.";
}

TEST(MasmMaterializationService, DiscoversNestedSwitchAfterAppendingCapturedCaseInstructions) {
    masm::Input input;
    input.implementation_relative_path = "functions/nested_switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.nested_switch";
    const core::AddressSpaceId space{"ram"};
    const core::Address entry{space, 0x140001000U};
    masm::Instruction image_base{entry, {0x4CU, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U},
                                 "LEA R9, [__ImageBase]", {}, {}};
    image_base.references.push_back({core::Address{space, input.preferred_image_base},
                                     masm::ReferenceKind::global, "__ImageBase", "__ImageBase", 0U});
    function.instructions = {
        std::move(image_base),
        {{space, 0x140001007U}, {0x41U, 0x8BU, 0x0CU, 0x81U, 0U, 0x30U, 0U, 0U},
         "MOV ECX, DWORD PTR [R9+RAX*4+3000h]", {}, {}},
        {{space, 0x14000100FU}, {0x49U, 0x01U, 0xC9U}, "ADD RCX, R9", {}, {}},
        {{space, 0x140001012U}, {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
    std::set<masm::SwitchTableDispatchIdentity> discovered;
    const masm::MaterializationService service;
    auto initial = service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered);
    ASSERT_EQ(initial.size(), 1U);
    EXPECT_EQ(initial.front().table, (core::Address{space, 0x140003000U}));

    auto& instructions = input.functions.front().instructions;
    const auto append = [&](core::Address address, std::vector<std::uint8_t> bytes, std::string assembly,
                            std::optional<core::Address> branch_target = std::nullopt) {
        const auto index = instructions.size();
        instructions.push_back({address, std::move(bytes), std::move(assembly), branch_target, {}});
        locations[address].emplace_back(0U, index);
    };
    append({space, 0x140001100U}, {0x83U, 0xFAU, 0x09U}, "CMP EDX, 9h");
    append({space, 0x140001103U}, {0x77U, 0x1BU}, "JA L_nested_default", core::Address{space, 0x140001120U});
    append({space, 0x140001105U}, {0x41U, 0x8BU, 0x8CU, 0x91U, 0x28U, 0x30U, 0U, 0U},
           "MOV ECX, DWORD PTR [R9+RDX*4+3028h]");
    append({space, 0x14000110DU}, {0x49U, 0x01U, 0xC9U}, "ADD RCX, R9");
    append({space, 0x140001110U}, {0xFFU, 0xE1U}, "JMP RCX");

    // A recovered block can arrive out of address order across capture waves.
    std::ranges::reverse(instructions);
    service.order_captured_instructions(input, locations);
    // Address order alone does not prove the image-base value at a disconnected block.
    EXPECT_TRUE(service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered).empty());
    ASSERT_TRUE(initial.front().dispatch);
    input.verified_dispatch_targets[*initial.front().dispatch] = {{space, 0x140001100U}};
    auto nested = service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered);
    ASSERT_EQ(nested.size(), 1U);
    EXPECT_EQ(nested.front().load, (core::Address{space, 0x140001105U}));
    EXPECT_EQ(nested.front().table, (core::Address{space, 0x140003028U}));
    EXPECT_TRUE(service.discover_unseen_switch_table_dispatches(input, locations, {}, discovered).empty());
}

TEST(MasmMaterializationService, RequiresImageBaseOnEveryCapturedIncomingPath) {
    const auto discover = [](std::string alternate) {
        masm::Input input;
        input.preferred_image_base = 0x140000000U;
        masm::Function function;
        const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
        const auto address = [&](std::uint64_t delta) { return core::Address{entry.space, entry.offset + delta}; };
        function.instructions = {
            {address(0U), {0x4CU, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U}, "LEA R9, [140000000h]", {}, {}},
            {address(7U), {0x4DU, 0x89U, 0xCAU}, "MOV R10, R9", {}, {}},
            {address(10U), {0x85U, 0xD2U}, "TEST EDX, EDX", {}, {}},
            {address(12U), {0x74U, 0x03U}, "JZ 140001011h", address(17U), {}},
            {address(14U), {0x4DU, 0x31U, 0xD2U}, std::move(alternate), {}, {}},
            {address(17U), {0x41U, 0x8BU, 0x84U, 0x8AU, 0U, 0x30U, 0U, 0U},
             "MOV EAX, DWORD PTR [R10+RCX*4+3000h]", {}, {}},
            {address(25U), {0x4CU, 0x01U, 0xD0U}, "ADD RAX, R10", {}, {}},
            {address(28U), {0xFFU, 0xE0U}, "JMP RAX", {}, {}},
        };
        input.functions.push_back(std::move(function));
        masm::InstructionLocationIndex locations;
        for (std::size_t i{}; i < input.functions.front().instructions.size(); ++i)
            locations[input.functions.front().instructions[i].address].emplace_back(0U, i);
        return masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    };
    EXPECT_TRUE(discover("XOR R10, R10").empty());
    EXPECT_TRUE(discover("MOV R10B, AL").empty());
    EXPECT_EQ(discover("MOV R10, R9").size(), 1U);
    EXPECT_EQ(discover("MOV R11, R9").size(), 1U);
}

TEST(MasmMaterializationService, InfersSwitchSlotLimitFromGuardedSourceIndexRegister) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.switch.bound";
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    function.instructions = {
        {entry, {0x4CU, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U}, "LEA R9, [140000000h]", {}, {}},
        {{entry.space, 0x140001007U}, {0x83U, 0xFAU, 0x09U}, "CMP EDX, 9h", {}, {}},
        {{entry.space, 0x14000100AU}, {0x77U, 0x34U}, "JA 140001040h", core::Address{entry.space, 0x140001040U}, {}},
        {{entry.space, 0x14000100CU}, {0x48U, 0x63U, 0xC2U}, "MOVSXD RAX, EDX", {}, {}},
        {{entry.space, 0x14000100FU}, {0x41U, 0x8BU, 0x0CU, 0x81U, 0U, 0x30U, 0U, 0U},
         "MOV ECX, DWORD PTR [R9+RAX*4+3000h]", {}, {}},
        {{entry.space, 0x140001017U}, {0x4CU, 0x01U, 0xC9U}, "ADD RCX, R9", {}, {}},
        {{entry.space, 0x14000101AU}, {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
    masm::SwitchTableDiscoveryStats stats;
    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, {}, &stats);

    EXPECT_EQ(stats.parsed_table_load_count, 1U);
    EXPECT_EQ(stats.load_without_image_base_count, 0U);
    EXPECT_EQ(stats.suffix_indirect_jump_count, 1U);
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, (core::Address{entry.space, 0x140003000U}));
    ASSERT_TRUE(candidates.front().slot_count.has_value());
    EXPECT_EQ(*candidates.front().slot_count, 10U);
}

TEST(MasmMaterializationService, DiscoversImageRelativeDispatchWithCombinedSelectorIndex) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.switch.combined_selector";
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140109010U};
    auto cursor = entry.offset;
    const auto append = [&](std::vector<std::uint8_t> bytes, std::string assembly) {
        function.instructions.push_back(
            {{entry.space, cursor}, std::move(bytes), std::move(assembly), {}, {}});
        cursor += function.instructions.back().bytes.size();
    };
    append({0xBAU, 4U, 0U, 0U, 0U}, "MOV EDX, 4");
    append({0xB8U, 2U, 0U, 0U, 0U}, "MOV EAX, 2");
    append({0x41U, 0x80U, 0x78U, 0x14U, 0U}, "CMP BYTE PTR [R8 + 14h], CL");
    append({0x0FU, 0x45U, 0xD1U}, "CMOVNZ EDX, ECX");
    append({0x80U, 0x7BU, 0x14U, 0U}, "CMP BYTE PTR [RBX + 14h], CL");
    append({0x0FU, 0x45U, 0xC1U}, "CMOVNZ EAX, ECX");
    append({0x09U, 0xD0U}, "OR EAX, EDX");
    append({0x48U, 0x8DU, 0x15U, 0U, 0U, 0U, 0U}, "LEA RDX, [140000000h]");
    append({0x41U, 0x80U, 0x7BU, 0x14U, 0U}, "CMP BYTE PTR [R11 + 14h], CL");
    append({0x0FU, 0x94U, 0xC1U}, "SETZ CL");
    append({0x09U, 0xC8U}, "OR EAX, ECX");
    append({0x8BU, 0x8CU, 0x82U, 0xA8U, 0x98U, 0x10U, 0U},
           "MOV ECX, DWORD PTR [RDX + RAX*4h + 1098A8h]");
    append({0x48U, 0x01U, 0xD1U}, "ADD RCX, RDX");
    append({0xFFU, 0xE1U}, "JMP RCX");
    input.functions.push_back(std::move(function));

    masm::InstructionLocationIndex locations;
    for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
        locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
    masm::SwitchTableDiscoveryStats stats;
    const auto candidates = masm::MaterializationService{}.detect_switch_table_dispatches(
        input, locations, {}, &stats);

    EXPECT_EQ(stats.parsed_table_load_count, 1U);
    EXPECT_EQ(stats.load_without_image_base_count, 0U);
    EXPECT_EQ(stats.suffix_indirect_jump_count, 1U);
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front().table, (core::Address{entry.space, 0x1401098A8U}));
    EXPECT_EQ(candidates.front().dispatch, (core::Address{entry.space, cursor - 2U}));
}

TEST(MasmMaterializationService, Infers64BitSwitchIndexExtentFromZeroExtended32BitDefinitions) {
    const auto candidates_for = [](std::string producer, std::vector<std::uint8_t> producer_bytes) {
        masm::Input input;
        input.implementation_relative_path = "functions/switches.cpp";
        input.preferred_image_base = 0x140000000U;
        masm::Function function;
        function.entity_id = "fn.switch.zero_extended_index";
        const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
        auto cursor = entry.offset;
        const auto append = [&](std::vector<std::uint8_t> bytes, std::string assembly,
                                std::optional<core::Address> branch_target = std::nullopt) {
            function.instructions.push_back(
                {core::Address{entry.space, cursor}, std::move(bytes), std::move(assembly), branch_target, {}});
            cursor += function.instructions.back().bytes.size();
        };
        append({0x4CU, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U}, "LEA R9, [140000000h]");
        append(std::move(producer_bytes), std::move(producer));
        append({0x8DU, 0x42U, 0xFBU}, "LEA EAX, [RDX - 5h]");
        append({0x3CU, 0x02U}, "CMP AL, 2h");
        append({0x77U, 0x6DU}, "JA L_range_fallback", core::Address{entry.space, 0x140001080U});
        append({0x83U, 0xFAU, 0x09U}, "CMP EDX, 9h");
        append({0x77U, 0x68U}, "JA L_switch_default", core::Address{entry.space, 0x140001080U});
        append({0x41U, 0x8BU, 0x8CU, 0x91U, 0U, 0x30U, 0U, 0U},
               "MOV ECX, DWORD PTR [R9 + RDX*4h + 3000h]");
        append({0x4CU, 0x01U, 0xC9U}, "ADD RCX, R9");
        append({0xFFU, 0xE1U}, "JMP RCX");
        input.functions.push_back(std::move(function));

        masm::InstructionLocationIndex locations;
        for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
            locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
        return masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    };

    for (const auto& [producer, bytes] : std::array{
             std::pair{std::string{"MOVZX EDX, BYTE PTR [R15]"}, std::vector<std::uint8_t>{0x41U, 0x0FU, 0xB6U, 0x17U}},
             std::pair{std::string{"MOV EDX, EAX"}, std::vector<std::uint8_t>{0x89U, 0xC2U}},
             std::pair{std::string{"XOR EDX, EDX"}, std::vector<std::uint8_t>{0x31U, 0xD2U}}}) {
        SCOPED_TRACE(producer);
        const auto candidates = candidates_for(producer, bytes);
        ASSERT_EQ(candidates.size(), 1U);
        ASSERT_TRUE(candidates.front().slot_count.has_value());
        EXPECT_EQ(*candidates.front().slot_count, 10U);
    }

    const auto partial_write = candidates_for(
        "MOV DL, BYTE PTR [R15]", {0x41U, 0x8AU, 0x17U});
    ASSERT_EQ(partial_write.size(), 1U);
    EXPECT_FALSE(partial_write.front().slot_count.has_value());
}

TEST(MasmCapturePolicy, TransfersGuardedBoundsOnlyThroughProvenRegisterValues) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto infer = [&](std::string guard, std::string index, const std::vector<std::string>& suffix,
                           bool bypass = false) {
        std::vector<masm::Instruction> instructions;
        auto offset = entry.offset;
        const auto append = [&](std::string assembly, std::optional<core::Address> target = std::nullopt) {
            instructions.push_back({{entry.space, offset++}, {0x90U}, std::move(assembly), target, {}});
        };
        append(std::move(guard));
        append("JA fallback", core::Address{entry.space, entry.offset + 0x100U});
        for (const auto& instruction : suffix)
            append(instruction);
        const auto load = instructions.size();
        append("MOV ECX, DWORD PTR [R9+RAX*4+3000h]");
        if (bypass)
            append("JMP load", instructions[load].address);
        return masm::infer_guarded_index_count(instructions, load, index);
    };
    EXPECT_EQ(infer("CMP EAX, 9", "RAX", {"CDQE"}), 10U);
    EXPECT_FALSE(infer("CMP EDX, 9", "RDX", {"CDQE"}));
    EXPECT_EQ(infer("CMP EDX, 9", "RAX", {"MOV EAX, EDX", "MOV R10, RAX", "MOV RAX, R10"}), 10U);
    EXPECT_EQ(infer("CMP RDX, 9", "RDX", {"CMP RDX, 0", "NOP"}), 10U);
    EXPECT_FALSE(infer("CMP RDX, 9", "RDX", {"XCHG RAX, RDX"}));
    EXPECT_FALSE(infer("CMP RDX, 9", "RDX", {"NOP"}, true));
    EXPECT_FALSE(infer("CMP AH, 9", "RAX", {"MOVZX EAX, AL"}));
}

TEST(MasmCapturePolicy, AcceptsOnlyProvenEqualityBypassesAroundGuardedByteReads) {
    const auto infer = [](const std::vector<std::string>& assembly, std::size_t guarded_compare,
                          std::size_t load, std::size_t equality_branch, std::size_t bypass_jump,
                          std::size_t equality_compare, std::string_view index_register = "RAX") {
        const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
        std::vector<masm::Instruction> instructions;
        instructions.reserve(assembly.size());
        for (std::size_t i{}; i < assembly.size(); ++i) {
            std::optional<core::Address> target;
            if (i == equality_branch)
                target = core::Address{entry.space, entry.offset + equality_compare};
            else if (i == bypass_jump)
                target = core::Address{entry.space, entry.offset + load - 1U};
            else if (i == guarded_compare + 1U)
                target = core::Address{entry.space, entry.offset + 0x100U};
            instructions.push_back({{entry.space, entry.offset + i}, {0x90U}, assembly[i], target, {}});
        }
        return masm::infer_guarded_index_count(instructions, load, index_register);
    };

    // The compiler computes the index before the equality test, then bypasses the range check
    // only for the single selector value that yields index 11.
    const std::vector<std::string> lea_before_equality{
        "MOV EDX, DWORD PTR [R12]", "LEA EAX, [RDX + 1h]", "CMP EDX, 0Ah", "JNZ L_guard",
        "INC qword ptr [RDI + 30h]", "MOV qword ptr [RDI + 28h], R15", "JMP L_load",
        "CMP EAX, 0F5h", "JA L_fallback", "CDQE", "MOVZX EAX, BYTE PTR [R8 + RAX + 6190Ch]"};
    EXPECT_EQ(infer(lea_before_equality, 7U, 10U, 3U, 6U, 7U), 246U);

    // The equivalent lowering compares the index itself and increments it on the equality path.
    const std::vector<std::string> increment_on_equality{
        "MOV EAX, DWORD PTR [RBX + 14h]", "CMP EAX, 0Ah", "JNZ L_guard", "INC EAX",
        "MOV qword ptr [RBX + 28h], R12", "JMP L_load", "INC EAX", "CMP EAX, 0F5h",
        "JA L_fallback", "CDQE", "MOVZX EAX, BYTE PTR [R15 + RAX + 3DB04h]"};
    EXPECT_EQ(infer(increment_on_equality, 7U, 10U, 2U, 5U, 6U), 246U);

    auto unrelated_selector = increment_on_equality;
    unrelated_selector[1] = "CMP EDX, 0Ah";
    EXPECT_FALSE(infer(unrelated_selector, 7U, 10U, 2U, 5U, 6U));

    auto clobbered_index = increment_on_equality;
    clobbered_index[4] = "MOV EAX, EDX";
    EXPECT_FALSE(infer(clobbered_index, 7U, 10U, 2U, 5U, 6U));
}

TEST(MasmMaterializationService, InfersGuardedSwitchExtentAcrossControlFlowToTheGuard) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.switch.control_flow_guard";
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t offset) { return core::Address{entry.space, offset}; };
    const auto guard = at(0x140001015U);
    const auto fallback = at(0x140001100U);
    function.instructions = {
        {at(0x140001000U), {0x41U, 0x0FU, 0xB6U, 0x16U}, "MOVZX EDX, BYTE PTR [R14]", {}, {}},
        {at(0x140001004U), {0x8DU, 0x42U, 0xFBU}, "LEA EAX, [RDX - 5h]", {}, {}},
        {at(0x140001007U), {0x3CU, 0x02U}, "CMP AL, 2h", {}, {}},
        {at(0x140001009U), {0x76U, 0x0AU}, "JBE L_switch_guard", guard, {}},
        {at(0x14000100BU), {0xFFU, 0xD0U}, "CALL RAX", {}, {}},
        {at(0x14000100DU), {0xE9U, 0xEEU, 0U, 0U, 0U}, "JMP L_switch_fallback", fallback, {}},
        {guard, {0x83U, 0xFAU, 0x09U}, "CMP EDX, 9h", {}, {}},
        {at(0x140001018U), {0x0FU, 0x87U, 0xE2U, 0U, 0U, 0U}, "JA L_switch_fallback", fallback, {}},
        {at(0x14000101EU), {0x48U, 0x8DU, 0x35U, 0U, 0U, 0U, 0U}, "LEA RSI, [140000000h]", {}, {}},
        {at(0x140001025U), {0x8BU, 0x8CU, 0x96U, 0U, 0x30U, 0U, 0U},
         "MOV ECX, DWORD PTR [RSI + RDX*4h + 3000h]", {}, {}},
        {at(0x14000102CU), {0x48U, 0x03U, 0xCEU}, "ADD RCX, RSI", {}, {}},
        {at(0x14000102FU), {0xFFU, 0xE1U}, "JMP RCX", {}, {}},
    };
    input.functions.push_back(function);

    const auto discover = [&] {
        masm::InstructionLocationIndex locations;
        for (std::size_t index{}; index < input.functions.front().instructions.size(); ++index)
            locations[input.functions.front().instructions[index].address].emplace_back(0U, index);
        return masm::MaterializationService{}.detect_switch_table_dispatches(input, locations, {});
    };

    auto candidates = discover();
    ASSERT_EQ(candidates.size(), 1U);
    ASSERT_TRUE(candidates.front().slot_count.has_value());
    EXPECT_EQ(*candidates.front().slot_count, 10U);

    // A 64-bit reaching write leaves the high half unconstrained even when the low 32 bits are guarded.
    input.functions.front().instructions.front().assembly = "MOV RDX, QWORD PTR [R14]";
    candidates = discover();
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_FALSE(candidates.front().slot_count.has_value());

    // A separate entry that reaches the guard without the zero-extending definition defeats the must-proof.
    input.functions.front().instructions.front().assembly = "MOVZX EDX, BYTE PTR [R14]";
    input.functions.front().instructions.push_back(
        {at(0x140001200U), {0xE9U, 0x10U, 0xFEU, 0xFFU, 0xFFU}, "JMP L_switch_guard", guard, {}});
    candidates = discover();
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_FALSE(candidates.front().slot_count.has_value());
}

TEST(MasmMaterializationService, GuardedSwitchExtentIgnoresSymbolBoundaryInsideTable) {
    masm::SwitchTableDispatchCandidate guarded{
        0U, {core::AddressSpaceId{"ram"}, 0x140001010U},
        {core::AddressSpaceId{"ram"}, 0x140003000U}, {}, 10U};
    const masm::MaterializationService service;

    // A symbol at slot 1 is an interior label, not a valid truncation point for the ten-slot guarded table.
    const auto exact = service.switch_table_capture_extent(guarded, 0x400U, 0x28U, 0x4U);
    ASSERT_TRUE(exact);
    EXPECT_EQ(*exact, 0x28U);

    // Mapping and the next candidate table remain hard boundaries even when the index guard is exact.
    EXPECT_FALSE(service.switch_table_capture_extent(guarded, 0x24U, 0x28U, 0x4U));
    EXPECT_FALSE(service.switch_table_capture_extent(guarded, 0x400U, 0x24U, 0x4U));

    // Without an exact index guard, the following structural table candidate is the stronger boundary.
    guarded.slot_count.reset();
    const auto adjacent = service.switch_table_capture_extent(guarded, 0x400U, 0x28U, 0x4U);
    ASSERT_TRUE(adjacent);
    EXPECT_EQ(*adjacent, 0x28U);

    // Without an adjacent table candidate there is no evidence that the symbol is inside a table.
    const auto conservative = service.switch_table_capture_extent(guarded, 0x400U, std::nullopt, 0x14U);
    ASSERT_TRUE(conservative);
    EXPECT_EQ(*conservative, 0x14U);
}

TEST(MasmMaterializationService, ReusesStagedInstructionForSharedSwitchCaseTarget) {
    const core::AddressSpaceId space{"ram"};
    const core::Address captured{space, 0x140001000U};
    const core::Address shared_case{space, 0x140001010U};
    const core::Address unmaterialized{space, 0x140001020U};
    const masm::InstructionLocationIndex instruction_locations{
        {captured, {{0U, 0U}}}};
    const masm::InstructionRangeIndex staged_instruction_ranges{
        {shared_case, shared_case.offset + 7U}};

    EXPECT_TRUE(masm::switch_case_target_already_materialized(
        captured, instruction_locations, staged_instruction_ranges));
    EXPECT_TRUE(masm::switch_case_target_already_materialized(
        shared_case, instruction_locations, staged_instruction_ranges));
    EXPECT_FALSE(masm::switch_case_target_already_materialized(
        unmaterialized, instruction_locations, staged_instruction_ranges));
}

TEST(MasmMaterializationService, DoesNotConsumeAdjacentSlotsPastProvenSwitchIndexLimit) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function materialized_function;
    materialized_function.entity_id = "fn.switch.bound";
    input.functions.push_back(std::move(materialized_function));

    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::FunctionSnapshot selected_function;
    selected_function.key = core::FunctionKey{core::EntityId{"fn.switch.bound"}, entry};
    masm::SwitchTableDispatchCandidate candidate{
        0U, {entry.space, 0x140001010U}, {entry.space, 0x140003000U}, {}, 2U};
    const std::array<std::uint8_t, 16U> encoded_rvas{
        0x10U, 0x10U, 0U, 0U, 0x20U, 0x10U, 0U, 0U,
        0x30U, 0x10U, 0U, 0U, 0x40U, 0x10U, 0U, 0U};
    const auto resolved = masm::MaterializationService{}.resolve_switch_table_slots(
        input, std::span{&selected_function, 1U}, candidate, encoded_rvas, {});

    ASSERT_TRUE(resolved) << resolved.error().message;
    ASSERT_TRUE(resolved->has_value());
    EXPECT_EQ(resolved->value().slots,
              (std::vector<core::Address>{{entry.space, 0x140001010U}, {entry.space, 0x140001020U}}));
}

TEST(MasmMaterializationService, ResolvesOnlyCompleteAllowedSwitchTableRvaSlots) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function materialized_function;
    materialized_function.entity_id = "fn.switch";
    input.functions.push_back(std::move(materialized_function));

    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::FunctionSnapshot selected_function;
    selected_function.key = core::FunctionKey{core::EntityId{"fn.switch"}, entry};
    const auto first_target = core::Address{entry.space, 0x140000010U};
    const auto second_target = core::Address{entry.space, 0x140000020U};
    const masm::SwitchTableDispatchCandidate candidate{
        0U, {entry.space, 0x140001010U}, {entry.space, 0x140003000U}, {first_target, second_target}};
    const std::array<std::uint8_t, 8U> encoded_rvas{0x10U, 0U, 0U, 0U, 0x20U, 0U, 0U, 0U};
    masm::InstructionLocationIndex locations;
    locations[first_target].emplace_back(0U, 0U);
    const std::array selected_functions{selected_function};
    const masm::MaterializationService service;

    const auto resolved = service.resolve_switch_table_slots(input, selected_functions, candidate, encoded_rvas,
                                                              locations);
    ASSERT_TRUE(resolved) << resolved.error().message;
    ASSERT_TRUE(resolved->has_value());
    EXPECT_EQ(resolved->value().slots, (std::vector<core::Address>{first_target, second_target}));
    EXPECT_EQ(resolved->value().missing_function_instructions, (std::vector<core::Address>{second_target}));

    const std::array<std::uint8_t, 4U> incomplete_rvas{0x10U, 0U, 0U, 0U};
    const auto incomplete = service.resolve_switch_table_slots(input, selected_functions, candidate,
                                                                incomplete_rvas, locations);
    ASSERT_TRUE(incomplete) << incomplete.error().message;
    EXPECT_FALSE(incomplete->has_value());

    auto invalid_candidate = candidate;
    invalid_candidate.function_index = 1U;
    const auto invalid = service.resolve_switch_table_slots(input, selected_functions, invalid_candidate,
                                                             encoded_rvas, locations);
    EXPECT_FALSE(invalid);
}

TEST(MasmMaterializationService, AcceptsValidatedSwitchSlotsWhenComputedJumpXrefsAreIncomplete) {
    masm::Input input;
    input.implementation_relative_path = "functions/switches.cpp";
    input.preferred_image_base = 0x140000000U;
    masm::Function materialized_function;
    materialized_function.entity_id = "fn.switch";
    input.functions.push_back(std::move(materialized_function));

    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::FunctionSnapshot selected_function;
    selected_function.key = core::FunctionKey{core::EntityId{"fn.switch"}, entry};
    const auto indexed_target = core::Address{entry.space, 0x140001020U};
    const auto omitted_target = core::Address{entry.space, 0x140001030U};
    const masm::SwitchTableDispatchCandidate candidate{
        0U, {entry.space, 0x140001010U}, {entry.space, 0x140003000U}, {indexed_target}};
    const std::array<std::uint8_t, 8U> encoded_rvas{0x20U, 0x10U, 0U, 0U, 0x30U, 0x10U, 0U, 0U};
    masm::InstructionLocationIndex locations;
    locations[indexed_target].emplace_back(0U, 0U);
    const std::array selected_functions{selected_function};

    const auto resolved = masm::MaterializationService{}.resolve_switch_table_slots(
        input, selected_functions, candidate, encoded_rvas, locations);

    ASSERT_TRUE(resolved) << resolved.error().message;
    ASSERT_TRUE(resolved->has_value());
    EXPECT_EQ(resolved->value().slots, (std::vector<core::Address>{indexed_target, omitted_target}));
    EXPECT_EQ(resolved->value().missing_function_instructions, (std::vector<core::Address>{omitted_target}));
}

TEST(MasmMaterializationService, PlansBoundedMemoryCopyRelocationsAndConservativelyMergesFields) {
    constexpr std::uint64_t image_base{0x140000000U};
    const core::Address source{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{source.space, 0x140002000U};
    const masm::MaterializationService service;
    masm::InstructionLocationIndex locations;

    const auto write_qword = [](std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint64_t value) {
        for (std::size_t index{}; index < sizeof(value); ++index)
            bytes[offset + index] = static_cast<std::uint8_t>(value >> (index * 8U));
    };
    std::vector<std::uint8_t> pointer_bytes(8U);
    write_qword(pointer_bytes, 0U, target.offset);
    masm::ReadOnlyData pointer_copy{source, "L_copy", pointer_bytes};
    core::Reference pointer_reference;
    pointer_reference.source = source;
    pointer_reference.target = target;
    pointer_reference.target_entity = core::EntityId{"global.target"};
    pointer_reference.kind = core::ReferenceKind::read;
    const std::array pointer_references{pointer_reference};
    const auto pointer_plan = service.plan_memory_copy_relocations(
        pointer_copy, source, 0U, pointer_bytes, pointer_references, {}, image_base, locations);
    ASSERT_TRUE(pointer_plan) << pointer_plan.error().message;
    ASSERT_EQ(pointer_plan->relocations.size(), 1U);
    EXPECT_EQ(pointer_plan->relocations.front().width, 8U);
    EXPECT_EQ(pointer_plan->relocations.front().target.link_name, "global.target");
    EXPECT_EQ(pointer_plan->target_addresses, (std::vector<core::Address>{target}));
    EXPECT_EQ(pointer_plan->target_entity_ids, (std::vector<std::string>{"global.target"}));

    // A missing entity hint is compatible with the same proven field; conflicting identities are not.
    auto missing_hint = pointer_reference;
    missing_hint.target_entity.reset();
    auto conflicting_hint = pointer_reference;
    conflicting_hint.target_entity = core::EntityId{"global.other"};
    for (const auto& hints : std::array{
             std::array{missing_hint, pointer_reference}, std::array{pointer_reference, missing_hint}}) {
        const auto plan = service.plan_memory_copy_relocations(
            pointer_copy, source, 0U, pointer_bytes, hints, {}, image_base, locations);
        ASSERT_TRUE(plan);
        ASSERT_EQ(plan->relocations.size(), 1U);
        EXPECT_EQ(plan->relocations.front().target.link_name, "global.target");
        EXPECT_EQ(plan->overlapping_field_count, 0U);
    }
    for (const auto& hints : std::array{
             std::array{conflicting_hint, pointer_reference}, std::array{pointer_reference, conflicting_hint}}) {
        const auto plan = service.plan_memory_copy_relocations(
            pointer_copy, source, 0U, pointer_bytes, hints, {}, image_base, locations);
        ASSERT_TRUE(plan);
        ASSERT_EQ(plan->relocations.size(), 1U);
        EXPECT_EQ(plan->relocations.front().target.kind, masm::ReferenceKind::local_data);
        EXPECT_TRUE(plan->relocations.front().target.link_name.empty());
        EXPECT_EQ(plan->overlapping_field_count, 1U);
    }

    auto stack_reference = pointer_reference;
    stack_reference.kind = core::ReferenceKind::stack;
    const std::array stack_kind_references{stack_reference};
    const auto stack_kind_plan = service.plan_memory_copy_relocations(
        pointer_copy, source, 0U, pointer_bytes, stack_kind_references, {}, image_base, locations);
    ASSERT_TRUE(stack_kind_plan) << stack_kind_plan.error().message;
    EXPECT_TRUE(stack_kind_plan->relocations.empty());
    EXPECT_TRUE(stack_kind_plan->target_addresses.empty());

    stack_reference.kind = core::ReferenceKind::read;
    stack_reference.location_kind = core::ReferenceLocationKind::stack;
    const std::array stack_location_references{stack_reference};
    const auto stack_location_plan = service.plan_memory_copy_relocations(
        pointer_copy, source, 0U, pointer_bytes, stack_location_references, {}, image_base, locations);
    ASSERT_TRUE(stack_location_plan) << stack_location_plan.error().message;
    EXPECT_TRUE(stack_location_plan->relocations.empty());
    EXPECT_TRUE(stack_location_plan->target_addresses.empty());

    const core::Address halo_source{source.space, source.offset + 1U};
    masm::ReadOnlyData clipped_copy{halo_source, "L_clipped",
                                    {pointer_bytes.begin() + 1, pointer_bytes.begin() + 5}};
    pointer_reference.source = source;
    const auto clipped_plan = service.plan_memory_copy_relocations(
        clipped_copy, source, 1U, pointer_bytes, pointer_references, {}, image_base, locations);
    ASSERT_TRUE(clipped_plan) << clipped_plan.error().message;
    ASSERT_EQ(clipped_plan->relocations.size(), 1U);
    EXPECT_EQ(clipped_plan->relocations.front().width, 4U);
    EXPECT_EQ(clipped_plan->relocations.front().target.kind, masm::ReferenceKind::local_data);
    EXPECT_TRUE(clipped_plan->target_addresses.empty());

    std::vector<std::uint8_t> overlapping_bytes(16U);
    const auto rva_target = core::Address{source.space, image_base + 0x20000000U};
    for (std::size_t index{}; index < sizeof(std::uint32_t); ++index)
        overlapping_bytes[index] = static_cast<std::uint8_t>(0x20000000U >> (index * 8U));
    write_qword(overlapping_bytes, 2U, target.offset);
    masm::ReadOnlyData overlapping_copy{source, "L_overlapping", overlapping_bytes};
    core::Reference rva_reference;
    rva_reference.source = source;
    rva_reference.target = rva_target;
    rva_reference.kind = core::ReferenceKind::read;
    core::Reference second_reference;
    second_reference.source = {source.space, source.offset + 2U};
    second_reference.target = target;
    second_reference.kind = core::ReferenceKind::read;
    const std::array overlapping_references{rva_reference, second_reference};
    const auto overlapping_plan = service.plan_memory_copy_relocations(
        overlapping_copy, source, 0U, overlapping_bytes, overlapping_references, {}, image_base, locations);
    ASSERT_TRUE(overlapping_plan) << overlapping_plan.error().message;
    ASSERT_EQ(overlapping_plan->relocations.size(), 1U);
    EXPECT_EQ(overlapping_plan->relocations.front().offset, 0U);
    EXPECT_EQ(overlapping_plan->relocations.front().width, 10U);
    EXPECT_EQ(overlapping_plan->relocations.front().target.kind, masm::ReferenceKind::local_data);
    EXPECT_EQ(overlapping_plan->overlapping_field_count, 1U);

    masm::ReadOnlyData switch_copy{source, "L_switch", {0x10U, 0U, 0U, 0U, 0x20U, 0U, 0U, 0U}};
    switch_copy.switch_table = true;
    const std::array switch_targets{core::Address{source.space, image_base + 0x10U},
                                    core::Address{source.space, image_base + 0x20U}};
    locations[switch_targets.front()].emplace_back(0U, 0U);
    const auto switch_plan = service.plan_memory_copy_relocations(
        switch_copy, source, 0U, switch_copy.bytes, {}, switch_targets, image_base, locations);
    ASSERT_TRUE(switch_plan) << switch_plan.error().message;
    ASSERT_EQ(switch_plan->relocations.size(), 2U);
    EXPECT_EQ(switch_plan->relocations.front().encoding, masm::MemoryRelocationEncoding::image_relative);
    EXPECT_EQ(switch_plan->relocations.front().target.kind, masm::ReferenceKind::local_label);
    EXPECT_EQ(switch_plan->relocations.back().target.kind, masm::ReferenceKind::external);
}

TEST(MasmMaterializationService, CapturesOnlyContiguousStraightLineSwitchCaseTails) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord nop;
    nop.instruction.key.address = first;
    nop.instruction.length = 1U;
    nop.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    nop.instruction.mnemonic = "NOP";
    nop.instruction.assembly = "NOP";
    core::contracts::ListingQueryRecord ret;
    ret.instruction.key.address = {first.space, first.offset + 1U};
    ret.instruction.length = 1U;
    ret.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    ret.instruction.mnemonic = "RET";
    ret.instruction.assembly = "RET";
    ret.instruction.flow.kind = core::FlowKind::return_op;
    const std::array contiguous{nop, ret};
    const masm::MaterializationService service;

    const auto complete = service.capture_switch_table_case_tail(contiguous, first);
    ASSERT_TRUE(complete) << complete.error().message;
    EXPECT_TRUE(complete->ends_in_return);
    EXPECT_EQ(complete->addresses, (std::vector<core::Address>{first, {first.space, first.offset + 1U}}));
    ASSERT_EQ(complete->instructions.size(), 2U);
    EXPECT_EQ(complete->instructions.back().assembly, "RET");

    auto gap = ret;
    gap.instruction.key.address.offset += 1U;
    const std::array discontinuous{nop, gap};
    const auto partial = service.capture_switch_table_case_tail(discontinuous, first);
    ASSERT_TRUE(partial) << partial.error().message;
    EXPECT_FALSE(partial->ends_in_return);
    EXPECT_EQ(partial->addresses, (std::vector<core::Address>{first}));

    auto branch = ret;
    branch.instruction.key.address = {first.space, first.offset + 1U};
    branch.instruction.flow.kind = core::FlowKind::branch;
    const std::array branched{nop, branch};
    const auto rejected_branch = service.capture_switch_table_case_tail(branched, first);
    ASSERT_TRUE(rejected_branch) << rejected_branch.error().message;
    EXPECT_FALSE(rejected_branch->ends_in_return);
    EXPECT_EQ(rejected_branch->addresses, (std::vector<core::Address>{first}));
}

TEST(MasmMaterializationService, UsesSameAdmissionRulesForRecoveredCodeExtents) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord row;
    row.instruction.key.address = first;
    row.instruction.length = 1U;
    row.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    row.instruction.mnemonic = "RET";
    row.instruction.flow.kind = core::FlowKind::return_op;
    const masm::MaterializationService service;
    const auto check = [&](bool expected) {
        const std::array records{row};
        const auto name = masm::local_function_link_name(first, "code");
        const auto body = service.capture_address_taken_code_target(records, first, "body", name);
        const auto gap = service.capture_function_instruction_gap(
            records, first, {first.space, first.offset + 1U}, "gap", name);
        EXPECT_EQ(body.has_value(), expected);
        EXPECT_EQ(gap.has_value(), expected);
        EXPECT_EQ(masm::address_taken_code_target_listing_has_terminal(records, first), expected);
        if (body && gap) {
            ASSERT_EQ(body->function.instructions.size(), gap->function.instructions.size());
            EXPECT_EQ(body->function.instructions.front().bytes, gap->function.instructions.front().bytes);
            EXPECT_EQ(body->function.instructions.front().assembly, gap->function.instructions.front().assembly);
        }
    };
    check(true);
    row.instruction.length = 2U;
    check(false);
    row.instruction.length = 1U;
    row.instruction.key.address.offset++;
    check(false);
    row.instruction.key.address = first;
    row.instruction.mnemonic.clear();
    check(false);
    row.instruction.mnemonic = "JMP";
    row.instruction.flow.kind = core::FlowKind::branch;
    check(false); // Direct flow cannot silently lose its target in either capture mode.
}

TEST(MasmMaterializationService, CapturesBoundedAddressTakenCodeThunksThroughTerminalJump) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140227FA0U};
    const core::Address target{first.space, 0x140068160U};
    core::contracts::ListingQueryRecord setup;
    setup.instruction.key.address = first;
    setup.instruction.length = 7U;
    setup.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8DU, 0x0DU, 0x89U, 0xC0U, 0x05U, 0U}};
    setup.instruction.mnemonic = "LEA";
    setup.instruction.assembly = "RCX, [140284030h]";
    core::contracts::ListingQueryRecord tail_jump;
    tail_jump.instruction.key.address = {first.space, first.offset + 7U};
    tail_jump.instruction.length = 5U;
    tail_jump.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0xB4U, 0x01U, 0xE4U, 0xFFU}};
    tail_jump.instruction.mnemonic = "JMP";
    tail_jump.instruction.assembly = "140068160h";
    tail_jump.instruction.flow.kind = core::FlowKind::branch;
    tail_jump.instruction.flow.target = target;
    tail_jump.instruction.flow.has_fallthrough = false;
    tail_jump.instruction.flow.terminal = true;
    const std::array records{setup, tail_jump};
    const masm::MaterializationService service;

    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140227fa0",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    EXPECT_FALSE(captured->function.public_definition);
    ASSERT_EQ(captured->function.instructions.size(), 2U);
    EXPECT_EQ(captured->function.instructions[0].assembly, "LEA RCX, [140284030h]");
    EXPECT_EQ(captured->function.instructions[1].assembly, "JMP 140068160h");
    EXPECT_EQ(captured->function.instructions[1].branch_target, target);
    ASSERT_EQ(captured->control_references.size(), 1U);
    EXPECT_EQ(captured->control_references.front().source, tail_jump.instruction.key.address);
    EXPECT_EQ(captured->control_references.front().target, target);
    EXPECT_EQ(captured->control_references.front().kind, core::ReferenceKind::unconditional_jump);
}

/// Verifies an incomplete Listing prefix is reused only when every overlapping byte matches image decoding.
TEST(MasmMaterializationService, RevalidatesIncompleteListingPrefixThroughImageDecodedTerminal) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord setup;
    setup.instruction.key.address = first;
    setup.instruction.length = 2U;
    setup.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x89U}};
    setup.instruction.mnemonic = "MOV";
    setup.instruction.assembly = "MOV RAX, RBX";

    core::contracts::ListingQueryRecord ret;
    ret.instruction.key.address = {first.space, first.offset + 2U};
    ret.instruction.length = 1U;
    ret.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    ret.instruction.mnemonic = "RET";
    ret.instruction.assembly = "RET";
    ret.instruction.flow.kind = core::FlowKind::return_op;

    const std::array incomplete_listing{setup};
    const std::array decoded_body{setup, ret};
    EXPECT_FALSE(masm::address_taken_code_target_listing_has_terminal(incomplete_listing, first));
    EXPECT_TRUE(masm::address_taken_code_target_listing_has_terminal(decoded_body, first));
    EXPECT_TRUE(masm::address_taken_code_target_listing_matches_decoded_prefix(
        incomplete_listing, decoded_body, first));

    auto conflicting_listing_row = setup;
    conflicting_listing_row.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8BU}};
    const std::array conflicting_listing{conflicting_listing_row};
    EXPECT_FALSE(masm::address_taken_code_target_listing_matches_decoded_prefix(
        conflicting_listing, decoded_body, first));

    auto interior_listing_row = setup;
    interior_listing_row.instruction.key.address.offset += 1U;
    const std::array interior_listing{interior_listing_row};
    EXPECT_FALSE(masm::address_taken_code_target_listing_matches_decoded_prefix(
        interior_listing, decoded_body, first));
}

TEST(MasmMaterializationService, CapturesIndirectTerminalBranchWithAddressOperand) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord setup;
    setup.instruction.key.address = first;
    setup.instruction.length = 1U;
    setup.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    setup.instruction.mnemonic = "NOP";
    setup.instruction.assembly = "NOP";

    core::contracts::ListingQueryRecord indirect_jump;
    indirect_jump.instruction.key.address = {first.space, first.offset + 1U};
    indirect_jump.instruction.length = 6U;
    indirect_jump.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xFFU, 0x25U, 0U, 0U, 0U, 0U}};
    indirect_jump.instruction.mnemonic = "JMP";
    indirect_jump.instruction.assembly = "qword ptr [140030000h]";
    indirect_jump.instruction.flow.kind = core::FlowKind::indirect_branch;
    indirect_jump.instruction.flow.target = {first.space, 0x140030000U};
    indirect_jump.instruction.flow.has_fallthrough = false;
    indirect_jump.instruction.flow.terminal = true;
    const std::array records{setup, indirect_jump};

    const masm::MaterializationService service;
    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->function.instructions.size(), 2U);
    EXPECT_EQ(captured->function.instructions.back().assembly, "JMP qword ptr [140030000h]");
    EXPECT_TRUE(captured->control_references.empty());
    EXPECT_TRUE(service.address_taken_code_target_transfer_targets(*captured).empty());

    // Inline switch-gap probes use this exact bounded capture as well. The indirect
    // memory operand is not a direct CFG edge in either recovery mode.
    const auto gap = service.capture_function_instruction_gap(
        records, first, {first.space, first.offset + 7U}, "masm.switch_gap_probe",
        masm::local_function_link_name(first, "switch-gap-probe"));
    ASSERT_TRUE(gap);
    ASSERT_EQ(gap->function.instructions.size(), 2U);
    EXPECT_FALSE(gap->function.instructions.back().branch_target);
    EXPECT_TRUE(gap->control_references.empty());
}

TEST(MasmMaterializationService, FindsUniqueDirectTransfersOutsideCapturedAddressTakenBody) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address called{first.space, 0x140010000U};
    const core::Address conditional_target{first.space, 0x140020000U};
    core::contracts::ListingQueryRecord direct_call;
    direct_call.instruction.key.address = first;
    direct_call.instruction.length = 5U;
    direct_call.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xE8U, 0U, 0U, 0U, 0U}};
    direct_call.instruction.mnemonic = "CALL";
    direct_call.instruction.assembly = "140010000h";
    direct_call.instruction.flow.kind = core::FlowKind::call;
    direct_call.instruction.flow.target = called;
    direct_call.instruction.flow.has_fallthrough = true;

    core::contracts::ListingQueryRecord conditional_branch;
    conditional_branch.instruction.key.address = {first.space, first.offset + 5U};
    conditional_branch.instruction.length = 2U;
    conditional_branch.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x75U, 0U}};
    conditional_branch.instruction.mnemonic = "JNZ";
    conditional_branch.instruction.assembly = "140020000h";
    conditional_branch.instruction.flow.kind = core::FlowKind::conditional_branch;
    conditional_branch.instruction.flow.target = conditional_target;
    conditional_branch.instruction.flow.has_fallthrough = true;

    core::contracts::ListingQueryRecord terminal_jump;
    terminal_jump.instruction.key.address = {first.space, first.offset + 7U};
    terminal_jump.instruction.length = 5U;
    terminal_jump.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0U, 0U, 0U, 0U}};
    terminal_jump.instruction.mnemonic = "JMP";
    terminal_jump.instruction.assembly = "140001000h";
    terminal_jump.instruction.flow.kind = core::FlowKind::branch;
    terminal_jump.instruction.flow.target = first;
    terminal_jump.instruction.flow.has_fallthrough = false;
    terminal_jump.instruction.flow.terminal = true;
    const std::array records{direct_call, conditional_branch, terminal_jump};

    const masm::MaterializationService service;
    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(service.address_taken_code_target_transfer_targets(*captured),
              (std::vector<core::Address>{called, conditional_target}));
}

TEST(MasmMaterializationService, FindsExecutableAddressReferencesOutsideCapturedAddressTakenBody) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address data_target{first.space, 0x140030000U};
    const core::Address body_target{first.space, first.offset + 5U};
    const core::Address scalar_target{first.space, 0x140040000U};
    const core::Address stack_target{first.space, 0x140050000U};
    core::contracts::ListingQueryRecord instruction;
    instruction.instruction.key.address = first;
    instruction.instruction.length = 5U;
    instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xE8U, 0U, 0U, 0U, 0U}};
    instruction.instruction.mnemonic = "CALL";
    instruction.instruction.assembly = "140010000h";
    instruction.instruction.flow.kind = core::FlowKind::call;
    instruction.instruction.flow.target = {first.space, 0x140010000U};
    instruction.instruction.flow.has_fallthrough = true;
    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = body_target;
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.assembly = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    const std::array records{instruction, return_instruction};

    const masm::MaterializationService service;
    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));
    ASSERT_TRUE(captured);

    core::Reference address_reference;
    address_reference.source = first;
    address_reference.target = data_target;
    address_reference.kind = core::ReferenceKind::data;
    core::Reference body_reference;
    body_reference.source = first;
    body_reference.target = body_target;
    body_reference.kind = core::ReferenceKind::data;
    core::Reference scalar_reference;
    scalar_reference.source = first;
    scalar_reference.target = scalar_target;
    scalar_reference.kind = core::ReferenceKind::scalar;
    core::Reference stack_reference;
    stack_reference.source = first;
    stack_reference.target = stack_target;
    stack_reference.kind = core::ReferenceKind::stack;
    stack_reference.location_kind = core::ReferenceLocationKind::stack;
    const std::array references{address_reference, body_reference, scalar_reference, stack_reference};

    EXPECT_EQ(service.address_taken_code_target_reference_targets(*captured, references),
              (std::vector<core::Address>{{first.space, 0x140010000U}, data_target}));
}

TEST(MasmMaterializationService, CapturesAddressTakenBodiesWithInternalConditionalBranches) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord initial;
    initial.instruction.key.address = first;
    initial.instruction.length = 1U;
    initial.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    initial.instruction.mnemonic = "NOP";
    initial.instruction.assembly = "NOP";

    core::contracts::ListingQueryRecord loop_branch;
    loop_branch.instruction.key.address = {first.space, first.offset + 1U};
    loop_branch.instruction.length = 2U;
    loop_branch.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x75U, 0xFDU}};
    loop_branch.instruction.mnemonic = "JNZ";
    loop_branch.instruction.assembly = "140001000h";
    loop_branch.instruction.flow.kind = core::FlowKind::conditional_branch;
    loop_branch.instruction.flow.target = first;
    loop_branch.instruction.flow.has_fallthrough = true;

    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 3U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.assembly = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.instruction.flow.has_fallthrough = false;

    const std::array records{initial, loop_branch, return_instruction};
    const masm::MaterializationService service;
    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->control_references.size(), 1U);
    EXPECT_EQ(captured->control_references.front().kind, core::ReferenceKind::conditional_jump);
    EXPECT_EQ(captured->control_references.front().target, first);
    EXPECT_TRUE(service.address_taken_code_target_transfer_targets(*captured).empty());
}

TEST(MasmMaterializationService, FindsOnlyUnmaterializedDirectBranchTargets) {
    const core::AddressSpaceId space{"ram"};
    const core::Address branch_source{space, 0x140001000U};
    const core::Address missing_target{space, 0x140001008U};
    const core::Address captured_target{space, 0x140001100U};
    const core::Address call_target{space, 0x140001300U};

    masm::Input input;
    masm::Function source_function;
    source_function.entity_id = "function.source";
    source_function.instructions.push_back(
        {branch_source, {0x73U, 0x06U}, "JNC 140001008h", missing_target, {}});
    source_function.instructions.push_back(
        {{space, branch_source.offset + 2U}, {0xEBU, 0x0CU}, "JMP 140001100h", captured_target, {}});
    source_function.instructions.push_back(
        {{space, branch_source.offset + 4U}, {0xFFU, 0xE0U}, "JMP RAX", std::nullopt, {}});
    source_function.instructions.push_back(
        {{space, branch_source.offset + 6U}, {0xE8U, 0U, 0U, 0U, 0U}, "CALL 140001300h", call_target, {}});
    source_function.instructions.push_back(
        {{space, branch_source.offset + 11U}, {0xEBU, 0xF3U}, "JMP 140001000h", branch_source, {}});
    input.functions.push_back(std::move(source_function));

    masm::Function captured_function;
    captured_function.entity_id = "function.captured";
    captured_function.instructions.push_back(
        {captured_target, {0xC3U}, "RET", std::nullopt, {}});
    input.functions.push_back(std::move(captured_function));

    EXPECT_EQ(masm::unmaterialized_direct_branch_targets(input),
              (std::vector<core::Address>{missing_target}));
    const auto synthesized_references = masm::direct_branch_references(input.functions.front());
    ASSERT_EQ(synthesized_references.size(), 3U);
    EXPECT_EQ(synthesized_references[0].source, branch_source);
    EXPECT_EQ(synthesized_references[0].target, missing_target);
    EXPECT_EQ(synthesized_references[0].kind, core::ReferenceKind::conditional_jump);
    EXPECT_EQ(synthesized_references[1].target, captured_target);
    EXPECT_EQ(synthesized_references[1].kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(synthesized_references[2].target, branch_source);
    EXPECT_EQ(synthesized_references[2].kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(masm::direct_branch_reference_kind("loop 140001008h"),
              core::ReferenceKind::conditional_jump);
    EXPECT_EQ(masm::direct_branch_reference_kind("CALL 140001300h"), std::nullopt);
}

TEST(MasmMaterializationService, CapturesAddressTakenCaseBlocksThroughTheirTerminalJump) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord load;
    load.instruction.key.address = first;
    load.instruction.length = 3U;
    load.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8BU, 0x01U}};
    load.instruction.mnemonic = "MOV";
    load.instruction.assembly = "MOV RAX, qword ptr [RCX]";

    core::contracts::ListingQueryRecord jump;
    jump.instruction.key.address = {first.space, first.offset + 3U};
    jump.instruction.length = 2U;
    jump.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xEBU, 0x05U}};
    jump.instruction.mnemonic = "JMP";
    jump.instruction.assembly = "JMP 14000100Ah";
    jump.instruction.flow.kind = core::FlowKind::branch;
    jump.instruction.flow.target = core::Address{first.space, first.offset + 10U};
    jump.instruction.flow.has_fallthrough = false;
    const std::array records{load, jump};

    const auto captured = masm::MaterializationService{}.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->function.instructions.size(), 2U);
    ASSERT_EQ(captured->control_references.size(), 1U);
    EXPECT_EQ(captured->control_references.front().kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(captured->control_references.front().target, jump.instruction.flow.target);
    EXPECT_EQ(masm::MaterializationService{}.address_taken_code_target_transfer_targets(*captured),
              (std::vector<core::Address>{*jump.instruction.flow.target}));

    auto capture_without_synthesized_references = *captured;
    capture_without_synthesized_references.control_references.clear();
    EXPECT_EQ(masm::MaterializationService{}.address_taken_code_target_transfer_targets(
                  capture_without_synthesized_references),
              (std::vector<core::Address>{*jump.instruction.flow.target}));
}

TEST(MasmMaterializationService, CapturesCompleteMissingInstructionGapsAcrossBasicBlocks) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord conditional;
    conditional.instruction.key.address = first;
    conditional.instruction.length = 2U;
    conditional.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x74U, 0x05U}};
    conditional.instruction.mnemonic = "JZ";
    conditional.instruction.assembly = "JZ 140001007h";
    conditional.instruction.flow.kind = core::FlowKind::conditional_branch;
    conditional.instruction.flow.target = core::Address{first.space, first.offset + 7U};
    conditional.instruction.flow.has_fallthrough = true;

    core::contracts::ListingQueryRecord jump;
    jump.instruction.key.address = {first.space, first.offset + 2U};
    jump.instruction.length = 5U;
    jump.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0x05U, 0U, 0U, 0U}};
    jump.instruction.mnemonic = "JMP";
    jump.instruction.assembly = "JMP 14000100Ch";
    jump.instruction.flow.kind = core::FlowKind::branch;
    jump.instruction.flow.target = core::Address{first.space, first.offset + 12U};
    jump.instruction.flow.has_fallthrough = false;

    core::contracts::ListingQueryRecord case_body;
    case_body.instruction.key.address = {first.space, first.offset + 7U};
    case_body.instruction.length = 5U;
    case_body.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xB8U, 1U, 0U, 0U, 0U}};
    case_body.instruction.mnemonic = "MOV";
    case_body.instruction.assembly = "MOV EAX, 1h";
    const std::array records{conditional, jump, case_body};

    const auto captured = masm::MaterializationService{}.capture_switch_table_case_body(
        records, first, std::optional<core::Address>{{first.space, first.offset + 12U}},
        "masm.code_gap.ram:140001000",
        masm::local_function_link_name(first, "code-gap"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(captured->path, masm::SwitchTableCaseCapturePath::bounded_function_gap);
    ASSERT_EQ(captured->body.function.instructions.size(), records.size());
    ASSERT_EQ(captured->body.control_references.size(), 2U);
    EXPECT_EQ(captured->body.control_references[0].kind, core::ReferenceKind::conditional_jump);
    EXPECT_EQ(captured->body.control_references[0].target, conditional.instruction.flow.target);
    EXPECT_EQ(captured->body.control_references[1].kind, core::ReferenceKind::unconditional_jump);
    EXPECT_EQ(captured->body.control_references[1].target, jump.instruction.flow.target);
}

TEST(MasmMaterializationService, BoundedGapInstructionBudgetCoversItsFullByteRange) {
    static_assert(masm::capture_limits.code_gap_instructions == masm::capture_limits.code_gap_bytes);
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto count = masm::capture_limits.code_gap_bytes;
    std::vector<core::contracts::ListingQueryRecord> records;
    records.reserve(count);
    for (std::size_t index{}; index < count; ++index) {
        core::contracts::ListingQueryRecord row;
        row.instruction.key.address = {first.space, first.offset + index};
        row.instruction.length = 1U;
        row.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        row.instruction.mnemonic = "NOP";
        row.instruction.assembly = "NOP";
        records.push_back(std::move(row));
    }

    const auto captured = masm::MaterializationService{}.capture_function_instruction_gap(
        records, first, {first.space, first.offset + count}, "masm.code_gap.full_byte_budget",
        masm::local_function_link_name(first, "full-byte-budget-gap"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(captured->function.instructions.size(), count);
}

/// Verifies a terminal instruction bounds a usable prefix when a complete owner-to-owner gap is unavailable.
TEST(MasmMaterializationService, CapturesTerminalSwitchBodyFromIncompleteBoundedGapPrefix) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord setup;
    setup.instruction.key.address = first;
    setup.instruction.length = 1U;
    setup.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    setup.instruction.mnemonic = "NOP";
    setup.instruction.assembly = "NOP";

    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 1U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.assembly = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.instruction.flow.has_fallthrough = false;
    const std::array prefix{setup, return_instruction};

    const auto captured = masm::MaterializationService{}.capture_switch_table_case_body(
        prefix, first, std::optional<core::Address>{{first.space, first.offset + 8U}},
        "masm.switch_case.ram:140001000",
        masm::local_function_link_name(first, "switch-case"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(captured->path, masm::SwitchTableCaseCapturePath::terminal_body);
    ASSERT_EQ(captured->body.function.instructions.size(), 2U);
    EXPECT_EQ(captured->body.function.instructions.back().assembly, "RET");
}

/// Verifies a complete bounded gap accepts operandless instructions when the decoder supplies only their mnemonic.
TEST(MasmMaterializationService, CapturesMnemonicOnlyInstructionsInCompleteSwitchGap) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord vector_clear;
    vector_clear.instruction.key.address = first;
    vector_clear.instruction.length = 3U;
    vector_clear.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC5U, 0xF8U, 0x77U}};
    vector_clear.instruction.mnemonic = "VZEROUPPER";

    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 3U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.instruction.flow.has_fallthrough = false;
    const std::array records{vector_clear, return_instruction};

    const auto captured = masm::MaterializationService{}.capture_switch_table_case_body(
        records, first, std::optional<core::Address>{{first.space, first.offset + 4U}},
        "masm.switch_case.ram:140001000",
        masm::local_function_link_name(first, "switch-case"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(captured->path, masm::SwitchTableCaseCapturePath::bounded_function_gap);
    ASSERT_EQ(captured->body.function.instructions.size(), 2U);
    EXPECT_EQ(captured->body.function.instructions[0].assembly, "VZEROUPPER");
    EXPECT_EQ(captured->body.function.instructions[1].assembly, "RET");
}

/// Verifies terminal-flow recovery uses mnemonic-only text and stops before bytes beyond an operandless return.
TEST(MasmMaterializationService, CapturesMnemonicOnlyInstructionsInTerminalSwitchBody) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord vector_clear;
    vector_clear.instruction.key.address = first;
    vector_clear.instruction.length = 3U;
    vector_clear.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC5U, 0xF8U, 0x77U}};
    vector_clear.instruction.mnemonic = "VZEROUPPER";

    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 3U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.instruction.flow.has_fallthrough = false;
    const std::array records{vector_clear, return_instruction};

    const auto captured = masm::MaterializationService{}.capture_switch_table_case_body(
        records, first, std::optional<core::Address>{{first.space, first.offset + 8U}},
        "masm.switch_case.ram:140001000",
        masm::local_function_link_name(first, "switch-case"));

    ASSERT_TRUE(captured);
    EXPECT_EQ(captured->path, masm::SwitchTableCaseCapturePath::terminal_body);
    ASSERT_EQ(captured->body.function.instructions.size(), 2U);
    EXPECT_EQ(captured->body.function.instructions[0].assembly, "VZEROUPPER");
    EXPECT_EQ(captured->body.function.instructions[1].assembly, "RET");
}

/// Verifies the independently bounded switch-tail policy also accepts a mnemonic-only return instruction.
TEST(MasmMaterializationService, CapturesMnemonicOnlyInstructionsInSwitchCaseTail) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord vector_clear;
    vector_clear.instruction.key.address = first;
    vector_clear.instruction.length = 3U;
    vector_clear.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC5U, 0xF8U, 0x77U}};
    vector_clear.instruction.mnemonic = "VZEROUPPER";

    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 3U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    const std::array records{vector_clear, return_instruction};

    const auto captured = masm::MaterializationService{}.capture_switch_table_case_tail(records, first);

    ASSERT_TRUE(captured);
    EXPECT_TRUE(captured->ends_in_return);
    ASSERT_EQ(captured->instructions.size(), 2U);
    EXPECT_EQ(captured->instructions[0].assembly, "VZEROUPPER");
    EXPECT_EQ(captured->instructions[1].assembly, "RET");
}

TEST(MasmMaterializationService, RejectsIncompleteSwitchBodyPrefixWithoutTerminalFlow) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    core::contracts::ListingQueryRecord instruction;
    instruction.instruction.key.address = first;
    instruction.instruction.length = 1U;
    instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.instruction.mnemonic = "NOP";
    instruction.instruction.assembly = "NOP";
    const std::array prefix{instruction};

    EXPECT_FALSE(masm::MaterializationService{}.capture_switch_table_case_body(
        prefix, first, std::optional<core::Address>{{first.space, first.offset + 8U}},
        "masm.switch_case.ram:140001000",
        masm::local_function_link_name(first, "switch-case")));
}

TEST(MasmMaterializationService, CapturesAddressTakenBodiesWithinTheBoundedInstructionLimit) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    std::vector<core::contracts::ListingQueryRecord> records;
    records.reserve(81U);
    for (std::size_t index{}; index < 80U; ++index) {
        core::contracts::ListingQueryRecord instruction;
        instruction.instruction.key.address = {first.space, first.offset + index};
        instruction.instruction.length = 1U;
        instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.instruction.mnemonic = "NOP";
        instruction.instruction.assembly = "NOP";
        records.push_back(std::move(instruction));
    }
    core::contracts::ListingQueryRecord return_instruction;
    return_instruction.instruction.key.address = {first.space, first.offset + 80U};
    return_instruction.instruction.length = 1U;
    return_instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    return_instruction.instruction.mnemonic = "RET";
    return_instruction.instruction.assembly = "RET";
    return_instruction.instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.instruction.flow.has_fallthrough = false;
    records.push_back(std::move(return_instruction));

    const masm::MaterializationService service;
    const auto captured = service.capture_address_taken_code_target(
        records, first, "masm.address_taken_code.ram:140001000",
        masm::local_function_link_name(first, "address-taken-code"));

    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->function.instructions.size(), records.size());
    EXPECT_EQ(captured->function.instructions.back().address.offset, first.offset + 80U);
}

TEST(MasmReferenceResolver, ResolvesExclusiveBodyRangeEndsWithoutEntryRelativeOffsets) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address body_end{entry.space, 0x14000102FU};
    core::FunctionSnapshot function;
    function.key.entity = core::EntityId{"fn.boundary"};
    function.key.entry = entry;
    function.body.add({entry, body_end});

    EXPECT_TRUE(masm::is_function_body_end_boundary(
                  function, {entry.space, body_end.offset + 1U}));
    EXPECT_FALSE(masm::is_function_body_end_boundary(function, body_end));
    EXPECT_FALSE(masm::is_function_body_end_boundary(function, {entry.space, body_end.offset + 2U}));
    EXPECT_FALSE(masm::is_function_body_end_boundary(
        function, {core::AddressSpaceId{"other"}, body_end.offset + 1U}));
    const core::Address boundary{entry.space, body_end.offset + 1U};
    const auto resolved = masm::resolve_function_body_end_reference(function, boundary, "?fn@@YAXXZ");
    ASSERT_TRUE(resolved);
    EXPECT_EQ(resolved->addend, 0U);
    EXPECT_EQ(resolved->link_name, masm::function_code_end_link_name("?fn@@YAXXZ", boundary));
    EXPECT_NE(resolved->link_name, masm::function_code_end_link_name("?other@@YAXXZ", boundary));
    EXPECT_FALSE(masm::resolve_function_body_end_reference(function, body_end, "?fn@@YAXXZ"));

    // A split function may own an earlier cold fragment. Its exclusive end must be
    // named independently, without unsigned subtraction from the main entry.
    const core::Address cold_begin{entry.space, entry.offset - 0x100U};
    const core::Address cold_end{entry.space, cold_begin.offset + 0x20U};
    function.body.add({cold_begin, {entry.space, cold_end.offset - 1U}});
    EXPECT_TRUE(masm::is_function_body_end_boundary(function, cold_end));
    EXPECT_TRUE(masm::owns_runtime_function_interval(function, cold_begin, cold_end));
    EXPECT_FALSE(masm::owns_runtime_function_interval(function, cold_begin, boundary));
    const auto cold = masm::resolve_function_body_end_reference(function, cold_end, "?fn@@YAXXZ");
    ASSERT_TRUE(cold);
    const auto cold_start = masm::resolve_function_body_start_reference(function, cold_begin, "?fn@@YAXXZ");
    ASSERT_TRUE(cold_start);
    EXPECT_EQ(cold_start->addend, 0U);
    EXPECT_NE(cold_start->link_name, cold->link_name);
    EXPECT_FALSE(masm::resolve_function_body_start_reference(
        function, {cold_begin.space, cold_begin.offset + 1U}, "?fn@@YAXXZ"));
    EXPECT_EQ(cold->addend, 0U);
    EXPECT_NE(cold->link_name, resolved->link_name);
}

TEST(MasmMaterializationService, RejectsAddressTakenCodeWithoutAContiguousTerminalBody) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto link_name = masm::local_function_link_name(first, "address-taken-code");
    core::contracts::ListingQueryRecord instruction;
    instruction.instruction.key.address = first;
    instruction.instruction.length = 1U;
    instruction.instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    instruction.instruction.mnemonic = "NOP";
    instruction.instruction.assembly = "NOP";
    const std::array unterminated{instruction};
    const masm::MaterializationService service;

    EXPECT_FALSE(service.capture_address_taken_code_target(
        unterminated, first, "masm.address_taken_code.ram:140001000", link_name));

    auto conditional = instruction;
    conditional.instruction.key.address.offset += 1U;
    conditional.instruction.flow.kind = core::FlowKind::conditional_branch;
    conditional.instruction.flow.target = core::Address{first.space, first.offset + 0x10U};
    conditional.instruction.flow.has_fallthrough = true;
    const std::array branched{instruction, conditional};
    EXPECT_FALSE(service.capture_address_taken_code_target(
        branched, first, "masm.address_taken_code.ram:140001000", link_name));

    auto gap = conditional;
    gap.instruction.key.address.offset += 1U;
    gap.instruction.flow.kind = core::FlowKind::return_op;
    gap.instruction.flow.target.reset();
    const std::array discontinuous{instruction, gap};
    EXPECT_FALSE(service.capture_address_taken_code_target(
        discontinuous, first, "masm.address_taken_code.ram:140001000", link_name));
}

TEST(MasmCapturePolicy, ClassifiesAddressTakenCodeFlowForListingAndByteCapture)
{
    using Disposition = masm::AddressTakenCodeTargetFlowDisposition;
    EXPECT_EQ(masm::classify_address_taken_code_target_flow(
                  core::FlowKind::conditional_branch, true, true, "JZ"),
              Disposition::continue_fallthrough);
    EXPECT_EQ(masm::classify_address_taken_code_target_flow(
                  core::FlowKind::conditional_branch, true, false, "JZ"),
              Disposition::terminal);
    EXPECT_EQ(masm::classify_address_taken_code_target_flow(
                  core::FlowKind::indirect_branch, false, false, "JMP"),
              Disposition::terminal);
    EXPECT_EQ(masm::classify_address_taken_code_target_flow(
                  core::FlowKind::none, false, true, "RETN"),
              Disposition::terminal);
    EXPECT_EQ(masm::classify_address_taken_code_target_flow(
                  core::FlowKind::indirect_branch, false, true, "JMP"),
              Disposition::unsupported);
}

TEST(MasmCapturePolicy, OwnsLinkerIdentityAndReferenceClassificationRules) {
    const core::Address address{core::AddressSpaceId{"ram-space"}, 0x140001234U};
    const auto stub = masm::local_function_link_name(address, "database-name");
    EXPECT_TRUE(masm::valid_msvc_link_name(stub));
    EXPECT_EQ(stub, "?__recode_local_function_database_name_ram_space_140001234@@YAXXZ");
    EXPECT_FALSE(masm::valid_msvc_link_name("not_a_decorated_name"));
    EXPECT_EQ(masm::local_read_only_data_label(address), "L_rdata_ram_space_140001234");
    EXPECT_TRUE(masm::is_function_reference(core::ReferenceKind::unconditional_call));
    EXPECT_FALSE(masm::is_function_reference(core::ReferenceKind::read));
}

TEST(MasmCapturePolicy, PublishesExplicitBoundedCaptureBudgets) {
    EXPECT_EQ(masm::capture_limits.functions, 9'000U);
    EXPECT_EQ(masm::capture_limits.instructions, 25'000U);
    EXPECT_EQ(masm::capture_limits.instruction_bytes, 2U * 1024U * 1024U);
    EXPECT_EQ(masm::capture_limits.references, 8'192U);
    EXPECT_EQ(masm::capture_limits.address_taken_code_target_instructions, 512U);
    EXPECT_EQ(masm::capture_limits.address_taken_code_target_bytes, 4U * 1024U);
    EXPECT_EQ(masm::capture_limits.types, 16'384U);
    EXPECT_EQ(masm::capture_limits.read_only_data_bytes, 16U * 1024U * 1024U);
    EXPECT_EQ(masm::capture_limits.read_only_data_range_bytes, 64U * 1024U);
    EXPECT_EQ(masm::capture_limits.diagnostic_events, 16U);
    EXPECT_EQ(masm::capture_limits.diagnostic_bytes, 512U);
}

TEST(MasmCapturePolicy, CopiesOnlyTypedReadsFromInitializedReadOnlyData) {
    const core::Address source{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{source.space, 0x140003000U};
    const masm::Instruction instruction{source, {0x8BU, 0x0DU, 0U, 0U, 0U, 0U},
        "MOV ECX, DWORD PTR [140003000h]", {}, {}};
    core::Reference reference;
    reference.source = source;
    reference.target = target;
    reference.kind = core::ReferenceKind::read;
    core::MemoryRegion region;
    region.initialized = true;
    region.permissions.readable = true;

    const auto selected = masm::classify_read_only_memory_read(instruction, reference, region, 0x140000000U);
    ASSERT_TRUE(selected);
    EXPECT_EQ(selected->width, 4U);
    EXPECT_FALSE(selected->indexed);

    reference.kind = core::ReferenceKind::stack;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, region, 0x140000000U));
    reference.kind = core::ReferenceKind::read;
    reference.location_kind = core::ReferenceLocationKind::stack;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, region, 0x140000000U));
    reference.location_kind = core::ReferenceLocationKind::memory;

    reference.kind = core::ReferenceKind::write;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, region, 0x140000000U));
    reference.kind = core::ReferenceKind::read;

    auto writable = region;
    writable.permissions.writable = true;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, writable, 0x140000000U));
    auto executable = region;
    executable.permissions.executable = true;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, executable, 0x140000000U));

    auto address_only = instruction;
    address_only.assembly = "LEA RAX, [140003000h]";
    EXPECT_FALSE(masm::classify_read_only_memory_read(address_only, reference, region, 0x140000000U));

    reference.operand_index = 2U;
    EXPECT_FALSE(masm::classify_read_only_memory_read(instruction, reference, region, 0x140000000U));
}

TEST(MasmCapturePolicy, CapturesGuardedByteLookupExtentFromExecutableRegion) {
    const core::AddressSpaceId space{"ram"};
    const core::Address table{space, 0x14006190CU};
    const std::vector<masm::Instruction> instructions{
        {{space, 0x140001000U}, {0x83U, 0xF8U, 0xF5U}, "CMP EAX, 0F5h", {}, {}},
        {{space, 0x140001003U}, {0x77U, 0x1BU}, "JA 140001020h", core::Address{space, 0x140001020U}, {}},
        {{space, 0x140001005U}, {0x48U, 0x98U}, "CDQE", {}, {}},
        {{space, 0x140001007U}, {0x41U, 0x0FU, 0xB6U, 0x84U, 0U, 0U, 0U, 0U},
         "MOVZX EAX, BYTE PTR [R8 + RAX*1h + 6190Ch]", {}, {}},
    };
    core::Reference reference;
    reference.source = instructions.back().address;
    reference.target = table;
    reference.kind = core::ReferenceKind::read;
    core::MemoryRegion executable;
    executable.initialized = true;
    executable.permissions.readable = true;
    executable.permissions.executable = true;

    const auto selected = masm::classify_read_only_memory_read(
        instructions.back(), reference, executable, 0x140000000U, instructions, instructions.size() - 1U);
    ASSERT_TRUE(selected);
    EXPECT_EQ(selected->width, 1U);
    EXPECT_TRUE(selected->indexed);
    ASSERT_TRUE(selected->bounded_indexed_bytes);
    EXPECT_EQ(*selected->bounded_indexed_bytes, 246U);

    masm::Input input;
    input.preferred_image_base = 0x140000000U;
    masm::Function function;
    function.entity_id = "fn.guarded_byte_map";
    function.instructions = instructions;
    input.functions.push_back(std::move(function));
    const masm::InstructionLocationIndex locations{{instructions.back().address, {{0U, instructions.size() - 1U}}}};
    const masm::ReferenceAddressIndex references{{instructions.back().address, {reference}}};
    auto executable_region = executable;
    executable_region.range = {core::Address{space, 0x140061000U}, core::Address{space, 0x140061FFFU}};
    const std::map<core::Address, core::MemoryRegion> regions{{table, executable_region}};
    const auto embedded_ranges = masm::detect_guarded_executable_read_ranges(input, locations, references, regions);
    ASSERT_EQ(embedded_ranges.size(), 1U);
    EXPECT_EQ(embedded_ranges.front().function_index, 0U);
    EXPECT_EQ(embedded_ranges.front().source, instructions.back().address);
    EXPECT_EQ(embedded_ranges.front().target, table);
    EXPECT_EQ(embedded_ranges.front().byte_count, 246U);

    const auto unguarded = std::span<const masm::Instruction>{instructions}.last(1U);
    EXPECT_FALSE(masm::classify_read_only_memory_read(
        instructions.back(), reference, executable, 0x140000000U, unguarded, 0U));
}

TEST(MasmCapturePolicy, DerivesIndexedExtentFromElementStrideAndRejectsRawExecutableDwordTables) {
    const core::AddressSpaceId space{"ram"};
    const core::Address table{space, 0x140070F78U};
    const std::vector<masm::Instruction> instructions{
        {{space, 0x140001000U}, {0x83U, 0xF9U, 0x09U}, "CMP ECX, 9h", {}, {}},
        {{space, 0x140001003U}, {0x77U, 0x2BU}, "JA 140001030h", core::Address{space, 0x140001030U}, {}},
        {{space, 0x140001005U}, {0x48U, 0x63U, 0xC1U}, "MOVSXD RAX, ECX", {}, {}},
        {{space, 0x140001008U}, {0x8BU, 0x84U, 0x86U, 0U, 0U, 0U, 0U},
         "MOV EAX, DWORD PTR [RSI + RAX*4h + 70F78h]", {}, {}},
    };
    core::Reference reference;
    reference.source = instructions.back().address;
    reference.target = table;
    reference.kind = core::ReferenceKind::read;
    core::MemoryRegion read_only;
    read_only.initialized = true;
    read_only.permissions.readable = true;

    const auto operand = masm::memory_operand(instructions.back().assembly, table.offset, 0x140000000U);
    ASSERT_TRUE(operand);
    EXPECT_EQ(operand->index_scale, 4U);
    const auto selected = masm::classify_read_only_memory_read(
        instructions.back(), reference, read_only, 0x140000000U, instructions, instructions.size() - 1U);
    ASSERT_TRUE(selected);
    ASSERT_TRUE(selected->bounded_indexed_bytes);
    EXPECT_EQ(*selected->bounded_indexed_bytes, 40U);

    auto larger_guard = instructions;
    larger_guard.front().assembly = "CMP ECX, 1000h";
    const auto larger = masm::classify_read_only_memory_read(
        larger_guard.back(), reference, read_only, 0x140000000U, larger_guard, larger_guard.size() - 1U);
    ASSERT_TRUE(larger);
    ASSERT_TRUE(larger->bounded_indexed_bytes);
    EXPECT_EQ(*larger->bounded_indexed_bytes, 16'388U);

    read_only.permissions.executable = true;
    EXPECT_FALSE(masm::classify_read_only_memory_read(
        instructions.back(), reference, read_only, 0x140000000U, instructions, instructions.size() - 1U));
}

TEST(MasmCapturePolicy, RequiresAContiguousUnsignedGuardAndUnmodifiedIndexedValue) {
    const core::AddressSpaceId space{"ram"};
    const core::Address table{space, 0x14006190CU};
    const auto make_instructions = [&](std::string guard_branch, std::string between,
                                       std::string compare = "CMP EAX, 0F5h") {
        std::vector<masm::Instruction> instructions{
            {{space, 0x140001000U}, {0x83U, 0xF8U, 0xF5U}, std::move(compare), {}, {}},
            {{space, 0x140001003U}, {0x77U, 0x1BU}, std::move(guard_branch),
             core::Address{space, 0x140001020U}, {}},
        };
        if (!between.empty())
            instructions.push_back({{space, 0x140001005U}, {0x48U, 0x98U}, std::move(between), {}, {}});
        instructions.push_back({{space, 0x140001007U}, {0x41U, 0x0FU, 0xB6U, 0U, 0U, 0U, 0U},
                                "MOVZX EAX, BYTE PTR [R8 + RAX*1h + 6190Ch]", {}, {}});
        return instructions;
    };
    core::Reference reference;
    reference.target = table;
    reference.kind = core::ReferenceKind::read;
    core::MemoryRegion executable;
    executable.initialized = true;
    executable.permissions.readable = true;
    executable.permissions.executable = true;

    for (auto instructions : {
             make_instructions("JA 140001020h", "CDQE"),
             make_instructions("JAE 140001020h", "CDQE", "CMP EAX, 0F6h"),
         }) {
        reference.source = instructions.back().address;
        const auto selected = masm::classify_read_only_memory_read(
            instructions.back(), reference, executable, 0x140000000U, instructions, instructions.size() - 1U);
        ASSERT_TRUE(selected);
        ASSERT_TRUE(selected->bounded_indexed_bytes);
        EXPECT_EQ(*selected->bounded_indexed_bytes, 246U);
    }

    auto clobbered_flags = make_instructions("JA 140001020h", "CDQE");
    clobbered_flags.insert(clobbered_flags.begin() + 1U,
        {{space, 0x140001002U}, {0x85U, 0xC0U}, "TEST EAX, EAX", {}, {}});
    reference.source = clobbered_flags.back().address;
    EXPECT_FALSE(masm::classify_read_only_memory_read(
        clobbered_flags.back(), reference, executable, 0x140000000U, clobbered_flags,
        clobbered_flags.size() - 1U));

    auto clobbered_index = make_instructions("JA 140001020h", "INC RAX");
    reference.source = clobbered_index.back().address;
    EXPECT_FALSE(masm::classify_read_only_memory_read(
        clobbered_index.back(), reference, executable, 0x140000000U, clobbered_index,
        clobbered_index.size() - 1U));

    auto wrong_source = make_instructions("JA 140001020h", "MOVSXD RAX, ECX", "CMP EDX, 0F5h");
    reference.source = wrong_source.back().address;
    EXPECT_FALSE(masm::classify_read_only_memory_read(
        wrong_source.back(), reference, executable, 0x140000000U, wrong_source, wrong_source.size() - 1U));
}

TEST(MasmCapturePolicy, ResolvesExactAndInteriorGeneratedGlobalOwnersWithinStorage) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{owner.space, 0x140001018U};
    const masm::GlobalOwnerResolver resolver{{{"global.rdata", owner, 0x40U}}};

    const auto match = resolver.resolve(target);
    ASSERT_TRUE(match.owner);
    EXPECT_EQ(match.owner->first, "global.rdata");
    EXPECT_EQ(match.owner->second, 0x18U);
    EXPECT_EQ(match.kind, masm::GlobalOwnerMatchKind::interior);

    const auto exact = resolver.resolve(owner);
    ASSERT_TRUE(exact.owner);
    ASSERT_TRUE(exact.owner);
    EXPECT_EQ(exact.owner->second, 0U);
    EXPECT_EQ(exact.kind, masm::GlobalOwnerMatchKind::exact);
}

TEST(MasmCapturePolicy, RejectsOutOfExtentInteriorAndKeepsExactAddressAliasesDeterministic) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const masm::GlobalOwnerResolver aliases{{{"global.alpha", owner, 0x40U},
                                             {"global.beta", owner, 0x40U}}};
    const auto exact = aliases.resolve(owner);
    ASSERT_TRUE(exact.owner);
    EXPECT_EQ(exact.owner->first, "global.beta");
    EXPECT_EQ(exact.kind, masm::GlobalOwnerMatchKind::exact);

    const core::Address target{owner.space, 0x140001010U};
    const masm::GlobalOwnerResolver bounded{{{"global.rdata", owner, 0x10U}}};
    const auto outside = bounded.resolve(target);
    EXPECT_FALSE(outside.owner);
    EXPECT_EQ(outside.kind, masm::GlobalOwnerMatchKind::outside_storage);

    const core::Address other_space{core::AddressSpaceId{"other"}, target.offset};
    EXPECT_FALSE(bounded.resolve(other_space).owner);
}

TEST(MasmCapturePolicy, RejectsConflictingGlobalIdentityFactsRegardlessOfOrder) {
    const core::Address first{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address second{first.space, first.offset + 0x100U};
    std::vector<masm::GlobalOwnerCandidate> facts{
        {"global.conflict", first, 0x40U},
        {"global.stable", {first.space, first.offset + 0x80U}, 0x10U},
        {"global.conflict", second, 0x20U},
        {"global.stable", {first.space, first.offset + 0x80U}, 0x10U},
    };
    for (int permutation{}; permutation < 2; ++permutation) {
        const masm::GlobalOwnerResolver resolver{facts};
        EXPECT_FALSE(resolver.resolve(first).owner);
        EXPECT_FALSE(resolver.resolve(second).owner);
        const auto stable = resolver.resolve({first.space, first.offset + 0x85U});
        ASSERT_TRUE(stable.owner);
        EXPECT_EQ(stable.owner->first, "global.stable");
        EXPECT_EQ(stable.owner->second, 5U);
        std::ranges::reverse(facts);
    }
}

TEST(MasmReferenceResolver, SectionFallbackRequiresActualContainedDataAddress) {
    const core::Address start{core::AddressSpaceId{"ram"}, 0x140002000U};
    const core::Address target{start.space, start.offset + 0x10U};
    core::MemoryRegion region;
    region.id = core::EntityId{"region.test"};
    region.name = ".data";
    region.range = {start, {start.space, start.offset + 0xFFU}};
    region.file_backed = true;
    region.initialized = true;
    region.permissions.readable = true;
    std::map<core::Address, core::MemoryRegion> regions{{target, region}};
    const auto valid = masm::resolve_mapped_section_address(target, regions);
    ASSERT_TRUE(valid);
    EXPECT_EQ(valid->link_name, "recode_data_start");
    EXPECT_EQ(valid->addend, 0x10U);
    regions.at(target).file_backed = false;
    EXPECT_EQ(masm::resolve_mapped_section_address(target, regions)->link_name, "recode_data_virtual_start");
    regions.at(target).permissions.executable = true;
    EXPECT_FALSE(masm::resolve_mapped_section_address(target, regions));
    regions.at(target).permissions.executable = false;
    regions.at(target).range.start.offset = target.offset + 1U;
    EXPECT_FALSE(masm::resolve_mapped_section_address(target, regions));
    const masm::GlobalOwnerResolver owner{{{"global.stale", target, 8U}}};
    EXPECT_FALSE(owner.resolve(target, regions, {}).owner);
    // A named global can own real storage even in an executable region, unlike a generic section anchor.
    regions.at(target).range = region.range;
    regions.at(target).permissions.executable = true;
    EXPECT_TRUE(owner.resolve(target, regions, {}).owner);
}

TEST(MasmCapturePolicy, UsesAStorageCoveringAliasForInteriorGlobalRelocations) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{owner.space, 0x140001018U};
    const masm::GlobalOwnerResolver aliases{{{"global.alpha", owner, 0x40U},
                                             {"global.beta", owner, 0x10U}}};

    const auto match = aliases.resolve(target);
    ASSERT_TRUE(match.owner);
    EXPECT_EQ(match.owner->first, "global.alpha");
    EXPECT_EQ(match.owner->second, 0x18U);
    EXPECT_EQ(match.kind, masm::GlobalOwnerMatchKind::interior);
}

TEST(MasmCapturePolicy, ShortInterveningGlobalDoesNotHideContainingStorage) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address nearby{owner.space, owner.offset + 0x10U};
    const core::Address target{owner.space, owner.offset + 0x20U};
    const masm::GlobalOwnerResolver resolver{{{"global.table", owner, 0x40U},
                                             {"global.nearby", nearby, 0x8U}}};

    const auto match = resolver.resolve(target);
    ASSERT_TRUE(match.owner);
    EXPECT_EQ(match.owner->first, "global.table");
    EXPECT_EQ(match.owner->second, 0x20U);
}

TEST(MasmCapturePolicy, PlansDataSectionRelocationsImportsAndUnresolvedFieldsFromBoundedFacts) {
    constexpr std::uint64_t image_base{0x140000000U};
    const core::Address function_entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address interior_function_target{function_entry.space, 0x140001008U};
    const core::Address unresolved_function_entry{function_entry.space, 0x140001100U};
    const core::Address global_target{function_entry.space, 0x140002010U};
    const core::Address external_function_entry{function_entry.space, 0x140004000U};
    const core::Address unowned_target{function_entry.space, 0x1400030B0U};
    const core::Address unowned_rva_target{function_entry.space, 0x1400030C0U};
    std::vector<std::uint8_t> section_bytes(80U);
    const auto write_little_endian = [&section_bytes](std::size_t offset, std::uint64_t value, std::size_t width) {
        for (std::size_t byte{}; byte < width; ++byte)
            section_bytes[offset + byte] = static_cast<std::uint8_t>((value >> (byte * 8U)) & 0xFFU);
    };
    write_little_endian(0U, function_entry.offset, 8U);
    write_little_endian(8U, global_target.offset - image_base, 4U);
    write_little_endian(32U, unresolved_function_entry.offset, 8U);
    write_little_endian(48U, unowned_target.offset, 8U);
    write_little_endian(56U, unowned_rva_target.offset - image_base, 4U);
    write_little_endian(64U, image_base, 8U);
    write_little_endian(72U, interior_function_target.offset, 8U);

    const std::vector<masm::DataSectionReferenceCandidate> references{
        {0U, function_entry, {}, {}, false,
         masm::data_sections::ReferenceFieldEncoding{8U, masm::data_sections::RelocationEncoding::pointer}},
        {0U, function_entry, "fn.mapped", {}, false},
        {8U, global_target, {}, {}, false},
        {16U, std::nullopt, "symbol.import", "GetProcAddress", true},
        {24U, function_entry, {}, {}, false},
        {24U, global_target, {}, {}, false},
        {32U, unresolved_function_entry, {}, {}, false},
        {40U, external_function_entry, {}, {}, false},
        {48U, unowned_target, {}, {}, false},
        {56U, unowned_rva_target, {}, {}, false},
        {64U, core::Address{function_entry.space, image_base}, {}, {}, false},
        {72U, interior_function_target, {}, {}, false},
    };
    const std::vector<masm::DataSectionFunctionTarget> functions{
        {function_entry, false, {}, "?mapped@@YAXXZ", "mapped"},
        {interior_function_target, false, {}, "?mapped@@YAXXZ", "mapped", 8U},
        {unresolved_function_entry, false, {}, {}, "unmapped::target"},
        {external_function_entry, true, "ucrt", {}, "ucrt::external_call"},
    };
    const std::vector<masm::DataSectionExternalTarget> external_targets{
        {"symbol.import", true, "kernel32", "GetProcAddress", "kernelbase!GetProcAddress"},
    };
    std::vector<masm::DataGlobalOwnerCandidate> globals{
        {"global.owner", "?owner@@3HA", "owner", core::Address{function_entry.space, 0x140002000U}, 0x40U},
    };
    core::MemoryRegion unowned_target_region;
    unowned_target_region.id = core::EntityId{"region.unowned.target"};
    unowned_target_region.name = ".rdata";
    unowned_target_region.range = {{function_entry.space, 0x140003000U}, {function_entry.space, 0x140003FFFU}};
    unowned_target_region.initialized = true;
    unowned_target_region.permissions.readable = true;
    const std::map<core::Address, core::MemoryRegion> target_regions{
        {unowned_target, unowned_target_region}, {unowned_rva_target, unowned_target_region}};
    const auto reader = [&section_bytes](std::uint64_t offset,
                                         std::span<std::uint8_t> destination) -> core::Result<void> {
        if (offset > section_bytes.size() || destination.size() > section_bytes.size() - offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, "out of range"));
        std::ranges::copy(std::span<const std::uint8_t>{section_bytes}.subspan(static_cast<std::size_t>(offset),
                                                                               destination.size()),
                          destination.begin());
        return {};
    };

    const auto plan = masm::plan_data_section_reference_overlays(
        references, functions, external_targets, std::move(globals), target_regions, section_bytes.size(), 8U,
        image_base, reader);
    ASSERT_TRUE(plan) << plan.error().message;
    ASSERT_EQ(plan->relocations.size(), 6U);
    EXPECT_EQ(plan->relocations[0].offset, 0U);
    EXPECT_EQ(plan->relocations[0].target_link_name, "?mapped@@YAXXZ");
    EXPECT_EQ(plan->relocations[1].offset, 8U);
    EXPECT_EQ(plan->relocations[1].encoding, recode::source_materialization::masm::data_sections::RelocationEncoding::image_relative);
    EXPECT_EQ(plan->relocations[1].target_link_name, "?owner@@3HA");
    EXPECT_EQ(plan->relocations[1].addend, 0x10);
    EXPECT_EQ(plan->relocations[2].offset, 48U);
    EXPECT_EQ(plan->relocations[2].encoding,
              recode::source_materialization::masm::data_sections::RelocationEncoding::pointer);
    EXPECT_EQ(plan->relocations[2].target_link_name,
              recode::source_materialization::masm::data_sections::section_address_anchor(
                  unowned_target_region.name, unowned_target_region.file_backed));
    EXPECT_EQ(plan->relocations[2].addend, 0xB0);
    EXPECT_EQ(plan->relocations[3].offset, 56U);
    EXPECT_EQ(plan->relocations[3].encoding,
              recode::source_materialization::masm::data_sections::RelocationEncoding::image_relative);
    EXPECT_EQ(plan->relocations[3].addend, 0xC0);
    EXPECT_EQ(plan->relocations[4].offset, 64U);
    EXPECT_EQ(plan->relocations[4].target_link_name, "__ImageBase");
    EXPECT_EQ(plan->relocations[5].offset, 72U);
    EXPECT_EQ(plan->relocations[5].target_link_name, "?mapped@@YAXXZ");
    EXPECT_EQ(plan->relocations[5].addend, 8);
    ASSERT_EQ(plan->import_slots.size(), 2U);
    EXPECT_EQ(plan->import_slots[0].offset, 16U);
    EXPECT_EQ(plan->import_slots[0].library_name, "kernelbase");
    EXPECT_EQ(plan->import_slots[0].api_name, "GetProcAddress");
    EXPECT_EQ(plan->import_slots[1].offset, 40U);
    EXPECT_EQ(plan->import_slots[1].library_name, "ucrt");
    EXPECT_EQ(plan->import_slots[1].api_name, "ucrt::external_call");
    ASSERT_EQ(plan->unresolved_fields.size(), 1U);
    EXPECT_EQ(plan->unresolved_fields.front().offset, 32U);
    EXPECT_NE(plan->unresolved_fields.front().description.find("unmapped::target"), std::string::npos);
    EXPECT_EQ(plan->interior_global_owner_matches, 1U);
}


TEST(MasmReferenceResolver, ResolvesRuntimeFunctionEndSeparatelyFromAdjacentFunctionEntry) {
    namespace ds = recode::source_materialization::masm::data_sections;
    constexpr std::uint64_t base{0x140000000U};
    const core::Address begin{core::AddressSpaceId{"ram"}, base + 0x1000U};
    const core::Address end{begin.space, base + 0x1030U};
    core::FunctionSnapshot owner;
    owner.key.entry = begin;
    owner.key.entity = core::EntityId{"fn.first"};
    owner.body.add({begin, {begin.space, end.offset - 1U}});
    ASSERT_TRUE(masm::owns_runtime_function_interval(owner, begin, end));
    const auto boundary = masm::resolve_function_body_end_reference(owner, end, "?first@@YAXXZ");
    ASSERT_TRUE(boundary);
    const ds::ReferenceFieldEncoding rva{4U, ds::RelocationEncoding::image_relative};
    const std::array<std::uint8_t, 8U> bytes{0x30U, 0x10U, 0U, 0U, 0x30U, 0x10U, 0U, 0U};
    const std::vector<masm::DataSectionReferenceCandidate> references{
        {0U, end, "fn.next", {}, false},
        {0U, end, {}, {}, false, rva, begin},
        {4U, end, "fn.next", {}, false, rva}};
    const std::vector<masm::DataSectionFunctionTarget> functions{
        {end, false, {}, "?next@@YAXXZ", "next", 0U, "fn.next"}};
    const std::map<std::uint64_t, masm::DataSectionFunctionTarget> ends{
        {0U, {end, false, {}, boundary->link_name, boundary->display_name, 0U, "fn.first"}}};
    const ds::ByteReader reader = [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
        std::ranges::copy(std::span{bytes}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    const auto resolved = masm::plan_data_section_reference_overlays(
        references, functions, {}, {}, {}, bytes.size(), 8U, base, reader, ends);
    ASSERT_TRUE(resolved);
    ASSERT_EQ(resolved->relocations.size(), 2U);
    EXPECT_EQ(resolved->relocations[0].target_link_name, boundary->link_name);
    EXPECT_EQ(resolved->relocations[0].target_entity_id, "fn.first");
    EXPECT_EQ(resolved->relocations[0].addend, 0);
    EXPECT_EQ(resolved->relocations[1].target_link_name, "?next@@YAXXZ");
    const auto missing = masm::plan_data_section_reference_overlays(
        references, functions, {}, {}, {}, bytes.size(), 8U, base, reader);
    ASSERT_TRUE(missing);
    ASSERT_EQ(missing->relocations.size(), 1U);
    ASSERT_EQ(missing->unresolved_fields.size(), 1U);
    EXPECT_TRUE(missing->unresolved_fields.front().mandatory);
    EXPECT_EQ(missing->unresolved_fields.front().offset, 0U);
}

TEST(MasmReferenceResolver, ResolvesPeSubintervalsWithoutChangingOrdinaryBodyBoundaryPolicy) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x140001000U};
    const auto at = [&](std::uint64_t offset) { return core::Address{entry.space, entry.offset + offset}; };
    core::FunctionSnapshot function;
    function.key.entry = entry;
    function.body.add({entry, at(0x7FU)});
    function.body.add({at(0x100U), at(0x11FU)});
    ASSERT_TRUE(masm::owns_runtime_function_interval(function, at(0x10U), at(0x30U)));
    EXPECT_FALSE(masm::owns_runtime_function_interval(function, at(0x70U), at(0x110U)));
    EXPECT_FALSE(masm::owns_runtime_function_interval(function, at(0x70U), at(0x81U)));
    EXPECT_FALSE(masm::resolve_function_body_start_reference(function, at(0x10U), "?fn@@YAXXZ"));
    EXPECT_FALSE(masm::resolve_function_body_end_reference(function, at(0x30U), "?fn@@YAXXZ"));
    const auto start = masm::resolve_runtime_function_boundary(function, at(0x10U), at(0x30U),
                                                               false, "?fn@@YAXXZ");
    const auto end = masm::resolve_runtime_function_boundary(function, at(0x10U), at(0x30U),
                                                             true, "?fn@@YAXXZ");
    ASSERT_TRUE(start);
    ASSERT_TRUE(end);
    EXPECT_EQ(start->link_name, masm::function_code_start_link_name("?fn@@YAXXZ", at(0x10U)));
    EXPECT_EQ(end->link_name, masm::function_code_end_link_name("?fn@@YAXXZ", at(0x30U)));
    EXPECT_EQ(start->addend, 0U);
    EXPECT_EQ(end->addend, 0U);
}

TEST(MasmReferenceResolver, RuntimeFunctionBeginRequiresAnEmittedRangeStartNotAnInteriorAddend) {
    namespace ds = recode::source_materialization::masm::data_sections;
    constexpr std::uint64_t base{0x140000000U};
    const core::Address begin{core::AddressSpaceId{"ram"}, base + 0x1000U};
    const core::Address end{begin.space, begin.offset + 0x30U};
    const ds::ReferenceFieldEncoding rva{4U, ds::RelocationEncoding::image_relative};
    const std::array<std::uint8_t, 4U> bytes{0U, 0x10U, 0U, 0U};
    const std::vector<masm::DataSectionReferenceCandidate> references{
        {0U, begin, "fn.guessed", {}, false},
        {0U, begin, {}, {}, false, rva, {}, end}};
    const std::vector<masm::DataSectionFunctionTarget> functions{
        {begin, false, {}, "?guessed@@YAXXZ", "guessed", 0x20U, "fn.guessed"}};
    const auto name = masm::function_code_start_link_name("?owner@@YAXXZ", begin);
    const std::map<std::uint64_t, masm::DataSectionFunctionTarget> boundaries{
        {0U, {begin, false, {}, name, "range start", 0U, "fn.owner"}}};
    const ds::ByteReader reader = [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
        std::ranges::copy(std::span{bytes}.subspan(static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    const auto plan = masm::plan_data_section_reference_overlays(
        references, functions, {}, {}, {}, bytes.size(), 8U, base, reader, boundaries);
    ASSERT_TRUE(plan);
    ASSERT_EQ(plan->relocations.size(), 1U);
    EXPECT_EQ(plan->relocations.front().target_link_name, name);
    EXPECT_EQ(plan->relocations.front().addend, 0);
    const auto missing = masm::plan_data_section_reference_overlays(
        references, functions, {}, {}, {}, bytes.size(), 8U, base, reader);
    ASSERT_TRUE(missing);
    EXPECT_TRUE(missing->relocations.empty());
    ASSERT_EQ(missing->unresolved_fields.size(), 1U);
    EXPECT_TRUE(missing->unresolved_fields.front().mandatory);
}

TEST(MasmReferenceResolver, PreservesMandatoryPeFieldEncodingAndDiagnosesMissingEvidence) {
    namespace ds = recode::source_materialization::masm::data_sections;
    const core::Address target{core::AddressSpaceId{"ram"}, 0x140001000U};
    constexpr std::uint64_t image_base{0x140000000U};
    std::vector<std::uint8_t> bytes(32U);
    for (std::size_t i{}; i < 8U; ++i)
        bytes[i] = static_cast<std::uint8_t>(target.offset >> (i * 8U));
    // The RVA is encoded correctly, but the authoritative field says VA64.
    bytes[9U] = 0x10U;
    const ds::ReferenceFieldEncoding va{8U, ds::RelocationEncoding::pointer};
    const ds::ReferenceFieldEncoding rva{4U, ds::RelocationEncoding::image_relative};
    std::vector<masm::DataSectionReferenceCandidate> references{
        {0U, target, {}, {}, false, va},
        {0U, target, "fn.target", {}, false},
        {8U, target, {}, {}, false, va},
        {16U, std::nullopt, {}, {}, false, va},
        {24U, target, {}, {}, false, va},
        {24U, target, {}, {}, false, rva},
    };
    const std::vector<masm::DataSectionFunctionTarget> functions{
        {target, false, {}, "?target@@YAXXZ", "target", 0U, "fn.target"},
    };
    const auto reader = [&](std::uint64_t offset, std::span<std::uint8_t> out) -> core::Result<void> {
        std::ranges::copy(std::span<const std::uint8_t>{bytes}.subspan(
            static_cast<std::size_t>(offset), out.size()), out.begin());
        return {};
    };
    const auto check = [&] {
        const auto plan = masm::plan_data_section_reference_overlays(
            references, functions, {}, {}, {}, bytes.size(), 8U, image_base, reader);
        ASSERT_TRUE(plan);
        ASSERT_EQ(plan->relocations.size(), 1U);
        EXPECT_EQ(plan->relocations.front().width, 8U);
        EXPECT_EQ(plan->relocations.front().target_link_name, "?target@@YAXXZ");
        ASSERT_EQ(plan->unresolved_fields.size(), 3U);
        EXPECT_EQ(plan->unresolved_fields[0].offset, 8U);
        EXPECT_EQ(plan->unresolved_fields[1].offset, 16U);
        EXPECT_EQ(plan->unresolved_fields[2].offset, 24U);
    };
    check();
    std::swap(references[0], references[1]);
    std::swap(references[4], references[5]);
    check();
}

TEST(MasmReferenceResolver, ResolvesStaticVaAndRvaOperandsWithinMappedRegion) {
    const core::AddressSpaceId space{"ram"};
    core::MemoryRegion region;
    region.range = {{space, 0x14000C000U}, {space, 0x14000CFFFU}};

    const auto va = masm::references::resolve_static_memory_operand_target(
        "LEA RAX, [0x14000C328]", space, region, 0x140000000U);
    ASSERT_TRUE(va);
    EXPECT_EQ(va->offset, 0x14000C328U);

    const auto rva = masm::references::resolve_static_memory_operand_target(
        "LEA RAX, [0C328h]", space, region, 0x140000000U);
    ASSERT_TRUE(rva);
    EXPECT_EQ(rva->offset, 0x14000C328U);

    EXPECT_FALSE(masm::references::resolve_static_memory_operand_target(
        "LEA RAX, [RIP + 0x1234]", space, region, 0x140000000U));
    EXPECT_FALSE(masm::references::resolve_static_memory_operand_target(
        "LEA RAX, [0x140010000]", space, region, 0x140000000U));
}

TEST(MasmReferenceResolver, ParsesStructuredAddressExpressionsWithoutConfusingDisplacementAndScale) {
    constexpr std::uint64_t base{0x140000000U};
    constexpr std::uint64_t target{base + 0x3000U};
    for (const auto assembly : {"MOV EAX, DWORD PTR [R9+RCX*4+3000h]",
                                "MOV EAX, DWORD PTR [4h*RCX + 0x3000 + R9]",
                                "MOV EAX, DWORD PTR [3000h+R9+RCX*4h]"}) {
        const auto operand = masm::memory_operand(assembly, target, base);
        ASSERT_TRUE(operand);
        EXPECT_TRUE(operand->image_relative);
        EXPECT_EQ(operand->base_register, "R9");
        EXPECT_EQ(operand->index_register, "RCX");
        EXPECT_EQ(operand->index_scale, 4U);
        EXPECT_EQ(operand->width, 4U);
        EXPECT_EQ(operand->operand_index, 1U);
        EXPECT_EQ(masm::references::parse_unsigned_literal(
            std::string_view{assembly}.substr(operand->literal_start, operand->literal_length)), 0x3000U);
    }
    for (const auto assembly : {"MOV EAX, DWORD PTR [R9+RCX*4+3000h+1]",
                                "MOV EAX, DWORD PTR [R9-RCX*4+3000h]",
                                "MOV EAX, DWORD PTR [R9+RCX*4-3000h]",
                                "MOV EAX, DWORD PTR [R9+RCX*3+3000h]",
                                "MOV EAX, DWORD PTR GS:[R9+RCX*4+3000h]",
                                "MOV EAX, DWORD PTR [R9+RCX*4+RDX*2+3000h]"}) {
        EXPECT_FALSE(masm::memory_operand(assembly, target, base)) << assembly;
    }
}

TEST(MasmReferenceResolver, ParsesOnlyDirectStaticMemoryOperandAddresses) {
    EXPECT_EQ(masm::references::parse_static_memory_operand_value("dword ptr [14022CA00h]"), 0x14022CA00U);
    EXPECT_EQ(masm::references::parse_static_memory_operand_value("[0x14022CA00]"), 0x14022CA00U);
    EXPECT_EQ(masm::references::parse_static_memory_operand_value("[00014022CA00h]"), 0x14022CA00U);
    EXPECT_FALSE(masm::references::parse_static_memory_operand_value("[RIP + 10h]"));
    EXPECT_FALSE(masm::references::parse_static_memory_operand_value("[RAX + 10h]"));
    EXPECT_FALSE(masm::references::parse_static_memory_operand_value("[14022CA00h + 4]"));
    EXPECT_FALSE(masm::references::parse_static_memory_operand_value("GS:[14022CA00h]"));
    EXPECT_FALSE(masm::references::parse_static_memory_operand_value("[14022CA00h], [1234h]"));
}

TEST(MasmCapturePolicy, ResolvesFunctionGlobalOwnersAcrossAdjacentSectionRegions) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{owner.space, 0x140001018U};
    const auto make_region = [&](std::string id, std::string name, std::uint64_t start, std::uint64_t end) {
        core::MemoryRegion region;
        region.id = core::EntityId{std::move(id)};
        region.range = {{owner.space, start}, {owner.space, end}};
        region.name = std::move(name);
        region.initialized = true;
        region.permissions.readable = true;
        return region;
    };
    const auto first = make_region("region.first", ".rdata", 0x140001000U, 0x140001007U);
    const auto second = make_region("region.second", ".rdata", 0x140001008U, 0x14000103FU);
    std::map<core::Address, core::MemoryRegion> address_regions{{owner, first}, {target, second}};
    const std::array regions{first, second};
    const masm::GlobalOwnerResolver resolver{{{"global.rdata", owner, 0x40U}}};

    const auto match = resolver.resolve(target, address_regions, regions);
    ASSERT_TRUE(match.owner);
    EXPECT_EQ(match.owner->first, "global.rdata");
    EXPECT_EQ(match.owner->second, 0x18U);
    EXPECT_EQ(match.kind, masm::GlobalOwnerMatchKind::interior);
    EXPECT_TRUE(match.crosses_split_regions);
}

TEST(MasmCapturePolicy, RejectsFunctionGlobalOwnerAcrossDifferentPeSections) {
    const core::Address owner{core::AddressSpaceId{"ram"}, 0x140001000U};
    const core::Address target{owner.space, 0x140002010U};
    const auto make_region = [&](std::string id, std::string name, std::uint64_t start, std::uint64_t end) {
        core::MemoryRegion region;
        region.id = core::EntityId{std::move(id)};
        region.range = {{owner.space, start}, {owner.space, end}};
        region.name = std::move(name);
        region.initialized = true;
        region.permissions.readable = true;
        return region;
    };
    const auto owner_region = make_region("region.rdata", ".rdata", 0x140001000U, 0x1400010FFU);
    const auto target_region = make_region("region.pdata", ".pdata", 0x140002000U, 0x1400020FFU);
    std::map<core::Address, core::MemoryRegion> address_regions{{owner, owner_region}, {target, target_region}};
    const std::array regions{owner_region, target_region};
    const masm::GlobalOwnerResolver resolver{{{"global.rdata", owner}}};

    const auto match = resolver.resolve(target, address_regions, regions);
    EXPECT_FALSE(match.owner);
    EXPECT_EQ(match.kind, masm::GlobalOwnerMatchKind::cross_section);
}

TEST(MasmCapturePolicy, RejectsUnrelatedNearestGlobalAndPrefersAContainingCallbackTableGlobal) {
    const core::Address rtti{core::AddressSpaceId{"ram"}, 0x140287098U};
    const core::Address callback_table{rtti.space, 0x14028F948U};
    const core::Address callback_slot{rtti.space, 0x14028F950U};
    core::MemoryRegion data_region;
    data_region.id = core::EntityId{"region.data"};
    data_region.range = {{rtti.space, 0x140280000U}, {rtti.space, 0x140290000U}};
    data_region.name = ".data";
    data_region.initialized = true;
    data_region.permissions.readable = true;
    const std::map<core::Address, core::MemoryRegion> address_regions{
        {rtti, data_region}, {callback_table, data_region}, {callback_slot, data_region}};
    const std::array sections{data_region};

    const masm::GlobalOwnerResolver unrelated{{{"global.rtti_descriptor", rtti, 0x100U}}};
    const auto rejected = unrelated.resolve(callback_slot, address_regions, sections);
    EXPECT_FALSE(rejected.owner);
    EXPECT_EQ(rejected.kind, masm::GlobalOwnerMatchKind::outside_storage);

    const masm::GlobalOwnerResolver with_callback_owner{
        {{"global.rtti_descriptor", rtti, 0x100U}, {"global.engine_callbacks", callback_table, 0x28U}}};
    const auto resolved = with_callback_owner.resolve(callback_slot, address_regions, sections);
    ASSERT_TRUE(resolved.owner);
    EXPECT_EQ(resolved.owner->first, "global.engine_callbacks");
    EXPECT_EQ(resolved.owner->second, 8U);
    EXPECT_EQ(resolved.kind, masm::GlobalOwnerMatchKind::interior);
}

} // namespace
} // namespace recode::services::source_materialization::tests
