// Module purpose: Verifies known and discovered no-return decisions, call-fixup precedence, scan depth, and Java-style
// post-call reference evidence through the analyzer and shared listing models.

module;

#include <gtest/gtest.h>

export module non_returning_functions_tests;

import analyzer_disassemble_entry_points;
import analyzer_call_fixup_installer;
import analyzer_non_returning_functions;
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
    ASSERT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Non-Returning Function"; }),
              2U);
    EXPECT_TRUE(std::all_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return (pair.first == 0x140001000 || pair.first == 0x140001014) || !pair.second.no_return;
    }));
}

/// Verifies three independent post-call indicators mark a discovered no-return target.
TEST(AnalyzerPipelineTest, DiscoversNoReturnFromCallEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = true;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = true;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<NonReturningFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Copied from the discovered-no-return Ghidra Delta: four call sites to
    // the marked target are repaired, although only three carry INT3 evidence.
    ASSERT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().at(0x140001000).no_return);
    EXPECT_FALSE(context.functions().at(0x140001080).no_return);
    EXPECT_EQ(
        std::count_if(context.references().begin(), context.references().end(),
                      [](const Reference& reference) { return reference.flow_override == FlowOverride::call_return; }),
        4);
    EXPECT_TRUE(std::all_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.target != 0x140001000 || reference.flow_override == FlowOverride::call_return;
    }));
}

/// Prevents a temporary decode gap in executable memory from being treated as proof that a call never returns.
TEST(AnalyzerPipelineTest, DefersExecutableMissingFallthroughEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140001000;
    constexpr Address call = 0x140001100;
    constexpr Address fallthrough = call + 5U;

    // The fixture maps this address as executable, but a fresh AnalysisContext has not decoded it yet.
    ASSERT_TRUE(context.image().is_executable(fallthrough));
    ASSERT_FALSE(context.instructions().contains(fallthrough));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "returning_target"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.create_function(call, "caller_with_pending_fallthrough"));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // Missing executable code is pending analyzer work, so no no-return flag or call override is justified yet.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_FALSE(context.function_at(target)->no_return);
    const auto call_reference = std::find_if(context.references().begin(), context.references().end(),
                                             [&](const Reference& reference) { return reference.source == call; });
    ASSERT_NE(call_reference, context.references().end());
    EXPECT_EQ(call_reference->flow_override, FlowOverride::none);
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
    manager.register_analyzer(std::make_unique<NonReturningFunctionsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_FALSE(context.functions().contains(0x140001000));
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(),
                             [](const Bookmark& bookmark) { return bookmark.category == "Non-Returning Function"; }));
}

/// Applies an explicit PDB procedure no-return attribute and repairs calls before target-only propagation runs.
TEST(AnalyzerPipelineTest, PdbNoReturnMetadataRepairsCallers) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010080;
    constexpr Address call = 0x140010100;
    constexpr Address fallthrough = call + 5U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "pdb_no_return_target"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(call, "caller_of_pdb_no_return_target"));
    ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_pdb_symbol(
        PdbSymbolRecord{target, "pdb_no_return_target", {}, "function", 1U, true, false, true}));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // PDB flags remain authoritative even with name matching disabled; the call edge is cut before the caller pass.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_TRUE(context.function_at(target)->no_return);
    const auto call_reference = std::find_if(context.references().begin(), context.references().end(),
                                             [&](const Reference& reference) { return reference.source == call; });
    ASSERT_NE(call_reference, context.references().end());
    EXPECT_EQ(call_reference->flow_override, FlowOverride::call_return);
    EXPECT_TRUE(analyzer.descriptor().triggers.contains(EventKind::pdb_symbol_added));
}

/// Verifies discovered evidence follows the decoded fall-through chain beyond the old 256-instruction cutoff.
TEST(AnalyzerPipelineTest, DiscoversNoReturnFromIndicatorBeyondFormerScanLimit) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address call = 0x140010100;
    constexpr std::size_t intervening_instructions = 300;

    // Synthetic records isolate scan depth from disassembler scheduling while retaining the production analyzer path.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "long_scan_target"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.add_reference(
        Reference{call, target, ReferenceKind::unconditional_call, std::nullopt, call + 5, FlowOverride::none, false}));

    for (std::size_t index = 0; index < intervening_instructions; ++index) {
        const Address address = call + 5 + index;
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)))
            << "failed to define fall-through instruction " << index;
    }
    const Address indicator = call + 5 + intervening_instructions;
    auto breakpoint = synthetic_instruction(indicator, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
    breakpoint.mnemonic = "INT3";
    breakpoint.assembly = "int3";
    ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The far indicator is valid evidence in Ghidra's unbounded listing walk and must still repair its call edge.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_TRUE(context.function_at(target)->no_return);
    ASSERT_EQ(context.references().size(), 1U);
    EXPECT_EQ(context.references().front().flow_override, FlowOverride::call_return);
}

/// Prevents an INT3 after a known no-return call from being counted as evidence for an earlier returning call.
TEST(AnalyzerPipelineTest, StopsFallthroughEvidenceAtKnownNoReturnCall) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address candidate = 0x140010000;
    constexpr Address known_no_return = 0x140010080;
    constexpr Address first_caller = 0x140010100;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(candidate, "returning_candidate"));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(known_no_return, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(known_no_return, "known_no_return_target"));
    ASSERT_TRUE(context.set_function_no_return(known_no_return, true));

    for (std::size_t index = 0; index < 3U; ++index) {
        const Address caller = first_caller + static_cast<Address>(index * 0x20U);
        const Address outer_call = caller;
        const Address middle_instruction = outer_call + 5U;
        const Address no_return_call = middle_instruction + 1U;
        const Address trap = no_return_call + 5U;

        auto outer_call_instruction =
            synthetic_instruction(outer_call, sleigh_runtime::FlowKind::call, candidate, true, false);
        outer_call_instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(outer_call_instruction)));
        ASSERT_TRUE(context.add_reference(Reference{outer_call, candidate, ReferenceKind::unconditional_call,
                                                    std::nullopt, middle_instruction, FlowOverride::none, false}));
        ASSERT_TRUE(context.define_instruction(synthetic_instruction(
            middle_instruction, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        auto no_return_call_instruction =
            synthetic_instruction(no_return_call, sleigh_runtime::FlowKind::call, known_no_return, true, false);
        no_return_call_instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(no_return_call_instruction)));
        ASSERT_TRUE(context.add_reference(Reference{no_return_call, known_no_return, ReferenceKind::unconditional_call,
                                                    std::nullopt, trap, FlowOverride::none, false}));
        ASSERT_TRUE(context.set_flow_override(no_return_call, FlowOverride::call_return, known_no_return));
        auto breakpoint = synthetic_instruction(trap, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
        breakpoint.mnemonic = "INT3";
        breakpoint.assembly = "int3";
        ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
        ASSERT_TRUE(context.create_function(caller, "caller_with_unreachable_trap"));
    }

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // Each outer call returns normally before an independent no-return call; its later trap cannot prove otherwise.
    ASSERT_NE(context.function_at(candidate), nullptr);
    EXPECT_FALSE(context.function_at(candidate)->no_return);
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                  return reference.target == candidate && reference.flow_override == FlowOverride::none;
              }),
              3);
}

/// Verifies a heuristic mark is revoked when a later no-return call makes all recorded padding paths unreachable.
TEST(AnalyzerPipelineTest, RetractsNoReturnWhenLaterTerminalCallsInvalidateEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address terminal_target = 0x140010080;
    constexpr Address first_call = 0x140010100;
    constexpr Address second_call = first_call + 5U;
    constexpr Address third_call = second_call + 5U;
    constexpr Address intervening_instruction = third_call + 5U;
    constexpr Address terminal_call = intervening_instruction + 1U;
    constexpr Address breakpoint_address = terminal_call + 5U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "returning_candidate"));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(terminal_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(terminal_target, "later_terminal_target"));

    // Three calls in one caller all appear to return to a shared INT3 until the later target is resolved terminal.
    for (const Address source : {first_call, second_call, third_call}) {
        auto instruction = synthetic_instruction(source, sleigh_runtime::FlowKind::call, target, true, false);
        instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
        ASSERT_TRUE(context.add_reference(Reference{source, target, ReferenceKind::unconditional_call, std::nullopt,
                                                    source + 5U, FlowOverride::none, false}));
    }
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        intervening_instruction, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    auto terminal_instruction =
        synthetic_instruction(terminal_call, sleigh_runtime::FlowKind::call, terminal_target, true, false);
    terminal_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(terminal_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{terminal_call, terminal_target, ReferenceKind::unconditional_call,
                                                std::nullopt, breakpoint_address, FlowOverride::none, false}));
    auto breakpoint =
        synthetic_instruction(breakpoint_address, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
    breakpoint.mnemonic = "INT3";
    breakpoint.assembly = "int3";
    ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
    ASSERT_TRUE(context.create_function(first_call, "caller_with_later_terminal_call"));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.function_at(target), nullptr);
    ASSERT_TRUE(context.function_at(target)->no_return);
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                  return reference.target == target && reference.flow_override == FlowOverride::call_return;
              }),
              3);

    // Another analyzer later marks the shared call terminal. The remembered paths must be replayed against that
    // updated flow so the unreachable INT3 bytes no longer justify a flag on the three earlier call sites.
    ASSERT_TRUE(context.set_function_no_return(terminal_target, true));
    ASSERT_TRUE(context.set_flow_override(terminal_call, FlowOverride::call_return, terminal_target));
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.function_at(target)->no_return);
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                  return reference.target == target && reference.flow_override == FlowOverride::none;
              }),
              3);
}

/// Verifies an incoming data reference to post-call code is Java-compatible evidence when the call has no owner.
TEST(AnalyzerPipelineTest, DiscoversNoReturnFromDataReferenceAfterUnownedCall) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address call = 0x140010100;
    constexpr Address fallthrough = call + 5;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "data_reference_target"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::none, false}));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough + 1, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    Reference incoming_read{call + 0x100,       fallthrough, ReferenceKind::data, std::nullopt, std::nullopt,
                            FlowOverride::none, false};
    incoming_read.access = ReferenceAccess::read;
    ASSERT_TRUE(context.add_reference(std::move(incoming_read)));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The incoming data reference is the Java indicator; the ordinary following return prevents boundary heuristics.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_TRUE(context.function_at(target)->no_return);
    const auto call_reference = std::find_if(context.references().begin(), context.references().end(),
                                             [&](const Reference& reference) { return reference.source == call; });
    ASSERT_NE(call_reference, context.references().end());
    EXPECT_EQ(call_reference->flow_override, FlowOverride::call_return);
}

/// Verifies only Java-compatible read/write references qualify as inconsistent references into post-call code.
TEST(AnalyzerPipelineTest, DistinguishesReadWriteAndUnspecifiedPostCallReferences) {
    for (const ReferenceAccess access : {ReferenceAccess::read, ReferenceAccess::write, ReferenceAccess::unspecified}) {
        auto context = load_fixture("non_returning_functions_discovered");
        constexpr Address target = 0x140010000;
        constexpr Address call = 0x140010100;
        constexpr Address fallthrough = call + 5U;

        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        ASSERT_TRUE(context.create_function(target, "access_target"));
        auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
        call_instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
        ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                    fallthrough, FlowOverride::none, false}));
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(fallthrough + 1U, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

        Reference incoming{call + 0x100U,      fallthrough, ReferenceKind::data, std::nullopt, std::nullopt,
                           FlowOverride::none, false};
        incoming.access = access;
        ASSERT_TRUE(context.add_reference(std::move(incoming)));
        context.options().known_non_returning_functions = false;
        context.options().discovered_non_returning_functions = true;
        context.options().non_return_threshold = 1U;
        NonReturningFunctionsAnalyzer analyzer;
        CancellationToken cancellation;
        analyzer.analyze(context, {}, cancellation);

        const auto* function = context.function_at(target);
        ASSERT_NE(function, nullptr);
        EXPECT_EQ(function->no_return, access != ReferenceAccess::unspecified);
    }
}

/// Verifies an unrelated function's data reference does not trigger the same-function consistency heuristic.
TEST(AnalyzerPipelineTest, IgnoresUnrelatedDataReferenceAfterOwnedCall) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address call = 0x140010100;
    constexpr Address fallthrough = call + 5;
    constexpr Address unrelated_source = call - 0x10;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unrelated_source, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "unrelated_reference_target"));
    ASSERT_TRUE(context.create_function(unrelated_source, "other_function"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough + 1, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(call, "caller_function"));
    ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::none, false}));
    Reference unrelated_write{unrelated_source,   fallthrough, ReferenceKind::data, std::nullopt, std::nullopt,
                              FlowOverride::none, false};
    unrelated_write.access = ReferenceAccess::write;
    ASSERT_TRUE(context.add_reference(std::move(unrelated_write)));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The only read/write reference belongs to another function, so this returning target remains untouched.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_FALSE(context.function_at(target)->no_return);
    const auto call_reference = std::find_if(context.references().begin(), context.references().end(),
                                             [&](const Reference& reference) { return reference.source == call; });
    ASSERT_NE(call_reference, context.references().end());
    EXPECT_EQ(call_reference->flow_override, FlowOverride::none);
}

/// Verifies target-only inference walks reachable simple blocks and ignores an unreachable return instruction.
TEST(AnalyzerPipelineTest, TargetOnlyNoReturnUsesReachableSimpleBlocks) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address candidate_entry = 0x140010100;
    constexpr Address no_return_target = 0x140010080;
    constexpr Address unreachable_return = 0x140010120;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(no_return_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(no_return_target, "known_no_return_target"));
    ASSERT_TRUE(context.set_function_no_return(no_return_target, true));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_entry, sleigh_runtime::FlowKind::call, no_return_target, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{candidate_entry, no_return_target, ReferenceKind::unconditional_call,
                                                std::nullopt, candidate_entry + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unreachable_return, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    Function candidate;
    candidate.entry = candidate_entry;
    candidate.simple_blocks.push_back(BasicBlock{candidate_entry, candidate_entry, {candidate_entry}, {}, {}});
    candidate.simple_blocks.push_back(BasicBlock{unreachable_return, unreachable_return, {unreachable_return}, {}, {}});

    // Ghidra's SimpleBlockModel never reaches the disconnected return block, so the known no-return call is enough.
    EXPECT_TRUE(NonReturningFunctionsAnalyzer::target_only_calls_no_return(context, candidate));

    // Making the same return block reachable changes the result because one real path now returns.
    candidate.simple_blocks.front().successors.push_back(unreachable_return);
    EXPECT_FALSE(NonReturningFunctionsAnalyzer::target_only_calls_no_return(context, candidate));
}

/// Verifies fall-through call-fixup metadata takes precedence over otherwise sufficient no-return evidence.
TEST(AnalyzerPipelineTest, DoesNotOverrideFallthroughCallFixupWithNoReturnEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    auto& options = context.options();
    options.function_start_search = false;
    options.subroutine_references = true;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = true;
    options.non_return_threshold = 1;
    options.call_fixup_installer = true;

    // Three real fixture callers contain post-call INT3 evidence, so an unprotected target would exceed this threshold.
    AutoAnalysisManager listing_manager(context);
    listing_manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    listing_manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    ASSERT_TRUE(listing_manager.analyze().completed);

    // Apply fixup metadata after the fixture functions exist, then run discovery against that exact input state.
    constexpr Address target = 0x140001000;
    ASSERT_NE(context.function_at(target), nullptr);
    const std::string target_name = context.function_at(target)->name;
    CallFixupInstallerAnalyzer fixup_installer({CallFixupRule{target_name, "fixture_fallthrough_fixup", false, true}});
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    fixup_installer.analyze(context, {}, cancellation);
    ASSERT_EQ(context.function_at(target)->call_fixup_name, std::optional<std::string>{"fixture_fallthrough_fixup"});
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(target);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->call_fixup_name, std::optional<std::string>{"fixture_fallthrough_fixup"});
    EXPECT_TRUE(function->call_fixup_fallthrough);
    EXPECT_FALSE(function->no_return);
    EXPECT_TRUE(std::none_of(context.references().begin(), context.references().end(), [](const Reference& reference) {
        return reference.target == target && reference.flow_override == FlowOverride::call_return;
    }));
}

} // namespace
} // namespace recode::analyzer::tests
