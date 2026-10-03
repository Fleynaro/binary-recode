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
