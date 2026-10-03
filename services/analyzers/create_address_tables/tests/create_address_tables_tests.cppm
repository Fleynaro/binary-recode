// Module purpose: Verifies address-table threshold, pointer validation, per-entry data, bookmark, and sentinel behavior
// using deterministic PE fixtures derived from Ghidra's analyzer expectations.

module;

#include <gtest/gtest.h>

export module create_address_tables_tests;

import analyzer_create_address_tables;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies the image-density rule matches Ghidra's one-in-a-billion default and two-entry floor.
TEST(CreateAddressTablesRulesTest, ComputesGhidraMinimumRunThreshold) {
    EXPECT_EQ(CreateAddressTablesAnalyzer::minimum_entries_for(0U, 4U), 2U);
    EXPECT_EQ(CreateAddressTablesAnalyzer::minimum_entries_for(64U * 1024U * 1024U, 4U), 5U);
    EXPECT_EQ(CreateAddressTablesAnalyzer::minimum_entries_for(0x1'0000'0000ULL, 4U),
              std::numeric_limits<std::uint32_t>::max());
}

/// Verifies raw PE RVAs are rejected while absolute mapped addresses remain valid.
TEST(CreateAddressTablesRulesTest, RequiresAbsoluteMappedPointerValues) {
    const auto context = load_fixture("create_address_tables");
    EXPECT_FALSE(CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), 0x2038U));
    EXPECT_EQ(CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), 0x140002038ULL),
              std::optional<Address>{0x140002038ULL});
}

/// Verifies Ghidra's data-organization shift is applied to four-byte values before mapped-address validation.
TEST(CreateAddressTablesRulesTest, AppliesShiftTo32BitPointerValuesOnly) {
    const auto context = load_fixture("windows_pe_x86_propagate_external_parameters");
    ASSERT_FALSE(context.image().optional_header().pe32_plus);
    const auto target = context.image().entry_point_va();
    ASSERT_TRUE(target.has_value());
    ASSERT_EQ(*target % 4U, 0U);

    const std::uint64_t stored_value = *target >> 2U;
    EXPECT_FALSE(CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), stored_value, 4U, 0U));
    EXPECT_EQ(CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), stored_value, 4U, 2U), target);
    EXPECT_FALSE(CreateAddressTablesAnalyzer::resolve_pointer_target(context.image(), stored_value, 8U, 2U));
}

/// Verifies the four-entry PE32+ fixture table and its Address Table bookmark.
TEST(CreateAddressTablesIntegrationTest, RecognizesFixturePointerRun) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 0U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 1U);
    const auto& table = context.address_tables().front();
    EXPECT_EQ(table.address, 0x140002038ULL);
    EXPECT_EQ(table.entry_size, 8U);
    EXPECT_EQ(table.targets.size(), 4U);
    for (const Address target : table.targets) {
        // The fixture's destinations decode as code, so Ghidra's all-valid-code path must schedule each one.
        EXPECT_TRUE(context.instructions().contains(target));
    }
    for (std::size_t index = 0; index < table.targets.size(); ++index) {
        const auto cell = table.address + index * table.entry_size;
        ASSERT_TRUE(context.data().contains(cell));
        EXPECT_EQ(context.data().at(cell).size, table.entry_size);
        EXPECT_EQ(context.data().at(cell).type, "pointer");
    }
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Address Table"; }),
              1U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == table.address && bookmark.comment == "Address table[4] created";
    }));
}

/// Verifies executable permissions alone do not authorize table-driven disassembly when a target is defined data.
TEST(CreateAddressTablesIntegrationTest, DoesNotDisassembleCodeEntriesWhenAnyTargetIsDefinedData) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    // AddressTable.getFunctionEntries() excludes defined data, so Ghidra does not batch-disassemble this table.
    ASSERT_TRUE(context.add_data(DataObject{0x140001000ULL, 1U, "byte"}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 1U);
    EXPECT_TRUE(context.data().contains(0x140001000ULL));
    EXPECT_FALSE(context.instructions().contains(0x140001014ULL));
    EXPECT_FALSE(context.instructions().contains(0x140001028ULL));
    EXPECT_FALSE(context.instructions().contains(0x14000103CULL));
}

/// Verifies that a user-specified minimum above the discovered run suppresses table creation.
TEST(CreateAddressTablesIntegrationTest, HonorsExplicitMinimumTableSize) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 5U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Address Table"; }));
}

/// Verifies an incoming reference after two entries truncates the run, matching Ghidra's candidate guard.
TEST(CreateAddressTablesIntegrationTest, StopsAtReferencedCellInsidePointerRun) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    ASSERT_TRUE(context.add_reference(Reference{0x140001000ULL, 0x140002048ULL, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Address Table"; }));
}

/// Verifies the incoming-reference guard applies only after two entries in the current candidate.
TEST(CreateAddressTablesIntegrationTest, AllowsReferencedCellAsSecondCandidateEntry) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 3U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    ASSERT_TRUE(context.add_reference(Reference{0x140001000ULL, 0x140002048ULL, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 1U);
    EXPECT_EQ(context.address_tables().front().address, 0x140002040ULL);
    EXPECT_EQ(context.address_tables().front().targets.size(), 3U);
}

/// Verifies an existing fall-through predecessor rejects a code target even when the offcut option is enabled.
TEST(CreateAddressTablesIntegrationTest, RejectsTargetWithFallThroughPredecessor) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_allow_offcuts = true;

    const Address target = 0x140001014ULL;
    sleigh_runtime::Instruction predecessor;
    predecessor.address = target - 1U;
    predecessor.length = 1U;
    predecessor.flow = {sleigh_runtime::FlowKind::call, sleigh_runtime::Varnode{"ram", 0x140001000ULL, 8U}, true,
                        false};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = target;
    target_instruction.length = 1U;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(predecessor)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.kind == ReferenceKind::fallthrough && reference.target == target;
    }));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_TRUE(context.address_tables().empty());
}

/// Verifies Ghidra's shared-routine exception for a direct branch into a function interior remains accepted.
TEST(CreateAddressTablesIntegrationTest, AllowsDirectJumpToSharedFunctionInterior) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    const Address target = 0x140001000ULL;
    const Address function_entry = target + 0x20U;
    sleigh_runtime::Instruction branch;
    branch.address = function_entry;
    branch.length = 1U;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", target, 8U}, true,
                   false};
    sleigh_runtime::Instruction fallthrough_return;
    fallthrough_return.address = function_entry + 1U;
    fallthrough_return.length = 1U;
    fallthrough_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction shared_return;
    shared_return.address = target;
    shared_return.length = 1U;
    shared_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough_return)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_return)));
    ASSERT_TRUE(context.create_function(function_entry));
    const auto* function = context.function_containing(target);
    ASSERT_NE(function, nullptr);
    ASSERT_NE(function->entry, target);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 1U);
    EXPECT_EQ(context.address_tables().front().address, 0x140002038ULL);
    EXPECT_EQ(context.address_tables().front().targets.size(), 4U);
}

/// Verifies that the exported non-pointer sentinel is not consumed as a fifth table entry.
TEST(CreateAddressTablesIntegrationTest, StopsAtSentinel) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 0U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    ASSERT_EQ(context.address_tables().size(), 1U);
    EXPECT_EQ(context.address_tables().front().targets.size(), 4U);
    EXPECT_FALSE(context.data().contains(0x140002058ULL));
}

} // namespace
} // namespace recode::analyzer::tests
