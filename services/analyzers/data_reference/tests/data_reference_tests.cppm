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
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies Data Reference scans pointer-sized PE data cells after its prerequisite event.
TEST(AnalyzerPipelineTest, FollowsDataSectionPointers) {
    auto context = load_fixture("data_reference");
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = false;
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
    EXPECT_EQ(actual, (std::set<std::pair<Address, Address>>{{0x140002058, 0x140002048}, {0x140002060, 0x140002050}}));
    // Ghidra defines pointer data at the referenced pointer target, not at the
    // relocation cell that stores the pointer. This distinguishes the data
    // object contract from the reference source/target relation.
    ASSERT_TRUE(context.data().contains(0x140002048));
    ASSERT_TRUE(context.data().contains(0x140002050));
    EXPECT_EQ(context.data().at(0x140002048).size, 8U);
    EXPECT_EQ(context.data().at(0x140002050).size, 8U);
    EXPECT_EQ(context.data().at(0x140002048).type, "relocated pointer");
    EXPECT_EQ(context.data().at(0x140002050).type, "relocated pointer");
    EXPECT_FALSE(context.functions().contains(0x140002040));
    EXPECT_FALSE(context.functions().contains(0x140002048));
    EXPECT_FALSE(context.functions().contains(0x140002050));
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
