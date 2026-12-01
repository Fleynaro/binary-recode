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

/// Verifies ordinary external namespace changes do not schedule an analyzer that only scans executable memory.
TEST(DisassembleEntryPointsAnalyzerTest, TriggersOnlyOnMemoryChanges) {
    const auto descriptor = DisassembleEntryPointsAnalyzer{}.descriptor();

    EXPECT_EQ(descriptor.triggers, (std::set<EventKind>{EventKind::memory_added}));
}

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
    const std::size_t loader_data_count = context.data().size();
    // PE loading now defines headers, export strings, and runtime metadata before this synthetic memory callback.
    // Find a mapped byte outside all current Listing ownership so RecordingAnalyzer can add its one-byte test object.
    const auto is_unowned = [&context](Address address) {
        auto data = context.data().upper_bound(address);
        if (data != context.data().begin()) {
            --data;
            if (address >= data->first && address - data->first < data->second.size) {
                return false;
            }
        }
        auto instruction = context.instructions().upper_bound(address);
        if (instruction != context.instructions().begin()) {
            --instruction;
            if (address >= instruction->first &&
                address - instruction->first < instruction->second.instruction.length) {
                return false;
            }
        }
        if (context.function_containing(address) != nullptr || context.external_entries().contains(address) ||
            context.is_external_iat_address(address)) {
            return false;
        }
        return std::ranges::none_of(context.symbols(), [address](const SymbolRecord& symbol) {
            return symbol.address == address;
        });
    };
    std::optional<Address> scratch_address;
    for (const auto& region : context.image().memory_regions()) {
        // Keep fixture setup bounded while allowing loader-owned rows near the beginning of a region to be skipped.
        const Address search_size = std::min<Address>(region.size, 0x10000U);
        for (Address offset = 0U; offset < search_size; ++offset) {
            const Address candidate = region.start + offset;
            if (context.image().find_memory_region(candidate, 1U) && is_unowned(candidate)) {
                scratch_address = candidate;
                break;
            }
        }
        if (scratch_address) {
            break;
        }
    }
    ASSERT_TRUE(scratch_address.has_value()) << "Fixture must provide a mapped byte outside loader Listing ownership";
    std::vector<std::string> order;
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<RecordingAnalyzer>("late", 300, order));
    manager.register_analyzer(std::make_unique<RecordingAnalyzer>("early", 100, order, true));
    const auto result = manager.analyze(std::array<Address, 1>{*scratch_address});
    ASSERT_TRUE(result.completed);
    ASSERT_EQ(order.size(), 2U);
    EXPECT_EQ(order[0], "early");
    EXPECT_EQ(order[1], "late");
    // Loader-owned .pdata code units exist before analyzer scheduling and must not be mistaken for emitted data.
    EXPECT_EQ(context.data().size(), loader_data_count + 1U);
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
    const std::size_t loader_data_count = context.data().size();
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CancellingEmitter>());
    auto observer = std::make_unique<DataObserver>();
    auto* observer_state = observer.get();
    manager.register_analyzer(std::move(observer));

    const auto cancelled = manager.analyze(std::array<Address, 1>{0x140001000});
    ASSERT_TRUE(cancelled.cancelled);
    EXPECT_EQ(observer_state->calls, 0U);
    // Cancellation retains one committed test mutation alongside loader-owned metadata already present at startup.
    ASSERT_EQ(context.data().size(), loader_data_count + 1U);

    const auto resumed = manager.analyze(std::span<const Address>{});
    ASSERT_TRUE(resumed.completed);
    EXPECT_EQ(observer_state->calls, 0U);
    EXPECT_EQ(context.data().size(), loader_data_count + 1U);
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
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options() = {};
    context.options().seed_provider_functions = false;
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto removed_entry = find_export("branch_queue_entry");
    const auto surviving_entry = find_export("__security_check_cookie");
    ASSERT_NE(removed_entry, context.image().exported_symbols().end());
    ASSERT_NE(surviving_entry, context.image().exported_symbols().end());
    for (const auto* exported : {&*removed_entry, &*surviving_entry}) {
        ASSERT_GT(context.disassemble_flow(exported->address_va), 0U);
        ASSERT_TRUE(context.create_function(exported->address_va));
    }
    ASSERT_TRUE(context.remove_function(removed_entry->address_va));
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
    // This tiny PE keeps code-map entry flow separate from the exported entry labels under test.
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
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
    const auto branch_entry = std::find_if(context.image().exported_symbols().begin(),
                                           context.image().exported_symbols().end(),
                                           [](const pe::ExportedSymbol& symbol) {
                                               return symbol.name && *symbol.name == "branch_queue_entry";
                                           });
    ASSERT_NE(branch_entry, context.image().exported_symbols().end());
    EXPECT_TRUE(context.instructions().contains(branch_entry->address_va));
    ASSERT_FALSE(context.functions().empty());
    EXPECT_TRUE(std::ranges::all_of(context.functions(), [&context](const auto& item) {
        return context.external_entries().contains(item.first);
    }));
}

/// Verifies the disassembler attaches Ghidra's default write reference for an absolute memory operand.
TEST(AnalyzerPipelineTest, CreatesDefaultMemoryOperandReferencesDuringEntryPointDisassembly) {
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
    const auto write_reference = std::find_if(
        context.references().begin(), context.references().end(), [](const Reference& reference) {
            return reference.source == 0x140001000ULL && reference.target == 0x140003000ULL &&
                   reference.kind == ReferenceKind::data && reference.operand_index == 0U &&
                   reference.access == ReferenceAccess::write;
        });
    EXPECT_NE(write_reference, context.references().end())
        << "Ghidra's CodeManager creates the operand WRITE reference when EntryPointAnalyzer disassembles this store";
}

/// Verifies default references include absolute operands outside memory and a jump to its own fall-through.
TEST(AnalyzerPipelineTest, CreatesGhidraDefaultReferencesForUnmappedOperandsAndFallthroughJump) {
    auto context = load_fixture("disassemble_entry_points", "test_default_operand_references.exe");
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
    const auto has_reference = [&context](Address source, Address target, ReferenceKind kind,
                                          ReferenceAccess access) {
        return std::ranges::any_of(context.references(), [&](const Reference& reference) {
            return reference.source == source && reference.target == target && reference.kind == kind &&
                   reference.access == access;
        });
    };
    EXPECT_TRUE(has_reference(0x140001000ULL, 1U, ReferenceKind::data, ReferenceAccess::read))
        << "Ghidra retains the default memory reference even though address 1 is unmapped";
    EXPECT_TRUE(has_reference(0x140001008ULL, 0U, ReferenceKind::data, ReferenceAccess::read))
        << "Ghidra retains an absolute read reference to address 0";
    EXPECT_TRUE(has_reference(0x140001010ULL, 0U, ReferenceKind::data, ReferenceAccess::write))
        << "Ghidra retains an absolute write reference to address 0";
    EXPECT_TRUE(has_reference(0x14000101BULL, 0x14000101DULL, ReferenceKind::conditional_jump,
                              ReferenceAccess::unspecified))
        << "Ghidra preserves the conditional flow reference when its target equals fall-through";
    const auto prefetch = std::find_if(context.instructions().begin(), context.instructions().end(),
                                       [](const auto& entry) {
                                           const auto& instruction = entry.second.instruction;
                                           return instruction.mnemonic == "PREFETCHW" &&
                                                  !instruction.operands.empty() &&
                                                  instruction.operands.front().text.find("[0x140003000]") !=
                                                      std::string::npos;
                                       });
    ASSERT_NE(prefetch, context.instructions().end()) << "fixture must decode its RIP-relative PREFETCHW";
    ASSERT_FALSE(prefetch->second.instruction.operands.empty());
    const auto& prefetch_operand = prefetch->second.instruction.operands.front();
    std::string operand_details = "operand text=" + prefetch_operand.text +
                                  " kind=" + std::to_string(static_cast<int>(prefetch_operand.kind)) +
                                  " value=" + (prefetch_operand.value ? std::to_string(*prefetch_operand.value)
                                                                     : std::string("<none>"));
    for (const auto& object : prefetch_operand.objects) {
        operand_details += " object(kind=" + std::to_string(static_cast<int>(object.kind)) + ", value=" +
                           std::to_string(object.value) + ", address_scalar=" +
                           (object.address_scalar ? "true" : "false") + ")";
    }
    EXPECT_TRUE(has_reference(prefetch->first, 0x140003000ULL, ReferenceKind::data, ReferenceAccess::unspecified))
        << "Ghidra CodeManager creates the default data reference for a RIP-relative PREFETCHW operand; "
        << operand_details;
    std::string instruction_details;
    for (const auto& [instruction_address, record] : context.instructions()) {
        instruction_details += " " + std::to_string(instruction_address) + ":" + record.instruction.mnemonic;
        for (const auto& operand : record.instruction.operands) {
            instruction_details += " {" + operand.text + "}";
        }
    }
    const auto segment_relative = std::find_if(context.instructions().begin(), context.instructions().end(),
                                               [](const auto& entry) {
                                                   const auto& instruction = entry.second.instruction;
                                                   return instruction.mnemonic == "MOV" &&
                                                          !instruction.operands.empty() &&
                                                          instruction.operands.back().text.find("GS:") !=
                                                              std::string::npos;
                                               });
    ASSERT_NE(segment_relative, context.instructions().end()) << instruction_details;
    EXPECT_FALSE(has_reference(segment_relative->first, 0x58U, ReferenceKind::data,
                               ReferenceAccess::unspecified))
        << "GS:[0x58] is a thread-local segment offset, not a RAM reference to address 0x58";
}

/// Verifies all unowned decoded external entries are selected before the first function body is materialized.
TEST(AnalyzerPipelineTest, CreatesAdjacentExternalEntriesFromOneCandidateSnapshot) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto find_export = [&context](std::string_view name) {
        const auto symbol = std::find_if(context.image().exported_symbols().begin(),
                                         context.image().exported_symbols().end(),
                                         [name](const pe::ExportedSymbol& candidate) {
                                             return candidate.name && *candidate.name == name;
                                         });
        EXPECT_NE(symbol, context.image().exported_symbols().end()) << name;
        return symbol == context.image().exported_symbols().end() ? Address{} : symbol->address_va;
    };
    const Address preceding_entry = find_export("preceding_entry");
    const Address later_entry = find_export("later_entry");
    ASSERT_NE(preceding_entry, 0U);
    ASSERT_NE(later_entry, 0U);
    ASSERT_LT(preceding_entry, later_entry);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    const Function* preceding = context.function_at(preceding_entry);
    ASSERT_NE(preceding, nullptr);
    const Function* later = context.function_at(later_entry);
    ASSERT_NE(later, nullptr)
        << "the later export was eligible before the earlier function claimed its fall-through body";
    EXPECT_FALSE(std::ranges::any_of(preceding->body_ranges,
                                     [later_entry](const AddressRange& range) { return range.contains(later_entry); }));
}

/// Verifies entry-point analysis leaves an unseeded executable NOP prefix undecoded before a later shared-return callback.
TEST(AnalyzerPipelineTest, DoesNotDecodeUnseededSharedReturnTargetPrefix) {
    auto context = load_fixture("shared_return_calls");
    constexpr Address target = 0x140002010ULL;
    constexpr Address prefix_start = target - 16U;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(context.instructions().contains(target));
    EXPECT_FALSE(context.instructions().contains(prefix_start));
    EXPECT_FALSE(context.instructions().contains(target - 1U))
        << "The unseeded NOP prefix must not manufacture a Ghidra fall-from edge before Shared Return runs";
}
/// Verifies an external-entry event disassembles its address and creates the function Ghidra's analyzer publishes.
TEST(AnalyzerPipelineTest, CreatesFunctionForDecodedExternalEntryEvent) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto exported_entry = std::find_if(context.image().exported_symbols().begin(),
                                             context.image().exported_symbols().end(),
                                             [](const pe::ExportedSymbol& symbol) {
                                                 return symbol.name && *symbol.name == "branch_queue_entry";
                                             });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());
    const Address entry = exported_entry->address_va;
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

/// Verifies the PE CodeMap entry is decoded before an ordinary external-entry seed, as in Ghidra's first phase.
TEST(AnalyzerPipelineTest, DecodesPeCodeMapEntryBeforeOrdinaryEntrySeeds) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    const auto code_map_entry = context.image().entry_point_va();
    ASSERT_TRUE(code_map_entry.has_value());
    ASSERT_TRUE(context.can_disassemble_entry_seed(*code_map_entry));

    const auto ordinary_seed = std::find_if(
        context.external_entries().begin(), context.external_entries().end(), [&context, code_map_entry](Address entry) {
            return entry != *code_map_entry && context.image().is_executable(entry);
        });
    ASSERT_NE(ordinary_seed, context.external_entries().end())
        << "The fixture needs an executable external entry distinct from the PE image entry point";

    std::optional<Address> first_decoded_address;
    context.set_event_observer([&first_decoded_address](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (!first_decoded_address && mutation.kind == EventKind::code_added) {
            first_decoded_address = mutation.address;
        }
    });

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::external_entry_added, .addresses = {*ordinary_seed}}};
    analyzer.analyze(context, events, cancellation);

    ASSERT_TRUE(first_decoded_address.has_value());
    EXPECT_EQ(*first_decoded_address, *code_map_entry)
        << "EntryPointAnalyzer disassembles PE CODE_MAP_NAME markers before ordinary symbol seeds";
    EXPECT_TRUE(context.instructions().contains(*ordinary_seed));
}

/// Verifies Ghidra's one-external-entry fast path skips suspect validation but still submits an already-defined
/// entry to the doNow disassembly callback for its owned-function rejection decision.
TEST(AnalyzerPipelineTest, MatchesSingleExternalEntryDoNowFastPathTrace) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) {
            return symbol.name && *symbol.name == "branch_queue_entry";
        });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    const Address entry = exported->address_va;
    ASSERT_TRUE(context.external_entries().contains(entry));
    ASSERT_TRUE(context.create_function_placeholder(entry, "predecoded_external"));

    struct CandidateDecision final {
        std::string outcome;
        std::string reason;
        std::string phase;
    };
    std::vector<CandidateDecision> candidate_decisions;
    auto previous_candidate_handler = context.exchange_function_candidate_decision_facts_handler(
        [&candidate_decisions, entry](Address address, std::string_view producer, std::string_view outcome,
                                      std::string_view reason, std::optional<Address>,
                                      const FunctionCandidateDecisionFacts& facts) {
            if (address != entry || producer != "Disassemble Entry Points") {
                return;
            }
            const auto phase = facts.find("phase");
            candidate_decisions.push_back(CandidateDecision{
                std::string{outcome}, std::string{reason}, phase == facts.end() ? std::string{} : phase->second});
        });
    std::vector<std::pair<std::string, std::string>> seed_decisions;
    auto previous_seed_handler = context.exchange_entry_point_seed_decision_handler(
        [&seed_decisions, entry](Address address, std::string_view stage, std::string_view outcome,
                                 std::string_view reason, const FunctionCandidateDecisionFacts&) {
            if (address == entry) {
                seed_decisions.emplace_back(std::string{stage}, std::string{reason});
                static_cast<void>(outcome);
            }
        });

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {entry},
                                          .memory_ranges = {{entry, entry}}}};
    analyzer.analyze(context, events, cancellation);
    static_cast<void>(context.exchange_function_candidate_decision_facts_handler(
        std::move(previous_candidate_handler)));
    static_cast<void>(context.exchange_entry_point_seed_decision_handler(std::move(previous_seed_handler)));

    EXPECT_TRUE(context.instructions().contains(entry));
    EXPECT_EQ(std::ranges::count_if(seed_decisions, [](const auto& decision) {
                  return decision.first == "validation";
              }), 0)
        << "Ghidra's single external entry fast path bypasses moveSuspectSymbolsToDoLaterSet()";
    EXPECT_TRUE(std::ranges::any_of(seed_decisions, [](const auto& decision) {
        return decision.first == "discovery" && decision.second == "code_label_in_new_memory";
    }));
    EXPECT_TRUE(std::ranges::any_of(candidate_decisions, [](const CandidateDecision& decision) {
        return decision.phase == "do_now" && decision.outcome == "rejected" &&
               decision.reason == "entry_already_owned_by_function";
    })) << ::testing::PrintToString(candidate_decisions);
}

/// Verifies Ghidra skips an external code label already decoded during placeholder handling.
TEST(AnalyzerPipelineTest, DoesNotPromoteAnExternalEntryAlreadyDecodedBeforeItsSeedPass) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;
    constexpr Address entry = 0x140001000ULL;
    ASSERT_TRUE(context.external_entries().contains(entry));
    ASSERT_EQ(context.function_at(entry), nullptr);

    // EntryPointAnalyzer.findDummyFunctions() runs before code-label seed collection. When that phase has already
    // defined an instruction at an export label, moveSuspectSymbolsToDoLaterSet removes it from doNowSet rather than
    // promoting the label into a function during Disassemble Entry Points.
    ASSERT_GT(context.disassemble_flow(entry), 0U);
    ASSERT_TRUE(context.instructions().contains(entry));
    ASSERT_EQ(context.function_at(entry), nullptr);

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::external_entry_added, .addresses = {entry}}};
    analyzer.analyze(context, events, cancellation);

    EXPECT_EQ(context.function_at(entry), nullptr);
}

/// Verifies decode tracing preserves Ghidra's reparse when a later phase reaches existing code mid-block.
TEST(AnalyzerPipelineTest, MatchesGhidraReparseAcrossCodeMapAndPlaceholderPhases) {
    auto context = load_fixture("disassemble_entry_points", "test_placeholder_seed_batch_order.exe");
    context.options().seed_provider_functions = false;
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto branch_seed = find_export("fixture_branch_seed");
    const auto fallthrough_seed = find_export("fixture_fallthrough_seed");
    ASSERT_NE(branch_seed, context.image().exported_symbols().end());
    ASSERT_NE(fallthrough_seed, context.image().exported_symbols().end());
    ASSERT_LT(branch_seed->address_va, fallthrough_seed->address_va);

    // Ghidra's findDummyFunctions() observes these one-byte bodies before either entry has code, then submits the
    // complete set to one doDisassembly() call. Keep the initial Listing state equivalent on the native side.
    ASSERT_TRUE(context.create_function_placeholder(branch_seed->address_va, "fixture_branch_placeholder"));
    ASSERT_TRUE(context.create_function_placeholder(fallthrough_seed->address_va,
                                                    "fixture_fallthrough_placeholder"));
    ASSERT_FALSE(context.instructions().contains(branch_seed->address_va));
    ASSERT_FALSE(context.instructions().contains(fallthrough_seed->address_va));

    std::vector<Address> decoded_instruction_order;
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(
        [&decoded_instruction_order](Address address, std::uint32_t) {
            decoded_instruction_order.push_back(address);
        }));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());

    // Ghidra's code-map phase reaches shared_target from the branch seed. Its later placeholder phase starts at the
    // second export and parses through that already-defined instruction as part of the new fall-through block.
    const Address shared_target = fallthrough_seed->address_va + 3U;
    ASSERT_TRUE(context.instructions().contains(shared_target));
    const std::vector<Address> expected_instruction_order{
        branch_seed->address_va,
        branch_seed->address_va + 3U,
        branch_seed->address_va + 5U,
        shared_target,
        fallthrough_seed->address_va,
        shared_target,
    };
    EXPECT_EQ(decoded_instruction_order, expected_instruction_order)
        << "Ghidra parses the shared instruction once in code_map and again inside the later placeholder block";
}

/// Verifies each Ghidra AddressSet seed gets its own queue even when seeds share one analyzer phase.
TEST(AnalyzerPipelineTest, MatchesGhidraReparseBetweenSeedsInOnePlaceholderPhase) {
    auto context = load_fixture("disassemble_entry_points", "test_placeholder_same_phase_batch.exe");
    context.options().seed_provider_functions = false;
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto branch_seed = find_export("fixture_branch_seed");
    const auto fallthrough_seed = find_export("fixture_fallthrough_seed");
    ASSERT_NE(branch_seed, context.image().exported_symbols().end());
    ASSERT_NE(fallthrough_seed, context.image().exported_symbols().end());
    ASSERT_TRUE(context.create_function_placeholder(branch_seed->address_va, "fixture_branch_placeholder"));
    ASSERT_TRUE(context.create_function_placeholder(fallthrough_seed->address_va,
                                                    "fixture_fallthrough_placeholder"));

    std::vector<Address> decoded_instruction_order;
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(
        [&decoded_instruction_order](Address address, std::uint32_t) {
            decoded_instruction_order.push_back(address);
        }));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());

    // Ghidra's outer AddressSet loop creates a DisassemblerQueue for each undefined seed. The second seed's
    // fall-through block therefore parses the existing shared target again, even though both seeds belong to the
    // same placeholder doDisassembly() call.
    const std::vector<Address> expected_instruction_order{
        0x140001000ULL,
        0x140001001ULL,
        0x140001004ULL,
        0x140001006ULL,
        0x14000100AULL,
        0x140001007ULL,
        0x14000100AULL,
    };
    EXPECT_EQ(decoded_instruction_order, expected_instruction_order)
        << "Expected Ghidra's same-phase per-seed queue and existing-instruction continuation behavior";
}

/// Verifies an existing instruction is not reparsed when a later seed reaches it as a queued block start.
TEST(AnalyzerPipelineTest, MatchesGhidraSkipForExistingPlaceholderBranchTarget) {
    auto context = load_fixture("disassemble_entry_points", "test_placeholder_branch_to_existing_target.exe");
    context.options().seed_provider_functions = false;
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto branch_seed = find_export("fixture_branch_seed");
    const auto fallthrough_seed = find_export("fixture_fallthrough_seed");
    ASSERT_NE(branch_seed, context.image().exported_symbols().end());
    ASSERT_NE(fallthrough_seed, context.image().exported_symbols().end());
    ASSERT_TRUE(context.create_function_placeholder(branch_seed->address_va, "fixture_branch_placeholder"));
    ASSERT_TRUE(context.create_function_placeholder(fallthrough_seed->address_va,
                                                    "fixture_fallthrough_placeholder"));

    std::vector<Address> decoded_instruction_order;
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(
        [&decoded_instruction_order](Address address, std::uint32_t) {
            decoded_instruction_order.push_back(address);
        }));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());

    const Address existing_target = branch_seed->address_va + 4U;
    EXPECT_EQ(fallthrough_seed->address_va, branch_seed->address_va + 2U);
    EXPECT_EQ(decoded_instruction_order,
              (std::vector<Address>{0x140001000ULL, branch_seed->address_va, existing_target,
                                    fallthrough_seed->address_va}))
        << "Ghidra skips an existing Listing instruction when it is reached as a new branch block start";
}

/// Verifies a non-empty fall-through block reparses committed instructions even within one Ghidra flow walk.
TEST(AnalyzerPipelineTest, MatchesGhidraReparseAfterInstructionSetBoundary) {
    auto context = load_fixture("disassemble_entry_points",
                                "test_fallthrough_revisits_instruction_after_set_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto entry = std::find_if(context.image().exported_symbols().begin(),
                                    context.image().exported_symbols().end(), [](const pe::ExportedSymbol& symbol) {
                                        return symbol.name && *symbol.name == "fixture_entry";
                                    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    std::vector<Address> decoded_instruction_order;
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(
        [&decoded_instruction_order](Address address, std::uint32_t) {
            decoded_instruction_order.push_back(address);
        }));

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());

    const Address shared_target = entry->address_va + 5U;
    ASSERT_EQ(decoded_instruction_order.size(), 4096U)
        << "Ghidra parses the already-committed fall-through run again from the back-edge block";
    EXPECT_EQ(decoded_instruction_order.front(), entry->address_va);
    EXPECT_EQ(decoded_instruction_order[1], shared_target);
    EXPECT_EQ(decoded_instruction_order[2055], shared_target);
}

/// Verifies the decoded export flow promotes a valid external function with its imported symbol name.
TEST(AnalyzerPipelineTest, PreservesExportNameOnPromotedExternalEntry) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) {
            return symbol.name && *symbol.name == "branch_queue_entry";
        });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    ASSERT_EQ(context.function_at(exported->address_va), nullptr);
    const auto named_functions_before = context.artifact_statistics().named_functions;

    std::vector<std::string> candidate_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> owner) {
            candidate_decisions.push_back(std::format(
                "address=0x{:X} producer={} outcome={} reason={} owner={}", address, producer, outcome, reason,
                owner ? std::format("0x{:X}", *owner) : "none"));
        });

    std::size_t function_added_with_imported_name{};
    std::size_t late_function_name_mutations{};
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (mutation.address != exported->address_va) {
            return;
        }
        if (mutation.kind == EventKind::function_added) {
            const Function* function = observed.function_at(exported->address_va);
            ASSERT_NE(function, nullptr);
            EXPECT_EQ(function->name, "branch_queue_entry");
            EXPECT_EQ(function->name_source, SymbolSource::imported);
            ++function_added_with_imported_name;
        } else if (mutation.kind == EventKind::function_name_changed) {
            ++late_function_name_mutations;
        }
    });

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {exported->address_va},
                                          .memory_ranges = {{exported->address_va, exported->address_va}}}};
    analyzer.analyze(context, events, cancellation);

    const Function* function = context.function_at(exported->address_va);
    ASSERT_NE(function, nullptr) << "decoded=" << context.instructions().contains(exported->address_va)
                                 << "; candidate decisions=" << ::testing::PrintToString(candidate_decisions);
    EXPECT_EQ(function->name, "branch_queue_entry");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
    EXPECT_EQ(function_added_with_imported_name, 1U);
    EXPECT_EQ(late_function_name_mutations, 0U);
    const auto image_entry = context.image().entry_point_va();
    ASSERT_TRUE(image_entry.has_value());
    ASSERT_NE(context.function_at(*image_entry), nullptr);
    EXPECT_EQ(context.function_at(*image_entry)->name, "fixture_entry");
    EXPECT_EQ(context.artifact_statistics().named_functions, named_functions_before + 2U)
        << "Ghidra's code-map phase creates fixture_entry before the requested branch_queue_entry seed";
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

/// Verifies Ghidra's ordered branch queue prefers the lower branch destination within a split control-flow fixture.
TEST(AnalysisContextTest, ProcessesQueuedBranchDestinationsInAddressOrder) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    const auto exported_entry = std::find_if(context.image().exported_symbols().begin(),
                                             context.image().exported_symbols().end(),
                                             [](const pe::ExportedSymbol& symbol) {
                                                 return symbol.name && *symbol.name == "branch_queue_entry";
                                             });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());

    std::vector<Address> decode_order;
    const auto decoded = context.disassemble_flow(
        exported_entry->address_va, nullptr, {}, [&decode_order](Address address, std::uint64_t) {
            decode_order.push_back(address);
        });
    ASSERT_GT(decoded, 0U);

    std::vector<Address> call_sites_to_shared_target;
    for (const Address address : decode_order) {
        const auto instruction = context.instructions().find(address);
        ASSERT_NE(instruction, context.instructions().end());
        const auto& flow = instruction->second.instruction.flow;
        if (flow.kind == sleigh_runtime::FlowKind::call && flow.target) {
            call_sites_to_shared_target.push_back(address);
        }
    }
    ASSERT_EQ(call_sites_to_shared_target.size(), 2U);
    EXPECT_LT(call_sites_to_shared_target[0], call_sites_to_shared_target[1])
        << "Ghidra's DisassemblerQueue orders pending branch destinations before adding the call references";
}

/// Verifies Ghidra commits call references in InstructionSet block order after decoding the higher branch first.
TEST(AnalysisContextTest, CommitsCallReferencesInGhidraInstructionSetOrder) {
    auto context = load_fixture("disassemble_entry_points", "test_call_fallthrough_commit_order.exe");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto entry = find_export("fixture_entry");
    const auto target = find_export("discovered_target");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    std::vector<Address> committed_call_sources;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::reference_added && mutation.reference_target == target->address_va &&
            mutation.reference_kind == ReferenceKind::unconditional_call) {
            committed_call_sources.push_back(mutation.address);
        }
    });
    std::vector<Address> decoded_addresses;
    auto previous_decode_observer = context.exchange_disassembly_instruction_trace_handler(
        [&decoded_addresses](Address address, std::uint32_t) { decoded_addresses.push_back(address); });
    const std::size_t decoded = context.disassemble_flow(entry->address_va);
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(std::move(previous_decode_observer)));

    std::vector<Address> decode_call_sources;
    for (const Address address : decoded_addresses) {
        const auto instruction = context.instructions().find(address);
        if (instruction != context.instructions().end() &&
            instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::call &&
            instruction->second.instruction.flow.target &&
            instruction->second.instruction.flow.target->offset == target->address_va) {
            decode_call_sources.push_back(address);
        }
    }

    ASSERT_GT(decoded, 0U);
    ASSERT_EQ(committed_call_sources.size(), 2U);
    ASSERT_EQ(decode_call_sources.size(), 2U);
    EXPECT_GT(decode_call_sources.front(), decode_call_sources.back())
        << "Ghidra decodes the high branch call first before committing the parsed InstructionSet";
    EXPECT_LT(committed_call_sources.front(), committed_call_sources.back())
        << "CodeManager.addInstructions commits the lower call block first, matching InstructionSet.BlockIterator";
}

/// Verifies bounded 2048-instruction commits preserve Ghidra call-reference ordering across set boundaries.
TEST(AnalysisContextTest, CommitsCallReferencesInGhidraOrderAcrossInstructionSetBoundary) {
    auto context = load_fixture("disassemble_entry_points", "test_call_commit_instruction_set_boundary.exe");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) {
                                return symbol.name && *symbol.name == name;
                            });
    };
    const auto entry = find_export("fixture_entry");
    const auto target = find_export("discovered_target");
    ASSERT_NE(entry, context.image().exported_symbols().end());
    ASSERT_NE(target, context.image().exported_symbols().end());

    std::vector<Address> committed_call_sources;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::reference_added && mutation.reference_target == target->address_va &&
            mutation.reference_kind == ReferenceKind::unconditional_call) {
            committed_call_sources.push_back(mutation.address);
        }
    });
    std::vector<Address> decoded_addresses;
    auto previous_decode_observer = context.exchange_disassembly_instruction_trace_handler(
        [&decoded_addresses](Address address, std::uint32_t) { decoded_addresses.push_back(address); });
    const std::size_t decoded = context.disassemble_flow(entry->address_va);
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(std::move(previous_decode_observer)));

    std::vector<Address> decode_call_sources;
    for (const Address address : decoded_addresses) {
        const auto instruction = context.instructions().find(address);
        if (instruction != context.instructions().end() &&
            instruction->second.instruction.flow.kind == sleigh_runtime::FlowKind::call &&
            instruction->second.instruction.flow.target &&
            instruction->second.instruction.flow.target->offset == target->address_va) {
            decode_call_sources.push_back(address);
        }
    }

    ASSERT_GT(decoded, 2048U);
    ASSERT_EQ(committed_call_sources.size(), 2U);
    ASSERT_EQ(decode_call_sources.size(), 2U);
    EXPECT_LT(decode_call_sources.front(), decode_call_sources.back())
        << "the low call belongs to the seed block, before its long continuation reaches the set limit";
    EXPECT_LT(committed_call_sources.front(), committed_call_sources.back())
        << "each set is committed in Ghidra's block order, even when the first set reaches its size limit";
}

/// Verifies a branch carried over from the preceding InstructionSet beats a new branch in the current set.
TEST(AnalysisContextTest, PriorInstructionSetBranchPrecedesCurrentSetBranch) {
    auto context = load_fixture("disassemble_entry_points",
                                "test_priority_branch_over_current_branch_after_set_boundary.exe");
    const auto entry = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                    [](const pe::ExportedSymbol& symbol) {
                                        return symbol.name && *symbol.name == "fixture_entry";
                                    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    // The entry contains 2047 three-byte INC instructions; the conditional branch is instruction 2048 and
    // therefore leaves its target in Ghidra's priority queue when the InstructionSet cap is reached.
    const Address prior_branch_address = entry->address_va + 2047U * 3U;
    const auto prior_branch = context.decode(prior_branch_address);
    ASSERT_TRUE(prior_branch.has_value()) << prior_branch.error().message;
    ASSERT_EQ(prior_branch->flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(prior_branch->flow.target.has_value());

    const Address current_branch_address = prior_branch_address + prior_branch->length;
    const auto current_branch = context.decode(current_branch_address);
    ASSERT_TRUE(current_branch.has_value()) << current_branch.error().message;
    ASSERT_EQ(current_branch->flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(current_branch->flow.target.has_value());
    ASSERT_LT(current_branch->flow.target->offset, prior_branch->flow.target->offset)
        << "the current-set target is lower so address sorting alone would incorrectly choose it first";

    std::vector<Address> decoded_addresses;
    auto previous_trace_handler = context.exchange_disassembly_instruction_trace_handler(
        [&decoded_addresses](Address address, std::uint32_t) { decoded_addresses.push_back(address); });
    const std::size_t decoded = context.disassemble_flow(entry->address_va);
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(std::move(previous_trace_handler)));
    ASSERT_GT(decoded, 0U);

    const auto prior_target = std::find(decoded_addresses.begin(), decoded_addresses.end(),
                                        prior_branch->flow.target->offset);
    const auto current_target = std::find(decoded_addresses.begin(), decoded_addresses.end(),
                                          current_branch->flow.target->offset);
    ASSERT_NE(prior_target, decoded_addresses.end());
    ASSERT_NE(current_target, decoded_addresses.end());
    const auto prior_target_index = std::distance(decoded_addresses.begin(), prior_target);
    const auto current_target_index = std::distance(decoded_addresses.begin(), current_target);
    EXPECT_LT(prior_target_index, current_target_index)
        << "Ghidra drains an older priorityQueue flow before a newly discovered currentBranchQueue flow; "
        << "prior target index=" << prior_target_index << " current target index=" << current_target_index;
}

/// Negative control: a forward branch target decoded by linear fall-through is not decoded a second time by Ghidra.
TEST(AnalysisContextTest, DoesNotDuplicateForwardBranchTargetAfterFallthrough) {
    auto context = load_fixture("disassemble_entry_points", "test_forward_branch_revisits_fallthrough.exe");
    const auto entry = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                    [](const pe::ExportedSymbol& symbol) {
                                        return symbol.name && *symbol.name == "fixture_entry";
                                    });
    ASSERT_NE(entry, context.image().exported_symbols().end());

    std::vector<Address> decoded_addresses;
    auto previous_decode_observer = context.exchange_disassembly_instruction_trace_handler(
        [&decoded_addresses](Address address, std::uint32_t) { decoded_addresses.push_back(address); });
    const std::size_t decoded = context.disassemble_flow(entry->address_va);
    static_cast<void>(context.exchange_disassembly_instruction_trace_handler(std::move(previous_decode_observer)));

    ASSERT_GT(decoded, 0U);
    const auto branch = context.instructions().find(entry->address_va + 3U);
    ASSERT_NE(branch, context.instructions().end());
    ASSERT_EQ(branch->second.instruction.flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(branch->second.instruction.flow.target);
    const Address branch_target = branch->second.instruction.flow.target->offset;

    EXPECT_EQ(decoded_addresses,
              (std::vector<Address>{entry->address_va, entry->address_va + 3U, entry->address_va + 5U,
                                    branch_target}))
        << "Ghidra follows the linear block first and does not decode this forward target twice";
}

/// Verifies bulk memory coverage discovers an export omitted from the event's point seeds and promotes its function.
TEST(AnalyzerPipelineTest, CreatesFunctionsForExternalEntriesInsideAddedMemoryRange) {
    auto context = load_fixture("disassemble_entry_points", "test_external_entry_boundary.exe");
    context.options().seed_provider_functions = false;
    const auto exported_entry = std::find_if(context.image().exported_symbols().begin(),
                                             context.image().exported_symbols().end(),
                                             [](const pe::ExportedSymbol& symbol) {
                                                 return symbol.name && *symbol.name == "branch_queue_entry";
                                             });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());
    const Address entry = exported_entry->address_va;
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

/// Verifies an EXTERNAL AddressSet range boundary is not treated as a local PE code seed.
TEST(AnalyzerPipelineTest, IgnoresExternalMemoryRangeAnchorAsCodeSeed) {
    auto context = load_fixture("disassemble_entry_points");
    context.options().seed_provider_functions = false;

    std::vector<Address> candidate_entries;
    context.set_function_candidate_decision_handler(
        [&candidate_entries](Address entry, std::string_view, std::string_view, std::string_view,
                             std::optional<Address>) { candidate_entries.push_back(entry); });

    DisassembleEntryPointsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {0x0U},
                                          .external_memory_ranges = {{0x0U, 0xFFFFFFFFU}}}};
    analyzer.analyze(context, events, cancellation);

    EXPECT_EQ(std::ranges::find(candidate_entries, Address{0U}), candidate_entries.end());
    EXPECT_FALSE(context.instructions().contains(0x0U));
}

/// Verifies the image entry point uses Ghidra's external-entry symbol classification in candidate diagnostics.
TEST(AnalyzerPipelineTest, ClassifiesOwnedImageEntryAsExternalLikeGhidra) {
    auto context = load_fixture("disassemble_entry_points");
    const auto image_entry = context.image().entry_point_va();
    ASSERT_TRUE(image_entry.has_value());
    ASSERT_FALSE(context.external_entries().contains(*image_entry))
        << "the fixture entry is not a PE export; Ghidra nevertheless marks the primary image-entry symbol external";
    ASSERT_TRUE(context.create_function_placeholder(*image_entry, "entry"))
        << "Ghidra's oracle has an existing function at the image entry before D.E.P.; seed the same owner here";
    ASSERT_NE(context.function_containing(*image_entry), nullptr);

    struct CandidateDecision {
        std::string outcome;
        std::string reason;
    };
    std::vector<CandidateDecision> image_entry_decisions;
    context.set_function_candidate_decision_handler(
        [image_entry, &image_entry_decisions](Address address, std::string_view producer, std::string_view outcome,
                                              std::string_view reason, std::optional<Address>) {
            if (address == *image_entry && producer == "Disassemble Entry Points") {
                image_entry_decisions.push_back(CandidateDecision{std::string{outcome}, std::string{reason}});
            }
        });

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_FALSE(image_entry_decisions.empty());
    EXPECT_EQ(image_entry_decisions.front().outcome, "rejected");
    EXPECT_EQ(image_entry_decisions.front().reason, "entry_already_owned_by_function");
}

/// Verifies a disconnected PE provider entry is promoted from its one-byte loader placeholder after its code is
/// decoded; Ghidra's fixture oracle identifies memset_repstos as an unreferenced 16-byte function with a REP loop.
TEST(AnalyzerPipelineTest, RepairsUnreferencedProviderPlaceholderAfterDisassembly) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);

    AnalysisContext context{std::move(*image), "x86-64.sla"};
    const auto entry_value = find_pdb_function_address(context, "memset_repstos");
    ASSERT_TRUE(entry_value.has_value());
    const Address entry = *entry_value;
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

/// Verifies CFG-cache refreshes are not reported as Listing-body repairs when Ghidra's fixupFunctionBody would no-op.
TEST(AnalyzerPipelineTest, ReportsUnchangedProviderPlaceholderBodyAsUnrepaired) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);

    AnalysisContext context{std::move(*image), "x86-64.sla"};
    const auto nlg_dispatch = find_pdb_function_address(context, "__NLG_Dispatch2");
    const auto nlg_notify = find_pdb_function_address(context, "__NLG_Return2");
    ASSERT_TRUE(nlg_dispatch.has_value());
    ASSERT_TRUE(nlg_notify.has_value());
    const std::array<Address, 2> entries{*nlg_dispatch, *nlg_notify};
    for (const Address entry : entries) {
        const auto runtime = std::find_if(context.image().exception_functions().begin(),
                                          context.image().exception_functions().end(),
                                          [entry](const pe::RuntimeFunction& function) {
                                              return function.begin_va == entry;
                                          });
        ASSERT_NE(runtime, context.image().exception_functions().end());
        EXPECT_FALSE(context.instructions().contains(entry));
    }

    std::map<Address, std::pair<std::string, std::string>> placeholder_decisions;
    context.set_function_candidate_decision_handler(
        [&placeholder_decisions, &entries](Address entry, std::string_view, std::string_view outcome, std::string_view reason,
                                 std::optional<Address>) {
            if (std::ranges::find(entries, entry) != entries.end()) {
                placeholder_decisions[entry] = {std::string{outcome}, std::string{reason}};
            }
        });

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_EQ(placeholder_decisions.size(), entries.size());
    for (const Address entry : entries) {
        EXPECT_EQ(placeholder_decisions.at(entry),
                  (std::pair<std::string, std::string>{"rejected", "provider_placeholder_body_rebuild_failed"}));
        ASSERT_EQ(context.functions().at(entry).body_ranges, (std::vector<AddressRange>{{entry, entry}}));
    }
}

/// Verifies EntryPointAnalyzer follows an unowned cold block beyond a provider row while retaining the unwind end as
/// metadata; PE unwind bounds do not cap a function's reachable body.
TEST(AnalyzerPipelineTest, FollowsUnownedColdBlockBeyondProviderRow) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_root, context.image().exported_symbols().end());
    const Address entry = exported_root->address_va;
    const auto runtime_row = std::find_if(context.image().exception_functions().begin(),
                                          context.image().exception_functions().end(),
                                          [entry](const pe::RuntimeFunction& row) { return row.begin_va == entry; });
    ASSERT_NE(runtime_row, context.image().exception_functions().end());
    ASSERT_GT(runtime_row->end_va, entry);

    const AddressRange provider_body{entry, runtime_row->end_va - 1U};
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    ASSERT_TRUE(result.errors.empty());
    ASSERT_TRUE(context.instructions().contains(entry));
    const auto jump = context.instructions().find(entry + 2U);
    ASSERT_NE(jump, context.instructions().end());
    ASSERT_TRUE(jump->second.instruction.flow.target.has_value());
    const Address cold_entry = jump->second.instruction.flow.target->offset;
    ASSERT_GT(cold_entry, provider_body.end);
    EXPECT_TRUE(context.instructions().contains(cold_entry));

    const Function* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    ASSERT_TRUE(function->provider_end.has_value());
    EXPECT_EQ(*function->provider_end, provider_body.end);
    EXPECT_EQ(function->body_ranges,
              (std::vector<AddressRange>{{entry, provider_body.end}, {cold_entry, cold_entry + 3U}}));
    const auto decoded_provider_starts = static_cast<std::size_t>(std::ranges::count_if(
        context.instructions(), [provider_body](const auto& item) { return provider_body.contains(item.first); }));
    EXPECT_EQ(function->instruction_starts.size(), decoded_provider_starts + 2U);
    EXPECT_TRUE(function->instruction_starts.contains(cold_entry));
}

/// Verifies PE unwind metadata remains provisional ownership so an independent exported entry inside the row can be
/// promoted after its instruction is decoded, as Ghidra's one-byte loader functions permit.
TEST(AnalyzerPipelineTest, PromotesExternalEntryInsideProviderRuntimeRow) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_root, context.image().exported_symbols().end());
    const Address root = exported_root->address_va;
    const auto runtime_row = std::find_if(context.image().exception_functions().begin(),
                                          context.image().exception_functions().end(),
                                          [root](const pe::RuntimeFunction& row) { return row.begin_va == root; });
    ASSERT_NE(runtime_row, context.image().exception_functions().end());
    ASSERT_GT(runtime_row->end_va, root + 2U);

    // The direct jump is a valid independent entry located inside the root's unwind row; a prefilled provider range
    // would incorrectly make the root own it before EntryPointAnalyzer applies export discovery.
    const Address secondary_entry = root + 2U;
    ASSERT_TRUE(context.add_external_entry(secondary_entry));
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(context.instructions().contains(secondary_entry));
    EXPECT_NE(context.function_at(secondary_entry), nullptr);
}

/// Verifies a provider-backed source cannot absorb a reached cold block owned by another provider row when that block
/// is not itself the owner's entry. The owner must retain the cold instructions after entry-point repair.
TEST(AnalyzerPipelineTest, KeepsColdBlockWithItsProviderOwner) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto source_symbol = find_export("provider_overlap_source");
    const auto owner_symbol = find_export("provider_overlap_owner");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address source_entry = source_symbol->address_va;
    const Address owner_entry = owner_symbol->address_va;
    ASSERT_LT(source_entry, owner_entry);

    const auto source_jump = context.decode(source_entry + 2U);
    ASSERT_TRUE(source_jump.has_value()) << source_jump.error().message;
    ASSERT_TRUE(source_jump->flow.target.has_value());
    const Address cold_entry = source_jump->flow.target->offset;
    const auto owner_row = std::find_if(context.image().exception_functions().begin(),
                                        context.image().exception_functions().end(),
                                        [owner_entry](const pe::RuntimeFunction& row) {
                                            return row.begin_va == owner_entry;
                                        });
    ASSERT_NE(owner_row, context.image().exception_functions().end());
    ASSERT_GT(owner_row->end_va, cold_entry);
    EXPECT_NE(cold_entry, owner_entry);

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    const Function* source = context.function_at(source_entry);
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(source, nullptr);
    ASSERT_NE(owner, nullptr);
    EXPECT_FALSE(source->instruction_starts.contains(cold_entry));
    EXPECT_TRUE(owner->instruction_starts.contains(cold_entry));
}

/// Verifies a flow walk can enter another provider row before final overlap reconciliation assigns a single owner.
/// The observed intermediate body distinguishes Ghidra's symbol-entry boundary from a PE interval hard stop.
TEST(AnalyzerPipelineTest, FollowsIntoProviderRowBeforeReconcilingBodyOwnership) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto source_symbol = find_export("provider_overlap_source");
    const auto owner_symbol = find_export("provider_overlap_owner");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address source_entry = source_symbol->address_va;
    const Address owner_entry = owner_symbol->address_va;
    ASSERT_LT(source_entry, owner_entry);
    const auto source_jump = context.decode(source_entry + 2U);
    ASSERT_TRUE(source_jump.has_value()) << source_jump.error().message;
    ASSERT_TRUE(source_jump->flow.target.has_value());
    const Address cold_entry = source_jump->flow.target->offset;
    const auto owner_row = std::find_if(context.image().exception_functions().begin(),
                                        context.image().exception_functions().end(),
                                        [owner_entry](const pe::RuntimeFunction& row) {
                                            return row.begin_va == owner_entry;
                                        });
    ASSERT_NE(owner_row, context.image().exception_functions().end());
    ASSERT_GT(owner_row->end_va, cold_entry);

    ASSERT_TRUE(context.create_function_placeholder(source_entry));
    ASSERT_TRUE(context.create_function_placeholder(owner_entry));
    std::vector<std::vector<AddressRange>> source_body_snapshots;
    context.set_event_observer([&](const AnalysisContext& observed, const AnalysisMutation& mutation) {
        if (mutation.kind != EventKind::function_body_changed || mutation.address != source_entry) {
            return;
        }
        const Function* source = observed.function_at(source_entry);
        if (source != nullptr) {
            source_body_snapshots.push_back(source->body_ranges);
        }
    });
    ASSERT_GT(context.disassemble_flow(source_entry), 0U);
    ASSERT_GT(context.disassemble_flow(owner_entry), 0U);
    ASSERT_TRUE(context.rebuild_function_body(source_entry));
    EXPECT_TRUE(std::ranges::any_of(source_body_snapshots, [cold_entry](const auto& ranges) {
        return std::ranges::any_of(ranges, [cold_entry](const AddressRange& range) { return range.contains(cold_entry); });
    }));
    ASSERT_TRUE(context.rebuild_function_body(owner_entry));
    const Function* source = context.function_at(source_entry);
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(source, nullptr);
    ASSERT_NE(owner, nullptr);
    EXPECT_FALSE(source->instruction_starts.contains(cold_entry));
    EXPECT_TRUE(owner->instruction_starts.contains(cold_entry));
}

/// Verifies overlapping body repair transfers a shared cold block beyond both PE unwind rows to the later function.
/// The fixture is intentionally small so the ownership rule can be checked without a full program analysis.
TEST(AnalyzerPipelineTest, AssignsSharedColdBlockToLaterProviderFunction) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto source_symbol = find_export("provider_shared_source");
    const auto owner_symbol = find_export("provider_shared_owner");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address source_entry = source_symbol->address_va;
    const Address owner_entry = owner_symbol->address_va;
    ASSERT_LT(source_entry, owner_entry);

    const auto source_jump = context.decode(source_entry + 2U);
    ASSERT_TRUE(source_jump.has_value()) << source_jump.error().message;
    ASSERT_TRUE(source_jump->flow.target.has_value());
    const Address shared_cold_entry = source_jump->flow.target->offset;
    const auto source_row = std::find_if(context.image().exception_functions().begin(),
                                         context.image().exception_functions().end(),
                                         [source_entry](const pe::RuntimeFunction& row) {
                                             return row.begin_va == source_entry;
                                         });
    const auto owner_row = std::find_if(context.image().exception_functions().begin(),
                                        context.image().exception_functions().end(),
                                        [owner_entry](const pe::RuntimeFunction& row) {
                                            return row.begin_va == owner_entry;
                                        });
    ASSERT_NE(source_row, context.image().exception_functions().end());
    ASSERT_NE(owner_row, context.image().exception_functions().end());
    // Runtime-function end addresses are exclusive, so equality already places the block beyond the provider body.
    ASSERT_GE(shared_cold_entry, source_row->end_va);
    ASSERT_GE(shared_cold_entry, owner_row->end_va);

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    const Function* source = context.function_at(source_entry);
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(source, nullptr);
    ASSERT_NE(owner, nullptr);
    EXPECT_FALSE(source->instruction_starts.contains(shared_cold_entry));
    EXPECT_TRUE(owner->instruction_starts.contains(shared_cold_entry));
    EXPECT_GT(context.rebuilt_body_overlap_owner_edit_count(), 0U);
}

/// Verifies the shared-block owner is independent of which flowed body is repaired first.
/// The later entry is repaired first, so the earlier candidate must retain the existing cold-block owner.
TEST(AnalyzerPipelineTest, PreservesLaterOwnerWhenBodiesAreRepairedInReverseOrder) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto source_symbol = find_export("provider_shared_source");
    const auto owner_symbol = find_export("provider_shared_owner");
    ASSERT_NE(source_symbol, context.image().exported_symbols().end());
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address source_entry = source_symbol->address_va;
    const Address owner_entry = owner_symbol->address_va;
    ASSERT_LT(source_entry, owner_entry);
    const auto source_jump = context.decode(source_entry + 2U);
    ASSERT_TRUE(source_jump.has_value()) << source_jump.error().message;
    ASSERT_TRUE(source_jump->flow.target.has_value());
    const Address shared_cold_entry = source_jump->flow.target->offset;
    ASSERT_TRUE(context.create_function_placeholder(source_entry));
    ASSERT_TRUE(context.create_function_placeholder(owner_entry));
    ASSERT_GT(context.disassemble_flow(source_entry), 0U);
    ASSERT_GT(context.disassemble_flow(owner_entry), 0U);

    ASSERT_TRUE(context.rebuild_function_body(owner_entry));
    ASSERT_TRUE(context.rebuild_function_body(source_entry));
    const Function* source = context.function_at(source_entry);
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(source, nullptr);
    ASSERT_NE(owner, nullptr);
    EXPECT_FALSE(source->instruction_starts.contains(shared_cold_entry));
    EXPECT_TRUE(owner->instruction_starts.contains(shared_cold_entry));
}

/// Verifies provider-body repair follows Ghidra's set iteration when two entries compete for a backward-flow block.
/// The fixture's Java HashSet order repairs the higher entry first; that function must retain the shared low address.
TEST(AnalyzerPipelineTest, MatchesGhidraRepairSetOrderForSharedBackwardBody) {
    auto context = load_shared_fixture("body_repair_order");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto low_symbol = find_export("repair_order_low_candidate");
    const auto high_symbol = find_export("repair_order_high_candidate");
    ASSERT_NE(low_symbol, context.image().exported_symbols().end());
    ASSERT_NE(high_symbol, context.image().exported_symbols().end());
    const Address low_entry = low_symbol->address_va;
    const Address high_entry = high_symbol->address_va;
    ASSERT_LT(low_entry, high_entry);

    const auto low_branch = context.decode(low_entry + 2U);
    const auto high_branch = context.decode(high_entry + 2U);
    ASSERT_TRUE(low_branch.has_value()) << low_branch.error().message;
    ASSERT_TRUE(high_branch.has_value()) << high_branch.error().message;
    ASSERT_TRUE(low_branch->flow.target.has_value());
    ASSERT_TRUE(high_branch->flow.target.has_value());
    const Address shared_return = low_branch->flow.target->offset;
    ASSERT_EQ(high_branch->flow.target->offset, shared_return);
    ASSERT_LT(shared_return, low_entry);

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    const Function* low = context.function_at(low_entry);
    const Function* high = context.function_at(high_entry);
    ASSERT_NE(low, nullptr);
    ASSERT_NE(high, nullptr);
    EXPECT_FALSE(low->instruction_starts.contains(shared_return));
    EXPECT_TRUE(high->instruction_starts.contains(shared_return));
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
