module;

#include <gtest/gtest.h>

export module function_start_search_tests;

import analyzer_disassemble_entry_points;
import analyzer_function_start_search;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

/// Owns a unique temporary pattern root for tests that need precise XML rules.
struct ScopedPatternDirectory {
    /// Creates the directory used as one test context's pattern corpus.
    ScopedPatternDirectory() {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        root = std::filesystem::temp_directory_path() /
               std::format("recode-function-start-patterns-{}", nonce);
        std::filesystem::create_directories(root);
    }

    /// Removes the test-only corpus without masking the test's primary result.
    ~ScopedPatternDirectory() {
        std::error_code error;
        std::filesystem::remove_all(root, error);
    }

    /// Writes the architecture-selected corpus file consumed by the PE analyzer.
    /// @param xml Complete XML document parsed by the analyzer under test.
    /// @return True when the corpus file was opened and all XML bytes were written.
    [[nodiscard]] bool write(std::string_view xml) const {
        std::ofstream output{root / "x86-64win_patterns.xml", std::ios::binary};
        output.write(xml.data(), static_cast<std::streamsize>(xml.size()));
        return output.good();
    }

    /// Temporary directory passed through AnalysisOptions::pattern_root.
    std::filesystem::path root;
};

/// Verifies the pattern phase creates both independent positive candidates while
/// preserving the two already-defined compiler-generated negative candidates. A retained candidate from the earlier
/// pre-search phase is injected to ensure it cannot suppress the ordinary x64 Windows corpus scan.
TEST(AnalyzerPipelineTest, PatternSearchCreatesPositiveCandidate) {
    auto context = load_fixture("function_start_search");
    const auto first_pattern = std::find_if(context.image().exported_symbols().begin(),
                                            context.image().exported_symbols().end(), [](const pe::ExportedSymbol& s) {
                                                return s.name == "function_start_positive_pattern";
                                            });
    const auto second_pattern = std::find_if(context.image().exported_symbols().begin(),
                                             context.image().exported_symbols().end(), [](const pe::ExportedSymbol& s) {
                                                 return s.name == "function_start_positive_pattern_two";
                                             });
    const auto unreferenced_leaf = std::find_if(context.image().exported_symbols().begin(),
                                                context.image().exported_symbols().end(), [](const pe::ExportedSymbol& s) {
                                                    return s.name == "function_start_unreferenced_leaf";
                                                });
    ASSERT_NE(first_pattern, context.image().exported_symbols().end());
    ASSERT_NE(second_pattern, context.image().exported_symbols().end());
    ASSERT_NE(unreferenced_leaf, context.image().exported_symbols().end());
    const Address first_pattern_mark = first_pattern->address_va + 3U;
    const Address second_pattern_mark = second_pattern->address_va + 3U;
    for (const Address existing : {0x140001000ULL, 0x140001080ULL, 0x140001100ULL}) {
        ASSERT_TRUE(context.create_function(existing));
    }
    // The pre-search phase and ordinary search use independent Ghidra pattern corpora but share delayed candidate
    // state. This harmless existing-entry candidate reproduces a nonempty pre-search result before main scanning.
    ASSERT_TRUE(context.mark_potential_function_start(0x140001100ULL, 999U));
    auto& options = context.options();
    options.disassemble_entry_points = false;
    options.pattern_root = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_start_search" / "data" / "patterns";
    options.subroutine_references = false;
    options.reference = false;
    options.data_reference = false;
    options.scalar_operand_references = false;
    options.stack = false;
    options.constant_propagation = false;
    options.non_returning_functions = false;
    std::vector<std::string> candidate_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> owner) {
            candidate_decisions.push_back(std::format("address=0x{:X} producer={} outcome={} reason={} owner={}", address,
                                                      producer, outcome, reason,
                                                      owner ? std::format("0x{:X}", *owner) : "none"));
        });
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPostAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartDataPostAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    // Derive marks from PE exports so adding another independently linked code section does not freeze linker order.
    EXPECT_TRUE(context.functions().contains(first_pattern_mark))
        << ::testing::PrintToString(candidate_decisions);
    EXPECT_TRUE(context.functions().contains(second_pattern_mark))
        << ::testing::PrintToString(candidate_decisions);
    // The oracle runs only Function Start Search: export labels and unrelated valid code do not become functions.
    EXPECT_FALSE(context.functions().contains(first_pattern->address_va));
    EXPECT_FALSE(context.functions().contains(second_pattern->address_va));
    EXPECT_FALSE(context.functions().contains(unreferenced_leaf->address_va));
    EXPECT_TRUE(context.functions().contains(0x140001000));
    EXPECT_TRUE(context.functions().contains(0x140001080));
    EXPECT_EQ(context.functions().size(), 5U);
    EXPECT_EQ(std::count_if(context.bookmarks().begin(), context.bookmarks().end(),
                            [](const Bookmark& bookmark) { return bookmark.category == "Function Start Search"; }),
              2U);
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [first_pattern_mark](const Bookmark& bookmark) {
        return bookmark.address == first_pattern_mark && bookmark.category == "Function Start Search";
    }));
    EXPECT_TRUE(std::any_of(context.bookmarks().begin(), context.bookmarks().end(), [second_pattern_mark](const Bookmark& bookmark) {
        return bookmark.address == second_pattern_mark && bookmark.category == "Function Start Search";
    }));

    const auto last_decision_position = [&](Address address, std::string_view outcome,
                                            std::string_view reason) -> std::size_t {
        const std::string prefix = std::format("address=0x{:X} producer=Function Start Search outcome={} reason={}",
                                               address, outcome, reason);
        for (std::size_t index = candidate_decisions.size(); index > 0U; --index) {
            if (candidate_decisions[index - 1U].starts_with(prefix)) {
                return index - 1U;
            }
        }
        return candidate_decisions.size();
    };
    const Address earlier_candidate = std::min(first_pattern_mark, second_pattern_mark);
    const Address later_candidate = std::max(first_pattern_mark, second_pattern_mark);
    const auto earlier_match = last_decision_position(earlier_candidate, "observed", "byte_pattern_matched");
    const auto earlier_action =
        last_decision_position(earlier_candidate, "scheduled", "undefined_data_pattern_start");
    const auto later_match = last_decision_position(later_candidate, "observed", "byte_pattern_matched");
    ASSERT_LT(earlier_match, candidate_decisions.size()) << ::testing::PrintToString(candidate_decisions);
    ASSERT_LT(earlier_action, candidate_decisions.size()) << ::testing::PrintToString(candidate_decisions);
    ASSERT_LT(later_match, candidate_decisions.size()) << ::testing::PrintToString(candidate_decisions);
    EXPECT_LT(earlier_match, earlier_action);
    EXPECT_LT(earlier_action, later_match)
        << "Ghidra applies each byte-pattern action as the ordered scan reaches it, while deferring disassembly and "
           "CreateFunctionCmd until the complete search batch ends";
}

/// Verifies Ghidra completes byte-pattern actions for the search batch before it queues any resulting disassembly.
TEST(FunctionStartSearchAnalyzerTest, ObservesAllBatchMatchesBeforeStartingDisassembly) {
    auto context = load_fixture("function_start_search");
    context.options().function_start_search = true;
    context.options().pattern_root = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_start_search" / "data" /
                                    "patterns";

    std::vector<std::string> ordered_events;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            if (producer == "Function Start Search" && outcome == "observed" &&
                reason == "byte_pattern_matched") {
                ordered_events.push_back(std::format("match:{:x}", address));
            }
        });
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::code_added && !mutation.removed) {
            ordered_events.push_back(std::format("code:{:x}", mutation.address));
        }
    });

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());

    const auto first_code = std::find_if(ordered_events.begin(), ordered_events.end(), [](const std::string& event) {
        return event.starts_with("code:");
    });
    const auto last_match = std::find_if(ordered_events.rbegin(), ordered_events.rend(),
                                         [](const std::string& event) { return event.starts_with("match:"); });
    const auto match_count = std::count_if(ordered_events.begin(), ordered_events.end(),
                                           [](const std::string& event) { return event.starts_with("match:"); });
    ASSERT_GE(match_count, 2);
    ASSERT_NE(first_code, ordered_events.end()) << ::testing::PrintToString(ordered_events);
    ASSERT_NE(last_match, ordered_events.rend()) << ::testing::PrintToString(ordered_events);
    EXPECT_LT(last_match.base() - 1, first_code)
        << "Ghidra's MemorySearcher applies every candidate action before FunctionStartAnalyzer schedules the "
           "collected disassembly set";
}

/// Verifies a new unreferenced match does not report removal of a symbol that Ghidra would not have created.
TEST(FunctionStartSearchAnalyzerTest, DoesNotRemoveMissingPrimarySymbolWhenCreatingPatternFunction) {
    auto context = load_fixture("function_start_search");
    context.options().pattern_root = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_start_search" / "data" /
                                     "patterns";
    const auto target = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                     [](const pe::ExportedSymbol& symbol) {
                                         return symbol.name == "function_start_positive_pattern_two";
                                     });
    ASSERT_NE(target, context.image().exported_symbols().end());
    const Address mark = target->address_va + 3U;
    ASSERT_EQ(context.function_at(mark), nullptr);
    ASSERT_EQ(std::ranges::find(context.symbols(), mark, &SymbolRecord::address), context.symbols().end());
    const auto* incoming = context.reference_indices_to(mark);
    ASSERT_TRUE(incoming == nullptr || incoming->empty())
        << "the fixture candidate must have no incoming references and therefore no Ghidra dynamic primary symbol";

    std::vector<Address> removed_symbol_addresses;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::symbol_added && mutation.removed) {
            removed_symbol_addresses.push_back(mutation.address);
        }
    });
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    const AddressRange selected{mark, mark};
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {mark},
                                          .memory_ranges = {selected}}};
    analyzer.analyze(context, events, cancellation);
    context.set_event_observer({});

    EXPECT_NE(context.function_at(mark), nullptr);
    EXPECT_FALSE(std::ranges::contains(removed_symbol_addresses, mark))
        << "FunctionManagerDB only deletes an existing primary/dynamic label before adding a function symbol";
}

/// Verifies the separately selectable Ghidra pre-disassembly pattern analyzer can be omitted while ordinary
/// Function Start Search remains enabled in an explicit oracle profile.
TEST(FunctionStartSearchAnalyzerTest, PreSearchCanBeDisabledIndependently) {
    auto context = load_fixture("function_start_search");
    context.options().function_start_search = true;
    context.options().function_start_pre_search = false;

    std::vector<std::string> progress_analyzers;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        progress_analyzers.push_back(snapshot.analyzer);
    });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_FALSE(std::ranges::any_of(progress_analyzers, [](const std::string& analyzer) {
        return analyzer == "Function Start Pre Search";
    }));
    EXPECT_TRUE(std::ranges::any_of(progress_analyzers, [](const std::string& analyzer) {
        return analyzer == "Function Start Search";
    }));
}

/// Verifies Function Start Search preserves Ghidra's one-byte function when a decoded candidate would cross an
/// already-defined instruction owned by the function immediately after it. The fixture encodes a REX prefix at the
/// candidate address and the remaining MOV bytes at the existing function entry, so accepting the alternate decode
/// would create an impossible overlapping Listing instruction.
TEST(FunctionStartSearchAnalyzerTest, KeepsOneBytePlaceholderWhenCandidateDecodeOverlapsNextFunction) {
    auto context = load_shared_fixture("body_ranges");
    const auto owner_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_overlap_owner"; });
    ASSERT_NE(owner_export, context.image().exported_symbols().end());
    const Address owner_entry = owner_export->address_va;
    ASSERT_GT(owner_entry, 0U);
    const Address candidate_entry = owner_entry - 1U;

    // The owner establishes Listing code at the candidate instruction's second byte, matching the GTA5 differential.
    ASSERT_TRUE(context.create_function(owner_entry, "body_overlap_owner"));
    const auto alternate_decode = context.decode(candidate_entry);
    ASSERT_TRUE(alternate_decode.has_value()) << alternate_decode.error().message;
    ASSERT_EQ(alternate_decode->length, 5U);
    ASSERT_TRUE(context.instructions().contains(owner_entry));
    ASSERT_FALSE(context.instructions().contains(candidate_entry));
    EXPECT_FALSE(context.disassemble(candidate_entry));
    ASSERT_FALSE(context.instructions().contains(candidate_entry));
    ASSERT_TRUE(context.mark_potential_function_start(candidate_entry, 999U));

    // Invoke the main pass directly so only the seeded candidate is materialized; no unrelated fixture patterns run.
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    const Function* candidate = context.function_at(candidate_entry);
    ASSERT_NE(candidate, nullptr);
    EXPECT_EQ(candidate->body_ranges, (std::vector<AddressRange>{{candidate_entry, candidate_entry}}));
    EXPECT_TRUE(candidate->instruction_starts.empty());
    EXPECT_FALSE(context.instructions().contains(candidate_entry));
    EXPECT_TRUE(context.instructions().contains(owner_entry));
}

/// Verifies a pattern candidate at an existing function entry is rejected before requesting duplicate creation.
/// Ghidra's FunctionStartAction checks Listing ownership in applyActionToSet() and never calls CreateFunctionCmd here.
TEST(FunctionStartSearchAnalyzerTest, RejectsExistingFunctionEntryBeforeRequestingDuplicateCreation) {
    auto context = load_fixture("function_start_search");
    const auto candidate_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "function_start_positive_pattern"; });
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());
    const Address candidate = candidate_symbol->address_va + 3U;
    ASSERT_TRUE(context.create_function(candidate, "existing_pattern_candidate"));
    ASSERT_TRUE(context.mark_potential_function_start(candidate, 999U));

    std::vector<std::pair<std::string, std::string>> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address, std::string_view, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            decisions.emplace_back(outcome, reason);
        });

    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_NE(std::find(decisions.begin(), decisions.end(),
                        std::pair<std::string, std::string>{"rejected", "instruction_already_in_function_body"}),
              decisions.end());
    EXPECT_EQ(std::find(decisions.begin(), decisions.end(),
                        std::pair<std::string, std::string>{"observed", "function_creation_requested"}),
              decisions.end());
    EXPECT_EQ(std::find(decisions.begin(), decisions.end(),
                        std::pair<std::string, std::string>{"rejected", "entry_already_has_function"}),
              decisions.end());
    EXPECT_NE(context.function_at(candidate), nullptr);
}

/// Verifies the function-constrained phase does not report ordinary candidates as deferred work.
TEST(FunctionStartSearchAnalyzerTest, SkipsCandidatesWithoutAnExistingFunctionAction) {
    auto context = load_fixture("function_start_search");
    const auto candidate_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "function_start_positive_pattern"; });
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());
    const Address candidate = candidate_symbol->address_va + 3U;
    ASSERT_TRUE(context.mark_potential_function_start(candidate, 999U));

    std::vector<std::pair<std::string, std::string>> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address, std::string_view, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            decisions.emplace_back(outcome, reason);
        });

    FunctionStartFunctionAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);

    EXPECT_TRUE(decisions.empty());
    EXPECT_EQ(context.function_at(candidate), nullptr);
}

/// Existing functions are processed by the ordinary pattern action, but do not leave Ghidra's pre-function-match
/// breadcrumb and therefore must not be reconsidered by the function-constrained callback.
TEST(FunctionStartSearchAnalyzerTest, DoesNotRecheckExistingFunctionCandidateWithoutMissingFunctionBreadcrumb) {
    auto context = load_fixture("function_start_search");
    const auto candidate_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "function_start_positive_pattern"; });
    ASSERT_NE(candidate_symbol, context.image().exported_symbols().end());
    const Address candidate = candidate_symbol->address_va + 3U;
    ASSERT_TRUE(context.create_function(candidate, "existing_pattern_candidate"));
    FunctionStartProperties properties;
    properties.valid_code.existing_function = true;
    ASSERT_TRUE(context.mark_potential_function_start(candidate, 999U, std::move(properties)));

    std::vector<std::pair<std::string, std::string>> decisions;
    context.set_function_candidate_decision_handler(
        [&](Address, std::string_view, std::string_view outcome, std::string_view reason,
            std::optional<Address>) { decisions.emplace_back(outcome, reason); });

    CancellationToken cancellation;
    FunctionStartAnalyzer memory_search;
    memory_search.analyze(context, {}, cancellation);
    const auto decision_count_after_memory_search = decisions.size();
    ASSERT_EQ(decision_count_after_memory_search, 1U)
        << "The ordinary phase reports the body's rejection; applying the existing-function action is not a separate decision";

    FunctionStartFunctionAnalyzer function_phase;
    function_phase.analyze(context, {}, cancellation);

    EXPECT_EQ(decisions.size(), decision_count_after_memory_search)
        << "The function phase should only recheck candidates whose validcode=function prerequisite was missing";
}

/// Verifies a named `<funcstart validcode="function">` action renames an existing function.
/// Ghidra's `FunctionStartAnalyzer.FunctionStartAction` promotes the pattern label to the primary symbol even when
/// the candidate already has a body; this PE carries the Windows cookie pattern used by the default corpus.
TEST(FunctionStartSearchAnalyzerTest, AppliesPatternLabelToExistingFunction) {
    const auto fixture_path = std::filesystem::path(ANALYZER_FIXTURE_DIR) / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image) << image.error().message;
    AnalysisContext context(std::move(*image), "x86-64.sla");
    const auto entry = find_pdb_function_address(context, "__security_check_cookie");
    ASSERT_TRUE(entry.has_value());
    FunctionStartProperties properties;
    properties.valid_code.existing_function = true;
    properties.label = "__security_check_cookie";
    ASSERT_TRUE(context.mark_potential_function_start(*entry, 22U, std::move(properties)));

    CancellationToken cancellation;
    FunctionStartAnalyzer memory_search;
    memory_search.analyze(context, {}, cancellation);
    ASSERT_TRUE(context.potential_function_properties().at(*entry).pending_existing_function_match)
        << "The missing exact function entry should leave Ghidra's pre-function-match breadcrumb";
    ASSERT_TRUE(context.create_function(*entry));

    const std::size_t symbols_before = context.symbols().size();
    std::vector<AnalysisMutation> emitted_mutations;
    std::vector<std::pair<std::string, std::string>> candidate_decisions;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        emitted_mutations.push_back(mutation);
    });
    context.set_function_candidate_decision_handler(
        [&](Address, std::string_view, std::string_view outcome, std::string_view reason,
            std::optional<Address>) {
            candidate_decisions.emplace_back(outcome, reason);
        });

    FunctionStartFunctionAnalyzer analyzer;
    analyzer.analyze(context, {}, cancellation);

    const auto* function = context.function_at(*entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "__security_check_cookie");
    EXPECT_EQ(context.symbols().size(), symbols_before)
        << "An existing function's primary symbol is renamed; a second label is not created";
    ASSERT_EQ(emitted_mutations.size(), 2U);
    EXPECT_EQ(emitted_mutations[0].kind, EventKind::function_name_changed);
    EXPECT_EQ(emitted_mutations[1].kind, EventKind::function_added);
    EXPECT_TRUE(emitted_mutations[1].scheduler_notification)
        << "Ghidra calls AutoAnalysisManager.functionDefined() after renaming the primary symbol";
    EXPECT_NE(std::find(candidate_decisions.begin(), candidate_decisions.end(),
                        std::pair<std::string, std::string>{"rejected", "instruction_already_in_function_body"}),
              candidate_decisions.end());
    EXPECT_EQ(std::find(candidate_decisions.begin(), candidate_decisions.end(),
                        std::pair<std::string, std::string>{"accepted", "pattern_action_targets_existing_function"}),
              candidate_decisions.end());
}

/// Verifies paired patterns honor fixed-bit thresholds, nibble masks, alignment, marked starts, and callback bounds.
/// The two fixture arrays intentionally share the pair bytes, so an address-limited event must select only one.
TEST(FunctionStartSearchAnalyzerTest, AppliesPairedPatternRulesOnlyInsideCallbackRange) {
    auto context = load_fixture("function_start_search");
    const auto first = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                    [](const pe::ExportedSymbol& symbol) {
                                        return symbol.name == "function_start_positive_pattern";
                                    });
    const auto second = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                     [](const pe::ExportedSymbol& symbol) {
                                         return symbol.name == "function_start_positive_pattern_two";
                                     });
    ASSERT_NE(first, context.image().exported_symbols().end());
    ASSERT_NE(second, context.image().exported_symbols().end());
    const Address first_mark = first->address_va + 3U;
    const Address second_mark = second->address_va + 3U;
    const auto prefix = context.image().read_memory(first->address_va, 3U);
    ASSERT_TRUE(prefix.has_value());

    // Vary pair thresholds and the post-rule independently while keeping bytes and callback selection fixed.
    const auto make_xml = [&](std::uint32_t total_bits, std::uint32_t post_bits, std::uint64_t align_mark) {
        return std::format(
            "<patternlist><patternpairs totalbits=\"{}\" postbits=\"{}\"><prepatterns>"
            "<data>0x{:02x}{:02x}{:02x}</data></prepatterns><postpatterns>"
            "<data>0x4. 0x83 0xec # high-nibble wildcard remains one fixed nibble\n</data>"
            "<align mark=\"{}\" bits=\"3\"/><funcstart/></postpatterns></patternpairs></patternlist>",
            total_bits, post_bits, (*prefix)[0], (*prefix)[1], (*prefix)[2], align_mark);
    };
    const std::uint64_t passing_alignment = (8U - (first->address_va % 8U)) % 8U;
    ScopedPatternDirectory corpus;
    ASSERT_TRUE(corpus.write(make_xml(44U, 20U, passing_alignment)));
    context.options().pattern_root = corpus.root;

    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {first_mark},
                                          .memory_ranges = {{first_mark, first_mark}}}};
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, events, cancellation);

    EXPECT_NE(context.function_at(first_mark), nullptr);
    EXPECT_EQ(context.function_at(second_mark), nullptr)
        << "a byte-identical match outside the callback AddressSet must not be searched";

    auto threshold_context = load_fixture("function_start_search");
    threshold_context.options().pattern_root = corpus.root;
    ASSERT_TRUE(corpus.write(make_xml(45U, 20U, passing_alignment)));
    const std::array threshold_events{AnalysisEvent{.kind = EventKind::memory_added,
                                                    .addresses = {first_mark},
                                                    .memory_ranges = {{first_mark, first_mark}}}};
    FunctionStartAnalyzer threshold_analyzer;
    CancellationToken threshold_cancellation;
    threshold_analyzer.analyze(threshold_context, threshold_events, threshold_cancellation);
    EXPECT_EQ(threshold_context.function_at(first_mark), nullptr)
        << "totalbits above the exact 44 fixed-bit pair must reject the pattern";

    auto alignment_context = load_fixture("function_start_search");
    alignment_context.options().pattern_root = corpus.root;
    const std::uint64_t failing_alignment = (passing_alignment + 1U) % 8U;
    ASSERT_TRUE(corpus.write(make_xml(44U, 20U, failing_alignment)));
    const std::array alignment_events{AnalysisEvent{.kind = EventKind::memory_added,
                                                    .addresses = {first_mark},
                                                    .memory_ranges = {{first_mark, first_mark}}}};
    FunctionStartAnalyzer alignment_analyzer;
    CancellationToken alignment_cancellation;
    alignment_analyzer.analyze(alignment_context, alignment_events, alignment_cancellation);
    EXPECT_EQ(alignment_context.function_at(first_mark), nullptr)
        << "the alignment post-rule must check raw match start plus its declared mark";

    auto post_threshold_context = load_fixture("function_start_search");
    post_threshold_context.options().pattern_root = corpus.root;
    ASSERT_TRUE(corpus.write(make_xml(44U, 21U, passing_alignment)));
    const std::array post_threshold_events{AnalysisEvent{.kind = EventKind::memory_added,
                                                         .addresses = {first_mark},
                                                         .memory_ranges = {{first_mark, first_mark}}}};
    FunctionStartAnalyzer post_threshold_analyzer;
    CancellationToken post_threshold_cancellation;
    post_threshold_analyzer.analyze(post_threshold_context, post_threshold_events, post_threshold_cancellation);
    EXPECT_EQ(post_threshold_context.function_at(first_mark), nullptr)
        << "postbits above the exact 20 fixed post bits must reject the pattern";
}

/// Verifies standalone XML mark attributes are used when `<data>` has no explicit `*` marker.
TEST(FunctionStartSearchAnalyzerTest, UsesStandalonePatternMarkAttribute) {
    auto context = load_fixture("function_start_search");
    const auto target = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                     [](const pe::ExportedSymbol& symbol) {
                                         return symbol.name == "function_start_positive_pattern";
                                     });
    ASSERT_NE(target, context.image().exported_symbols().end());
    const Address mark = target->address_va + 3U;
    const auto bytes = context.image().read_memory(target->address_va, 6U);
    ASSERT_TRUE(bytes.has_value());
    const auto pattern = std::format(
        "<patternlist><pattern mark=\"3\"><data>0x{:02x}{:02x}{:02x} 0x{:02x}{:02x}{:02x}</data>"
        "<funcstart/></pattern></patternlist>",
        (*bytes)[0], (*bytes)[1], (*bytes)[2], (*bytes)[3], (*bytes)[4], (*bytes)[5]);
    ScopedPatternDirectory corpus;
    ASSERT_TRUE(corpus.write(pattern));
    context.options().pattern_root = corpus.root;

    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {mark},
                                          .memory_ranges = {{mark, mark}}}};
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, events, cancellation);
    EXPECT_NE(context.function_at(mark), nullptr);
}

/// Verifies valid-code prerequisites use Ghidra's non-mutating pseudo-disassembler instead of changing Listing state.
TEST(FunctionStartSearchAnalyzerTest, RejectedValidCodePatternDoesNotDisassembleProgramListing) {
    auto context = load_fixture("function_start_search");
    const auto target = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                     [](const pe::ExportedSymbol& symbol) {
                                         return symbol.name == "function_start_positive_pattern";
                                     });
    ASSERT_NE(target, context.image().exported_symbols().end());
    const auto bytes = context.image().read_memory(target->address_va, 6U);
    ASSERT_TRUE(bytes.has_value());
    const auto pattern = std::format(
        "<patternlist><pattern mark=\"3\"><data>0x{:02x} 0x{:02x} 0x{:02x} 0x{:02x} 0x{:02x} 0x{:02x}</data>"
        "<funcstart validcode=\"100\"/></pattern></patternlist>",
        (*bytes)[0], (*bytes)[1], (*bytes)[2], (*bytes)[3], (*bytes)[4], (*bytes)[5]);
    ScopedPatternDirectory corpus;
    ASSERT_TRUE(corpus.write(pattern));
    context.options().pattern_root = corpus.root;
    const auto instruction_count_before = context.instructions().size();
    const auto reference_count_before = context.references().size();
    const Address mark = target->address_va + 3U;
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {mark},
                                          .memory_ranges = {{mark, mark}}}};

    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, events, cancellation);

    EXPECT_EQ(context.instructions().size(), instruction_count_before)
        << "Ghidra's PseudoDisassembler validates bytes without adding instructions to the program Listing";
    EXPECT_EQ(context.references().size(), reference_count_before)
        << "pseudo-disassembly must not publish references from a rejected candidate";
    EXPECT_EQ(context.function_at(mark), nullptr);
}

/// Verifies a valid unreferenced leaf without a corpus pattern stays code rather than becoming a new function.
/// @details The byte sequence is copied from a Ghidra-only GTA5 function; keeping it as a negative control tests
/// whether Function Start Search itself can explain that missing entry before investigating surrounding analyzers.
TEST(FunctionStartSearchAnalyzerTest, DoesNotPromoteUnreferencedLeafWithoutStartPattern) {
    auto context = load_fixture("function_start_search");
    const auto leaf = std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                                   [](const pe::ExportedSymbol& symbol) {
                                       return symbol.name == "function_start_unreferenced_leaf";
                                   });
    ASSERT_NE(leaf, context.image().exported_symbols().end());
    ASSERT_TRUE(context.image().find_memory_region(leaf->address_va).has_value());
    ASSERT_GT(context.disassemble_flow(leaf->address_va), 0U)
        << "The unreferenced leaf bytes must be independently decodable before the search callback";
    ASSERT_TRUE(context.instructions().contains(leaf->address_va));
    ASSERT_EQ(context.function_at(leaf->address_va), nullptr);

    context.options().pattern_root =
        std::filesystem::path(ANALYZER_FIXTURE_DIR) / "function_start_search" / "data" / "patterns";
    FunctionStartAnalyzer analyzer;
    CancellationToken cancellation;
    const AddressRange selected_code{leaf->address_va, leaf->address_va + 14U};
    const std::array events{AnalysisEvent{.kind = EventKind::memory_added,
                                          .addresses = {selected_code.start},
                                          .memory_ranges = {selected_code}}};
    analyzer.analyze(context, events, cancellation);

    EXPECT_EQ(context.function_at(leaf->address_va), nullptr)
        << "The GTA5 leaf has no matching Function Start rule; another analyzer or prior Listing state must explain "
           "its Ghidra-only function entry";
}

} // namespace
} // namespace recode::analyzer::tests
