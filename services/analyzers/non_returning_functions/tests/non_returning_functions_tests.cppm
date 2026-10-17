// Module purpose: Verifies known and discovered no-return decisions, call-fixup precedence, scan depth, and Java-style
// post-call reference evidence through the analyzer and shared listing models.

module;

#include <gtest/gtest.h>

export module non_returning_functions_tests;

import analyzer_disassemble_entry_points;
import analyzer_call_fixup_installer;
import analyzer_cancellation_token;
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

/// Verifies a catalogued no-return name learned after the initial memory pass is handled on function changes.
TEST(AnalyzerPipelineTest, RechecksKnownNoReturnNamesAfterFunctionIdRenames) {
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

    EXPECT_TRUE(analyzer.descriptor().triggers.contains(EventKind::function_name_changed));
    EXPECT_TRUE(context.function_at(late_named_entry)->no_return);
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

/// Verifies parallel evidence discovery produces the same no-return flags, call repairs, and bookmarks as serial scan.
TEST(AnalyzerPipelineTest, ParallelEvidenceScanMatchesSerialOutput) {
    constexpr Address target = 0x140001000;
    constexpr Address first_caller = 0x140030000;
    constexpr Address caller_stride = 8U;
    // Eight 256-reference chunks ensure the configured eight-worker path can run at its requested width.
    constexpr std::size_t caller_count = 2048U;
    auto serial_context = load_fixture("non_returning_functions_discovered");
    auto parallel_context = load_fixture("non_returning_functions_discovered");
    const auto populate_context = [&](AnalysisContext& context, std::size_t worker_count) {
        context.options().known_non_returning_functions = false;
        context.options().discovered_non_returning_functions = true;
        context.options().non_return_threshold = 3U;
        context.options().non_returning_evidence_workers = worker_count;
        for (std::size_t caller_index = 0U; caller_index < caller_count; ++caller_index) {
            const Address call_address = first_caller + static_cast<Address>(caller_index) * caller_stride;
            const Address fallthrough = call_address + 5U;
            auto call = synthetic_instruction(call_address, sleigh_runtime::FlowKind::call, target, true, false);
            call.length = 5U;
            ASSERT_TRUE(context.define_instruction(std::move(call)));
            auto breakpoint = synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt,
                                                    false, true);
            breakpoint.mnemonic = "INT3";
            breakpoint.assembly = "int3";
            ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
            ASSERT_TRUE(context.create_function(call_address, "parallel_evidence_caller"));
        }
    };
    populate_context(serial_context, 1U);
    populate_context(parallel_context, 8U);

    NonReturningFunctionsAnalyzer serial_analyzer;
    NonReturningFunctionsAnalyzer parallel_analyzer;
    CancellationToken serial_cancellation;
    CancellationToken parallel_cancellation;
    serial_analyzer.analyze(serial_context, {}, serial_cancellation);
    parallel_analyzer.analyze(parallel_context, {}, parallel_cancellation);

    const auto no_return_entries = [](const AnalysisContext& context) {
        std::vector<Address> entries;
        for (const auto& [entry, function] : context.functions()) {
            if (function.no_return) {
                entries.push_back(entry);
            }
        }
        return entries;
    };
    const auto call_repairs = [](const AnalysisContext& context) {
        std::vector<std::tuple<Address, Address, FlowOverride>> repairs;
        for (const auto& reference : context.references()) {
            repairs.emplace_back(reference.source, reference.target, reference.flow_override);
        }
        return repairs;
    };
    const auto no_return_bookmarks = [](const AnalysisContext& context) {
        std::vector<std::pair<Address, std::string>> bookmarks;
        for (const auto& bookmark : context.bookmarks()) {
            if (bookmark.category == "Non-Returning Function") {
                bookmarks.emplace_back(bookmark.address, bookmark.category);
            }
        }
        return bookmarks;
    };
    EXPECT_EQ(no_return_entries(parallel_context), no_return_entries(serial_context));
    EXPECT_EQ(call_repairs(parallel_context), call_repairs(serial_context));
    EXPECT_EQ(no_return_bookmarks(parallel_context), no_return_bookmarks(serial_context));
    ASSERT_NE(parallel_context.function_at(target), nullptr);
    EXPECT_TRUE(parallel_context.function_at(target)->no_return);
}

/// Verifies imported IAT operands do not become heuristic callees when Ghidra has no resolved flow function.
TEST(AnalyzerPipelineTest, DoesNotInferNoReturnFromIndirectExternalCallEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address imported_iat_slot = 0x140020000;
    constexpr Address first_caller = 0x140010000;
    constexpr Address caller_stride = 0x40;
    constexpr Address call_length = 5;

    for (std::size_t caller_index = 0; caller_index < 3U; ++caller_index) {
        const Address call = first_caller + static_cast<Address>(caller_index) * caller_stride;
        const Address fallthrough = call + call_length;
        auto indirect_call = synthetic_instruction(call, sleigh_runtime::FlowKind::indirect_call,
                                                   std::nullopt, true, false);
        indirect_call.length = static_cast<std::uint32_t>(call_length);
        ASSERT_TRUE(context.define_instruction(std::move(indirect_call)));
        auto breakpoint = synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
        breakpoint.mnemonic = "INT3";
        ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
        ASSERT_TRUE(context.create_function(call, "imported_call_evidence_caller"));
        ASSERT_TRUE(context.add_reference(Reference{call, imported_iat_slot, ReferenceKind::external, 0U,
                                                    fallthrough, FlowOverride::none, true}));
    }

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // Ghidra sees three post-call INT3 indicators but has no function flow target at the IAT slot, so it does not
    // infer that the imported API is non-returning or truncate these callers.
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(),
                            [imported_iat_slot](const Reference& reference) {
                                return reference.target == imported_iat_slot &&
                                       reference.flow_override == FlowOverride::call_return;
                            }),
              0);
}

/// Verifies Ghidra's target-only fallback can promote a suspicious target below the repeated-evidence threshold.
TEST(AnalyzerPipelineTest, UsesTargetOnlyFallbackForBelowThresholdEvidenceTarget) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address known_no_return = 0x140010080;
    constexpr Address candidate = 0x140010000;
    constexpr Address internal_call = candidate + 1U;
    constexpr Address outer_call = 0x140010100;
    constexpr Address indicator = outer_call + 5U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(known_no_return, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    if (context.function_at(known_no_return) == nullptr) {
        static_cast<void>(context.create_function(known_no_return, "known_no_return_target"));
    }
    ASSERT_NE(context.function_at(known_no_return), nullptr);
    ASSERT_TRUE(context.set_function_no_return(known_no_return, true));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    if (context.function_at(candidate) == nullptr) {
        static_cast<void>(context.create_function(candidate, "candidate_that_only_calls_terminal"));
    }
    ASSERT_NE(context.function_at(candidate), nullptr);
    auto internal_instruction = synthetic_instruction(internal_call, sleigh_runtime::FlowKind::call,
                                                      known_no_return, true, false);
    internal_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(internal_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{internal_call, known_no_return, ReferenceKind::unconditional_call,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    auto* candidate_function = const_cast<Function*>(context.function_at(candidate));
    ASSERT_NE(candidate_function, nullptr);
    candidate_function->simple_blocks.push_back(
        BasicBlock{candidate, internal_call, {candidate, internal_call}, {}, {}});

    auto outer_instruction = synthetic_instruction(outer_call, sleigh_runtime::FlowKind::call, candidate, true, false);
    outer_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(outer_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{outer_call, candidate, ReferenceKind::unconditional_call,
                                                std::nullopt, indicator, FlowOverride::none, false}));
    auto breakpoint = synthetic_instruction(indicator, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
    breakpoint.mnemonic = "INT3";
    breakpoint.assembly = "int3";
    ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // One INT3 call-site is below threshold, but the candidate's only reachable path calls a known terminal target.
    ASSERT_NE(context.function_at(candidate), nullptr);
    EXPECT_TRUE(context.function_at(candidate)->no_return);
    const auto outer_reference = std::find_if(context.references().begin(), context.references().end(),
                                              [outer_call](const Reference& reference) {
                                                  return reference.source == outer_call;
                                              });
    ASSERT_NE(outer_reference, context.references().end());
    EXPECT_EQ(outer_reference->flow_override, FlowOverride::call_return);
}

/// Verifies target-only inference does not mark unrelated wrappers that have no suspicious incoming call evidence.
TEST(AnalyzerPipelineTest, DoesNotGloballyPropagateTargetOnlyNoReturn) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address known_no_return = 0x140010080;
    constexpr Address wrapper = 0x140010100;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(known_no_return, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    if (context.function_at(known_no_return) == nullptr) {
        static_cast<void>(context.create_function(known_no_return, "known_no_return_target"));
    }
    ASSERT_NE(context.function_at(known_no_return), nullptr);
    ASSERT_TRUE(context.set_function_no_return(known_no_return, true));
    auto wrapper_call = synthetic_instruction(wrapper, sleigh_runtime::FlowKind::call, known_no_return, true, false);
    wrapper_call.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(wrapper_call)));
    if (context.function_at(wrapper) == nullptr) {
        static_cast<void>(context.create_function(wrapper, "unobserved_terminal_wrapper"));
    }
    ASSERT_NE(context.function_at(wrapper), nullptr);
    ASSERT_TRUE(context.add_reference(Reference{wrapper, known_no_return, ReferenceKind::unconditional_call,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    auto* wrapper_function = const_cast<Function*>(context.function_at(wrapper));
    ASSERT_NE(wrapper_function, nullptr);
    wrapper_function->simple_blocks.push_back(BasicBlock{wrapper, wrapper, {wrapper}, {}, {}});

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The wrapper has no call site targeting it, so Ghidra never asks targetOnlyCallsNoReturn about this function.
    ASSERT_NE(context.function_at(wrapper), nullptr);
    EXPECT_FALSE(context.function_at(wrapper)->no_return);
}

/// Verifies post-call evidence stops at calls and conditional branches even when those flows have a fallthrough edge.
TEST(AnalyzerPipelineTest, StopsPostCallEvidenceAtCallsAndConditionalBranches) {
    for (const auto barrier_kind : {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::FlowKind::call}) {
        auto context = load_fixture("non_returning_functions_discovered");
        constexpr Address candidate = 0x140010000;
        constexpr Address returning_target = 0x140010080;
        constexpr Address first_caller = 0x140011000;
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(candidate, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        if (context.function_at(candidate) == nullptr) {
            static_cast<void>(context.create_function(candidate, "candidate_with_post_call_flow_barrier"));
        }
        ASSERT_NE(context.function_at(candidate), nullptr);
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(returning_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        if (context.function_at(returning_target) == nullptr) {
            static_cast<void>(context.create_function(returning_target, "ordinary_returning_target"));
        }
        ASSERT_NE(context.function_at(returning_target), nullptr);

        for (std::size_t caller_index = 0; caller_index < 2U; ++caller_index) {
            const Address call_address = first_caller + static_cast<Address>(caller_index * 0x40U);
            const Address barrier_address = call_address + 5U;
            const std::uint32_t barrier_length = barrier_kind == sleigh_runtime::FlowKind::call ? 5U : 1U;
            const Address indicator_address = barrier_address + barrier_length;
            auto outer_call = synthetic_instruction(call_address, sleigh_runtime::FlowKind::call, candidate, true, false);
            outer_call.length = 5U;
            ASSERT_TRUE(context.define_instruction(std::move(outer_call)));
            ASSERT_TRUE(context.add_reference(Reference{call_address, candidate, ReferenceKind::unconditional_call,
                                                        std::nullopt, barrier_address, FlowOverride::none, false}));
            auto barrier = synthetic_instruction(barrier_address, barrier_kind,
                                                 barrier_kind == sleigh_runtime::FlowKind::call
                                                     ? std::optional<Address>{returning_target}
                                                     : std::optional<Address>{indicator_address + 0x20U},
                                                 true, false);
            barrier.length = barrier_length;
            ASSERT_TRUE(context.define_instruction(std::move(barrier)));
            if (barrier_kind == sleigh_runtime::FlowKind::call) {
                ASSERT_TRUE(context.add_reference(Reference{barrier_address, returning_target,
                                                            ReferenceKind::unconditional_call, std::nullopt,
                                                            indicator_address, FlowOverride::none, false}));
            }
            auto breakpoint = synthetic_instruction(indicator_address, sleigh_runtime::FlowKind::none, std::nullopt,
                                                    false, true);
            breakpoint.mnemonic = "INT3";
            breakpoint.assembly = "int3";
            ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
        }

        context.options().known_non_returning_functions = false;
        context.options().discovered_non_returning_functions = true;
        context.options().non_return_threshold = 2U;
        NonReturningFunctionsAnalyzer analyzer;
        CancellationToken cancellation;
        analyzer.analyze(context, {}, cancellation);

        // Two later INT3 instructions cannot prove the candidate call is terminal across a flow-type boundary.
        ASSERT_NE(context.function_at(candidate), nullptr);
        EXPECT_FALSE(context.function_at(candidate)->no_return)
            << "barrier flow kind " << static_cast<int>(barrier_kind);
    }
}

/// Verifies only x86 INT3, rather than unrelated trap-like mnemonics, counts as the instruction-based indicator.
TEST(AnalyzerPipelineTest, DoesNotTreatUd2OrDebugbreakAsInt3Evidence) {
    for (const std::string mnemonic : {"UD2", "debugbreak"}) {
        auto context = load_fixture("non_returning_functions_discovered");
        constexpr Address target = 0x140010000;
        constexpr Address call = 0x140010100;
        constexpr Address indicator = call + 5U;
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        if (context.function_at(target) == nullptr) {
            static_cast<void>(context.create_function(target, "trap_indicator_target"));
        }
        ASSERT_NE(context.function_at(target), nullptr);
        auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
        call_instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
        ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                    indicator, FlowOverride::none, false}));
        auto trap = synthetic_instruction(indicator, sleigh_runtime::FlowKind::none, std::nullopt, false, true);
        trap.mnemonic = mnemonic;
        trap.assembly = mnemonic;
        ASSERT_TRUE(context.define_instruction(std::move(trap)));

        context.options().known_non_returning_functions = false;
        context.options().discovered_non_returning_functions = true;
        context.options().non_return_threshold = 1U;
        NonReturningFunctionsAnalyzer analyzer;
        CancellationToken cancellation;
        analyzer.analyze(context, {}, cancellation);

        // The original analyzer only recognizes INT3 text on x86; UD2 and debugbreak stay ordinary flow stops.
        ASSERT_NE(context.function_at(target), nullptr);
        EXPECT_FALSE(context.function_at(target)->no_return) << "unexpected indicator " << mnemonic;
    }
}

/// Verifies exact body-range probes reject unrelated functions that merely share the queried address page.
TEST(AnalyzerPipelineTest, BodyLookupDoesNotTreatSamePageMembershipAsOwnership) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address unrelated_entry = 0x1400102c0;
    constexpr Address call = 0x140010300;
    constexpr Address fallthrough = call + 5U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "same_page_lookup_target"));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unrelated_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(unrelated_entry, "unrelated_same_page_function"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(call, "same_page_lookup_caller"));
    ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::none, false}));

    // The context intentionally exposes functions as immutable; this test-only state narrows their exact ranges to
    // prove page membership is only a broad phase and cannot create a false function boundary.
    auto* unrelated = const_cast<Function*>(context.function_at(unrelated_entry));
    auto* caller = const_cast<Function*>(context.function_at(call));
    ASSERT_NE(unrelated, nullptr);
    ASSERT_NE(caller, nullptr);
    unrelated->body_ranges = {AddressRange{unrelated_entry, unrelated_entry}};
    caller->body_ranges = {AddressRange{call, call}};

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // The fall-through is decoded and executable but belongs to no function range, so the returning callee stays clear.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_FALSE(context.function_at(target)->no_return);
    EXPECT_EQ(context.references().back().flow_override, FlowOverride::none);
}

/// Verifies a lower-entry overlapping body is not mistaken for Ghidra's next function-entry boundary.
TEST(AnalyzerPipelineTest, EarlierOverlappingBodyDoesNotCreateNoReturnEvidence) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address target = 0x140010000;
    constexpr Address lower_owner_entry = 0x1400102c0;
    constexpr Address call = 0x140010300;
    constexpr Address fallthrough = call + 5U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "overlap_lookup_target"));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(lower_owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(lower_owner_entry, "lower_overlap_owner"));
    auto call_instruction = synthetic_instruction(call, sleigh_runtime::FlowKind::call, target, true, false);
    call_instruction.length = 5U;
    ASSERT_TRUE(context.define_instruction(std::move(call_instruction)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(call, "overlap_lookup_caller"));
    ASSERT_TRUE(context.add_reference(Reference{call, target, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::none, false}));

    // This synthetic overlap is not emitted by the selected-map builder, but it protects the lookup's documented
    // lowest-entry rule for contexts that temporarily retain shared function bodies.
    auto* lower_owner = const_cast<Function*>(context.function_at(lower_owner_entry));
    auto* caller = const_cast<Function*>(context.function_at(call));
    ASSERT_NE(lower_owner, nullptr);
    ASSERT_NE(caller, nullptr);
    lower_owner->body_ranges = {AddressRange{fallthrough, fallthrough}};
    caller->body_ranges = {AddressRange{call, fallthrough}};

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 1U;
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    // Ghidra checks the next function entry, not whichever prior function body owns this overlapping byte.
    ASSERT_NE(context.function_at(target), nullptr);
    EXPECT_FALSE(context.function_at(target)->no_return);
    EXPECT_EQ(context.references().back().flow_override, FlowOverride::none);
}

/// Verifies consumed feedback and operand-only edges do not repeat a global scan, while a new call edge does.
TEST(AnalyzerPipelineTest, ReusesCompletedNoReturnScanUntilContextChanges) {
    auto context = load_fixture("non_returning_functions_discovered");
    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = std::numeric_limits<std::uint32_t>::max();
    ASSERT_TRUE(context.add_reference(Reference{0x140020000, 0x140020010, ReferenceKind::unconditional_call,
                                                std::nullopt, 0x140020005, FlowOverride::none, false}));

    std::size_t reference_index_checkpoints{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Non-Returning Functions - Discovered" &&
            progress.phase == "scanning accumulated no-return evidence") {
            ++reference_index_checkpoints;
        }
    });
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    const auto first_scan_checkpoints = reference_index_checkpoints;
    ASSERT_GT(first_scan_checkpoints, 0U);

    // The first pass can emit flow/function notifications that requeue itself even though it already consumed them.
    const std::array same_state_events{AnalysisEvent{EventKind::flow_changed, {0x140020010},
                                                    context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, same_state_events, cancellation);
    EXPECT_EQ(reference_index_checkpoints, first_scan_checkpoints);

    // Scalar operand facts advance the mutation sequence but cannot alter call evidence or CFG successor traversal.
    constexpr Address scalar_source = 0x140020020;
    ASSERT_TRUE(context.add_reference(Reference{scalar_source, 0x140020040, ReferenceKind::scalar, std::nullopt,
                                                std::nullopt, FlowOverride::none, true}));
    const std::array irrelevant_reference_events{AnalysisEvent{EventKind::reference_added, {scalar_source},
                                                               context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, irrelevant_reference_events, cancellation);
    EXPECT_EQ(reference_index_checkpoints, first_scan_checkpoints);

    // A new call edge affects the evidence graph and must rebuild the analyzer's current call references.
    ASSERT_TRUE(context.add_reference(Reference{0x140020020, 0x140020030, ReferenceKind::unconditional_call,
                                                std::nullopt, 0x140020025, FlowOverride::none, false}));
    const std::array changed_state_events{AnalysisEvent{EventKind::reference_added, {0x140020020},
                                                        context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, changed_state_events, cancellation);
    EXPECT_GT(reference_index_checkpoints, first_scan_checkpoints);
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
    const std::array<Address, 3> evidence_calls{0x140010100, 0x140010200, 0x140010300};
    std::array<Address, 3> terminal_calls{};

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target, "returning_candidate"));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(terminal_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(terminal_target, "later_terminal_target"));

    // Each caller has one observed call followed by pure fall-through to an instruction whose call relation is not
    // known yet. This models the native pipeline receiving reference facts after its first decoded listing snapshot.
    for (std::size_t index = 0; index < evidence_calls.size(); ++index) {
        const Address source = evidence_calls[index];
        const Address fallthrough = source + 5U;
        const Address terminal_call = fallthrough + 1U;
        const Address breakpoint_address = terminal_call + 5U;
        terminal_calls[index] = terminal_call;
        auto instruction = synthetic_instruction(source, sleigh_runtime::FlowKind::call, target, true, false);
        instruction.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
        ASSERT_TRUE(context.add_reference(Reference{source, target, ReferenceKind::unconditional_call, std::nullopt,
                                                    fallthrough, FlowOverride::none, false}));
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(fallthrough, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        auto provisional_terminal_call = synthetic_instruction(
            terminal_call, sleigh_runtime::FlowKind::none, std::nullopt, true, false);
        provisional_terminal_call.length = 5U;
        ASSERT_TRUE(context.define_instruction(std::move(provisional_terminal_call)));
        auto breakpoint = synthetic_instruction(breakpoint_address, sleigh_runtime::FlowKind::none, std::nullopt,
                                                false, true);
        breakpoint.mnemonic = "INT3";
        breakpoint.assembly = "int3";
        ASSERT_TRUE(context.define_instruction(std::move(breakpoint)));
    }

    context.options().known_non_returning_functions = false;
    context.options().discovered_non_returning_functions = true;
    context.options().non_return_threshold = 3U;
    std::size_t reference_index_checkpoints{};
    std::size_t observed_evidence_targets{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Non-Returning Functions - Discovered" &&
            progress.phase == "scanning accumulated no-return evidence") {
            ++reference_index_checkpoints;
        }
        if (progress.analyzer == "Non-Returning Functions - Discovered" &&
            progress.phase == "applying post-call evidence and repairing callers") {
            observed_evidence_targets = progress.total;
        }
    });
    NonReturningFunctionsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    ASSERT_NE(context.function_at(target), nullptr);
    ASSERT_TRUE(context.function_at(target)->no_return)
        << "expected three independent indicator paths; indexed evidence targets=" << observed_evidence_targets;
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                  return reference.target == target && reference.flow_override == FlowOverride::call_return;
              }),
              3);

    // A later reference event identifies each intermediate instruction as a call, and the known no-return target
    // makes those saved INT3 witnesses unreachable even though their decoded linear flow has not yet been replaced.
    ASSERT_TRUE(context.set_function_no_return(terminal_target, true));
    for (const Address terminal_call : terminal_calls) {
        ASSERT_TRUE(context.add_reference(Reference{terminal_call, terminal_target, ReferenceKind::unconditional_call,
                                                    std::nullopt, terminal_call + 5U, FlowOverride::none, false}));
        ASSERT_TRUE(context.set_flow_override(terminal_call, FlowOverride::call_return, terminal_target));
    }
    const auto scans_before_retraction = reference_index_checkpoints;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_FALSE(context.function_at(target)->no_return);
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [&](const Reference& reference) {
                  return reference.target == target && reference.flow_override == FlowOverride::none;
              }),
              3);

    // Restoring caller flow can expose one additional evidence pass, so the self-triggered retry must still run.
    const auto scans_after_retraction = reference_index_checkpoints;
    EXPECT_GT(scans_after_retraction, scans_before_retraction);
    const std::array self_feedback_events{AnalysisEvent{EventKind::flow_changed, {terminal_calls.front()},
                                                       context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, self_feedback_events, cancellation);
    const auto scans_after_self_feedback_retry = reference_index_checkpoints;
    EXPECT_GT(scans_after_self_feedback_retry, scans_after_retraction);

    // A retry that still retracts must be checkpointed; the manager should not re-run the same global scan forever.
    const std::array repeated_self_feedback_events{AnalysisEvent{EventKind::flow_changed, {terminal_calls.front()},
                                                                 context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, repeated_self_feedback_events, cancellation);
    EXPECT_EQ(reference_index_checkpoints, scans_after_self_feedback_retry);

    // A delayed flow event can arrive after an independent function change advances the revision, even though that
    // particular event was already consumed by the guarded analysis.
    const auto consumed_mutation_sequence = context.latest_mutation_sequence();
    ASSERT_NE(context.function_at(terminal_target), nullptr);
    ASSERT_TRUE(context.set_function_no_return(terminal_target, !context.function_at(terminal_target)->no_return));
    const std::array delayed_consumed_event{AnalysisEvent{EventKind::flow_changed, {terminal_calls.front()},
                                                          consumed_mutation_sequence, false}};
    analyzer.analyze(context, delayed_consumed_event, cancellation);
    EXPECT_EQ(reference_index_checkpoints, scans_after_self_feedback_retry);

    // The stored final sequence proves every source in a delayed coalesced batch predates the completed scan.
    const std::array consumed_coalesced_events{AnalysisEvent{EventKind::flow_changed, {terminal_calls.front()},
                                                             consumed_mutation_sequence, false, 2U,
                                                             consumed_mutation_sequence}};
    analyzer.analyze(context, consumed_coalesced_events, cancellation);
    EXPECT_EQ(reference_index_checkpoints, scans_after_self_feedback_retry);

    // A legacy coalesced batch with no final sequence cannot prove that all of its source mutations were consumed.
    const std::array ambiguous_coalesced_events{AnalysisEvent{EventKind::flow_changed, {terminal_calls.front()},
                                                               consumed_mutation_sequence, false, 2U}};
    analyzer.analyze(context, ambiguous_coalesced_events, cancellation);
    EXPECT_GT(reference_index_checkpoints, scans_after_self_feedback_retry);

    // A new function change after that scan has a newer sequence and must be analyzed instead of being suppressed.
    const bool fresh_terminal_state = !context.function_at(terminal_target)->no_return;
    ASSERT_TRUE(context.set_function_no_return(terminal_target, fresh_terminal_state));
    const std::array fresh_event{AnalysisEvent{EventKind::function_changed, {terminal_target},
                                               context.latest_mutation_sequence(), false}};
    const auto scans_before_fresh_event = reference_index_checkpoints;
    analyzer.analyze(context, fresh_event, cancellation);
    EXPECT_GT(reference_index_checkpoints, scans_before_fresh_event);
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
    CancellationToken cancellation;
    const std::unordered_set<Address> no_return_external_targets;
    EXPECT_TRUE(NonReturningFunctionsAnalyzer::target_only_calls_no_return(
        context, candidate, no_return_external_targets, cancellation));

    // Making the same return block reachable changes the result because one real path now returns.
    candidate.simple_blocks.front().successors.push_back(unreachable_return);
    EXPECT_FALSE(NonReturningFunctionsAnalyzer::target_only_calls_no_return(
        context, candidate, no_return_external_targets, cancellation));
}

/// Verifies compact block lookup still resolves a flow target aimed at an instruction inside another simple block.
TEST(AnalyzerPipelineTest, TargetOnlyNoReturnResolvesInteriorSimpleBlockTargets) {
    auto context = load_fixture("non_returning_functions_discovered");
    constexpr Address candidate_entry = 0x140010200;
    constexpr Address second_block_start = candidate_entry + 0xffU;
    constexpr Address interior_target = candidate_entry + 0x100U;
    constexpr Address no_return_target = candidate_entry + 0x200U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_entry, sleigh_runtime::FlowKind::branch, interior_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        second_block_start, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        interior_target, sleigh_runtime::FlowKind::call, no_return_target, true, false)));
    ASSERT_TRUE(context.add_reference(Reference{candidate_entry, interior_target, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(Reference{interior_target, no_return_target, ReferenceKind::unconditional_call,
                                                std::nullopt, interior_target + 1U, FlowOverride::none, false}));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(no_return_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(no_return_target, "known_no_return_target"));
    ASSERT_TRUE(context.set_function_no_return(no_return_target, true));

    Function candidate;
    candidate.entry = candidate_entry;
    candidate.simple_blocks.push_back(BasicBlock{candidate_entry, candidate_entry, {candidate_entry},
                                                 {interior_target}, {}});
    candidate.simple_blocks.push_back(BasicBlock{second_block_start, interior_target,
                                                 {second_block_start, interior_target}, {}, {}});

    // Interior targets are not common after CFG splitting, but the address-to-block contract must remain exact.
    CancellationToken cancellation;
    const std::unordered_set<Address> no_return_external_targets;
    EXPECT_TRUE(NonReturningFunctionsAnalyzer::target_only_calls_no_return(
        context, candidate, no_return_external_targets, cancellation));
}

/// Verifies a long reference-index phase observes cancellation and leaves call-flow state unchanged.
TEST(AnalyzerPipelineTest, DiscoveredNoReturnIndexingStopsWhenProgressObserverCancels) {
    auto context = load_fixture("non_returning_functions_discovered");
    auto& options = context.options();
    options.known_non_returning_functions = false;
    options.discovered_non_returning_functions = true;
    // The raw fixture is intentionally pre-analysis, so seed one edge to exercise its first index checkpoint.
    ASSERT_TRUE(context.add_reference(Reference{0x140020000, 0x140020010, ReferenceKind::unconditional_call,
                                                std::nullopt, 0x140020005, FlowOverride::none, false}));
    CancellationToken cancellation;
    std::size_t progress_callbacks{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Non-Returning Functions - Discovered" &&
            progress.phase == "indexing reference targets") {
            ++progress_callbacks;
            cancellation.cancel();
        }
    });
    const auto call_return_overrides_before = std::count_if(
        context.references().begin(), context.references().end(), [](const Reference& reference) {
            return reference.flow_override == FlowOverride::call_return;
        });

    NonReturningFunctionsAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    // The observer stops indexing at its first checkpoint, and no partial target inference may repair call flow.
    EXPECT_TRUE(cancellation.is_cancelled());
    EXPECT_EQ(progress_callbacks, 1U);
    EXPECT_EQ(std::count_if(context.references().begin(), context.references().end(), [](const Reference& reference) {
                  return reference.flow_override == FlowOverride::call_return;
              }),
              call_return_overrides_before);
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
