/// This module verifies analyzer scheduling, entry-flow decoding, external-entry promotion, and placeholder repair.
/// Each scenario uses a small PE fixture so native event semantics stay testable without depending on GTA5-scale runs.
module;

#include <gtest/gtest.h>

export module disassemble_entry_points_tests;

import analyzer_disassemble_entry_points;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Verifies that registry insertion rejects duplicate analyzer identities.
TEST(AnalyzerRegistryTest, RejectsDuplicateNames) {
    auto context = load_fixture("disassemble_entry_points");
    AnalyzerRegistry registry;
    std::vector<std::string> order;
    registry.register_analyzer(std::make_unique<RecordingAnalyzer>("duplicate", 1, order));
    EXPECT_THROW(registry.register_analyzer(std::make_unique<RecordingAnalyzer>("duplicate", 2, order)),
                 std::invalid_argument);
    EXPECT_EQ(registry.analyzers().size(), 1U);
    static_cast<void>(context);
}

/// Verifies numeric priority, deterministic tie-breaking, and downstream events.
TEST(AutoAnalysisManagerTest, SchedulesPriorityAndNewEvents) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    std::vector<std::string> order;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<RecordingAnalyzer>("late", 300, order));
    manager.register_analyzer(std::make_unique<RecordingAnalyzer>("early", 100, order, true));
    const auto result = manager.analyze(std::array<Address, 1>{context.image().memory_regions().front().start});
    ASSERT_TRUE(result.completed);
    ASSERT_EQ(order.size(), 2U);
    EXPECT_EQ(order[0], "early");
    EXPECT_EQ(order[1], "late");
    EXPECT_EQ(context.data().size(), 1U);
}

/// Verifies analyzer exceptions remain visible and mark the run incomplete.
TEST(AutoAnalysisManagerTest, ReportsAnalyzerErrors) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<FailingAnalyzer>());
    const auto result = manager.analyze(std::array<Address, 1>{0x140001000});
    EXPECT_FALSE(result.completed);
    ASSERT_EQ(result.errors.size(), 1U);
    EXPECT_NE(result.errors.front().find("controlled analyzer failure"), std::string::npos);
}

/// Verifies cancellation discards downstream queued events while retaining committed state.
TEST(AutoAnalysisManagerTest, ClearsPendingEventsAfterCancellation) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CancellingEmitter>());
    auto observer = std::make_unique<DataObserver>();
    auto* observer_state = observer.get();
    manager.register_analyzer(std::move(observer));

    const auto cancelled = manager.analyze(std::array<Address, 1>{0x140001000});
    ASSERT_TRUE(cancelled.cancelled);
    EXPECT_EQ(observer_state->calls, 0U);
    ASSERT_EQ(context.data().size(), 1U);

    const auto resumed = manager.analyze(std::span<const Address>{});
    ASSERT_TRUE(resumed.completed);
    EXPECT_EQ(observer_state->calls, 0U);
}

/// Verifies prerequisite validation still delivers the terminal analyzer lifecycle callback.
TEST(AutoAnalysisManagerTest, CompletesLifecycleForInvalidPrerequisites) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    AutoAnalysisManager manager(context);
    auto analyzer = std::make_unique<PrerequisiteLifecycleAnalyzer>();
    auto* state = analyzer.get();
    manager.register_analyzer(std::move(analyzer));

    const auto result = manager.analyze(std::array<Address, 1>{0x140001000});
    EXPECT_FALSE(result.completed);
    ASSERT_FALSE(result.errors.empty());
    EXPECT_TRUE(state->ended);
    EXPECT_FALSE(state->ended_as_cancelled);
}

/// Verifies removed events and analysis-ended lifecycle callbacks are delivered.
TEST(AutoAnalysisManagerTest, DispatchesRemovalAndEndLifecycle) {
    auto context = load_fixture("disassemble_entry_points");
    context.options() = {};
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    ASSERT_TRUE(context.disassemble_flow(executable->start) > 0);
    ASSERT_TRUE(context.create_function(executable->start));
    ASSERT_TRUE(context.remove_function(executable->start));
    auto lifecycle = std::make_unique<LifecycleAnalyzer>();
    auto* observer = lifecycle.get();
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::move(lifecycle));
    const auto result = manager.analyze(std::span<const Address>{});
    ASSERT_TRUE(result.completed);
    EXPECT_GT(observer->added_count, 0U);
    EXPECT_EQ(observer->removed_count, 1U);
    EXPECT_TRUE(observer->ended);
}

/// Verifies the entry-point pipeline promotes decoded external entries without inventing functions at ordinary seeds.
TEST(AnalyzerPipelineTest, CreatesFunctionsOnlyForExternalEntries) {
    auto context = load_fixture("disassemble_entry_points");
    auto& options = context.options();
    options.seed_provider_functions = false;
    options.function_start_search = false;
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(context.instructions().contains(0x140001000));
    EXPECT_TRUE(context.instructions().contains(0x140001014));
    EXPECT_TRUE(context.instructions().contains(0x140001028));
    EXPECT_TRUE(context.instructions().contains(0x14000106C));
    EXPECT_FALSE(context.instructions().contains(0x140002000));
    ASSERT_FALSE(context.functions().empty());
    EXPECT_TRUE(std::ranges::all_of(context.functions(), [&context](const auto& item) {
        return context.external_entries().contains(item.first);
    }));
}

/// Verifies an external-entry event disassembles its address and creates the function Ghidra's analyzer publishes.
TEST(AnalyzerPipelineTest, CreatesFunctionForDecodedExternalEntryEvent) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    constexpr Address entry = 0x140001000ULL;
    ASSERT_TRUE(context.external_entries().contains(entry));
    ASSERT_EQ(context.function_at(entry), nullptr);

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::external_entry_added, .addresses = {entry}}};
    analyzer.analyze(context, events, cancellation);

    ASSERT_TRUE(context.instructions().contains(entry));
    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->body_ranges.empty());
}

/// Verifies Ghidra's call queue keeps caller fall-through work ahead of a discovered callee entry.
TEST(AnalysisContextTest, DefersCallTargetsUntilCallerFallthroughIsDecoded) {
    // The fixture's exported delta entry contains two direct calls behind conditional branches. Ghidra's
    // DisassemblerQueue places those calls on its ordered-seed queue while it finishes the caller's fall-through
    // and branch work, so the first return site must appear before the first callee in native decode order too.
    auto context = load_fixture("disassemble_entry_points");
    constexpr Address entry = 0x14000106CULL;

    std::vector<Address> decode_order;
    const auto decoded = context.disassemble_flow(
        entry, nullptr, {}, [&decode_order](Address address, std::uint64_t) { decode_order.push_back(address); });
    ASSERT_GT(decoded, 0U);

    const auto first_call = std::find_if(
        context.instructions().lower_bound(entry), context.instructions().end(), [](const auto& item) {
            const auto kind = item.second.instruction.flow.kind;
            return kind == sleigh_runtime::FlowKind::call || kind == sleigh_runtime::FlowKind::conditional_call;
        });
    ASSERT_NE(first_call, context.instructions().end());
    const auto& flow = first_call->second.instruction.flow;
    ASSERT_TRUE(flow.target.has_value());
    ASSERT_TRUE(flow.has_fallthrough);
    const Address call_target = flow.target->offset;
    const Address return_site = first_call->first + first_call->second.instruction.length;
    const auto call_index = std::find(decode_order.begin(), decode_order.end(), call_target);
    const auto return_index = std::find(decode_order.begin(), decode_order.end(), return_site);
    ASSERT_NE(call_index, decode_order.end());
    ASSERT_NE(return_index, decode_order.end());
    EXPECT_GT(call_index, return_index);
}

/// Verifies bulk memory coverage discovers an export omitted from the event's point seeds and promotes its function.
TEST(AnalyzerPipelineTest, CreatesFunctionsForExternalEntriesInsideAddedMemoryRange) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    constexpr Address entry = 0x140001014ULL;
    const auto region = context.executable_region(entry);
    ASSERT_TRUE(region.has_value());
    ASSERT_TRUE(context.external_entries().contains(entry));
    ASSERT_EQ(context.function_at(entry), nullptr);

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const AddressRange covered_range{entry, entry + 0xFU};
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {region->start},
                                          .memory_ranges = {covered_range}}};
    analyzer.analyze(context, events, cancellation);

    ASSERT_TRUE(context.instructions().contains(entry));
    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->body_ranges.empty());
}

/// Verifies a disconnected PE provider entry is promoted from its one-byte loader placeholder after its code is
/// decoded; Ghidra's fixture oracle identifies memset_repstos as an unreferenced 16-byte function with a REP loop.
TEST(AnalyzerPipelineTest, RepairsUnreferencedProviderPlaceholderAfterDisassembly) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);

    AnalysisContext context{std::move(*image), "x86-64.sla"};
    constexpr Address entry = 0x140005C60ULL;
    const auto runtime = std::find_if(context.image().exception_functions().begin(),
                                      context.image().exception_functions().end(),
                                      [entry](const pe::RuntimeFunction& function) {
                                          return function.begin_va == entry;
                                      });
    ASSERT_NE(runtime, context.image().exception_functions().end());

    EXPECT_FALSE(context.instructions().contains(entry));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    // The manager creates PE provider placeholders before dispatching this one metadata seed to the analyzer.
    const auto result = manager.analyze(std::array<Address, 1>{entry});

    ASSERT_TRUE(result.completed);
    ASSERT_TRUE(context.functions().contains(entry));
    ASSERT_TRUE(context.instructions().contains(entry));
    ASSERT_EQ(context.functions().at(entry).body_ranges.size(), 1U);
    EXPECT_EQ(context.functions().at(entry).body_ranges.front(), (AddressRange{entry, entry + 0xFU}));
}

/// Verifies a bulk memory-added range lets EntryPointAnalyzer discover an off-seed PDB-style placeholder.
TEST(AnalyzerPipelineTest, RepairsPdbPlaceholderInsideAddedMemoryRange) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);

    AnalysisContext context{std::move(*image), "x86-64.sla"};
    constexpr Address entry = 0x140002090ULL;
    const auto region = context.executable_region(entry);
    ASSERT_TRUE(region.has_value());
    context.options().seed_provider_functions = false;
    ASSERT_TRUE(context.create_function_placeholder(entry, "pdb_range_probe"));
    EXPECT_FALSE(context.instructions().contains(entry));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const std::array<Address, 1> seeds{region->start};
    const std::array<AddressRange, 1> memory_ranges{
        AddressRange{region->start, region->start + region->size - 1U}};
    // The explicit point seed alone does not name the placeholder; the mapped block range supplies Ghidra's
    // findDummyFunctions scope and must cause the entry's flow to be decoded and its one-byte body repaired.
    const auto result = manager.analyze(seeds, memory_ranges);

    ASSERT_TRUE(result.completed);
    ASSERT_TRUE(context.instructions().contains(entry));
    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    ASSERT_EQ(function->body_ranges.size(), 1U);
    EXPECT_GT(function->body_ranges.front().end, entry);
}

/// Verifies that a completed flow walk is reused when the same entry seed appears again.
TEST(AnalysisContextTest, ReusesCompletedFlowForRepeatedSeeds) {
    auto context = load_fixture("disassemble_entry_points");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    std::size_t first_work_items{};
    bool first_flow_finished{};
    const auto first_decoded = context.disassemble_flow(
        executable->start, nullptr, [&](const DisassemblyFlowProgress& progress) {
            first_work_items = static_cast<std::size_t>(progress.addresses_examined);
            first_flow_finished = progress.finished;
        });
    ASSERT_GT(first_decoded, 0U);
    ASSERT_GT(first_work_items, 0U);
    ASSERT_TRUE(first_flow_finished);
    const auto instruction_count = context.instructions().size();
    const auto reference_count = context.references().size();

    bool repeated_flow_reported{};
    const auto repeated_decoded = context.disassemble_flow(
        executable->start, nullptr, [&](const DisassemblyFlowProgress&) { repeated_flow_reported = true; });

    EXPECT_EQ(repeated_decoded, 0U);
    EXPECT_FALSE(repeated_flow_reported);
    EXPECT_EQ(context.instructions().size(), instruction_count);
    EXPECT_EQ(context.references().size(), reference_count);
}

/// Verifies every normal and delay import is represented by the PE-backed external namespace.
TEST(AnalyzerPipelineTest, PreservesImportedExternalSymbols) {
    auto context = load_fixture("windows_resource_reference");
    std::size_t expected = 0;
    for (const auto& descriptor : context.image().imports())
        expected += descriptor.symbols.size();
    for (const auto& descriptor : context.image().delay_imports())
        expected += descriptor.symbols.size();
    ASSERT_GT(expected, 0U);
    EXPECT_EQ(context.external_symbols().size(), expected);
    EXPECT_TRUE(
        std::all_of(context.external_symbols().begin(), context.external_symbols().end(),
                    [](const ExternalSymbol& symbol) { return !symbol.library.empty() && symbol.iat_address != 0; }));
}

} // namespace
} // namespace recode::analyzer::tests
