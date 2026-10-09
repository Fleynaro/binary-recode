// Module purpose: Exercises structured parameter recovery against compiled PE fixtures, including signature source
// protection and atomic completion of recovered types while preserving known ABI storage.

module;

#include <gtest/gtest.h>

export module analyzer_decompiler_parameter_id_tests;

import analyzer_decompiler_parameter_id;
import analyzer_test_support;
import std;

/// Finds the exported target entry without depending on linker ordering.
/// @param context PE-backed analyzer state whose export table contains the fixture target.
/// @return The target's preferred-image virtual address, or no value when the fixture export is absent.
[[nodiscard]] std::optional<std::uint64_t> parameter_fixture_entry(const recode::analyzer::AnalysisContext& context) {
    const auto symbol =
        std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                     [](const auto& item) { return item.name && *item.name == "parameter_fixture"; });
    if (symbol == context.image().exported_symbols().end())
        return std::nullopt;
    return symbol->address_va;
}

/// Verifies that weak ParamID evidence still updates the ABI model without erasing stronger stored parameter facts.
TEST(DecompilerParameterId, PreservesSignatureFactsWithoutStrongerParamIdTypeEvidence) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_parameter_id");
    context.options().decompiler_parameter_id = true;
    const auto entry = parameter_fixture_entry(context);
    ASSERT_TRUE(entry.has_value());
    ASSERT_TRUE(context.disassemble_flow(*entry));
    ASSERT_TRUE(context.create_function(*entry, "parameter_target"));
    const std::vector<recode::analyzer::FunctionParameter> seeded_parameters{
        {"param_1", "uint", "ECX:4", 0, 4, false},
        {"param_2", "longlong", "RDX:8", 0, 8, false},
        {"param_3", "longlong", "R8:8", 0, 8, false},
    };
    ASSERT_TRUE(context.set_function_signature(*entry, "unknown", "uint", seeded_parameters, false, true,
                                               recode::analyzer::SymbolSource::analysis));
    recode::analyzer::DecompilerParameterIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->parameter_id_complete);
    EXPECT_TRUE(function->parameter_id_attempted);
    EXPECT_TRUE(function->signature_committed);
    EXPECT_EQ(function->signature_source, recode::analyzer::SymbolSource::analysis);
    EXPECT_EQ(function->calling_convention, "__fastcall");
    ASSERT_EQ(function->parameters.size(), 3U);
    // ParamID measurements are width-only for this PE-only fixture, so the analyzer must retain existing types.
    for (std::size_t index = 0; index < seeded_parameters.size(); ++index) {
        EXPECT_EQ(function->parameters[index].type, seeded_parameters[index].type);
    }
    for (std::size_t index = 0; index < seeded_parameters.size(); ++index) {
        EXPECT_EQ(function->parameters[index].storage, seeded_parameters[index].storage);
        EXPECT_EQ(function->parameters[index].size, seeded_parameters[index].size);
    }
    EXPECT_NE(function->return_type, "");
}

/// Verifies user-authored function signatures are excluded before decompilation and keep retry state untouched.
TEST(DecompilerParameterId, PreservesUserDefinedSignature) {
    auto context = recode::analyzer::tests::load_fixture("decompiler_parameter_id");
    context.options().decompiler_parameter_id = true;
    const auto entry = parameter_fixture_entry(context);
    ASSERT_TRUE(entry.has_value());
    ASSERT_TRUE(context.disassemble_flow(*entry));
    ASSERT_TRUE(context.create_function(*entry, "parameter_target"));
    const std::vector<recode::analyzer::FunctionParameter> parameters{{"chosen", "size_t", "RCX:8", 0, 8, false}};
    ASSERT_TRUE(context.set_function_signature(*entry, "__cdecl", "size_t", parameters, false, true,
                                               recode::analyzer::SymbolSource::user_defined));

    recode::analyzer::DecompilerParameterIdAnalyzer analyzer;
    recode::analyzer::CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->calling_convention, "__cdecl");
    EXPECT_EQ(function->return_type, "size_t");
    EXPECT_EQ(function->parameters, parameters);
    EXPECT_FALSE(function->parameter_id_complete);
    EXPECT_FALSE(function->parameter_id_attempted);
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
    const auto path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                      "test_analyzers_integration_core.exe";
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
