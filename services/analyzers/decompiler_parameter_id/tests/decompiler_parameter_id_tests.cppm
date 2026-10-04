// Module purpose: Exercises native parameter analysis against compiled PE fixtures and protects the boundary between
// a successful decompiler run and a genuinely committed function signature.

module;

#include <gtest/gtest.h>

export module analyzer_decompiler_parameter_id_tests;

import analyzer_decompiler_parameter_id;
import analyzer_test_support;
import std;

/// Finds the exported target entry so the fixture can add typed helper functions without making
/// the native unit tests depend on linker ordering or a hard-coded text address.
[[nodiscard]] std::optional<std::uint64_t> parameter_fixture_entry(const recode::analyzer::AnalysisContext& context) {
    const auto symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& item) { return item.name && *item.name == "parameter_fixture"; });
    if (symbol == context.image().exported_symbols().end())
        return std::nullopt;
    return symbol->address_va;
}

/// Verifies that an available C artifact is not mistaken for recovered and committed parameter state.
TEST(DecompilerParameterId, DoesNotCompleteWithoutCommittedParameterRecovery) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_parameter_id");
    context.options().decompiler_parameter_id = true;
    const auto entry = parameter_fixture_entry(context);
    ASSERT_TRUE(entry.has_value());
    ASSERT_TRUE(context.disassemble_flow(*entry));
    ASSERT_TRUE(context.create_function(*entry, "parameter_target"));
    recode::analyzer::DecompilerParameterIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->parameter_id_complete);
    EXPECT_TRUE(function->parameter_id_attempted);
    EXPECT_TRUE(function->parameters.empty());
}

/// Verifies that an already completed signature is not rewritten by a later event.
TEST(DecompilerParameterId, PreservesCompletedState) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_parameter_id");
    context.options().decompiler_parameter_id = true;
    const auto entry = parameter_fixture_entry(context);
    ASSERT_TRUE(entry.has_value());
    ASSERT_TRUE(context.disassemble_flow(*entry));
    ASSERT_TRUE(context.create_function(*entry, "parameter_target"));
    ASSERT_TRUE(context.set_parameter_id_complete(*entry));
    const auto before = context.function_at(*entry)->parameters;
    recode::analyzer::DecompilerParameterIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_EQ(context.function_at(*entry)->parameters, before);
}

/// Verifies any later prototype change invalidates the completion and no-change guards for that old signature.
TEST(DecompilerParameterId, ResetsCompletionWhenFunctionSignatureChanges) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_parameter_id");
    const auto entry = parameter_fixture_entry(context);
    ASSERT_TRUE(entry.has_value());
    ASSERT_TRUE(context.disassemble_flow(*entry));
    ASSERT_TRUE(context.create_function(*entry, "parameter_target"));
    ASSERT_TRUE(context.set_parameter_id_complete(*entry));
    ASSERT_TRUE(context.function_at(*entry)->parameter_id_complete);
    ASSERT_TRUE(context.function_at(*entry)->parameter_id_attempted);

    ASSERT_TRUE(
        context.set_function_signature(*entry, "__fastcall", "int", {{"first", "int", "RCX:4", 0, 4, false}}, false));

    EXPECT_FALSE(context.function_at(*entry)->parameter_id_complete);
    EXPECT_FALSE(context.function_at(*entry)->parameter_id_attempted);
}

/// Verifies that an unsupported integration body is skipped without escaping
/// the parameter-identification analyzer's best-effort boundary.
TEST(DecompilerParameterId, IsolatesUnsupportedIntegrationBodies) {
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" / "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(path);
    ASSERT_TRUE(image.has_value()) << image.error().message;
    recode::analyzer::AnalysisContext context(std::move(*image), "x86-64.sla");
    context.options().decompiler_parameter_id = true;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    recode::analyzer::DecompilerParameterIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    EXPECT_NO_THROW(analyzer.analyze(context, {}, cancellation));
    EXPECT_FALSE(context.functions().empty());
}
