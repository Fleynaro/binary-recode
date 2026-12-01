// Module purpose: Verifies address-table thresholds, pointer validation, Java-style secondary indexes, per-entry data,
// bookmarks, and sentinel boundaries using deterministic PE fixtures derived from Ghidra's analyzer expectations.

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

/// Verifies the relocation-indexed four-entry PE32+ table, retained secondary index, pointer data, and bookmark.
TEST(CreateAddressTablesIntegrationTest, RecognizesFixturePointerRun) {
    auto context = load_fixture("create_address_tables");
    // The fixture begins without decoded code so this test exercises the flow callback that incrementally updates
    // later candidate-conflict checks after each table target is disassembled.
    ASSERT_TRUE(context.instructions().empty());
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
    EXPECT_TRUE(std::any_of(context.image().relocations().begin(), context.image().relocations().end(),
                            [&](const pe::RelocationBlock& block) {
                                return std::any_of(block.entries.begin(), block.entries.end(), [&](const auto& entry) {
                                    return entry.target_va == table.address;
                                });
                            })) << "the fixture must keep this pointer table on the relocation-indexed scan path";
    EXPECT_EQ(table.entry_size, 8U);
    EXPECT_EQ(table.targets.size(), 4U);
    ASSERT_EQ(table.secondary_index_address, std::optional<Address>{0x140002058ULL});
    EXPECT_EQ(table.secondary_index_values, (std::vector<std::uint8_t>{0U, 1U, 2U, 3U}));
    for (const Address target : table.targets) {
        // The fixture's destinations decode as code, so Ghidra's all-valid-code path must schedule each one.
        EXPECT_TRUE(context.instructions().contains(target));
    }
    for (std::size_t index = 0; index < table.targets.size(); ++index) {
        const auto cell = table.address + index * table.entry_size;
        ASSERT_TRUE(context.data().contains(cell));
        EXPECT_EQ(context.data().at(cell).size, table.entry_size);
        EXPECT_EQ(context.data().at(cell).type, "pointer");
        EXPECT_EQ(context.data().at(cell).referenced_address, std::optional<Address>{table.targets[index]});
        EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& ref) {
            return ref.source == cell && ref.target == table.targets[index] && ref.kind == ReferenceKind::data;
        }));
    }
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Address Table"; }),
              1U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == table.address && bookmark.comment == "Address table[4] created";
    }));
}

/// Verifies a pointer run stops before a target that is inside a preexisting defined data code unit.
TEST(CreateAddressTablesIntegrationTest, TruncatesPointerRunAtDataOffcutTarget) {
    auto context = load_fixture("create_address_tables", "test_create_address_tables_offcut.exe");
    const auto table_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "fixture_offcut_table"; });
    const auto target_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "fixture_offcut_target_data"; });
    const auto first_target_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "offcut_target_one"; });
    const auto second_target_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "offcut_target_two"; });
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(target_symbol, context.image().exported_symbols().end());
    ASSERT_NE(first_target_symbol, context.image().exported_symbols().end());
    ASSERT_NE(second_target_symbol, context.image().exported_symbols().end());

    // Java's AddressTableAnalyzer.checkTable rejects a target in the middle of any existing CodeUnit. The PE fixture
    // deliberately leaves this byte array undefined, so seed the same explicit Listing unit Ghidra uses in the probe.
    ASSERT_TRUE(context.add_data(DataObject{target_symbol->address_va, 14U, "byte_array", "offcut-target"}));
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 4U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_allow_offcuts = false;

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                    [&](const AddressTableRecord& candidate) {
                                        return candidate.address == table_symbol->address_va;
                                    });
    ASSERT_NE(table, context.address_tables().end());
    EXPECT_EQ(table->targets.size(), 2U);
    EXPECT_EQ(table->targets[0], first_target_symbol->address_va);
    EXPECT_EQ(table->targets[1], second_target_symbol->address_va);
}

/// Verifies the explicit allow-offcuts option preserves a target inside an already defined data unit.
TEST(CreateAddressTablesIntegrationTest, AllowsPointerRunThroughDataOffcutWhenConfigured) {
    auto context = load_fixture("create_address_tables", "test_create_address_tables_offcut.exe");
    const auto table_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "fixture_offcut_table"; });
    const auto target_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "fixture_offcut_target_data"; });
    ASSERT_NE(table_symbol, context.image().exported_symbols().end());
    ASSERT_NE(target_symbol, context.image().exported_symbols().end());

    // Enabling offcuts is an exposed compatibility setting, so its behavior must remain distinct from the default.
    ASSERT_TRUE(context.add_data(DataObject{target_symbol->address_va, 14U, "byte_array", "offcut-target"}));
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 4U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_allow_offcuts = true;

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto table = std::find_if(context.address_tables().begin(), context.address_tables().end(),
                                    [&](const AddressTableRecord& candidate) {
                                        return candidate.address == table_symbol->address_va;
                                    });
    ASSERT_NE(table, context.address_tables().end());
    EXPECT_EQ(table->targets.size(), 4U);
    EXPECT_EQ(table->targets[2], target_symbol->address_va + 1U);
}

/// Verifies the initial table-range snapshot prevents reanalysis from claiming pointer cells already owned by a table.
TEST(CreateAddressTablesIntegrationTest, SkipsPreviouslyAcceptedTableBodyWithoutBookmark) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_create_bookmarks = false;

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_EQ(context.address_tables().size(), 1U);
    ASSERT_TRUE(context.bookmarks().empty());
    const auto reference_count = context.references().size();

    // A second full scan has no bookmark marker, so only the retained table-body range can prevent duplicate claims.
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.address_tables().size(), 1U);
    EXPECT_EQ(context.references().size(), reference_count);
    EXPECT_TRUE(context.bookmarks().empty());
}

/// Verifies disabling this analyzer's default-on bookmark option leaves table materialization intact.
TEST(CreateAddressTablesIntegrationTest, HonorsBookmarkOptionWithoutDisablingTableCreation) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_create_bookmarks = false;

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_EQ(context.address_tables().size(), 1U);
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Address Table"; }));
    EXPECT_TRUE(context.data().contains(context.address_tables().front().address));
}

/// Verifies auto-labeling follows Ghidra's table/index labels and does not label every pointed-to entry.
TEST(CreateAddressTablesIntegrationTest, AutoLabelsOnlyTableAndRecognizedIndex) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_auto_label = true;

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_EQ(context.address_tables().size(), 1U);
    const auto& table = context.address_tables().front();
    ASSERT_TRUE(table.secondary_index_address.has_value());
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == table.address && symbol.demangled_name == "AddrTable140002038" && symbol.primary;
    }));
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
        return symbol.address == *table.secondary_index_address &&
               symbol.demangled_name == "IndexToAddrTable140002058" && symbol.primary;
    }));
    for (const Address target : table.targets) {
        EXPECT_FALSE(std::any_of(context.symbols().begin(), context.symbols().end(), [&](const SymbolRecord& symbol) {
            return symbol.address == target && symbol.kind == "address_table_element";
        }));
    }
}

/// Verifies an imported table label remains primary when analysis auto-labeling is enabled.
TEST(CreateAddressTablesIntegrationTest, AutoLabelingPreservesImportedTableName) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    context.options().address_table_auto_label = true;
    constexpr Address table_start = 0x140002038ULL;
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{table_start, {}, "trusted_table_name", {}, "label", false, true, SymbolSource::imported}));

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto primary =
        std::find_if(context.symbols().begin(), context.symbols().end(),
                     [&](const SymbolRecord& symbol) { return symbol.address == table_start && symbol.primary; });
    ASSERT_NE(primary, context.symbols().end());
    EXPECT_EQ(primary->demangled_name, "trusted_table_name");
    EXPECT_EQ(primary->source, SymbolSource::imported);
}

/// Verifies an existing Ghidra-style Address Table bookmark suppresses duplicate table creation at its address.
TEST(CreateAddressTablesIntegrationTest, SkipsCandidateWithExistingAddressTableBookmark) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    constexpr Address table_start = 0x140002038ULL;
    ASSERT_TRUE(context.add_bookmark(Bookmark{table_start, "Address Table", "Existing table"}));
    const std::size_t bookmark_count = context.bookmarks().size();
    const std::size_t data_count = context.data().size();

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_EQ(context.bookmarks().size(), bookmark_count);
    EXPECT_EQ(context.data().size(), data_count)
        << "The loader's existing .pdata rows are valid baseline data; the rejected table must add no pointer cells";
}

/// Verifies an earlier long instruction remains a conflict when a later overlapping instruction ends before the candidate.
TEST(CreateAddressTablesIntegrationTest, DetectsCandidateInsideOverlappingInstructionRanges) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    // The shorter later range forces the prefix-maximum index to look behind the nearest start address.
    sleigh_runtime::Instruction long_instruction;
    long_instruction.address = 0x140002030ULL;
    long_instruction.length = 16U;
    ASSERT_TRUE(context.define_instruction(std::move(long_instruction)));
    sleigh_runtime::Instruction short_overlapping_instruction;
    short_overlapping_instruction.address = 0x140002034ULL;
    short_overlapping_instruction.length = 2U;
    ASSERT_TRUE(context.define_instruction(std::move(short_overlapping_instruction)));

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(context.address_tables().empty());
}

/// Verifies defined non-pointer data at a table start still blocks the candidate after data ranges are indexed.
TEST(CreateAddressTablesIntegrationTest, RejectsCandidateInsideDefinedDataRange) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    ASSERT_TRUE(context.add_data(DataObject{0x140002038ULL, 8U, "byte"}));

    CancellationToken cancellation;
    CreateAddressTablesAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_EQ(context.data().at(0x140002038ULL).type, "byte");
}

/// Verifies scheduler events constrain table search to their changed range while a memory-block seed still scans that
/// block. The negative event must not rediscover an unrelated table elsewhere in the image.
TEST(CreateAddressTablesIntegrationTest, HonorsChangedAddressScope) {
    auto unrelated_context = load_fixture("create_address_tables");
    unrelated_context.options().create_address_tables = true;
    unrelated_context.options().address_table_minimum_entries = 4U;
    unrelated_context.options().address_table_alignment = 8U;
    unrelated_context.options().address_table_pointer_alignment = 1U;
    unrelated_context.options().address_table_relocation_guide = true;
    const AnalysisEvent unrelated_code{EventKind::code_added, {0x140001000ULL}, 1U, false};
    CancellationToken unrelated_cancellation;
    CreateAddressTablesAnalyzer analyzer;

    analyzer.analyze(unrelated_context, std::span<const AnalysisEvent>{&unrelated_code, 1U}, unrelated_cancellation);

    EXPECT_TRUE(unrelated_context.address_tables().empty());

    auto table_context = load_fixture("create_address_tables");
    table_context.options().create_address_tables = true;
    table_context.options().address_table_minimum_entries = 4U;
    table_context.options().address_table_alignment = 8U;
    table_context.options().address_table_pointer_alignment = 1U;
    table_context.options().address_table_relocation_guide = true;
    const AnalysisEvent table_data{EventKind::data_added, {0x140002038ULL}, 2U, false};
    CancellationToken table_cancellation;

    analyzer.analyze(table_context, std::span<const AnalysisEvent>{&table_data, 1U}, table_cancellation);

    ASSERT_EQ(table_context.address_tables().size(), 1U);
    EXPECT_EQ(table_context.address_tables().front().address, 0x140002038ULL);
}

/// Verifies a pointer table replaces one large undefined code unit while preserving its unconsumed index bytes.
TEST(CreateAddressTablesIntegrationTest, ReplacesUndefinedPointerArrayAndPreservesAdjacentBytes) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    // Ghidra accepts undefined arrays as table storage and clears only the pointer bytes it claims.
    ASSERT_TRUE(context.add_data(DataObject{0x140002038ULL, 37U, "undefined8"}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 1U);
    const auto& table = context.address_tables().front();
    ASSERT_EQ(table.targets.size(), 4U);
    for (std::size_t index = 0; index < table.targets.size(); ++index) {
        const auto cell = table.address + index * table.entry_size;
        ASSERT_TRUE(context.data().contains(cell));
        EXPECT_EQ(context.data().at(cell).type, "pointer");
    }
    ASSERT_TRUE(context.data().contains(0x140002058ULL));
    EXPECT_EQ(context.data().at(0x140002058ULL).size, 5U);
    EXPECT_EQ(context.data().at(0x140002058ULL).type, "undefined");
}

/// Verifies Ghidra's secondary-index size, range, zero-density, and small-table constraints.
TEST(CreateAddressTablesRulesTest, ValidatesSecondaryIndexShape) {
    const std::array<std::uint8_t, 4> valid_index{0U, 1U, 2U, 3U};
    const std::array<std::uint8_t, 4> zero_filled{0U, 0U, 0U, 0U};
    const std::array<std::uint8_t, 4> out_of_range{0U, 1U, 2U, 4U};
    const std::array<std::uint8_t, 3> too_short{0U, 1U, 2U};
    const std::array<std::uint8_t, 101> too_many_zeros{};

    EXPECT_TRUE(CreateAddressTablesAnalyzer::is_valid_secondary_index(valid_index, 4U));
    EXPECT_FALSE(CreateAddressTablesAnalyzer::is_valid_secondary_index(zero_filled, 4U));
    EXPECT_FALSE(CreateAddressTablesAnalyzer::is_valid_secondary_index(out_of_range, 4U));
    EXPECT_FALSE(CreateAddressTablesAnalyzer::is_valid_secondary_index(too_short, 4U));
    EXPECT_FALSE(CreateAddressTablesAnalyzer::is_valid_secondary_index(too_many_zeros, 1U));
    EXPECT_FALSE(CreateAddressTablesAnalyzer::is_valid_secondary_index(valid_index, 128U));
}

/// Verifies printable UTF-16 text truncates at the pointer cell whose start or fourth byte overlaps the text.
TEST(CreateAddressTablesRulesTest, TrimsCandidatesAtGhidraPossibleUnicodeStrings) {
    std::array<std::uint8_t, 32> memory_bytes{};
    constexpr std::array<std::uint8_t, 10> utf16_string{'A', 0U, 'B', 0U, 'C', 0U, 'D', 0U, 0U, 0U};
    std::copy(utf16_string.begin(), utf16_string.end(), memory_bytes.begin() + 7);

    EXPECT_EQ(CreateAddressTablesAnalyzer::first_possible_unicode_string_entry(memory_bytes, 16U, 4U, 4U),
              std::optional<std::size_t>{1U});

    std::array<std::uint8_t, 16> short_text{'A', 0U, 'B', 0U, 'C', 0U, 0U, 0U};
    EXPECT_FALSE(
        CreateAddressTablesAnalyzer::first_possible_unicode_string_entry(short_text, short_text.size(), 4U, 4U));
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

/// Verifies Ghidra splits a run at an interior reference even when destinations arrive out of address order.
TEST(CreateAddressTablesIntegrationTest, SplitsPointerRunAtReferencedCell) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    // Deliberately add later destinations first so the analyzer must order its incremental boundary index.
    ASSERT_TRUE(context.add_reference(Reference{0x140001000ULL, 0x140002080ULL, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(Reference{0x140001008ULL, 0x140002048ULL, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 2U);
    EXPECT_EQ(context.address_tables()[0].address, 0x140002038ULL);
    EXPECT_EQ(context.address_tables()[0].targets.size(), 2U);
    EXPECT_EQ(context.address_tables()[1].address, 0x140002048ULL);
    EXPECT_EQ(context.address_tables()[1].targets.size(), 2U);
}

/// Verifies a pointer table's newly emitted data reference splits a later candidate in the same analyzer pass.
TEST(CreateAddressTablesIntegrationTest, RefreshesIncomingReferencesAfterTableMaterialization) {
    auto context = load_fixture("create_address_tables", "test_create_address_tables_reference_boundary.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto source_symbol = find_export("fixture_source_table");
    const auto candidate_symbol = find_export("fixture_candidate_table");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());

    // The first table points into the third cell of the second; Ghidra sees that data edge before scanning the later run.
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [&](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto source_table = find_table(source_symbol->address_va);
    const auto candidate_table = find_table(candidate_symbol->address_va);
    const Address candidate_tail = candidate_symbol->address_va + 2U * sizeof(std::uint64_t);
    const auto tail_table = find_table(candidate_tail);
    ASSERT_NE(source_table, context.address_tables().end());
    ASSERT_NE(candidate_table, context.address_tables().end());
    ASSERT_NE(tail_table, context.address_tables().end());
    EXPECT_EQ(source_table->targets.size(), 3U);
    EXPECT_EQ(candidate_table->targets.size(), 2U);
    EXPECT_EQ(tail_table->targets.size(), 2U);
    EXPECT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source_symbol->address_va + 2U * sizeof(std::uint64_t) &&
               reference.target == candidate_tail && reference.kind == ReferenceKind::data;
    }));
}

/// Verifies cached reference indexes observe table-created edges across separate event-scoped callbacks.
TEST(CreateAddressTablesIntegrationTest, ReusesRunIndexesAcrossEventScopedCallbacks) {
    auto context = load_fixture("create_address_tables", "test_create_address_tables_reference_boundary.exe");
    // The exported symbols give stable addresses for the source table and the later candidate run.
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto source_symbol = find_export("fixture_source_table");
    const auto candidate_symbol = find_export("fixture_candidate_table");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());

    // Restrict each direct call to known candidate addresses so the second invocation must use incremental indexes.
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    const Address source_address = source_symbol->address_va;
    const AnalysisEvent source_event{EventKind::code_added, {source_address}, 1U, false};
    analyzer.analyze(context, std::span<const AnalysisEvent>{&source_event, 1U}, cancellation);

    // Creating the source table adds a data reference to the later run's third cell before this callback begins.
    const Address candidate_address = candidate_symbol->address_va;
    const Address candidate_tail = candidate_address + 2U * sizeof(std::uint64_t);
    const std::array candidate_events{
        AnalysisEvent{EventKind::code_added, {candidate_address}, 2U, false},
        AnalysisEvent{EventKind::code_added, {candidate_tail}, 3U, false},
    };
    analyzer.analyze(context, candidate_events, cancellation);

    // Matching the full-pass Ghidra fixture requires both two-entry pieces around the referenced interior cell.
    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [&](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto candidate_head = find_table(candidate_address);
    const auto candidate_suffix = find_table(candidate_tail);
    ASSERT_NE(candidate_head, context.address_tables().end());
    ASSERT_NE(candidate_suffix, context.address_tables().end());
    EXPECT_EQ(candidate_head->targets.size(), 2U);
    EXPECT_EQ(candidate_suffix->targets.size(), 2U);
}

/// Verifies CTA indexes direct READ operands from code it decodes through an earlier all-code pointer table.
TEST(CreateAddressTablesIntegrationTest, SplitsLaterTableAtReachedInstructionRead) {
    auto context = load_fixture("create_address_tables", "test_create_address_tables_reference_boundary.exe");
    const auto find_export = [&](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [&](const auto& symbol) { return symbol.name && *symbol.name == name; });
    };
    const auto reader_symbol = find_export("reference_boundary_read_interior_cell");
    const auto source_symbol = find_export("fixture_instruction_source_table");
    const auto candidate_symbol = find_export("fixture_instruction_candidate_table");
    ASSERT_NE(reader_symbol, context.image().exported_symbols().end());
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());

    // The sorted scan must decode the reader from source_symbol before evaluating the later candidate table.
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const Address candidate_tail = candidate_symbol->address_va + 2U * sizeof(std::uint64_t);
    const auto find_table = [&](Address address) {
        return std::find_if(context.address_tables().begin(), context.address_tables().end(),
                            [&](const AddressTableRecord& table) { return table.address == address; });
    };
    const auto candidate_head = find_table(candidate_symbol->address_va);
    const auto candidate_suffix = find_table(candidate_tail);
    std::string reader_diagnostics;
    for (auto instruction = context.instructions().lower_bound(reader_symbol->address_va);
         instruction != context.instructions().end() && instruction->first < reader_symbol->address_va + 0x30U;
         ++instruction) {
        reader_diagnostics += std::format("\n0x{:X}: {}", instruction->first, instruction->second.instruction.mnemonic);
        for (const auto& operand : instruction->second.instruction.operands) {
            reader_diagnostics += std::format(" [{} kind={} value={}]", operand.text,
                                              static_cast<unsigned>(operand.kind),
                                              operand.value ? std::format("0x{:X}", *operand.value) : "none");
        }
    }
    reader_diagnostics += std::format("\nreader=0x{:X} candidate=0x{:X} tail=0x{:X}", reader_symbol->address_va,
                                      candidate_symbol->address_va, candidate_tail);
    ASSERT_NE(candidate_head, context.address_tables().end());
    ASSERT_NE(candidate_suffix, context.address_tables().end()) << reader_diagnostics;
    EXPECT_EQ(candidate_head->targets.size(), 2U);
    EXPECT_EQ(candidate_suffix->targets.size(), 2U);
    const std::string rendered_candidate_tail = std::format("{:#x}", candidate_tail);
    EXPECT_TRUE(std::ranges::any_of(context.instructions(), [&](const auto& entry) {
        const auto& instruction = entry.second.instruction;
        return std::ranges::any_of(instruction.operands, [&](const auto& operand) {
            return operand.kind == sleigh_runtime::OperandKind::memory &&
                   (operand.value == candidate_tail || operand.text.find(rendered_candidate_tail) != std::string::npos);
        });
    })) << "The table-reached reader must be decoded before CTA evaluates its target table";
}

/// Verifies an existing symbol truncates a candidate and the later aligned run can become its own table.
TEST(CreateAddressTablesIntegrationTest, SplitsPointerRunAtExistingSymbol) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    ASSERT_TRUE(context.add_symbol(SymbolRecord{0x140002048ULL, {}, "user_boundary", {}, "label", false, true}));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.address_tables().size(), 2U);
    EXPECT_EQ(context.address_tables()[0].address, 0x140002038ULL);
    EXPECT_EQ(context.address_tables()[0].targets.size(), 2U);
    EXPECT_EQ(context.address_tables()[1].address, 0x140002048ULL);
    EXPECT_EQ(context.address_tables()[1].targets.size(), 2U);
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

/// Verifies concurrent snapshot construction preserves every table-driven mutation made by the serial baseline.
TEST(CreateAddressTablesIntegrationTest, ParallelSnapshotIndexBuildMatchesSerialOutput) {
    auto serial_context = load_fixture("create_address_tables");
    auto parallel_context = load_fixture("create_address_tables");
    serial_context.options().create_address_tables = true;
    serial_context.options().address_table_minimum_entries = 4U;
    serial_context.options().address_table_alignment = 8U;
    serial_context.options().address_table_pointer_alignment = 1U;
    serial_context.options().address_table_relocation_guide = true;
    serial_context.options().address_table_index_workers = 1U;
    parallel_context.options().create_address_tables = true;
    parallel_context.options().address_table_minimum_entries = 4U;
    parallel_context.options().address_table_alignment = 8U;
    parallel_context.options().address_table_pointer_alignment = 1U;
    parallel_context.options().address_table_relocation_guide = true;
    parallel_context.options().address_table_index_workers = 2U;

    CreateAddressTablesAnalyzer serial_analyzer;
    CreateAddressTablesAnalyzer parallel_analyzer;
    CancellationToken serial_cancellation;
    CancellationToken parallel_cancellation;
    serial_analyzer.analyze(serial_context, {}, serial_cancellation);
    parallel_analyzer.analyze(parallel_context, {}, parallel_cancellation);

    ASSERT_EQ(serial_context.address_tables().size(), parallel_context.address_tables().size());
    for (std::size_t index = 0U; index < serial_context.address_tables().size(); ++index) {
        const auto& serial_table = serial_context.address_tables()[index];
        const auto& parallel_table = parallel_context.address_tables()[index];
        EXPECT_EQ(serial_table.address, parallel_table.address);
        EXPECT_EQ(serial_table.entry_size, parallel_table.entry_size);
        EXPECT_EQ(serial_table.targets, parallel_table.targets);
        EXPECT_EQ(serial_table.relative, parallel_table.relative);
        EXPECT_EQ(serial_table.relocation_backed, parallel_table.relocation_backed);
        EXPECT_EQ(serial_table.split, parallel_table.split);
        EXPECT_EQ(serial_table.secondary_index_address, parallel_table.secondary_index_address);
        EXPECT_EQ(serial_table.secondary_index_values, parallel_table.secondary_index_values);
    }

    ASSERT_EQ(serial_context.references().size(), parallel_context.references().size());
    for (std::size_t index = 0U; index < serial_context.references().size(); ++index) {
        const auto& serial_reference = serial_context.references()[index];
        const auto& parallel_reference = parallel_context.references()[index];
        EXPECT_EQ(serial_reference.source, parallel_reference.source);
        EXPECT_EQ(serial_reference.target, parallel_reference.target);
        EXPECT_EQ(serial_reference.kind, parallel_reference.kind);
        EXPECT_EQ(serial_reference.operand_index, parallel_reference.operand_index);
        EXPECT_EQ(serial_reference.fallthrough, parallel_reference.fallthrough);
        EXPECT_EQ(serial_reference.flow_override, parallel_reference.flow_override);
        EXPECT_EQ(serial_reference.analysis_source, parallel_reference.analysis_source);
        EXPECT_EQ(serial_reference.stack_offset, parallel_reference.stack_offset);
        EXPECT_EQ(serial_reference.flow_original_kind, parallel_reference.flow_original_kind);
        EXPECT_EQ(serial_reference.flow_original_fallthrough, parallel_reference.flow_original_fallthrough);
        EXPECT_EQ(serial_reference.access, parallel_reference.access);
    }

    ASSERT_EQ(serial_context.data().size(), parallel_context.data().size());
    for (const auto& [address, serial_data] : serial_context.data()) {
        const auto parallel_data = parallel_context.data().find(address);
        ASSERT_NE(parallel_data, parallel_context.data().end());
        EXPECT_EQ(serial_data.size, parallel_data->second.size);
        EXPECT_EQ(serial_data.type, parallel_data->second.type);
        EXPECT_EQ(serial_data.value, parallel_data->second.value);
        EXPECT_EQ(serial_data.read_only, parallel_data->second.read_only);
        EXPECT_EQ(serial_data.alignment, parallel_data->second.alignment);
        EXPECT_EQ(serial_data.string_data, parallel_data->second.string_data);
        EXPECT_EQ(serial_data.character_width, parallel_data->second.character_width);
        EXPECT_EQ(serial_data.referenced_address, parallel_data->second.referenced_address);
    }
    EXPECT_EQ(serial_context.instructions().size(), parallel_context.instructions().size());
    EXPECT_EQ(serial_context.bookmarks().size(), parallel_context.bookmarks().size());
    EXPECT_EQ(serial_context.symbols().size(), parallel_context.symbols().size());
    EXPECT_EQ(serial_context.functions().size(), parallel_context.functions().size());
}

/// Verifies an unrelocated code event leaves state unchanged when relocation guidance proves no table start can match.
TEST(CreateAddressTablesIntegrationTest, SkipsChangedRangeWithoutRelocationCandidate) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_relocation_guide = true;
    constexpr Address changed_code = 0x140001001ULL;
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            ASSERT_NE(relocation.target_va, changed_code);
        }
    }
    const auto instruction_count = context.instructions().size();
    const auto data_count = context.data().size();
    const auto reference_count = context.references().size();
    const auto function_count = context.functions().size();
    const std::array changed_event{AnalysisEvent{EventKind::code_added, {changed_code}}};
    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;

    analyzer.analyze(context, changed_event, cancellation);

    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_EQ(context.instructions().size(), instruction_count);
    EXPECT_EQ(context.data().size(), data_count);
    EXPECT_EQ(context.references().size(), reference_count);
    EXPECT_EQ(context.functions().size(), function_count);
}

/// Verifies that relocation-shaped fields inside the PE Load Config CodeUnit are not mistaken for an address table.
TEST(CreateAddressTablesIntegrationTest, DoesNotClaimPeLoadConfigDirectoryAsAddressTable) {
    // The shared PE fixture carries a real Load Config directory whose fields include relocated pointer values.
    const auto image_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    auto context = AnalysisContext(std::move(*image), "x86-64.sla");
    const auto directory = std::ranges::find(context.image().data_directories(), pe::DirectoryIndex::load_config,
                                             &pe::DataDirectory::index);
    ASSERT_NE(directory, context.image().data_directories().end());
    ASSERT_GT(directory->size, 0U);
    const auto load_config_start = context.image().rva_to_va(directory->rva);
    ASSERT_TRUE(load_config_start.has_value());
    ASSERT_TRUE(context.image().load_config().has_value());
    ASSERT_EQ(context.image().load_config()->available_size, 0x140U);
    ASSERT_GT(context.image().load_config()->available_size, 0U);
    ASSERT_TRUE(context.image().find_memory_region(*load_config_start, context.image().load_config()->available_size));

    context.options().create_address_tables = true;
    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // Ghidra 12.3's IMAGE_LOAD_CONFIG_DIRECTORY64 CodeUnit spans the complete 0x140-byte declared record.
    const Address load_config_end = *load_config_start + context.image().load_config()->available_size - 1U;
    EXPECT_FALSE(std::any_of(context.address_tables().begin(), context.address_tables().end(),
                             [&](const AddressTableRecord& table) {
                                 return table.address >= *load_config_start && table.address <= load_config_end;
                             })) << "the Load Config fields are already owned by Ghidra's loader-defined CodeUnit";
    EXPECT_FALSE(std::any_of(context.address_tables().begin(), context.address_tables().end(),
                             [&](const AddressTableRecord& table) {
                                 return table.address == *load_config_start + 0x118U;
                             })) << "the PE32+ Load Config record owns its +0x118 field in Ghidra 12.3";
}

/// Verifies CTA uses the PE loader's relocation-derived references before Data Reference defines their source data.
TEST(CreateAddressTablesIntegrationTest, RejectsRunSplitByRelocatedInteriorReference) {
    const auto image_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    auto context = AnalysisContext(std::move(*image), "x86-64.sla");

    std::vector<Address> executable_pointer_cells;
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            if (relocation.type != 10U)
                continue;
            const auto bytes = context.image().read_memory(relocation.target_va, sizeof(Address));
            if (!bytes)
                continue;
            Address pointer_value{};
            for (std::size_t index = 0; index < bytes->size(); ++index)
                pointer_value |= static_cast<Address>((*bytes)[index]) << (index * 8U);
            if (context.image().is_executable(pointer_value))
                executable_pointer_cells.push_back(relocation.target_va);
        }
    }
    std::ranges::sort(executable_pointer_cells);
    const auto run_start = std::ranges::adjacent_find(executable_pointer_cells, [](Address left, Address right) {
        return right == left + sizeof(Address);
    });
    ASSERT_NE(run_start, executable_pointer_cells.end()) << "the PE must contain an adjacent relocated code-pointer run";
    const Address false_table_start = *run_start;
    const Address interior_table_cell = false_table_start + sizeof(Address);
    const auto executable = std::ranges::find_if(context.image().memory_regions(), &pe::MemoryRegion::executable);
    ASSERT_NE(executable, context.image().memory_regions().end());
    EXPECT_FALSE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.target == interior_table_cell;
    })) << "the selected relocated table cell has no preexisting reference";
    ASSERT_TRUE(context.add_reference(Reference{executable->start, interior_table_cell, ReferenceKind::data,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));

    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(std::ranges::any_of(context.address_tables(), [&](const AddressTableRecord& table) {
        return table.address == false_table_start || table.address == interior_table_cell;
    })) << "Ghidra's imported reference into the run prevents either aligned suffix from meeting the minimum";
}

/// Verifies a relocated pointer CodeUnit can be retained as one cell of a Ghidra-observed address table.
TEST(CreateAddressTablesIntegrationTest, AcceptsRelocatedPointerDataInTableBody) {
    auto context = load_fixture("create_address_tables");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 4U;
    context.options().address_table_alignment = 8U;
    context.options().address_table_pointer_alignment = 1U;
    context.options().address_table_relocation_guide = true;
    ASSERT_TRUE(context.add_data(DataObject{0x140002040ULL, 8U, "relocated pointer"}));
    ASSERT_TRUE(context.add_reference(Reference{0x140001000ULL, 0x140002038ULL, ReferenceKind::data,
                                                std::nullopt, std::nullopt, FlowOverride::none, true}));

    CreateAddressTablesAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto table = std::ranges::find(context.address_tables(), 0x140002038ULL, &AddressTableRecord::address);
    ASSERT_NE(table, context.address_tables().end())
        << "Ghidra permits pointer-compatible data cells while materializing the address table";
    EXPECT_EQ(table->targets.size(), 4U);
}

/// Verifies the oracle's 23-cell PE table is not split at a fully relocated pointer whose target is not code.
TEST(CreateAddressTablesIntegrationTest, KeepsRelocatedUnicodeTargetInAddressTable) {
    // Ghidra's isolated Create Address Tables run accepts the complete table from 0x14000CC90 through 0x14000CD40.
    const auto image_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                            "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(image_path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    auto context = AnalysisContext(std::move(*image), "x86-64.sla");
    context.options().create_address_tables = true;
    context.options().address_table_minimum_entries = 2U;
    context.options().address_table_alignment = 4U;
    context.options().address_table_relocation_guide = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto table = std::ranges::find_if(context.address_tables(), [](const AddressTableRecord& candidate) {
        return candidate.targets.size() == 23U;
    });
    ASSERT_NE(table, context.address_tables().end());
    const Address relocated_unicode_cell = table->address + 7U * sizeof(Address);
    const auto relocation_exists = std::any_of(
        context.image().relocations().begin(), context.image().relocations().end(),
        [relocated_unicode_cell](const pe::RelocationBlock& block) {
            return std::any_of(block.entries.begin(), block.entries.end(),
                               [relocated_unicode_cell](const auto& relocation) {
                                   return relocation.type == 10U && relocation.target_va == relocated_unicode_cell;
                               });
        });
    ASSERT_TRUE(relocation_exists) << "the boundary cell has the relocation accepted by Ghidra's loader";
    EXPECT_EQ(table->targets.size(), 23U)
        << "the target at 0x14000CF30 is a valid Unicode-data start, not an invalid table entry";
    ASSERT_GT(table->targets.size(), 7U);
    EXPECT_FALSE(context.image().is_executable(table->targets[7]));
    EXPECT_TRUE(context.image().find_memory_region(table->targets[7], 2U));
}
} // namespace
} // namespace recode::analyzer::tests
