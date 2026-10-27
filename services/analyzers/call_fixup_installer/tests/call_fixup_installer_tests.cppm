module;

#include <gtest/gtest.h>

export module call_fixup_installer_tests;

import analyzer_call_fixup_installer;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies target, underscore fallback, fixup evidence, and no-return state use the Java rules.
TEST(CallFixupInstallerAnalyzerTest, AppliesCompilerSpecRule) {
    auto context = load_fixture("call_fixup_installer");
    context.options().call_fixup_installer = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    ASSERT_TRUE(context.create_function(*entry, "fixture_target"));
    CallFixupInstallerAnalyzer analyzer({CallFixupRule{"__fixture_target", "fixture_fixup", true, false}});
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{EventKind::function_added, {*entry}}};
    analyzer.analyze(context, events, cancellation);

    ASSERT_NE(context.function_at(*entry), nullptr);
    EXPECT_TRUE(context.function_at(*entry)->no_return);
    ASSERT_EQ(context.symbols().size(), 1U);
    EXPECT_EQ(context.symbols().front().kind, "call_fixup");
    EXPECT_EQ(context.symbols().front().demangled_name, "fixture_fixup");
}

/// Verifies the built-in rule snapshot can install the same exported PE target mapping observed in the Ghidra fixture.
TEST(CallFixupInstallerAnalyzerTest, ReadsCompilerSpecMappingFromAnalysisOptions) {
    auto context = load_fixture("call_fixup_installer");
    context.options().call_fixup_installer = true;
    const auto target = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                     [](const pe::ExportedSymbol& symbol) {
                                         return symbol.name && *symbol.name == "__security_check_cookie";
                                     });
    ASSERT_NE(target, context.image().exported_symbols().end());
    ASSERT_GT(context.disassemble_flow(target->address_va), 0U);
    ASSERT_TRUE(context.create_function(target->address_va, "__security_check_cookie"));
    context.options().call_fixup_rules.push_back(
        CallFixupRule{"__security_check_cookie", "security_check_cookie", false, true});

    CallFixupInstallerAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{EventKind::function_added, {target->address_va}}};
    analyzer.analyze(context, events, cancellation);

    const Function* function = context.function_at(target->address_va);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->call_fixup_name.value_or(""), "security_check_cookie");
    EXPECT_TRUE(function->call_fixup_fallthrough);
}

/// Verifies no compiler-spec mappings means no guessed fixup or function state.
TEST(CallFixupInstallerAnalyzerTest, DoesNotGuessMissingCompilerSpecRules) {
    auto context = load_fixture("call_fixup_installer");
    CancellationToken cancellation;
    CallFixupInstallerAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);
    EXPECT_TRUE(context.symbols().empty());
    EXPECT_TRUE(context.bookmarks().empty());
}

} // namespace
} // namespace recode::analyzer::tests
