// Module purpose: Verifies that convention analysis consumes the native recovered compiler model, applies the
// Windows x64 default ABI as `__fastcall`, and preserves the function's stronger signature facts.

module;

#include <gtest/gtest.h>

export module analyzer_call_convention_id_tests;

import analyzer_call_convention_id;
import analyzer_test_support;
import std;

/// Verifies the x64 Windows compiler-spec default model is recovered as `__fastcall` without relying on printed C.
TEST(CallConventionId, RecoversWindowsX64DefaultConventionFromNativePrototype) {
    auto context = recode::analyzer::tests::load_fixture("call_convention_id");
    context.options().call_convention_id = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "convention_target"));
    ASSERT_TRUE(context.set_function_signature(
        0x140001000ULL, "unknown", "int",
        {{"first", "int", {}, 0, 4, false}, {"second", "int", {}, 0, 4, false}, {"third", "int", {}, 0, 4, false}},
        false, true, recode::analyzer::SymbolSource::user_defined));
    const auto original_parameters = context.function_at(0x140001000ULL)->parameters;
    recode::analyzer::CallConventionIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto* function = context.function_at(0x140001000ULL);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->calling_convention, "__fastcall");
    EXPECT_TRUE(function->signature_committed);
    EXPECT_EQ(function->signature_source, recode::analyzer::SymbolSource::user_defined);
    EXPECT_EQ(function->parameters, original_parameters);
}

/// Verifies a known ABI does not become a convention-analysis candidate, even when its parameters have useful types.
TEST(CallConventionId, PreservesKnownConvention) {
    auto context = recode::analyzer::tests::load_fixture("call_convention_id");
    context.options().call_convention_id = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "convention_target"));
    ASSERT_TRUE(context.set_function_signature(0x140001000ULL, "__cdecl", "int", {{"first", "int", {}, 0, 4, false}},
                                               false, true));

    recode::analyzer::CallConventionIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.function_at(0x140001000ULL)->calling_convention, "__cdecl");
}

/// Verifies the analyzer leaves the standard-library namespace untouched, matching Ghidra's thiscall namespace guard.
TEST(CallConventionId, SkipsStandardLibraryNamespaceFunctions) {
    auto context = recode::analyzer::tests::load_fixture("call_convention_id");
    context.options().call_convention_id = true;
    ASSERT_TRUE(context.disassemble_flow(0x140001000ULL));
    ASSERT_TRUE(context.create_function(0x140001000ULL, "std::convention_target"));
    ASSERT_TRUE(context.set_function_signature(0x140001000ULL, "unknown", "int", {{"first", "int", {}, 0, 4, false}},
                                               false, true));

    recode::analyzer::CallConventionIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_EQ(context.function_at(0x140001000ULL)->calling_convention, "unknown");
}

/// Verifies that one unsupported native body cannot escape the convention
/// analyzer and abort processing of the remaining integration functions.
TEST(CallConventionId, IsolatesUnsupportedIntegrationBodies) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration_core.exe";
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
