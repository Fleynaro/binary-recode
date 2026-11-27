// Module purpose: Exercise Call-Fixup Installer target resolution, function metadata, and caller repair with focused
// contexts. Synthetic control-flow cases isolate analyzer decisions from fixture compiler and disassembly variation.
module;

#include <gtest/gtest.h>

export module call_fixup_installer_tests;

import analyzer_call_fixup_installer;
import analyzer_test_support;
import sleigh_runtime;
import std;

namespace recode::analyzer::tests {
namespace {

/// Builds one-byte instructions so call-fixup tests can control Listing flow without depending on fixture bytes.
/// @param address Instruction start recorded in the context.
/// @param kind Semantic flow kind used by the native listing model.
/// @param target Optional concrete branch or call destination.
/// @param has_fallthrough Whether ordinary sequential flow follows this instruction.
/// @param terminal Whether the instruction terminates its basic block.
/// @return A decoded-instruction record suitable for `AnalysisContext::define_instruction`.
[[nodiscard]] sleigh_runtime::Instruction synthetic_instruction(Address address, sleigh_runtime::FlowKind kind,
                                                                std::optional<Address> target, bool has_fallthrough,
                                                                bool terminal) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.length = 1U;
    instruction.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8U}} : std::nullopt,
                        has_fallthrough, terminal};
    return instruction;
}

/// Verifies the native adapter uses Ghidra's primary function priority and never re-enters on reference-only events.
TEST(CallFixupInstallerAnalyzerTest, UsesGhidraFunctionPriorityWithoutReferenceTrigger) {
    const CallFixupInstallerAnalyzer analyzer;
    const auto descriptor = analyzer.descriptor();
    EXPECT_EQ(descriptor.priority, 301);
    EXPECT_EQ(descriptor.triggers,
              (std::set<EventKind>{EventKind::function_added, EventKind::function_modifier_changed}));
}

/// Verifies target fallback installs only function fixup metadata and does not invent no-return or symbol state.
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
    EXPECT_EQ(context.function_at(*entry)->call_fixup_name.value_or(""), "fixture_fixup");
    EXPECT_FALSE(context.function_at(*entry)->no_return);
    EXPECT_TRUE(context.symbols().empty());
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

/// Verifies an existing compiler-assigned fixup wins over a target-name mapping, as in Java's null-only assignment.
TEST(CallFixupInstallerAnalyzerTest, PreservesExistingFixupForMatchedTarget) {
    auto context = load_fixture("call_fixup_installer");
    context.options().call_fixup_installer = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    ASSERT_TRUE(context.create_function(*entry, "fixture_target"));
    ASSERT_TRUE(context.set_function_call_fixup(*entry, "existing_payload", false));

    CallFixupInstallerAnalyzer analyzer({CallFixupRule{"__fixture_target", "replacement_payload", false, true}});
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{EventKind::function_added, {*entry}}};
    analyzer.analyze(context, events, cancellation);

    const Function* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->call_fixup_name.value_or(""), "existing_payload");
    EXPECT_FALSE(function->call_fixup_fallthrough);
    EXPECT_FALSE(function->no_return);
    EXPECT_TRUE(context.symbols().empty());
}

/// Verifies an attached terminal fixup repairs a caller even when the function name has no compiler-spec rule.
TEST(CallFixupInstallerAnalyzerTest, RepairsCallerForExistingTerminalFixup) {
    auto context = load_fixture("call_fixup_installer");
    context.options().call_fixup_installer = true;
    const auto target = context.image().entry_point_va();
    ASSERT_TRUE(target.has_value());
    ASSERT_GT(context.disassemble_flow(*target), 0U);
    ASSERT_TRUE(context.create_function(*target, "unmapped_target_name"));
    ASSERT_TRUE(context.set_function_call_fixup(*target, "existing_terminal_payload", false));

    const Address caller = *target + 0x10000U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller, sleigh_runtime::FlowKind::call, *target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(caller + 1U, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(caller, "existing_fixup_caller"));

    CallFixupInstallerAnalyzer analyzer;
    CancellationToken cancellation;
    // The existing fixup mutation is a FUNCTION_MODIFIERS notification, not a reference or name event.
    const std::array events{AnalysisEvent{EventKind::function_modifier_changed, {*target}}};
    analyzer.analyze(context, events, cancellation);

    const auto call = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == caller && ref.target == *target && ref.kind == ReferenceKind::unconditional_call;
    });
    ASSERT_NE(call, context.references().end());
    EXPECT_EQ(call->flow_override, FlowOverride::call_return);
    EXPECT_FALSE(context.function_at(*target)->no_return);
}

/// Verifies conflict-marker removal and exact target spelling precede underscore fallbacks independent of rule order.
TEST(CallFixupInstallerAnalyzerTest, PrefersExactTargetNameOverUnderscoreFallback) {
    auto context = load_fixture("call_fixup_installer");
    context.options().call_fixup_installer = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry.has_value());
    ASSERT_GT(context.disassemble_flow(*entry), 0U);
    ASSERT_TRUE(context.create_function(*entry, "libID_conflict_fixture_target"));

    CallFixupInstallerAnalyzer analyzer({CallFixupRule{"_fixture_target", "underscore_payload", false, true},
                                         CallFixupRule{"fixture_target", "exact_payload", false, true}});
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{EventKind::function_added, {*entry}}};
    analyzer.analyze(context, events, cancellation);

    ASSERT_NE(context.function_at(*entry), nullptr);
    EXPECT_EQ(context.function_at(*entry)->call_fixup_name.value_or(""), "exact_payload");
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
