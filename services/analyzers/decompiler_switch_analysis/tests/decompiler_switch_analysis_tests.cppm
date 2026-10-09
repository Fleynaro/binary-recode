/// This module exercises decompiler-driven switch recovery and its direct analyzer event contract using stable PE fixtures.
module;

#include <gtest/gtest.h>

export module analyzer_decompiler_switch_analysis_tests;

import analyzer_decompiler_switch_analysis;
import analyzer_test_support;
import std;

/// Verifies stable parsing of native control-flow addresses used by switch recovery.
TEST(DecompilerSwitchAnalysis, ParsesControlFlowAddresses) {
    const auto addresses =
        recode::analyzer::decompiler_control_flow_addresses("block 0x140001019 -> 0x14000101b; block 0x140001021");
    ASSERT_EQ(addresses.size(), 3U);
    EXPECT_EQ(addresses[0], 0x140001019ULL);
    EXPECT_EQ(addresses[1], 0x14000101bULL);
    EXPECT_EQ(addresses[2], 0x140001021ULL);
}

/// Verifies the real fixture's eight computed-jump destinations are persisted after native switch recovery.
TEST(DecompilerSwitchAnalysis, RecoversFixtureSwitchTargets) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_switch_analysis");
    context.options().decompiler_switch_analysis = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "switch_target"));
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    // Direct analyzer tests must provide the event the runtime scheduler normally emits after function creation.
    const recode::analyzer::AnalysisEvent function_added{
        recode::analyzer::EventKind::function_added, {0x140001000ULL}, 1U, false};
    analyzer.analyze(context, std::span<const recode::analyzer::AnalysisEvent>{&function_added, 1U}, cancellation);
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->switch_recovered);
    const std::set<recode::analyzer::Address> expected{0x14000101bULL, 0x140001021ULL, 0x140001027ULL, 0x14000102dULL,
                                                       0x140001033ULL, 0x140001039ULL, 0x14000103fULL, 0x140001045ULL};
    std::set<recode::analyzer::Address> actual;
    for (const auto& reference : context.references())
        if (reference.source == 0x140001019ULL && reference.kind == recode::analyzer::ReferenceKind::computed_jump)
            actual.insert(reference.target);
    EXPECT_EQ(actual, expected);
}

/// Verifies that one unsupported integration body cannot escape switch
/// recovery and prevent later functions from being considered.
TEST(DecompilerSwitchAnalysis, IsolatesUnsupportedIntegrationBodies) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration_core.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_switch_analysis = true;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    recode::analyzer::DecompilerSwitchAnalysisAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    EXPECT_NO_THROW(analyzer.analyze(context, {}, cancellation));
    EXPECT_FALSE(context.functions().empty());
}
