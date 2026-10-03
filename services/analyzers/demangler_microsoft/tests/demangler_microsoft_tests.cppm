// Verifies the native Microsoft demangler subset and analyzer output against decorated-symbol fixtures.

module;

#include <gtest/gtest.h>

export module demangler_microsoft_tests;

import analyzer_demangler_microsoft;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies member and static MSVC signatures, including the implicit member receiver.
TEST(MicrosoftDemanglerTest, ParsesMemberAndStaticFunctions) {
    const MicrosoftDemangler demangler;
    const auto member = demangler.demangle("?add@Calculator@fixture@@QEAAHHH@Z");
    ASSERT_TRUE(member.valid);
    EXPECT_EQ(member.short_name, "add");
    EXPECT_EQ(member.namespace_name, "fixture::Calculator");
    EXPECT_EQ(member.calling_convention, "__thiscall");
    EXPECT_EQ(member.return_type, "int");
    ASSERT_EQ(member.parameter_types.size(), 3U);
    EXPECT_EQ(member.parameter_types[0], "Calculator *");
    EXPECT_EQ(member.parameter_types[1], "int");
    EXPECT_EQ(member.parameter_types[2], "int");

    const auto static_member = demangler.demangle("?scale@Calculator@fixture@@SAHH@Z");
    ASSERT_TRUE(static_member.valid);
    EXPECT_EQ(static_member.calling_convention, "__cdecl");
    EXPECT_EQ(static_member.parameter_types, std::vector<std::string>{"int"});

    const auto global = demangler.demangle("?convert@@YAHH@Z");
    ASSERT_TRUE(global.valid);
    EXPECT_TRUE(global.function);
    EXPECT_EQ(global.short_name, "convert");
    EXPECT_TRUE(global.namespace_name.empty());
    EXPECT_EQ(global.return_type, "int");
    EXPECT_EQ(global.parameter_types, std::vector<std::string>{"int"});

    const auto pointer_back_reference = demangler.demangle("?copy@@YAXPAH1@Z");
    ASSERT_TRUE(pointer_back_reference.valid);
    EXPECT_EQ(pointer_back_reference.parameter_types, (std::vector<std::string>{"int *", "int *"}));

    const auto constructor = demangler.demangle("??0Calculator@fixture@@QEAA@XZ");
    ASSERT_TRUE(constructor.valid);
    EXPECT_TRUE(constructor.function);
    EXPECT_EQ(constructor.short_name, "Calculator");
    EXPECT_EQ(constructor.namespace_name, "fixture::Calculator");
    EXPECT_EQ(constructor.class_name, "Calculator");
    EXPECT_EQ(constructor.return_type, "void");
    ASSERT_EQ(constructor.parameter_types.size(), 1U);
    EXPECT_EQ(constructor.parameter_types.front(), "Calculator *");

    const auto global_data = demangler.demangle("?value@Calculator@fixture@@3HA");
    ASSERT_TRUE(global_data.valid);
    EXPECT_FALSE(global_data.function);
    EXPECT_EQ(global_data.short_name, "value");
    EXPECT_EQ(global_data.namespace_name, "fixture::Calculator");

    const auto virtual_table = demangler.demangle("??_7Calculator@fixture@@6B@");
    ASSERT_TRUE(virtual_table.valid);
    EXPECT_EQ(virtual_table.short_name, "vftable");
    EXPECT_EQ(virtual_table.namespace_name, "fixture::Calculator");

    const auto unsupported_operator = demangler.demangle("??HCalculator@@QEAAHH@Z");
    EXPECT_FALSE(unsupported_operator.valid);
}

/// Verifies truncated function encodings are rejected instead of applying a plausible partial name.
TEST(MicrosoftDemanglerTest, RejectsIncompleteFunctionEncoding) {
    const MicrosoftDemangler demangler;
    const auto incomplete = demangler.demangle("?broken@@YAH");
    EXPECT_FALSE(incomplete.valid);
    EXPECT_FALSE(incomplete.function);
}

/// Verifies namespace output follows the analyzer option while preserving the leaf symbol name.
TEST(MicrosoftDemanglerAnalyzerTest, HonorsNamespaceApplicationOption) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    context.options().demangler_apply_namespaces = false;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto symbol = std::find_if(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& item) {
        return item.mangled_name == "?add@Calculator@fixture@@QEAAHHH@Z";
    });
    ASSERT_NE(symbol, context.symbols().end());
    EXPECT_EQ(symbol->demangled_name, "add");
    EXPECT_TRUE(symbol->namespace_name.empty());
}

TEST(MicrosoftDemanglerAnalyzerTest, AppliesFixtureNamesAndSignatures) {
    auto context = load_fixture("demangler_microsoft");
    context.options().seed_provider_functions = false;
    for (const auto& exported : context.image().exported_symbols()) {
        if (!exported.forwarded && context.image().is_executable(exported.address_va)) {
            static_cast<void>(context.disassemble_flow(exported.address_va));
            static_cast<void>(context.create_function(exported.address_va));
        }
    }
    CancellationToken cancellation;
    DemanglerMicrosoftAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto add = std::find_if(context.functions().begin(), context.functions().end(),
                                  [](const auto& item) { return item.second.name == "add"; });
    ASSERT_NE(add, context.functions().end());
    EXPECT_EQ(add->second.calling_convention, "__thiscall");
    ASSERT_EQ(add->second.parameters.size(), 3U);
    EXPECT_EQ(add->second.parameters[0].name, "this");
    EXPECT_EQ(add->second.parameters[0].type, "Calculator *");
    EXPECT_EQ(add->second.parameters[1].type, "int");
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name == "?scale@Calculator@fixture@@SAHH@Z" && symbol.demangled_name == "scale";
    }));
    EXPECT_TRUE(std::any_of(context.symbols().begin(), context.symbols().end(), [](const SymbolRecord& symbol) {
        return symbol.mangled_name == "?add@Calculator@fixture@@QEAAHHH@Z" &&
               symbol.namespace_name == "fixture::Calculator";
    }));
}

} // namespace
} // namespace recode::analyzer::tests
