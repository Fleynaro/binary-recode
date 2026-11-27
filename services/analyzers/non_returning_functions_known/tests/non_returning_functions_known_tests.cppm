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

/// Renames one existing function after the early Known analyzer has already consumed initial memory.
class LateKnownNameProducer final : public Analyzer {
public:
    /// Creates the late metadata producer used to exercise a post-priority-floor name event.
    /// @param entry Existing local function whose name is refined on the first memory callback.
    /// @param renamed Output flag set when the requested name mutation commits.
    LateKnownNameProducer(Address entry, bool& renamed) : entry_(entry), renamed_(renamed) {}

    /// Schedules this fixture after the early Known analyzer has processed the initial memory event.
    /// @return The deterministic late callback contract for the fixture.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Late Known Name Fixture", 1000, {EventKind::memory_added}, {}};
    }

    /// Publishes the known function name once, producing a late address-bearing name-change event.
    /// @param context Mutable fixture context receiving the name mutation.
    /// @param events Coalesced events delivered to this callback.
    /// @param cancellation Cooperative stop signal unused by this bounded fixture.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        if (renamed_ || cancellation.is_cancelled() ||
            !std::ranges::any_of(events, [](const AnalysisEvent& event) {
                return event.kind == EventKind::memory_added;
            })) {
            return;
        }
        renamed_ = context.set_function_name(entry_, "abort", SymbolSource::analysis);
    }

private:
    /// Address of the existing function that receives the catalog name.
    Address entry_{};
    /// Records whether the event source committed its one name mutation.
    bool& renamed_;
};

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
    for (const Address address : {Address{0x140001000}, Address{0x140001014}}) {
        const auto bookmark = std::find_if(context.bookmarks().begin(), context.bookmarks().end(),
                                           [address](const Bookmark& item) {
                                               return item.address == address &&
                                                      item.category == "Non-Returning Function";
                                           });
        ASSERT_NE(bookmark, context.bookmarks().end());
        EXPECT_EQ(bookmark->comment, "Non-Returning Function Identified");
    }
    EXPECT_TRUE(std::all_of(context.functions().begin(), context.functions().end(), [](const auto& pair) {
        return (pair.first == 0x140001000 || pair.first == 0x140001014) || !pair.second.no_return;
    }));
}

/// Verifies imported symbols use the memory pass and late names use a targeted name-change event.
TEST(AnalyzerPipelineTest, KnownNoReturnImportsAreScannedFromMemoryAdded) {
    auto context = load_fixture("non_returning_functions_known");
    context.options().known_non_returning_functions = true;
    KnownNoReturnFunctionsAnalyzer analyzer;
    CancellationToken cancellation;

    const auto exit_process = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                           [](const ExternalSymbol& symbol) { return symbol.name == "ExitProcess"; });
    ASSERT_NE(exit_process, context.external_symbols().end());
    EXPECT_FALSE(exit_process->no_return);
    EXPECT_FALSE(exit_process->function);
    EXPECT_EQ(exit_process->external_space_address, 1U);
    EXPECT_EQ(analyzer.descriptor().triggers, (std::set<EventKind>{EventKind::memory_added}));

    const std::array external_event{
        AnalysisEvent{.kind = EventKind::external_added, .addresses = {exit_process->iat_address}}};
    analyzer.analyze(context, external_event, cancellation);
    EXPECT_FALSE(exit_process->no_return);

    std::vector<AnalysisMutation> mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == exit_process->external_space_address) {
            mutations.push_back(mutation);
        }
    });
    const std::array memory_event{AnalysisEvent{.kind = EventKind::memory_added, .addresses = {0x140000000}}};
    analyzer.analyze(context, memory_event, cancellation);
    const auto scanned_exit_process = std::find_if(
        context.external_symbols().begin(), context.external_symbols().end(),
        [](const ExternalSymbol& symbol) { return symbol.name == "ExitProcess"; });
    ASSERT_NE(scanned_exit_process, context.external_symbols().end());
    EXPECT_TRUE(scanned_exit_process->no_return);
    EXPECT_TRUE(scanned_exit_process->function);
    ASSERT_EQ(mutations.size(), 5U);
    EXPECT_EQ(mutations[0].kind, EventKind::symbol_added);
    EXPECT_EQ(mutations[0].address, 1U);
    EXPECT_TRUE(mutations[0].removed);
    EXPECT_EQ(mutations[1].kind, EventKind::symbol_added);
    EXPECT_EQ(mutations[1].address, 1U);
    EXPECT_FALSE(mutations[1].removed);
    EXPECT_EQ(mutations[2].kind, EventKind::function_added);
    EXPECT_EQ(mutations[2].address, 1U);
    EXPECT_EQ(mutations[3].kind, EventKind::function_changed);
    EXPECT_EQ(mutations[3].address, 1U);
    EXPECT_EQ(mutations[4].kind, EventKind::function_modifier_changed);
    EXPECT_EQ(mutations[4].address, 1U);
}

/// Verifies an imported IAT READ operand stays a memory relation when the external function is no-return.
TEST(AnalyzerPipelineTest, KeepsKnownExternalIatCallFallthroughInTheBody) {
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

    const auto iat_read = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return caller->instruction_starts.contains(ref.source) && ref.target == external->iat_address &&
               ref.kind == ReferenceKind::data && ref.access == ReferenceAccess::read;
    });
    std::string diagnostics;
    for (const auto address : caller->instruction_starts) {
        const auto instruction = context.instructions().find(address);
        if (instruction != context.instructions().end()) {
            diagnostics += std::format(" instruction=0x{:X}/flow={}/asm={} ", address,
                                       static_cast<unsigned>(instruction->second.instruction.flow.kind),
                                       instruction->second.instruction.assembly);
        }
        for (const auto& reference : context.references()) {
            if (reference.source == address) {
                diagnostics += std::format(" ref=0x{:X}->0x{:X}/kind={}/access={} ", reference.source,
                                           reference.target, static_cast<unsigned>(reference.kind),
                                           static_cast<unsigned>(reference.access));
            }
        }
    }
    ASSERT_NE(iat_read, context.references().end()) << diagnostics;
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == iat_read->source && ref.target == external->iat_address &&
               ref.kind == ReferenceKind::external;
    }));
    const auto fallthrough = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == iat_read->source && ref.kind == ReferenceKind::fallthrough;
    });
    ASSERT_NE(fallthrough, context.references().end());
    EXPECT_TRUE(context.function_at(caller->entry)->body.contains(fallthrough->target));
}

/// Verifies Call-Fixup leaves an imported IAT READ operand and its fall-through intact during no-return flow repair.
TEST(AnalyzerPipelineTest, CallFixupLeavesKnownExternalIatCallFallthroughInTheBody) {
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
    options.call_fixup_installer = true;
    options.non_returning_repair_flow_damage = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<DiscoveredNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<CallFixupInstallerAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    const auto external = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [](const ExternalSymbol& symbol) { return symbol.name == "ExitProcess"; });
    ASSERT_NE(external, context.external_symbols().end());
    ASSERT_TRUE(external->no_return);

    const auto exported_caller = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const auto& symbol) { return symbol.name && *symbol.name == "exit_process_import_caller"; });
    ASSERT_NE(exported_caller, context.image().exported_symbols().end());
    const Function* caller = context.function_at(exported_caller->address_va);
    ASSERT_NE(caller, nullptr);

    const auto iat_read = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return caller->instruction_starts.contains(ref.source) && ref.target == external->iat_address &&
               ref.kind == ReferenceKind::data && ref.access == ReferenceAccess::read;
    });
    std::string diagnostics;
    for (const auto address : caller->instruction_starts) {
        const auto instruction = context.instructions().find(address);
        if (instruction != context.instructions().end()) {
            diagnostics += std::format(" instruction=0x{:X}/flow={}/asm={} ", address,
                                       static_cast<unsigned>(instruction->second.instruction.flow.kind),
                                       instruction->second.instruction.assembly);
        }
        for (const auto& reference : context.references()) {
            if (reference.source == address) {
                diagnostics += std::format(" ref=0x{:X}->0x{:X}/kind={}/access={} ", reference.source,
                                           reference.target, static_cast<unsigned>(reference.kind),
                                           static_cast<unsigned>(reference.access));
            }
        }
    }
    ASSERT_NE(iat_read, context.references().end()) << diagnostics;
    EXPECT_FALSE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == iat_read->source && ref.target == external->iat_address &&
               ref.kind == ReferenceKind::external;
    }));
    const auto fallthrough = std::find_if(context.references().begin(), context.references().end(), [&](const Reference& ref) {
        return ref.source == iat_read->source && ref.kind == ReferenceKind::fallthrough;
    });
    ASSERT_NE(fallthrough, context.references().end());
    EXPECT_TRUE(context.function_at(caller->entry)->body.contains(fallthrough->target));
}

/// Verifies the byte analyzer does not re-run solely because Function ID renames an already-scanned symbol.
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

    // Ghidra's byte analyzer is driven by newly initialized address ranges; changing a symbol name later does not
    // synthesize another byte-range callback. The matched oracle run has one initial memory-added invocation.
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
    EXPECT_TRUE(analyzer.descriptor().priority_reentry_triggers.empty());
    EXPECT_FALSE(context.function_at(late_named_entry)->no_return);
    EXPECT_TRUE(std::none_of(context.bookmarks().begin(), context.bookmarks().end(), [&](const Bookmark& bookmark) {
        return bookmark.address == late_named_entry && bookmark.category == "Non-Returning Function";
    }));
}

/// Verifies a late name mutation does not requeue Ghidra's address-set-driven Known byte analyzer.
TEST(AnalyzerPipelineTest, ManagerDoesNotRequeueKnownAnalyzerAfterLaterPriorityRename) {
    auto context = load_fixture("non_returning_functions_known");
    constexpr Address late_named_entry = 0x140001028;
    context.options().known_non_returning_functions = true;
    context.options().discovered_non_returning_functions = false;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_named_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(late_named_entry, "returning_control"));

    bool renamed{};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<KnownNoReturnFunctionsAnalyzer>());
    manager.register_analyzer(std::make_unique<LateKnownNameProducer>(late_named_entry, renamed));
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(renamed);
    ASSERT_NE(context.function_at(late_named_entry), nullptr);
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
