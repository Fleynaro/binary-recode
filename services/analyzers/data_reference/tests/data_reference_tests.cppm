// This module verifies the observable Data Reference contract against its real relocation-backed PE fixture. It covers
// discovered data-origin relations, the prohibition on function creation from data, and reuse of immutable relocation
// work when later analyzer events add explicit data objects.
module;

#include <gtest/gtest.h>

export module data_reference_tests;

import analyzer_constant_propagation;
import analyzer_data_reference;
import analyzer_reference;
import analyzer_subroutine_references;
import analyzer_test_support;
import analyzer_x86_constant_reference;
import std;

namespace recode::analyzer::tests {
namespace {

/// Loads the shared PE containing the Ghidra-probed data pointer and the named executable target.
/// @return An analysis context for the integration fixture before any analysis disassembles engine::Entity::kind.
/// @throws std::runtime_error When the fixture is missing or rejected by the production PE loader.
[[nodiscard]] AnalysisContext load_integration_fixture() {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    if (!image) {
        throw std::runtime_error(image.error().message);
    }
    return AnalysisContext(std::move(*image), "x86-64.sla");
}

/// Verifies Data Reference scans pointer-sized PE data cells after its prerequisite event.
TEST(AnalyzerPipelineTest, FollowsDataSectionPointers) {
    auto context = load_fixture("data_reference");
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    // Ghidra's golden rows are produced only after Reference creates code-to-pointer-array Listing references.
    options.reference = true;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<DataReferenceAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the data-reference Ghidra Delta pointer rows.
    std::set<std::pair<Address, Address>> actual;
    for (const auto& reference : context.references()) {
        if (reference.kind == ReferenceKind::data && reference.source >= 0x140002000 &&
            reference.source < 0x140002100) {
            actual.emplace(reference.source, reference.target);
        }
    }
    EXPECT_EQ(actual, (std::set<std::pair<Address, Address>>{
                           {0x140002068, 0x140002058},
                           {0x140002070, 0x140002060},
                           {0x140002078, 0x140002030},
                       }));
    // Ghidra defines pointer data at the referenced pointer target, not at the
    // relocation cell that stores the pointer. This distinguishes the data
    // object contract from the reference source/target relation.
    ASSERT_TRUE(context.data().contains(0x140002058));
    ASSERT_TRUE(context.data().contains(0x140002060));
    EXPECT_EQ(context.data().at(0x140002058).size, 8U);
    EXPECT_EQ(context.data().at(0x140002060).size, 8U);
    EXPECT_EQ(context.data().at(0x140002058).type, "relocated pointer");
    EXPECT_EQ(context.data().at(0x140002060).type, "relocated pointer");
    EXPECT_FALSE(context.functions().contains(0x140002030));
    EXPECT_FALSE(context.functions().contains(0x140002058));
    EXPECT_FALSE(context.functions().contains(0x140002060));

    // Data Reference inherits OperandReferenceAnalyzer's Unicode probe for data-origin edges; code does not point at
    // this locale string, so only the data callback can create its Listing record.
    const auto locale_symbol = std::find_if(context.image().exported_symbols().begin(),
                                            context.image().exported_symbols().end(), [](const auto& symbol) {
                                                return symbol.name && *symbol.name == "fixture_unicode_locale";
                                            });
    ASSERT_NE(locale_symbol, context.image().exported_symbols().end());
    const auto locale = std::find_if(context.strings().begin(), context.strings().end(), [&](const auto& string) {
        return string.address == locale_symbol->address_va;
    });
    ASSERT_NE(locale, context.strings().end()) << "Data Reference must recognize a UTF-16 target reached from data";
    EXPECT_EQ(locale->value, "ja-JP");
    EXPECT_EQ(locale->size, 12U);
    EXPECT_EQ(locale->type, "unicode");
}

/// Verifies Data Reference decodes a Ghidra-validated executable destination from a pointer CodeUnit without creating
/// a function, then allows the processor LEA pass to add its DATA relation. The integration PE's data pointer to
/// engine::Entity::kind is produced by Ghidra's Create Address Tables plus Data Reference pair.
TEST(AnalyzerPipelineTest, DisassemblesExecutableTargetReachedFromDataReference) {
    auto context = load_integration_fixture();
    const auto code_target = find_pdb_function_address(context, "engine::Entity::kind");
    ASSERT_TRUE(code_target.has_value());
    std::optional<Address> pointer_cell_address;
    for (const auto& block : context.image().relocations()) {
        for (const auto& relocation : block.entries) {
            if (relocation.type != 10U)
                continue;
            const auto bytes = context.image().read_memory(relocation.target_va, sizeof(Address));
            if (!bytes)
                continue;
            Address value{};
            for (std::size_t index = 0; index < bytes->size(); ++index)
                value |= static_cast<Address>((*bytes)[index]) << (index * 8U);
            if (value == *code_target) {
                pointer_cell_address = relocation.target_va;
                break;
            }
        }
        if (pointer_cell_address)
            break;
    }
    ASSERT_TRUE(pointer_cell_address.has_value());
    ASSERT_TRUE(context.image().find_memory_region(*pointer_cell_address, sizeof(Address)));
    ASSERT_TRUE(context.image().is_executable(*code_target));
    ASSERT_FALSE(context.instructions().contains(*code_target));

    auto& options = context.options();
    options = {};
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = true;
    options.data_reference = true;
    options.constant_propagation = false;
    options.x86_constant_reference = true;
    options.ascii_strings = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.non_returning_functions = false;
    ASSERT_TRUE(context.add_pointer_data(*pointer_cell_address, sizeof(Address), *code_target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<DataReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<X86ConstantReferenceAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed)
        << (result.errors.empty() ? "no analyzer error recorded" : result.errors.front());
    EXPECT_TRUE(context.instructions().contains(*code_target))
        << "Ghidra DataOperandReferenceAnalyzer decodes this valid pointer target as Listing code";
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == *code_target && reference.kind == ReferenceKind::data;
    })) << "The reprocessed code callback lets the x86 LEA analyzer retain its outgoing DATA relation";
    EXPECT_EQ(context.function_at(*code_target), nullptr)
        << "Data Reference's createFunctions() override must not promote data pointers to functions";
}

/// Verifies raw relocation metadata alone does not make an undefined PE byte a data-reference source.
TEST(DataReferenceAnalyzerTest, DoesNotFollowUnownedRelocationCell) {
    // Ghidra's Data Reference-only probe leaves both cells undefined with no edge; an undefined placeholder must not
    // turn relocation metadata into Listing reference evidence before another analyzer defines the source data.
    auto context = load_integration_fixture();
    constexpr Address relocation_source = 0x140013960ULL;
    constexpr Address relocation_target = 0x14000C1F8ULL;
    ASSERT_FALSE(context.data().contains(relocation_source));
    ASSERT_FALSE(context.data().contains(relocation_target));
    ASSERT_TRUE(context.add_data(DataObject{relocation_source, sizeof(Address), "undefined"}));

    DataReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(),
                             [](const Reference& reference) {
                                 return reference.source == relocation_source &&
                                        reference.target == relocation_target &&
                                        reference.kind == ReferenceKind::data;
                             })) << "Ghidra scans references from Listing CodeUnits instead of inventing an edge from a bare relocation";
    EXPECT_FALSE(context.data().contains(relocation_target))
        << "a relocation target becomes pointer data only when an owned source CodeUnit exposes that reference";
}

/// Verifies later data events reuse immutable relocation work and inspect only the newly defined data object.
TEST(DataReferenceAnalyzerTest, ReusesRelocationIndexForLaterDataEvents) {
    auto context = load_fixture("data_reference");
    DataReferenceAnalyzer analyzer;
    CancellationToken cancellation;
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });

    // The first invocation must build the relocation index and preserve the fixture's existing pointer facts.
    analyzer.analyze(context, {}, cancellation);
    ASSERT_TRUE(std::any_of(progress.begin(), progress.end(), [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase == "relocation cell index ready";
    }));
    const std::size_t reference_count_before_new_data = context.references().size();

    // These bytes are mapped initialized text, not a pointer to mapped memory; the event exercises incremental input
    // tracking without changing the expected relation set.
    constexpr Address explicit_text_address = 0x140002000ULL;
    ASSERT_TRUE(context.add_data(DataObject{explicit_text_address, 8U, "explicit text bytes"}));
    AnalysisEvent data_event;
    data_event.kind = EventKind::data_added;
    data_event.addresses.push_back(explicit_text_address);
    progress.clear();
    analyzer.analyze(context, std::span<const AnalysisEvent>{&data_event, 1U}, cancellation);

    EXPECT_TRUE(std::any_of(progress.begin(), progress.end(), [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase == "reusing cached relocation-backed data cells";
    }));
    EXPECT_FALSE(std::any_of(progress.begin(), progress.end(), [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase == "indexing relocation-backed data cells";
    }));
    ASSERT_FALSE(progress.empty());
    EXPECT_EQ(progress.back().phase, "explicit data cells scanned");
    EXPECT_EQ(progress.back().completed, 1U);
    EXPECT_EQ(progress.back().total, 1U);
    EXPECT_EQ(context.references().size(), reference_count_before_new_data);
}

} // namespace
} // namespace recode::analyzer::tests
