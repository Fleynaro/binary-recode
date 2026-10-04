// Module purpose: Verifies that convention analysis recognizes only the target declaration emitted by the decompiler
// and preserves existing signature state when the artifact does not provide unambiguous ABI evidence.

module;

#include <gtest/gtest.h>

export module analyzer_call_convention_id_tests;

import analyzer_call_convention_id;
import analyzer_test_support;
import std;

/// Verifies declaration scoping excludes body text, nested callback conventions, and unrelated prototypes.
TEST(CallConventionId, ReadsExplicitDecompilerConvention) {
    EXPECT_EQ(recode::analyzer::identify_calling_convention(
                  "int __fastcall convention_target(int a, int b, int c) { return a; }", "convention_target"),
              std::optional<std::string>("__fastcall"));
    EXPECT_FALSE(recode::analyzer::identify_calling_convention(
        "int convention_target(int a) { const char *text = \"__fastcall\"; return a; }", "convention_target"));
    EXPECT_FALSE(recode::analyzer::identify_calling_convention(
        "/* __stdcall */ int convention_target(int a) { return a; }", "convention_target"));
    EXPECT_FALSE(recode::analyzer::identify_calling_convention(
        "int convention_target(int (__stdcall *callback)(int)) { return 0; }", "convention_target"));
    EXPECT_FALSE(recode::analyzer::identify_calling_convention(
        "int __stdcall unrelated(int); int convention_target(int a) { return a; }", "convention_target"));
    EXPECT_FALSE(recode::analyzer::identify_calling_convention("int something__fastcall(int a) { return a; }",
                                                               "something__fastcall"));
}

/// Verifies that an eligible fixture function remains model-consistent when the frontend has no explicit convention.
TEST(CallConventionId, DoesNotInventConventionWhenFrontendOmitsOne) {
    auto context = recode::analyzer::tests::load_fixture("call_convention_id");
    context.options().call_convention_id = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "convention_target"));
    ASSERT_TRUE(context.set_function_signature(
        0x140001000ULL, "default", "int",
        {{"a", "int", {}, 0, 4, false}, {"b", "int", {}, 0, 4, false}, {"c", "int", {}, 0, 4, false}}, false, false));
    const auto original_parameters = context.function_at(0x140001000ULL)->parameters;
    recode::analyzer::CallConventionIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->calling_convention, "default");
    EXPECT_FALSE(function->signature_committed);
    EXPECT_EQ(function->parameters, original_parameters);
}

/// Verifies that one unsupported native body cannot escape the convention
/// analyzer and abort processing of the remaining integration functions.
TEST(CallConventionId, IsolatesUnsupportedIntegrationBodies) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" / "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().call_convention_id = true;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    recode::analyzer::CallConventionIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    EXPECT_NO_THROW(analyzer.analyze(context, {}, cancellation));
    EXPECT_FALSE(context.functions().empty());
}
