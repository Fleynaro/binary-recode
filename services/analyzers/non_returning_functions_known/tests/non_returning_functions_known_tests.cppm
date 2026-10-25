// Module purpose: Verifies catalogued no-return marking, Ghidra's external-symbol bookmark rules, the early scan
// boundary for late symbol renames, and independence of Known and Discovered option gates using PE fixtures.

module;

#include <gtest/gtest.h>

export module non_returning_functions_known_tests;

import analyzer_disassemble_entry_points;
import analyzer_call_fixup_installer;
import analyzer_constant_propagation;
import analyzer_cancellation_token;
import analyzer_non_returning_functions_known;
import analyzer_non_returning_functions_discovered;
import analyzer_reference;
import analyzer_subroutine_references;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Builds a one-byte instruction with explicit flow so boundary-depth tests do not depend on compiler layout.
/// @param address Program address assigned to the synthetic instruction.
/// @param kind Control-flow category to expose through the analysis listing.
/// @param target Optional direct flow destination for calls or branches.
/// @param has_fallthrough Whether sequential flow continues after this instruction.
/// @param terminal Whether this instruction terminates the current basic block.
/// @return An instruction record input ready for `AnalysisContext::define_instruction`.
[[nodiscard]] sleigh_runtime::Instruction synthetic_instruction(Address address, sleigh_runtime::FlowKind kind,
                                                                std::optional<Address> target, bool has_fallthrough,
                                                                bool terminal) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.length = 1;
    instruction.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8}} : std::nullopt,
                        has_fallthrough, terminal};
    return instruction;
}

/// Verifies known PE no-return names create the target function and bookmark.
TEST(AnalyzerPipelineTest, KnownNoReturnFunctionsAreMarked) {
    auto context = load_fixture("non_returning_functions_known");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the known-no-return Ghidra Delta: both exact and normalized
    // underscore spellings are marked, while the entry remains returning.
    ASSERT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().at(0x140001000).no_return);
    ASSERT_TRUE(context.functions().contains(0x140001014));
    EXPECT_TRUE(context.functions().at(0x140001014).no_return);
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(), [](const Bookmark& bookmark) {
                  return bookmark.category == "Non-Returning Function" &&
                         (bookmark.address == 0x140001000 || bookmark.address == 0x140001014);
              }),
              2U);
    EXPECT_TRUE(std::all_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return (pair.first == 0x140001000 || pair.first == 0x140001014) || !pair.second.no_return;
    }));
}

/// Verifies Ghidra Known and Discovered preserve an imported IAT call's READ-only flow boundary.
TEST(AnalyzerPipelineTest, KeepsKnownExternalIatCallFlowCompatibleWithGhidra) {
    auto context = load_fixture("non_returning_functions_known");
    auto& options = context.options();
    options.function_start_search = false;
    options.reference = true;
    options.constant_propagation = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = true;
    options.non_returning_repair_flow_damage = true;

    // Reference depends on constant-propagation services; registration keeps dependency validation intact while the
    // disabled option matches the selected seven-analyzer oracle profile.
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<DiscoveredNoReturnFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const auto external = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [](const ExternalSymbol& symbol) { return symbol.name == "ExitProcess"; });
    ASSERT_NE(external, context.external_symbols().end());
    EXPECT_TRUE(external->no_return);
    EXPECT_FALSE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == external->iat_address && bookmark.category == "Non-Returning Function";
    }));

    const auto exported_caller = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "exit_process_import_caller"; });
    ASSERT_NE(exported_caller, context.image().exported_symbols().end());
    const Function* caller = context.function_at(exported_caller->address_va);
    ASSERT_NE(caller, nullptr);

    const auto call = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return caller->instruction_starts.contains(ref.source) && ref.target == external->iat_address &&
               ref.kind == ReferenceKind::external;
    });
    ASSERT_NE(call, context.references().end());
    ASSERT_TRUE(call->fallthrough.has_value());
    EXPECT_EQ(call->flow_override, FlowOverride::none);
    EXPECT_TRUE(caller->body.contains(*call->fallthrough));
}

/// Verifies the early byte analyzer does not rescan a later Function ID name mutation absent in Ghidra's event contract.
TEST(AnalyzerPipelineTest, DoesNotRecheckKnownNoReturnNamesAfterFunctionIdRenames) {
    auto context = load_fixture("non_returning_functions_known");
    constexpr Address late_named_entry = 0x140001028;
    context.options().known_non_returning_functions = true;
    context.options().discovered_non_returning_functions = false;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_named_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(late_named_entry, "returning_control"));

    KnownNoReturnFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array memory_event{AnalysisEvent{.kind = EventKind::memory_added, .addresses = {late_named_entry}}};
    analyzer.analyze(context, memory_event, cancellation);
    ASSERT_NE(context.function_at(late_named_entry), nullptr);
    EXPECT_FALSE(context.function_at(late_named_entry)->no_return);

    // Function ID refines an already-existing function's name after the early memory pass has finished.
    bool dedicated_name_event_emitted{};
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        dedicated_name_event_emitted =
            dedicated_name_event_emitted || mutation.kind == EventKind::function_name_changed;
    });
    ASSERT_TRUE(context.set_function_name(late_named_entry, "abort", SymbolSource::analysis));
    EXPECT_TRUE(dedicated_name_event_emitted);
    const std::array name_event{
        AnalysisEvent{.kind = EventKind::function_name_changed, .addresses = {late_named_entry}}};
    analyzer.analyze(context, name_event, cancellation);

    EXPECT_FALSE(analyzer.descriptor().triggers.contains(EventKind::function_name_changed));
    EXPECT_FALSE(context.function_at(late_named_entry)->no_return);
}

/// Verifies the discovered phase respects the independent known-name option
/// instead of silently marking known symbols when discovery is enabled.
TEST(AnalyzerPipelineTest, KnownNoReturnOptionIsIndependent) {
    auto context = load_fixture("non_returning_functions_known");
    context.options() = {};
    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<DiscoveredNoReturnFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_FALSE(context.functions().contains(0x140001000));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Non-Returning Function"; }));
}


} // namespace
} // namespace recode::analyzer::tests
