module;

#include <gtest/gtest.h>

export module shared_return_calls_tests;

import analyzer_shared_return_calls;
import analyzer_create_address_tables;
import analyzer_constant_propagation;
import analyzer_disassemble_entry_points;
import analyzer_function_start_search;
import analyzer_reference;
import analyzer_subroutine_references;
import analyzer_test_support;
import analyzer_types;
import std;

namespace recode::analyzer::tests {
namespace {

class ScopedAnalyzerJsonlTraceRoot final {
public:
    explicit ScopedAnalyzerJsonlTraceRoot(std::filesystem::path root) : root_(std::move(root)) {
        if (const char* previous = std::getenv("RECODE_ANALYZER_JSONL_TRACE_DIR"); previous != nullptr) {
            previous_ = previous;
        }
        static_cast<void>(_putenv_s("RECODE_ANALYZER_JSONL_TRACE_DIR", root_.string().c_str()));
    }

    ~ScopedAnalyzerJsonlTraceRoot() {
        static_cast<void>(_putenv_s("RECODE_ANALYZER_JSONL_TRACE_DIR", previous_ ? previous_->c_str() : ""));
        std::error_code ignored;
        std::filesystem::remove_all(root_, ignored);
    }

    [[nodiscard]] const std::filesystem::path& path() const noexcept { return root_; }

private:
    std::filesystem::path root_;
    std::optional<std::string> previous_;
};

[[nodiscard]] std::vector<std::string> read_jsonl_lines(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(std::move(line));
        line.clear();
    }
    return lines;
}

/// Builds the one-byte synthetic instructions used to isolate SharedReturnAnalysisCmd flow rules.
[[nodiscard]] sleigh_runtime::Instruction synthetic_instruction(Address address, sleigh_runtime::FlowKind kind,
                                                                std::optional<Address> target, bool fallthrough,
                                                                bool terminal) {
    sleigh_runtime::Instruction instruction;
    instruction.address = address;
    instruction.length = 1U;
    instruction.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8U}} : std::nullopt,
                        fallthrough, terminal};
    return instruction;
}

/// Builds one synthetic image so long traversal tests do not depend on fixture section sizes.
/// @param image_base Preferred address for the executable test mapping.
/// @param image_size Number of mapped bytes; the complete size must fit the 32-bit PE image-size field.
/// @param executable Whether undecoded bytes may be expanded while function-body tests retain explicit instructions.
/// @param imported_iat_address Optional mapped address to model as an imported symbol, even when its region is code.
/// @return Analysis context with one readable region and no provider functions or references.
/// @throws std::bad_alloc if the requested mapped-image backing cannot be allocated.
[[nodiscard]] AnalysisContext make_executable_context(Address image_base, std::uint32_t image_size,
                                                      bool executable = true,
                                                      std::optional<Address> imported_iat_address = std::nullopt) {
    auto storage = std::make_unique<pe::LoadedPeImage::Storage>();
    storage->coff.machine = pe::Machine::amd64;
    storage->coff.machine_raw = static_cast<std::uint16_t>(pe::Machine::amd64);
    storage->optional.magic = 0x20bU;
    storage->optional.pe32_plus = true;
    storage->optional.image_base = image_base;
    storage->optional.size_of_image = image_size;
    storage->mapped_image.resize(image_size);
    storage->memory_regions.push_back(
        pe::MemoryRegion{"synthetic-code", image_base, image_size, true, false, executable, true, false, std::nullopt});
    storage->memory_region_indices_by_start.push_back(0U);
    if (imported_iat_address) {
        // Import metadata is kept separate from executable permissions so tests can model malformed/packed images.
        pe::ImportDescriptor descriptor;
        descriptor.dll_name = "test-imports.dll";
        pe::ImportedSymbol imported_symbol;
        imported_symbol.name = "ImportedProcedure";
        imported_symbol.iat_slot_va = *imported_iat_address;
        imported_symbol.iat_slot_rva = static_cast<pe::Rva>(*imported_iat_address - image_base);
        descriptor.symbols.push_back(std::move(imported_symbol));
        storage->imports.push_back(std::move(descriptor));
    }
    return AnalysisContext{pe::LoadedPeImage{std::move(storage)}, "x86-64.sla"};
}

/// Builds provider-function bodies in the fixture before Shared Return tests their later-discovered branch entries.
class SharedReturnProviderRangeFlowAnalyzer final : public Analyzer {
public:
    /// Returns the provider-function event contract used by the PE fixture.
    /// @return Descriptor that schedules this fixture helper after provider entries are seeded.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Shared Return Provider Flow Fixture", 10, {EventKind::function_added}, {}};
    }

    /// Decodes each seeded entry and rebuilds its body from the committed flow graph.
    /// @param context Mutable fixture state whose provider-function bodies must be made realistic.
    /// @param events Coalesced function-added events emitted by initial PE provider seeding.
    /// @param cancellation Cooperative stop token checked before each bounded body traversal.
    /// @sideeffects Adds reachable instructions and publishes rebuilt provider bodies for later analyzer callbacks.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        for (const AnalysisEvent& event : events) {
            if (event.kind != EventKind::function_added) {
                continue;
            }
            for (const Address entry : event.addresses) {
                if (cancellation.is_cancelled()) {
                    // Never publish a partially expanded provider body when the fixture run is cancelled.
                    return;
                }
                processed_entries.insert(entry);
                static_cast<void>(context.disassemble_flow(entry, &cancellation));
                static_cast<void>(context.rebuild_function_body(entry));
            }
        }
    }

    /// Provider entries actually expanded by this helper, used to prove the intended owner reached the body pass.
    std::set<Address> processed_entries;
};

/// Captures the manager's delivered code batches so Shared Return tests can assert the real scheduler boundary.
class SharedReturnCodeEventCaptureAnalyzer final : public Analyzer {
public:
    /// Returns a callback contract that observes code-added events before the Shared Return analyzer runs.
    /// @return Analyzer descriptor with a stable priority immediately before Shared Return Calls.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Shared Return Code Event Capture Fixture", 397, {EventKind::code_added}, {}};
    }

    /// Copies code-added callback metadata from scheduler deliveries for assertions after the manager drains.
    /// @param context Analysis state associated with this delivery; it is not mutated by this observer.
    /// @param events Coalesced event slice delivered by AutoAnalysisManager to this analyzer.
    /// @param cancellation Cooperative stop token; cancellation prevents collecting a partial callback history.
    /// @sideeffects Appends copied code-added events to `captured_events` for fixture assertions.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        static_cast<void>(context);
        if (cancellation.is_cancelled()) {
            return;
        }
        for (const auto& event : events) {
            if (event.kind == EventKind::code_added) {
                captured_events.push_back(event);
            }
        }
    }

    /// Code-added events received from the scheduler, including their callback-local address batches.
    /// Preserved scheduler deliveries used to verify exact callback boundaries after manager execution.
    std::vector<AnalysisEvent> captured_events;
};

/// Creates a function from the priority-399 phase after Shared Return Calls has already drained priority 398 work.
class LateFunctionEntryProducerAnalyzer final : public Analyzer {
public:
    /// Creates the late function producer for one pre-decoded test entry.
    explicit LateFunctionEntryProducerAnalyzer(Address entry) : entry_(entry) {}

    /// Runs after Shared Return Calls and emits one late function-added event from the initial memory callback.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Late Function Entry Producer Fixture", 399, {EventKind::memory_added}, {}};
    }

    /// Adds the test function exactly once after the lower-priority analyzer had its first opportunity to run.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events, CancellationToken&) override {
        const bool memory_event = std::ranges::any_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::memory_added;
        });
        if (memory_event && !function_created_) {
            function_created_ = context.create_function(entry_, "late_function_entry");
        }
    }

    /// Reports whether the fixture emitted its function-added event.
    [[nodiscard]] bool function_created() const noexcept {
        return function_created_;
    }

private:
    Address entry_{};
    bool function_created_{};
};

/// Adds a decoded jump after Shared Return Calls has already drained its priority-398 instruction work.
class LateJumpCodeProducerAnalyzer final : public Analyzer {
public:
    /// Creates the late jump producer for a pre-existing function target.
    LateJumpCodeProducerAnalyzer(Address source, Address target) : source_(source), target_(target) {}

    /// Runs after priority 398 and inserts one unconditional branch when initial memory is presented.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Late Jump Code Producer Fixture", 399, {EventKind::memory_added}, {}};
    }

    /// Defines the branch once; its new code event should requeue the earlier Shared Return instruction analyzer.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events, CancellationToken&) override {
        if (instruction_added_ ||
            std::none_of(events.begin(), events.end(), [](const AnalysisEvent& event) {
                return event.kind == EventKind::memory_added;
            })) {
            return;
        }
        instruction_added_ = context.define_instruction(
            synthetic_instruction(source_, sleigh_runtime::FlowKind::branch, target_, false, true));
    }

    /// Reports whether the late branch was inserted.
    [[nodiscard]] bool instruction_added() const noexcept { return instruction_added_; }

private:
    Address source_{};
    Address target_{};
    bool instruction_added_{};
};

/// Verifies the fixture's seeded destination-function scenario changes only the jump flow.
TEST(SharedReturnCallsIntegrationTest, EmitsAddressScopedCallbackAndCandidateTrace) {
    auto context = make_executable_context(0x140001000ULL, 0x1000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    // AnalysisContext imports a typed DOS header at the synthetic image base, so keep every code/data scratch byte
    // outside that loader-owned range while preserving the same entry/source/boundary/target ordering.
    constexpr Address first_entry = 0x140001100ULL;
    constexpr Address jump_source = 0x140001110ULL;
    constexpr Address next_entry = 0x140001200ULL;
    constexpr Address jump_target = 0x140001300ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, jump_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.create_function(first_entry));
    ASSERT_TRUE(context.create_function(next_entry));

    const std::array<Address, 2U> trace_addresses{jump_source, jump_target};
    context.set_diagnostic_trace_addresses(trace_addresses);
    std::vector<std::string> trace_phases;
    std::vector<std::tuple<Address, std::string, std::string, std::string, FunctionCandidateDecisionFacts>>
        candidate_decisions;
    context.set_analyzer_work_progress_handler([&trace_phases](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.phase.starts_with("TRACE ")) {
            trace_phases.push_back(progress.phase);
        }
    });
    static_cast<void>(context.exchange_function_candidate_decision_facts_handler(
        [&candidate_decisions](Address entry, std::string_view producer, std::string_view outcome,
                              std::string_view reason, std::optional<Address> conflicting_owner,
                              const FunctionCandidateDecisionFacts& facts) {
            static_cast<void>(conflicting_owner);
            candidate_decisions.emplace_back(entry, std::string{producer}, std::string{outcome},
                                             std::string{reason}, facts);
        }));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    std::string trace_summary;
    for (const std::string& phase : trace_phases) {
        trace_summary += phase + "\n";
    }
    EXPECT_NE(context.function_at(jump_target), nullptr);
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [](const std::string& phase) {
        return phase.starts_with("TRACE callback") && phase.find("address=0x140001110") != std::string::npos &&
               phase.find("in-scan-set=true") != std::string::npos;
    })) << "Trace should expose whether the jump source belongs to a callback scan set.\n" << trace_summary;
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [](const std::string& phase) {
        return phase.starts_with("TRACE scope") && phase.find("address=0x140001110") != std::string::npos &&
               phase.find("candidate-enumerated=true") != std::string::npos;
    })) << "Address-filtered scope diagnostics should find the source in the sorted candidate list.\n" << trace_summary;
    EXPECT_TRUE(std::ranges::any_of(trace_phases, [](const std::string& phase) {
        return phase.starts_with("TRACE candidate source=0x140001110 target=0x140001300") &&
               phase.find("decision=accepted_deferred_function_creation") != std::string::npos &&
               phase.find("next-updated-by=0x140001110") != std::string::npos;
    })) << "Trace should record the boundary decision and the source that primed the cache.\n" << trace_summary;
    EXPECT_TRUE(std::ranges::any_of(candidate_decisions, [](const auto& decision) {
        const auto& [entry, producer, outcome, reason, facts] = decision;
        const auto source = facts.find("source_address");
        return entry == 0x140001300ULL && producer == "Shared Return Calls" && outcome == "scheduled" &&
               reason == "shared_return_contiguous_target_queued_for_function_creation" &&
               source != facts.end() && source->second == "140001110";
    })) << "JSONL decision trace should mirror Ghidra's queued function candidate with its source address.";
}

/// Verifies Shared Return Calls is rescheduled when a later-priority analyzer creates a function.
TEST(SharedReturnCallsSchedulingTest, ReentersAfterLaterFunctionCreation) {
    auto context = make_executable_context(0x140001000ULL, 0x1000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    constexpr Address late_entry = 0x140001200ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    auto late_producer = std::make_unique<LateFunctionEntryProducerAnalyzer>(late_entry);
    auto* late_producer_state = late_producer.get();
    manager.register_analyzer(std::move(late_producer));

    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(late_producer_state->function_created());

    const auto producer_call = std::find(result.executed_analyzers.begin(), result.executed_analyzers.end(),
                                         "Late Function Entry Producer Fixture");
    ASSERT_NE(producer_call, result.executed_analyzers.end());
    const auto reentered_shared_return = std::find(producer_call + 1, result.executed_analyzers.end(),
                                                   "Shared Return Calls");
    EXPECT_NE(reentered_shared_return, result.executed_analyzers.end())
        << "Ghidra reruns Shared Return Calls after a later-priority function creation";
}

/// Verifies Ghidra's priority-398 instruction analyzer revisits code added by a later-priority analyzer.
TEST(SharedReturnCallsSchedulingTest, ReentersAfterLaterCodeAddition) {
    auto context = make_executable_context(0x140001000ULL, 0x1000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    constexpr Address late_source = 0x140001100ULL;
    constexpr Address target = 0x140001200ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    auto late_producer = std::make_unique<LateJumpCodeProducerAnalyzer>(late_source, target);
    auto* late_producer_state = late_producer.get();
    manager.register_analyzer(std::move(late_producer));

    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(late_producer_state->instruction_added());
    const auto converted_jump = std::find_if(context.references().begin(), context.references().end(),
                                             [&](const Reference& reference) {
                                                 return reference.source == late_source && reference.target == target;
                                             });
    ASSERT_NE(converted_jump, context.references().end());
    EXPECT_EQ(converted_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted_jump->flow_override, FlowOverride::call_return);

    const auto producer_call = std::find(result.executed_analyzers.begin(), result.executed_analyzers.end(),
                                         "Late Jump Code Producer Fixture");
    ASSERT_NE(producer_call, result.executed_analyzers.end());
    const auto reentered_shared_return = std::find(producer_call + 1, result.executed_analyzers.end(),
                                                   "Shared Return Calls");
    EXPECT_NE(reentered_shared_return, result.executed_analyzers.end())
        << "Ghidra's priority-398 SharedReturnJumpAnalyzer is requeued for late codeAdded events";
}

TEST(SharedReturnCallsIntegrationTest, ConvertsExistingFunctionJumpToCallReturn) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    constexpr Address target = 0x140001000ULL;
    constexpr Address source = 0x140001020ULL;
    constexpr Address entry = 0x140001030ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(source, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target));
    ASSERT_TRUE(context.create_function(entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_EQ(context.functions().size(), 2U);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [](const Reference& reference) { return reference.source == 0x140001020ULL; });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->target, target);
    EXPECT_EQ(converted->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies Ghidra's unconditional COMPUTED_JUMP relation to a known function also receives CALL_RETURN semantics.
TEST(SharedReturnCallsIntegrationTest, ConvertsComputedJumpToExistingFunctionAsCallReturn) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    constexpr Address target = 0x140001100ULL;
    constexpr Address source = 0x140001120ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(source, sleigh_runtime::FlowKind::indirect_branch, target, false, true)));
    ASSERT_TRUE(context.create_function(target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto computed_jump = std::find_if(context.references().begin(), context.references().end(),
                                            [source](const Reference& reference) {
                                                return reference.source == source;
                                            });
    ASSERT_NE(computed_jump, context.references().end());
    EXPECT_EQ(computed_jump->target, target);
    EXPECT_EQ(computed_jump->kind, ReferenceKind::computed_call);
    EXPECT_EQ(computed_jump->flow_original_kind, ReferenceKind::computed_jump);
    EXPECT_EQ(computed_jump->flow_override, FlowOverride::call_return);
}

/// Verifies reference-only and body-only changes are ignored while code-change events still scope jump discovery.
TEST(SharedReturnCallsIntegrationTest, IgnoresReferenceOnlyEventsAndUsesCodeChangeScope) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    constexpr Address target = 0x140001000ULL;
    constexpr Address source = 0x140001020ULL;
    constexpr Address entry = 0x140001030ULL;
    constexpr Address later_source = 0x140001040ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(source, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(target));
    ASSERT_TRUE(context.create_function(entry));

    std::size_t selected_target_checkpoints{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Shared Return Calls" &&
            progress.phase == "processing callback-local selected target functions") {
            ++selected_target_checkpoints;
        }
    });
    SharedReturnCallsAnalyzer analyzer;
    const auto descriptor = analyzer.descriptor();
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::code_added));
    EXPECT_FALSE(descriptor.triggers.contains(EventKind::memory_added));
    EXPECT_FALSE(descriptor.triggers.contains(EventKind::reference_added));
    EXPECT_TRUE(descriptor.triggers.contains(EventKind::function_body_changed));
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_GT(selected_target_checkpoints, 0U);
    const auto initial_checkpoint_count = selected_target_checkpoints;

    // AutoAnalysisManager routes both function creation and body changes through functionDefined().
    const std::array body_only_event{AnalysisEvent{EventKind::function_body_changed, {entry},
                                                   context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, body_only_event, cancellation);
    EXPECT_GT(selected_target_checkpoints, initial_checkpoint_count);
    const auto after_body_change_checkpoint_count = selected_target_checkpoints;

    // Scalar facts can share a source with control flow but cannot change the analyzer's jump candidate set.
    ASSERT_TRUE(context.add_reference(Reference{source, target + 1U, ReferenceKind::scalar, std::nullopt,
                                                std::nullopt, FlowOverride::none, true}));
    const std::array scalar_event{AnalysisEvent{EventKind::reference_added, {source},
                                               context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, scalar_event, cancellation);
    EXPECT_EQ(selected_target_checkpoints, after_body_change_checkpoint_count);

    // Add the second jump only after the explicit one-time pass so the later code-added callback still has work.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(later_source, sleigh_runtime::FlowKind::branch, target, false, true)));
    const bool later_jump_exists = std::ranges::any_of(context.references(), [=](const Reference& reference) {
        return reference.source == later_source && reference.target == target &&
               reference.kind == ReferenceKind::unconditional_jump;
    });
    if (!later_jump_exists) {
        ASSERT_TRUE(context.add_reference(Reference{later_source, target, ReferenceKind::unconditional_jump,
                                                    std::nullopt, std::nullopt, FlowOverride::none, false}));
    }
    // A jump reference by itself is outside the Java instruction analyzer's event contract.
    const std::array jump_event{AnalysisEvent{EventKind::reference_added, {later_source},
                                             context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, jump_event, cancellation);
    EXPECT_EQ(selected_target_checkpoints, after_body_change_checkpoint_count);

    // Ghidra invokes SharedReturnJumpAnalyzer when its source instruction is added; that event discovers the target.
    const std::array code_event{AnalysisEvent{EventKind::code_added, {later_source},
                                             context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, code_event, cancellation);
    EXPECT_GT(selected_target_checkpoints, after_body_change_checkpoint_count);
}

/// Verifies a late code-event batch containing two jump sources discovers the same unowned target as Ghidra.
TEST(SharedReturnCallsIntegrationTest, DiscoversBackwardTargetFromLateReferenceJumpBatch) {
    auto context = load_fixture("shared_return_calls", "test_reference_late_shared_return.exe");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    prepare_fixture_listing(context);

    const auto exported_address = [&context](std::string_view name) -> std::optional<Address> {
        const auto found = std::ranges::find_if(context.image().exported_symbols(), [name](const auto& symbol) {
            return symbol.name == name;
        });
        return found == context.image().exported_symbols().end() ? std::nullopt
                                                                 : std::optional{found->address_va};
    };
    const auto previous_boundary = exported_address("reference_late_shared_return_previous_boundary");
    const auto known_target = exported_address("reference_late_shared_return_known_target");
    const auto next_boundary = exported_address("reference_late_shared_return_next_boundary");
    ASSERT_TRUE(previous_boundary.has_value());
    ASSERT_TRUE(known_target.has_value());
    ASSERT_TRUE(next_boundary.has_value());

    const auto known_target_jump = std::ranges::find_if(
        context.references(), [known_target](const Reference& reference) {
            return reference.target == *known_target && reference.kind == ReferenceKind::unconditional_jump;
        });
    ASSERT_NE(known_target_jump, context.references().end());
    const auto backward_candidate_jump = std::ranges::find_if(
        context.references(), [known_target_jump, next_boundary](const Reference& reference) {
            return reference.source > known_target_jump->source && reference.source < *next_boundary &&
                   reference.target < known_target_jump->target &&
                   reference.kind == ReferenceKind::unconditional_jump;
        });
    ASSERT_NE(backward_candidate_jump, context.references().end());
    const Address known_target_jump_source = known_target_jump->source;
    const Address candidate_jump_source = backward_candidate_jump->source;
    const Address backward_candidate_target = backward_candidate_jump->target;
    ASSERT_EQ(context.function_at(backward_candidate_target), nullptr);

    ASSERT_TRUE(context.create_function(*previous_boundary));
    ASSERT_TRUE(context.create_function(*known_target));
    ASSERT_TRUE(context.create_function(*next_boundary));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array late_code_batch{AnalysisEvent{
        EventKind::code_added, {known_target_jump_source, candidate_jump_source},
        context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, late_code_batch, cancellation);

    EXPECT_NE(context.function_at(backward_candidate_target), nullptr)
        << "Ghidra promotes the earlier unowned target when both jump sources enter one late code batch";
}

/// Verifies that separate Reference table callbacks do not merge late jump sources into an earlier Shared Return pass.
TEST(SharedReturnCallsDifferentialTest, PreservesSeparateReferenceTableCallbackScopes) {
    auto context = load_fixture("shared_return_calls", "test_reference_split_tables_shared_return.exe");
    auto& options = context.options();
    options.create_address_tables = true;
    options.disassemble_entry_points = true;
    options.function_start_search = true;
    options.constant_propagation = false;
    options.reference = true;
    options.subroutine_references = true;
    options.shared_return_calls = true;

    std::vector<std::string> candidate_decisions;
    context.set_function_candidate_decision_handler(
        [&](Address address, std::string_view producer, std::string_view outcome, std::string_view reason,
            std::optional<Address> owner) {
            candidate_decisions.push_back(std::format(
                "address=0x{:X} producer={} outcome={} reason={} owner={}", address, producer, outcome, reason,
                owner ? std::format("0x{:X}", *owner) : "none"));
        });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<CreateAddressTablesAnalyzer>());
    manager.register_analyzer(std::make_unique<ConstantPropagationAnalyzer>());
    manager.register_analyzer(std::make_unique<DisassembleEntryPointsAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPreAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartFunctionAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartPostAnalyzer>());
    manager.register_analyzer(std::make_unique<FunctionStartDataPostAnalyzer>());
    manager.register_analyzer(std::make_unique<ReferenceAnalyzer>());
    manager.register_analyzer(std::make_unique<SubroutineReferencesAnalyzer>());
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());

    const auto result = manager.analyze();

    if (!result.completed) {
        for (const std::string& error : result.errors) {
            ADD_FAILURE() << error;
        }
    }
    ASSERT_TRUE(result.completed);
    EXPECT_EQ(context.functions().size(), 4U)
        << "functions=" << ::testing::PrintToString(context.functions())
        << "; candidate decisions=" << ::testing::PrintToString(candidate_decisions);
    EXPECT_EQ(context.function_at(0x140001046ULL), nullptr)
        << "Ghidra decodes the second table's backward jump after its Shared Return callback scope has passed";
    const auto late_jump = std::ranges::find_if(context.references(), [](const Reference& reference) {
        return reference.source == 0x140001054ULL && reference.target == 0x140001046ULL;
    });
    ASSERT_NE(late_jump, context.references().end());
    EXPECT_EQ(late_jump->kind, ReferenceKind::unconditional_jump);
}

/// Verifies a newly added jump to an existing function also schedules the destination's contiguous range scan.
TEST(SharedReturnCallsIntegrationTest, ScansContiguousRangesForNewJumpDestinations) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address existing_target = image_base + 0x1010U;
    constexpr Address missing_target = image_base + 0x1020U;
    constexpr Address next_boundary = image_base + 0x1030U;
    constexpr Address inter_function_jump = image_base + 0x1005U;
    constexpr Address newly_added_jump = image_base + 0x1015U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        inter_function_jump, sleigh_runtime::FlowKind::branch, missing_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(existing_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(newly_added_jump, sleigh_runtime::FlowKind::branch, existing_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(existing_target));
    ASSERT_TRUE(context.create_function(next_boundary));
    // define_instruction already publishes direct flow references; assert those relations instead of inserting
    // duplicates, which ReferenceManager correctly rejects as no-op duplicates.
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == inter_function_jump && reference.target == missing_target &&
               reference.kind == ReferenceKind::unconditional_jump;
    }));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [&](const Reference& reference) {
        return reference.source == newly_added_jump && reference.target == existing_target &&
               reference.kind == ReferenceKind::unconditional_jump;
    }));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array new_code_event{AnalysisEvent{EventKind::code_added, {newly_added_jump}}};
    analyzer.analyze(context, new_code_event, cancellation);

    EXPECT_NE(context.function_at(missing_target), nullptr)
        << "Ghidra forwards the existing destination to SharedReturnAnalysisCmd, which scans its neighbor ranges";
}

/// Verifies multiple tail jumps to external bodies retain caller membership without rebuilding an unchanged CFG.
TEST(SharedReturnCallsIntegrationTest, BatchesTailJumpCfgRebuildsPerCaller) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = false;

    constexpr Address caller_entry = image_base + 0x1000U;
    constexpr Address first_tail_jump = caller_entry + 1U;
    constexpr Address second_tail_jump = caller_entry + 2U;
    constexpr Address first_target = image_base + 0x2000U;
    constexpr Address second_target = image_base + 0x3000U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        caller_entry, sleigh_runtime::FlowKind::conditional_branch, second_tail_jump, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_tail_jump, sleigh_runtime::FlowKind::branch, first_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_tail_jump, sleigh_runtime::FlowKind::branch, second_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(first_target));
    ASSERT_TRUE(context.create_function(second_target));
    ASSERT_TRUE(context.create_function(caller_entry));
    EXPECT_TRUE(std::ranges::any_of(context.references(), [first_tail_jump](const Reference& reference) {
        return reference.source == first_tail_jump;
    })) << "the synthetic tail jump must have a retained flow relation before the scheduler runs";
    for (const Address target : {first_target, second_target}) {
        const auto* incoming = context.reference_indices_to(target);
        ASSERT_NE(incoming, nullptr) << "retained references: " << context.references().size();
        EXPECT_TRUE(std::ranges::any_of(*incoming, [&](std::size_t index) {
            return index < context.references().size() &&
                   context.references()[index].kind == ReferenceKind::unconditional_jump;
        }));
    }
    const auto original_body_ranges = context.functions().at(caller_entry).body_ranges;
    const auto original_instruction_starts = context.functions().at(caller_entry).instruction_starts;
    std::optional<AnalyzerWorkProgressSnapshot> cfg_flush_progress;
    std::size_t selected_target_function_count{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Shared Return Calls" &&
            snapshot.phase.starts_with("caller CFG flush complete:")) {
            cfg_flush_progress = snapshot;
        }
        if (snapshot.analyzer == "Shared Return Calls" &&
            snapshot.phase == "processing callback-local selected target functions") {
            selected_target_function_count = std::max(selected_target_function_count, snapshot.total);
        }
    });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_TRUE(cfg_flush_progress.has_value());
    EXPECT_GE(selected_target_function_count, 2U);
    EXPECT_EQ(cfg_flush_progress->total, 0U)
        << "external tail-call targets are outside the caller body, so their override cannot change its CFG";
    const auto& caller = context.functions().at(caller_entry);
    EXPECT_EQ(caller.body_ranges, original_body_ranges);
    EXPECT_EQ(caller.instruction_starts, original_instruction_starts);
    EXPECT_FALSE(caller.blocks.empty());
    for (const Address source : {first_tail_jump, second_tail_jump}) {
        const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                       [source](const Reference& reference) { return reference.source == source; });
        ASSERT_NE(jump, context.references().end());
        EXPECT_EQ(jump->flow_override, FlowOverride::call_return);
        EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
    }
}

/// Verifies overlapping shared bodies still rebuild when CALL_RETURN removes an in-body branch successor.
TEST(SharedReturnCallsIntegrationTest, RebuildsCallerCfgWhenJumpTargetIsInSharedBody) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = false;
    context.options().allow_shared_function_body = true;

    constexpr Address caller_entry = image_base + 0x1000U;
    constexpr Address jump_source = caller_entry + 1U;
    constexpr Address target = caller_entry + 2U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        caller_entry, sleigh_runtime::FlowKind::conditional_branch, jump_source, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(caller_entry));
    ASSERT_TRUE(context.create_function(target));
    ASSERT_TRUE(context.functions().at(caller_entry).instruction_starts.contains(target));
    // Block lookup by instruction membership survives the split between the preceding conditional and tail jump.
    const auto find_source_block = [jump_source](const Function& function) -> const BasicBlock* {
        const auto found = std::find_if(function.blocks.begin(), function.blocks.end(), [jump_source](const auto& block) {
            return std::ranges::find(block.instructions, jump_source) != block.instructions.end();
        });
        return found == function.blocks.end() ? nullptr : std::addressof(*found);
    };
    const auto* before_source_block = find_source_block(context.functions().at(caller_entry));
    ASSERT_NE(before_source_block, nullptr);
    ASSERT_NE(std::ranges::find(before_source_block->successors, target), before_source_block->successors.end());

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto& caller = context.functions().at(caller_entry);
    const auto* after_source_block = find_source_block(caller);
    ASSERT_NE(after_source_block, nullptr);
    EXPECT_EQ(std::ranges::find(after_source_block->successors, target), after_source_block->successors.end());
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [jump_source](const Reference& reference) {
                                            return reference.source == jump_source;
                                        });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies contiguous target discovery never promotes an imported IAT slot to a new local function.
/// The stale computed-jump relation simulates provider evidence for a slot placed in executable memory and checks
/// that the Java-compatible boundary scan still treats the target as an external symbol.
TEST(SharedReturnCallsIntegrationTest, SkipsContiguousTargetsThatAreImportedIatSlots) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address jump_source = image_base + 0x1040U;
    constexpr Address next_entry = image_base + 0x1080U;
    constexpr Address imported_iat = image_base + 0x1100U;
    auto context = make_executable_context(image_base, 0x2000U, true, imported_iat);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::indirect_branch, imported_iat, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.add_reference(Reference{jump_source, imported_iat, ReferenceKind::computed_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.create_function(previous_entry));
    ASSERT_TRUE(context.create_function(next_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(context.functions().size(), 2U);
    EXPECT_EQ(context.function_at(imported_iat), nullptr);
    const auto retained_jump = std::ranges::find_if(context.references(), [&](const Reference& reference) {
        return reference.source == jump_source && reference.target == imported_iat;
    });
    ASSERT_NE(retained_jump, context.references().end());
    EXPECT_EQ(retained_jump->kind, ReferenceKind::computed_jump);
    EXPECT_EQ(retained_jump->flow_override, FlowOverride::none);
}

/// Verifies the Java default rejects conditional branches as shared returns.
TEST(SharedReturnCallsIntegrationTest, IgnoresConditionalFunctionJumpByDefault) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    constexpr Address target = 0x140001100ULL;
    constexpr Address source = 0x140001120ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(source, sleigh_runtime::FlowKind::conditional_branch, target, true, false)));
    ASSERT_TRUE(context.create_function(target));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [](const Reference& reference) { return reference.source == 0x140001120ULL; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::conditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);
}

/// Verifies a jump in an inter-function gap can create a missing target beyond a known function boundary.
TEST(SharedReturnCallsIntegrationTest, CreatesContiguousTargetFromInterFunctionGap) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    constexpr Address owner_entry = 0x140001000ULL;
    constexpr Address boundary_entry = 0x140001010ULL;
    constexpr Address jump_source = 0x140001005ULL;
    constexpr Address missing_target = 0x140001020ULL;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        jump_source, sleigh_runtime::FlowKind::branch, missing_target, false, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.create_function(boundary_entry));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_EQ(context.function_containing(jump_source), nullptr);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_NE(context.function_at(missing_target), nullptr);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [&](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->target, missing_target);
    EXPECT_EQ(converted->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies an unowned backward JMP to a one-instruction stack-indirect epilogue is discovered as a function.
TEST(SharedReturnCallsIntegrationTest, CreatesBackwardTargetForStackIndirectJumpEpilogue) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address preceding_function = image_base + 0x1000U;
    constexpr Address stack_indirect_epilogue = image_base + 0x1008U;
    constexpr Address boundary_function = image_base + 0x1010U;
    constexpr Address unowned_jump_source = image_base + 0x1020U;
    constexpr Address following_function = image_base + 0x1030U;
    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        preceding_function, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    // Model GTA5's `JMP qword ptr [RSP-8]`: terminal indirect flow with no statically known destination.
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        stack_indirect_epilogue, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        boundary_function, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        unowned_jump_source, sleigh_runtime::FlowKind::branch, stack_indirect_epilogue, false, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        following_function, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(preceding_function));
    ASSERT_TRUE(context.create_function(boundary_function));
    ASSERT_TRUE(context.create_function(following_function));
    ASSERT_EQ(context.function_at(stack_indirect_epilogue), nullptr);
    ASSERT_EQ(context.function_containing(unowned_jump_source), nullptr);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_NE(context.function_at(stack_indirect_epilogue), nullptr);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [unowned_jump_source](const Reference& reference) {
                                            return reference.source == unowned_jump_source;
                                        });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->target, stack_indirect_epilogue);
    EXPECT_EQ(converted->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies Java rejects a conditional-sibling candidate before it updates the boundary cache.
TEST(SharedReturnCallsIntegrationTest, SkipsConditionalSiblingBeforeRefreshingBoundaryCache) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address final_target = previous_entry + 0x10U;
    constexpr Address cached_seed_target = previous_entry + 0x20U;
    constexpr Address conditional_source = previous_entry + 0x30U;
    constexpr Address cached_seed_source = previous_entry + 0x40U;
    constexpr Address owner_entry = image_base + 0x2000U;
    constexpr Address forward_source = owner_entry + 0x20U;
    constexpr Address later_backward_source = owner_entry + 0x30U;
    constexpr Address next_entry = owner_entry + 0x80U;
    constexpr Address terminal_forward_target = owner_entry + 0xA0U;

    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(final_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(cached_seed_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        conditional_source, sleigh_runtime::FlowKind::conditional_branch, cached_seed_target, true, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        cached_seed_source, sleigh_runtime::FlowKind::branch, cached_seed_target, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        forward_source, sleigh_runtime::FlowKind::branch, terminal_forward_target, false, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        later_backward_source, sleigh_runtime::FlowKind::branch, final_target, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        terminal_forward_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(previous_entry));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(next_entry));
    ASSERT_EQ(context.function_at(final_target), nullptr);
    ASSERT_EQ(context.function_at(cached_seed_target), nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    std::vector<std::string> progress_phases;
    context.set_analyzer_work_progress_handler([&progress_phases](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Shared Return Calls") {
            progress_phases.push_back(snapshot.phase);
        }
    });
    const std::array selected_function_events{
        AnalysisEvent{EventKind::function_added, {owner_entry}},
        AnalysisEvent{EventKind::function_added, {next_entry}},
    };
    analyzer.analyze(context, selected_function_events, cancellation);

    EXPECT_NE(context.function_at(final_target), nullptr)
        << "The conditional-sibling candidate must not seed the older previous-function boundary";
    EXPECT_EQ(context.function_at(cached_seed_target), nullptr)
        << "Ghidra rejects an unconditional candidate when a conditional flow also reaches its destination";
    EXPECT_EQ(context.function_at(terminal_forward_target), nullptr)
        << "The intervening forward jump must be rejected by the Java terminal-target guard after it advances next";
    EXPECT_NE(std::ranges::find_if(progress_phases, [](const std::string& phase) {
                  return phase.starts_with("contiguous scan complete:") &&
                         phase.find("conditional-incoming 1") != std::string::npos;
              }),
              progress_phases.end());
}

/// Verifies an accepted backward candidate retains Java's cached previous boundary across a later forward jump.
TEST(SharedReturnCallsIntegrationTest, PreservesCachedPreviousFunctionAcrossForwardJump) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address candidate_target = previous_entry + 0x20U;
    constexpr Address initial_backward_source = previous_entry + 0x40U;
    constexpr Address owner_entry = image_base + 0x2000U;
    constexpr Address forward_source = owner_entry + 0x20U;
    constexpr Address later_backward_source = owner_entry + 0x30U;
    constexpr Address next_entry = owner_entry + 0x80U;
    constexpr Address forward_gap_target = owner_entry + 0xA0U;

    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        candidate_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        initial_backward_source, sleigh_runtime::FlowKind::branch, candidate_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        forward_source, sleigh_runtime::FlowKind::branch, forward_gap_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        later_backward_source, sleigh_runtime::FlowKind::branch, candidate_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        forward_gap_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(previous_entry));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(next_entry));
    ASSERT_EQ(context.function_at(candidate_target), nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array selected_function_events{
        AnalysisEvent{EventKind::function_added, {owner_entry}},
        AnalysisEvent{EventKind::function_added, {next_entry}},
    };
    analyzer.analyze(context, selected_function_events, cancellation);

    EXPECT_EQ(context.function_at(forward_gap_target), nullptr)
        << "Ghidra rejects a terminal target only after its forward jump advances the cached next-function boundary";
    EXPECT_EQ(context.function_at(candidate_target), nullptr)
        << "The accepted earlier back-jump retains the previous entry while the forward jump advances only next";
    const auto later_backward_reference = std::find_if(
        context.references().begin(), context.references().end(), [later_backward_source](const Reference& reference) {
            return reference.source == later_backward_source;
        });
    ASSERT_NE(later_backward_reference, context.references().end());
    EXPECT_EQ(later_backward_reference->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(later_backward_reference->flow_override, FlowOverride::none);
}

/// Verifies a jump target already owned by another body is still a new function entry when no function starts there.
TEST(SharedReturnCallsIntegrationTest, CreatesExactEntryInsideExistingFunctionBody) {
    auto context = load_shared_fixture("body_ranges");

    const auto exported_owner = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_owner, context.image().exported_symbols().end());
    const Address owner_entry = exported_owner->address_va;
    const Address jump_source = owner_entry + 2U;
    const auto jump = context.decode(jump_source);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_TRUE(jump->flow.target.has_value());
    const Address target_entry = jump->flow.target->offset;

    // Expand only PE provider functions so the owner body contains the cold jump target before Shared Return runs.
    AutoAnalysisManager provider_manager{context};
    auto provider_flow = std::make_unique<SharedReturnProviderRangeFlowAnalyzer>();
    auto* provider_flow_state = provider_flow.get();
    provider_manager.register_analyzer(std::move(provider_flow));
    // This focused fixture needs function-added callbacks from provider seeding. The full imported-memory-set entry
    // point intentionally seeds loader-owned .pdata functions without re-announcing them to analyzers.
    const std::array<Address, 0U> no_memory_seeds{};
    const auto provider_analysis = provider_manager.analyze(no_memory_seeds);
    ASSERT_TRUE(provider_analysis.completed);
    EXPECT_TRUE(provider_analysis.errors.empty());
    EXPECT_TRUE(provider_flow_state->processed_entries.contains(owner_entry));
    const Function* owner_body_before = context.function_at(owner_entry);
    ASSERT_NE(owner_body_before, nullptr);
    EXPECT_EQ(owner_body_before->body_ranges,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 6U}, {target_entry, target_entry + 3U}}));

    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    const Function* owner_before = context.function_containing(target_entry);
    ASSERT_NE(owner_before, nullptr);
    EXPECT_EQ(owner_before->entry, owner_entry);
    EXPECT_FALSE(context.functions().contains(target_entry));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    // A real Ghidra function analyzer callback receives the newly added owner's entry rather than a full-context scan.
    const std::array owner_added_event{AnalysisEvent{EventKind::function_added, {owner_entry}}};
    analyzer.analyze(context, owner_added_event, cancellation);

    ASSERT_TRUE(context.functions().contains(target_entry));
    const Function* target_function = context.function_at(target_entry);
    ASSERT_NE(target_function, nullptr);
    EXPECT_EQ(target_function->entry, target_entry);
    const Function* owner_after = context.function_at(owner_entry);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [target_entry](const AddressRange& range) {
        return range.contains(target_entry);
    }));
    // Ghidra schedules another callback after queued function creation; that event processes jumps into the new entry.
    const std::array function_added_event{AnalysisEvent{EventKind::function_added, {target_entry},
                                                        context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, function_added_event, cancellation);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [jump_source](const Reference& reference) {
                                            return reference.source == jump_source;
                                        });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies a backward jump into an owner's earlier disjoint body range follows the Ghidra candidate rule.
TEST(SharedReturnCallsIntegrationTest, CreatesBackwardTargetInsideExistingDisjointFunctionBody) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_calls.exe");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    prepare_fixture_listing(context);

    const auto owner_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "shared_return_backward_body_owner"; });
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address owner_entry = owner_symbol->address_va;
    const Address jump_source = owner_entry + 2U;
    const auto jump_instruction = context.instructions().find(jump_source);
    ASSERT_NE(jump_instruction, context.instructions().end());
    ASSERT_EQ(jump_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(jump_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = jump_instruction->second.instruction.flow.target->offset;
    ASSERT_LT(target_entry, owner_entry);
    ASSERT_NE(context.instructions().find(target_entry), context.instructions().end());
    ASSERT_EQ(context.function_at(target_entry), nullptr);

    // Following the owner's direct JMP gives it a disjoint body range at the target without defining a function there.
    ASSERT_TRUE(context.create_function(owner_entry));
    const Function* owner_before = context.function_at(owner_entry);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_GT(owner_before->body_ranges.size(), 1U);
    ASSERT_NE(context.function_containing(target_entry), nullptr);
    ASSERT_EQ(context.function_containing(target_entry)->entry, owner_entry);
    ASSERT_EQ(context.function_at(target_entry), nullptr);

    std::vector<AnalysisMutation> creation_mutations;
    context.set_event_observer([&creation_mutations](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::function_body_changed || mutation.kind == EventKind::symbol_added ||
            mutation.kind == EventKind::function_added) {
            creation_mutations.push_back(mutation);
        }
    });

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array owner_added_event{AnalysisEvent{EventKind::function_added, {owner_entry}}};
    analyzer.analyze(context, owner_added_event, cancellation);

    const Function* target_function = context.function_at(target_entry);
    ASSERT_NE(target_function, nullptr);
    EXPECT_EQ(target_function->entry, target_entry);
    const Function* owner_after = context.function_at(owner_entry);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [target_entry](const AddressRange& range) {
        return range.contains(target_entry);
    }));

    const auto owner_body_change = std::ranges::find_if(creation_mutations, [owner_entry](const AnalysisMutation& m) {
        return m.kind == EventKind::function_body_changed && m.address == owner_entry;
    });
    const auto target_symbol_change = std::ranges::find_if(creation_mutations, [target_entry](const AnalysisMutation& m) {
        return m.kind == EventKind::symbol_added && m.address == target_entry;
    });
    const auto target_function_add = std::ranges::find_if(creation_mutations, [target_entry](const AnalysisMutation& m) {
        return m.kind == EventKind::function_added && m.address == target_entry;
    });
    ASSERT_NE(owner_body_change, creation_mutations.end());
    ASSERT_NE(target_symbol_change, creation_mutations.end());
    ASSERT_NE(target_function_add, creation_mutations.end());
    EXPECT_LT(std::distance(creation_mutations.begin(), owner_body_change),
              std::distance(creation_mutations.begin(), target_symbol_change))
        << "Ghidra subtracts the overlapping owner body before creating the candidate function symbol";
    EXPECT_LT(std::distance(creation_mutations.begin(), owner_body_change),
              std::distance(creation_mutations.begin(), target_function_add))
        << "Ghidra emits FUNCTION_BODY_CHANGED before FUNCTION_ADDED for the same CreateFunctionCmd";

    const std::array target_added_event{AnalysisEvent{EventKind::function_added, {target_entry},
                                                      context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, target_added_event, cancellation);
    const auto converted_jump = std::ranges::find_if(
        context.references(), [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(converted_jump, context.references().end());
    EXPECT_EQ(converted_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted_jump->flow_override, FlowOverride::call_return);
}

/// Verifies the instruction-analyzer callback promotes a backward target already owned by another function body.
TEST(SharedReturnCallsIntegrationTest, InstructionCallbackCreatesBackwardTargetInsideExistingFunctionBody) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_calls.exe");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    prepare_fixture_listing(context);

    const auto owner_symbol = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "shared_return_backward_body_owner"; });
    ASSERT_NE(owner_symbol, context.image().exported_symbols().end());
    const Address owner_entry = owner_symbol->address_va;
    const Address jump_source = owner_entry + 2U;
    const auto jump_instruction = context.instructions().find(jump_source);
    ASSERT_NE(jump_instruction, context.instructions().end());
    ASSERT_TRUE(jump_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = jump_instruction->second.instruction.flow.target->offset;

    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_EQ(context.function_at(target_entry), nullptr);
    ASSERT_NE(context.function_containing(target_entry), nullptr);
    ASSERT_EQ(context.function_containing(target_entry)->entry, owner_entry);

    const Address changed_jump_source = owner_entry + 0x100U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        changed_jump_source, sleigh_runtime::FlowKind::branch, owner_entry, false, true)));

    SharedReturnCallsAnalyzer analyzer{SharedReturnCallbackMode::instruction};
    CancellationToken cancellation;
    const std::array code_added_event{AnalysisEvent{EventKind::code_added, {changed_jump_source}}};
    analyzer.analyze(context, code_added_event, cancellation);

    const Function* promoted = context.function_at(target_entry);
    ASSERT_NE(promoted, nullptr)
        << "The code-added callback selected the owner function, then should discover its backward shared-return target";
    EXPECT_FALSE(std::ranges::any_of(context.function_at(owner_entry)->body_ranges,
                                     [target_entry](const AddressRange& range) {
                                         return range.contains(target_entry);
                                     }));
}

/// Verifies a backward JMP in the selected boundary interval can promote an owned one-instruction thunk.
TEST(SharedReturnCallsIntegrationTest, CreatesBackwardThunkTargetFromBoundaryScan) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address thunk_entry = image_base + 0x1000U;
    constexpr Address thunk_destination = image_base + 0x1100U;
    constexpr Address owner_entry = image_base + 0x2000U;
    constexpr Address jump_source = image_base + 0x2008U;
    constexpr Address selected_boundary = image_base + 0x2020U;

    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    // The candidate is itself a thunk, and an existing function supplies its terminal JMP destination.
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        thunk_entry, sleigh_runtime::FlowKind::branch, thunk_destination, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(thunk_destination, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(thunk_destination));

    // The owner falls through to the candidate source; its backward target is not pre-created as part of the owner.
    for (Address address = owner_entry; address < jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, thunk_entry, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(selected_boundary));

    const Function* owner_before = context.function_at(owner_entry);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_EQ(context.function_at(thunk_entry), nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    // The selected successor callback scans its preceding address interval, matching Ghidra's checkAboveFunction.
    const std::array boundary_added_event{AnalysisEvent{EventKind::function_added, {selected_boundary}}};
    analyzer.analyze(context, boundary_added_event, cancellation);

    const Function* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr);
    EXPECT_TRUE(thunk->thunk);
    EXPECT_EQ(thunk->thunk_target, thunk_destination);
    const Function* owner_after = context.function_at(owner_entry);
    ASSERT_NE(owner_after, nullptr);
    const Function* thunk_owner = context.function_containing(thunk_entry);
    ASSERT_NE(thunk_owner, nullptr);
    EXPECT_EQ(thunk_owner->entry, thunk_entry);

    const std::array thunk_added_event{AnalysisEvent{EventKind::function_added, {thunk_entry},
                                                     context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, thunk_added_event, cancellation);
    const auto converted_jump = std::ranges::find_if(
        context.references(), [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(converted_jump, context.references().end());
    EXPECT_EQ(converted_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted_jump->flow_override, FlowOverride::call_return);
}

/// Verifies the same backward owned-thunk case with a real PE fixture suitable for a Ghidra comparison.
TEST(SharedReturnCallsIntegrationTest, CreatesBackwardOwnedThunkFromPeFixture) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_backward_owned_thunk.exe");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto destination_entry = find_export("shared_return_owned_thunk_destination");
    const auto owner_entry = find_export("shared_return_owned_thunk_owner");
    const auto boundary_entry = find_export("shared_return_owned_thunk_boundary");
    ASSERT_TRUE(destination_entry.has_value());
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(boundary_entry.has_value());

    const auto owner_instruction = context.instructions().find(*owner_entry);
    ASSERT_NE(owner_instruction, context.instructions().end());
    ASSERT_EQ(owner_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(owner_instruction->second.instruction.flow.target.has_value());
    EXPECT_EQ(owner_instruction->second.instruction.flow.target->offset, *destination_entry);

    const auto jump_source_instruction = std::find_if(
        context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
            return item.first > *owner_entry && item.first < *boundary_entry &&
                   item.second.instruction.flow.kind == sleigh_runtime::FlowKind::branch &&
                   item.second.instruction.flow.target &&
                   item.second.instruction.flow.target->offset < *destination_entry &&
                   item.second.instruction.flow.target->offset < *owner_entry;
        });
    ASSERT_NE(jump_source_instruction, context.instructions().end());
    const Address jump_source = jump_source_instruction->first;
    const Address thunk_entry = jump_source_instruction->second.instruction.flow.target->offset;
    ASSERT_LT(thunk_entry, *destination_entry);
    ASSERT_LT(*destination_entry, *owner_entry);

    ASSERT_TRUE(context.create_function(*destination_entry));
    ASSERT_TRUE(context.create_function(*owner_entry));
    ASSERT_TRUE(context.create_function(*boundary_entry));
    const Function* owner_before = context.function_at(*owner_entry);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_GT(owner_before->body_ranges.size(), 1U);
    ASSERT_TRUE(std::ranges::any_of(owner_before->body_ranges, [thunk_entry](const AddressRange& range) {
        return range.contains(thunk_entry);
    }));
    ASSERT_EQ(context.function_at(thunk_entry), nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array boundary_added_event{AnalysisEvent{EventKind::function_added, {*boundary_entry}}};
    analyzer.analyze(context, boundary_added_event, cancellation);

    const Function* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr);
    EXPECT_TRUE(thunk->thunk);
    EXPECT_EQ(thunk->thunk_target, *destination_entry);
    const Function* owner_after = context.function_at(*owner_entry);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [thunk_entry](const AddressRange& range) {
        return range.contains(thunk_entry);
    }));

    const std::array thunk_added_event{AnalysisEvent{EventKind::function_added, {thunk_entry},
                                                     context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, thunk_added_event, cancellation);
    const auto converted_jump = std::ranges::find_if(
        context.references(), [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(converted_jump, context.references().end());
    EXPECT_EQ(converted_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted_jump->flow_override, FlowOverride::call_return);
}

/// Verifies creating an owned forward-jump thunk also creates its decoded local target, as Ghidra does.
TEST(SharedReturnCallsIntegrationTest, CreatesForwardOwnedThunkTargetAsCreateFunctionSideEffect) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_owned_forward_thunk_target.exe");
    context.options().seed_provider_functions = false;
    context.options().retain_decoded_pcode = false;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto owner_entry = find_export("shared_return_owned_forward_thunk_owner");
    const auto wrapper_entry = find_export("shared_return_owned_forward_thunk_wrapper");
    const auto target_entry = find_export("shared_return_owned_forward_thunk_target");
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_TRUE(target_entry.has_value());
    ASSERT_LT(*owner_entry, *wrapper_entry);
    ASSERT_LT(*wrapper_entry, *target_entry);

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_EQ(wrapper_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    EXPECT_EQ(wrapper_instruction->second.instruction.flow.target->offset, *target_entry);
    EXPECT_EQ(context.thunk_target(*wrapper_entry), target_entry);

    ASSERT_TRUE(context.create_function(*owner_entry));
    const Function* owner_before = context.function_at(*owner_entry);
    ASSERT_NE(owner_before, nullptr);
    const Function* wrapper_owner_before = context.function_containing(*wrapper_entry);
    const Function* target_owner_before = context.function_containing(*target_entry);
    ASSERT_NE(wrapper_owner_before, nullptr);
    ASSERT_NE(target_owner_before, nullptr);
    EXPECT_EQ(wrapper_owner_before->entry, *owner_entry);
    EXPECT_EQ(target_owner_before->entry, *owner_entry);
    EXPECT_EQ(context.function_at(*wrapper_entry), nullptr);
    EXPECT_EQ(context.function_at(*target_entry), nullptr);

    ASSERT_TRUE(context.create_function(*wrapper_entry));
    const Function* wrapper = context.function_at(*wrapper_entry);
    const Function* target = context.function_at(*target_entry);
    const Function* owner_after = context.function_at(*owner_entry);
    ASSERT_NE(wrapper, nullptr);
    ASSERT_NE(target, nullptr);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, target_entry);
    EXPECT_EQ(wrapper->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry +
                                                               wrapper_instruction->second.instruction.length - 1U}}));
    EXPECT_EQ(target->body_ranges, (std::vector<AddressRange>{{*target_entry, *target_entry}}));
    EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [wrapper_entry](const AddressRange& range) {
        return range.contains(*wrapper_entry);
    }));
    EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [target_entry](const AddressRange& range) {
        return range.contains(*target_entry);
    }));
}

/// Verifies a candidate below a later owner's entry cannot promote a target retained beyond that entry.
TEST(SharedReturnCallsIntegrationTest, PreservesOwnedTargetBeyondLaterFunctionEntry) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_owned_forward_thunk_target.exe");
    context.options().seed_provider_functions = false;
    context.options().retain_decoded_pcode = false;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto wrapper_entry = find_export("shared_return_later_owner_thunk_wrapper");
    const auto owner_entry = find_export("shared_return_later_owner_thunk_owner");
    const auto target_entry = find_export("shared_return_later_owner_thunk_target");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(target_entry.has_value());
    ASSERT_LT(*wrapper_entry, *owner_entry);
    ASSERT_LT(*owner_entry, *target_entry);

    ASSERT_TRUE(context.create_function(*owner_entry));
    const Function* owner_before = context.function_at(*owner_entry);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_EQ(context.function_containing(*target_entry), owner_before);
    EXPECT_EQ(context.function_at(*target_entry), nullptr);
    EXPECT_EQ(context.function_containing(*wrapper_entry), nullptr);

    // Ghidra subtracts only [candidate entry, next function entry - 1] from a later owner. The target lies after that
    // boundary, so it remains owned and CreateThunkFunctionCmd must not manufacture an overlapping target function.
    ASSERT_TRUE(context.create_function(*wrapper_entry));
    const Function* wrapper = context.function_at(*wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_FALSE(wrapper->thunk_target.has_value());
    EXPECT_EQ(context.function_at(*target_entry), nullptr);
    EXPECT_EQ(context.function_containing(*target_entry), context.function_at(*owner_entry));
    EXPECT_EQ(context.function_containing(*wrapper_entry), wrapper);
    EXPECT_FALSE(std::ranges::any_of(wrapper->body_ranges, [target_entry](const AddressRange& range) {
        return range.contains(*target_entry);
    }));
}

/// Verifies nested thunk resolution observes the outer CreateFunctionCmd body carve before creating its target chain.
TEST(SharedReturnCallsIntegrationTest, ResolvesNestedThunkAfterOuterBodyCarve) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_owned_forward_thunk_target.exe");
    context.options().seed_provider_functions = false;
    context.options().retain_decoded_pcode = false;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto owner_entry = find_export("shared_return_nested_thunk_owner");
    const auto outer_entry = find_export("shared_return_nested_thunk_outer");
    const auto target_entry = find_export("shared_return_nested_thunk_target");
    const auto inner_entry = find_export("shared_return_nested_thunk_inner");
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(outer_entry.has_value());
    ASSERT_TRUE(target_entry.has_value());
    ASSERT_TRUE(inner_entry.has_value());
    ASSERT_LT(*owner_entry, *outer_entry);
    ASSERT_LT(*outer_entry, *target_entry);
    ASSERT_LT(*target_entry, *inner_entry);

    ASSERT_TRUE(context.create_function(*owner_entry));
    const Function* owner_before = context.function_at(*owner_entry);
    ASSERT_NE(owner_before, nullptr);
    EXPECT_EQ(context.function_containing(*outer_entry), owner_before);
    EXPECT_EQ(context.function_containing(*target_entry), owner_before);
    EXPECT_EQ(context.function_containing(*inner_entry), owner_before);
    EXPECT_EQ(context.function_at(*outer_entry), nullptr);
    EXPECT_EQ(context.function_at(*target_entry), nullptr);
    EXPECT_EQ(context.function_at(*inner_entry), nullptr);

    // Java computes and carves the complete outer flow body before resolveThunk recursively creates inner and target.
    std::vector<std::pair<EventKind, Address>> observed_steps;
    context.set_event_observer([&observed_steps](const AnalysisContext&, const AnalysisMutation& event) {
        if (event.kind == EventKind::function_body_changed || event.kind == EventKind::function_added) {
            observed_steps.emplace_back(event.kind, event.address);
        }
    });
    ASSERT_TRUE(context.create_function(*outer_entry));
    const Function* outer = context.function_at(*outer_entry);
    const Function* inner = context.function_at(*inner_entry);
    const Function* target = context.function_at(*target_entry);
    ASSERT_NE(outer, nullptr);
    ASSERT_NE(inner, nullptr);
    ASSERT_NE(target, nullptr);
    EXPECT_TRUE(outer->thunk);
    EXPECT_EQ(outer->thunk_target, inner_entry);
    EXPECT_TRUE(inner->thunk);
    EXPECT_EQ(inner->thunk_target, target_entry);
    const Function* owner_after = context.function_at(*owner_entry);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_EQ(owner_after->body_ranges, (std::vector<AddressRange>{{*owner_entry, *owner_entry + 1U}}));
    EXPECT_EQ(outer->body_ranges, (std::vector<AddressRange>{{*outer_entry, *outer_entry + 4U}}));
    EXPECT_EQ(target->body_ranges, (std::vector<AddressRange>{{*target_entry, *target_entry}}));
    EXPECT_EQ(inner->body_ranges, (std::vector<AddressRange>{{*inner_entry, *inner_entry + 4U}}));
    for (const Address carved_entry : {*outer_entry, *target_entry, *inner_entry}) {
        EXPECT_FALSE(std::ranges::any_of(owner_after->body_ranges, [carved_entry](const AddressRange& range) {
            return range.contains(carved_entry);
        }));
    }
    EXPECT_EQ(observed_steps,
              (std::vector<std::pair<EventKind, Address>>{
                  {EventKind::function_body_changed, *owner_entry},
                  {EventKind::function_added, *target_entry},
                  {EventKind::function_added, *inner_entry},
                  {EventKind::function_added, *outer_entry}}));
}

/// Verifies a lower function candidate cannot steal a forward disjoint range already owned by a higher function.
TEST(SharedReturnCallsIntegrationTest, CreatesLowerCandidateWithoutStealingHigherOwnersForwardDisjointBody) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_forward_body_overlap.exe");
    context.options().seed_provider_functions = false;
    prepare_fixture_listing(context);

    /// Resolves one named PE export so native setup uses the same stable symbols as the Java fixture probe.
    /// @param name Export name whose image-relative address is required.
    /// @return Export virtual address, or no value when the fixture does not define the requested symbol.
    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto symbol = std::find_if(
            context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
            [name](const pe::ExportedSymbol& candidate) { return candidate.name == name; });
        if (symbol == context.image().exported_symbols().end()) {
            // Missing symbols are asserted by the caller so the test reports which fixture contract failed.
            return std::nullopt;
        }
        return symbol->address_va;
    };
    const auto candidate_entry = find_export("shared_return_forward_body_candidate");
    const auto owner_entry = find_export("shared_return_forward_body_owner");
    const auto target_entry = find_export("shared_return_forward_body_target");
    ASSERT_TRUE(candidate_entry.has_value());
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(target_entry.has_value());
    ASSERT_LT(*candidate_entry, *owner_entry);
    ASSERT_LT(*owner_entry, *target_entry);

    // The owner is established first and follows its direct JMP into a later, disjoint target range.
    ASSERT_TRUE(context.create_function(*owner_entry));
    const Function* owner_before = context.function_at(*owner_entry);
    ASSERT_NE(owner_before, nullptr);
    EXPECT_EQ(owner_before->body_ranges,
              (std::vector<AddressRange>{{*owner_entry, *owner_entry + 6U}, {*target_entry, *target_entry}}));
    ASSERT_NE(context.function_containing(*target_entry), nullptr);
    EXPECT_EQ(context.function_containing(*target_entry)->entry, *owner_entry);
    EXPECT_EQ(context.function_at(*target_entry), nullptr);

    // Creating the lower conditional candidate must preserve the higher owner's already-claimed forward range.
    ASSERT_TRUE(context.create_function(*candidate_entry));
    const Function* candidate_after = context.function_at(*candidate_entry);
    ASSERT_NE(candidate_after, nullptr);
    const Function* target_owner = context.function_containing(*target_entry);
    ASSERT_NE(target_owner, nullptr);
    EXPECT_EQ(target_owner->entry, *owner_entry);
    EXPECT_EQ(candidate_after->body_ranges,
              (std::vector<AddressRange>{{*candidate_entry, *candidate_entry + 6U}}));
    EXPECT_FALSE(std::ranges::any_of(candidate_after->body_ranges, [target_entry](const AddressRange& range) {
        return range.contains(*target_entry);
    }));
}

/// Verifies native placeholder repair resolves the same local thunk target and body as Ghidra's Java fixup command.
TEST(SharedReturnCallsIntegrationTest, RepairsThunkPlaceholderWhileCreatingDecodedTargetFunction) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_thunk_placeholder_repair.exe");
    context.options().seed_provider_functions = false;
    prepare_fixture_listing(context);

    /// Resolves the wrapper export used to seed the one-byte placeholder in the native context.
    /// @param name Exact PE export name declared by the standalone thunk-repair fixture.
    /// @return Export virtual address, or no value when the fixture does not retain the requested symbol.
    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        if (found == symbols.end()) {
            // Keep a missing export visible as a focused fixture-contract failure at the call site.
            return std::nullopt;
        }
        return found->address_va;
    };
    const auto wrapper_entry = find_export("shared_return_thunk_placeholder_wrapper");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_EQ(context.function_at(*wrapper_entry), nullptr);

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_EQ(wrapper_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = wrapper_instruction->second.instruction.flow.target->offset;
    ASSERT_NE(context.instructions().find(target_entry), context.instructions().end());
    EXPECT_EQ(context.function_at(target_entry), nullptr);
    EXPECT_TRUE(context.create_function_placeholder(*wrapper_entry));
    ASSERT_EQ(context.function_at(*wrapper_entry)->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry}}));

    // Body repair follows the decoded thunk target, creates that exact target function, then commits the wrapper.
    ASSERT_TRUE(context.rebuild_function_body(*wrapper_entry));
    const Function* wrapper_after = context.function_at(*wrapper_entry);
    const Function* target_after = context.function_at(target_entry);
    ASSERT_NE(wrapper_after, nullptr);
    ASSERT_NE(target_after, nullptr);
    EXPECT_TRUE(wrapper_after->thunk);
    ASSERT_TRUE(wrapper_after->thunk_target.has_value());
    EXPECT_EQ(*wrapper_after->thunk_target, target_entry);
    EXPECT_EQ(wrapper_after->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry +
                                                                  wrapper_instruction->second.instruction.length - 1U}}));

    const auto target_instruction = context.instructions().find(target_entry);
    ASSERT_NE(target_instruction, context.instructions().end());
    ASSERT_TRUE(target_instruction->second.instruction.flow.target.has_value());
    const Address cold_path = target_instruction->second.instruction.flow.target->offset;
    const auto cold_instruction = context.instructions().find(cold_path);
    ASSERT_NE(cold_instruction, context.instructions().end());
    ASSERT_TRUE(cold_instruction->second.instruction.flow.target.has_value());
    const Address ultimate_target = cold_instruction->second.instruction.flow.target->offset;
    const auto ultimate_instruction = context.instructions().find(ultimate_target);
    ASSERT_NE(ultimate_instruction, context.instructions().end());
    EXPECT_EQ(target_after->body_ranges,
              (std::vector<AddressRange>{{target_entry, target_entry + 6U},
                                         {cold_path, cold_path + cold_instruction->second.instruction.length - 1U},
                                         {ultimate_target, ultimate_target +
                                                                ultimate_instruction->second.instruction.length - 1U}}));
}

/// Verifies a newly resolved thunk target keeps its backwards body range instead of leaking it onto the wrapper.
TEST(SharedReturnCallsIntegrationTest, RepairsThunkPlaceholderWithBackwardTargetBodyRange) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_thunk_backward_body_repair.exe");
    context.options().seed_provider_functions = false;
    prepare_fixture_listing(context);

    /// Resolves the exported wrapper address while keeping fixture lookup failures explicit.
    /// @param name Exact PE export name declared by the backward-body fixture.
    /// @return Export virtual address, or no value when the fixture does not retain the requested symbol.
    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        if (found == symbols.end()) {
            // Report a missing export through the test assertion rather than hiding a malformed fixture.
            return std::nullopt;
        }
        return found->address_va;
    };
    const auto wrapper_entry = find_export("shared_return_thunk_placeholder_backward_wrapper");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_EQ(context.function_at(*wrapper_entry), nullptr);

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_EQ(wrapper_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = wrapper_instruction->second.instruction.flow.target->offset;
    const auto target_instruction = context.instructions().find(target_entry);
    ASSERT_NE(target_instruction, context.instructions().end());
    ASSERT_EQ(target_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(target_instruction->second.instruction.flow.target.has_value());
    const Address backward_target = target_instruction->second.instruction.flow.target->offset;
    ASSERT_LT(backward_target, *wrapper_entry);
    EXPECT_EQ(context.function_at(target_entry), nullptr);

    EXPECT_TRUE(context.create_function_placeholder(*wrapper_entry));
    ASSERT_EQ(context.function_at(*wrapper_entry)->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry}}));

    // Java's fixup resolves the unknown target, then retains only the wrapper instruction as the thunk body.
    ASSERT_TRUE(context.rebuild_function_body(*wrapper_entry));
    const Function* wrapper_after = context.function_at(*wrapper_entry);
    const Function* target_after = context.function_at(target_entry);
    ASSERT_NE(wrapper_after, nullptr);
    ASSERT_NE(target_after, nullptr);
    EXPECT_TRUE(wrapper_after->thunk);
    ASSERT_TRUE(wrapper_after->thunk_target.has_value());
    EXPECT_EQ(*wrapper_after->thunk_target, target_entry);
    EXPECT_EQ(wrapper_after->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry +
                                                               wrapper_instruction->second.instruction.length - 1U}}));
    const auto backward_instruction = context.instructions().find(backward_target);
    ASSERT_NE(backward_instruction, context.instructions().end());
    EXPECT_EQ(target_after->body_ranges,
              (std::vector<AddressRange>{{backward_target,
                                          backward_target + backward_instruction->second.instruction.length - 1U},
                                         {target_entry,
                                          target_entry + target_instruction->second.instruction.length}}));
}

/// Verifies a thunk body excludes target-owned code that lies numerically between the wrapper and its target.
TEST(SharedReturnCallsIntegrationTest, DoesNotAbsorbInterleavedCodeFromResolvedThunkTarget) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_thunk_interleaved_body.exe");
    context.options().seed_provider_functions = false;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& item) {
            return item.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto wrapper_entry = find_export("shared_return_thunk_interleaved_wrapper");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_EQ(context.function_at(*wrapper_entry), nullptr);

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_EQ(wrapper_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = wrapper_instruction->second.instruction.flow.target->offset;
    const auto secondary_instruction = std::find_if(
        context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
            return item.first > *wrapper_entry && item.first < target_entry &&
                   item.second.instruction.flow.kind == sleigh_runtime::FlowKind::branch;
        });
    ASSERT_NE(secondary_instruction, context.instructions().end());
    const Address secondary_entry = secondary_instruction->first;
    const auto target_instruction = context.instructions().find(target_entry);
    ASSERT_NE(target_instruction, context.instructions().end());
    ASSERT_EQ(target_instruction->second.instruction.flow.kind, sleigh_runtime::FlowKind::conditional_branch);
    ASSERT_TRUE(target_instruction->second.instruction.flow.target.has_value());
    ASSERT_EQ(target_instruction->second.instruction.flow.target->offset, secondary_entry);
    ASSERT_EQ(context.function_at(target_entry), nullptr);

    // Ghidra's matching provider repair sees the referenced function before the wrapper callback. Establish that
    // boundary first so the test isolates target-body ownership rather than function-discovery scheduling.
    ASSERT_TRUE(context.create_function(target_entry));
    const Function* target_before_repair = context.function_at(target_entry);
    ASSERT_NE(target_before_repair, nullptr);
    ASSERT_TRUE(target_before_repair->instruction_starts.contains(secondary_entry));

    ASSERT_TRUE(context.create_function_placeholder(*wrapper_entry));
    ASSERT_TRUE(context.rebuild_function_body(*wrapper_entry));

    const Function* wrapper = context.function_at(*wrapper_entry);
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(wrapper, nullptr);
    ASSERT_NE(target, nullptr);
    ASSERT_TRUE(wrapper->thunk);
    ASSERT_TRUE(wrapper->thunk_target.has_value());
    EXPECT_EQ(*wrapper->thunk_target, target_entry);
    EXPECT_EQ(wrapper->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry, *wrapper_entry +
                                                                wrapper_instruction->second.instruction.length - 1U}}));
    EXPECT_FALSE(wrapper->instruction_starts.contains(secondary_entry));
    EXPECT_TRUE(target->instruction_starts.contains(secondary_entry));
}

/// Verifies target creation during thunk repair preserves Ghidra's directional body ownership.
TEST(SharedReturnCallsIntegrationTest, ResolvesThunkTargetDuringRepairMatchesGhidraBodyOwnership) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_thunk_interleaved_body.exe");
    context.options().seed_provider_functions = false;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& item) {
            return item.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto wrapper_entry = find_export("shared_return_thunk_interleaved_wrapper");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_EQ(context.function_at(*wrapper_entry), nullptr);

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = wrapper_instruction->second.instruction.flow.target->offset;
    const auto secondary_instruction = std::find_if(
        context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
            return item.first > *wrapper_entry && item.first < target_entry &&
                   item.second.instruction.flow.kind == sleigh_runtime::FlowKind::branch;
        });
    ASSERT_NE(secondary_instruction, context.instructions().end());
    const Address secondary_entry = secondary_instruction->first;
    ASSERT_EQ(context.function_at(target_entry), nullptr);

    // Unlike the pre-resolved case above, this makes rebuild_function_body discover the target itself. Ghidra's
    // CreateFunctionCmd repair gives the wrapper the interleaved range and leaves that range out of the new target.
    ASSERT_TRUE(context.create_function_placeholder(*wrapper_entry));
    ASSERT_TRUE(context.rebuild_function_body(*wrapper_entry));

    const Function* wrapper = context.function_at(*wrapper_entry);
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(wrapper, nullptr);
    ASSERT_NE(target, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->body_ranges,
              (std::vector<AddressRange>{{*wrapper_entry,
                                          secondary_entry + secondary_instruction->second.instruction.length - 1U}}));
    EXPECT_TRUE(wrapper->instruction_starts.contains(secondary_entry));
    EXPECT_FALSE(target->instruction_starts.contains(secondary_entry));
}

/// Verifies Java rejects a backward target when the owned body has a conditional flow to that same address.
TEST(SharedReturnCallsIntegrationTest, SkipsBackwardJumpTargetWithConditionalIncomingFromOwnedBody) {
    auto context = load_fixture("shared_return_calls", "test_shared_return_thunk_interleaved_body.exe");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    prepare_fixture_listing(context);

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& item) {
            return item.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto wrapper_entry = find_export("shared_return_thunk_interleaved_wrapper");
    const auto caller_entry = find_export("shared_return_thunk_interleaved_caller");
    const auto successor_entry = find_export("shared_return_thunk_interleaved_successor");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_TRUE(caller_entry.has_value());
    ASSERT_TRUE(successor_entry.has_value());

    const auto wrapper_instruction = context.instructions().find(*wrapper_entry);
    ASSERT_NE(wrapper_instruction, context.instructions().end());
    ASSERT_TRUE(wrapper_instruction->second.instruction.flow.target.has_value());
    const Address target_entry = wrapper_instruction->second.instruction.flow.target->offset;
    const auto secondary_instruction = std::find_if(
        context.instructions().begin(), context.instructions().end(), [&](const auto& item) {
            return item.first > *wrapper_entry && item.first < target_entry &&
                   item.second.instruction.flow.kind == sleigh_runtime::FlowKind::branch;
        });
    ASSERT_NE(secondary_instruction, context.instructions().end());
    const Address secondary_entry = secondary_instruction->first;
    const Address caller_jump = *caller_entry + 1U;

    // Match the GTA5 ordering: the referenced function's flow walk first claims the interleaved jump.
    ASSERT_TRUE(context.create_function(target_entry));
    const Function* target_before = context.function_at(target_entry);
    ASSERT_NE(target_before, nullptr);
    ASSERT_TRUE(std::ranges::any_of(target_before->body_ranges, [secondary_entry](const AddressRange& range) {
        return range.contains(secondary_entry);
    }));
    ASSERT_EQ(context.function_at(secondary_entry), nullptr);

    ASSERT_TRUE(context.create_function_placeholder(*wrapper_entry));
    ASSERT_TRUE(context.rebuild_function_body(*wrapper_entry));
    const Function* wrapper_before = context.function_at(*wrapper_entry);
    ASSERT_NE(wrapper_before, nullptr);
    EXPECT_TRUE(wrapper_before->thunk);
    EXPECT_FALSE(std::ranges::any_of(wrapper_before->body_ranges, [secondary_entry](const AddressRange& range) {
        return range.contains(secondary_entry);
    }));

    // The later function has a one-byte NOP before its backward jump, so the source is not itself a thunk.
    ASSERT_TRUE(context.create_function(*caller_entry));
    ASSERT_TRUE(context.create_function(*successor_entry));
    const Function* caller = context.function_at(*caller_entry);
    ASSERT_NE(caller, nullptr);
    ASSERT_TRUE(std::ranges::any_of(caller->body_ranges, [caller_jump](const AddressRange& range) {
        return range.contains(caller_jump);
    }));
    ASSERT_NE(context.function_at(*successor_entry), nullptr);
    const auto source_reference = std::find_if(
        context.references().begin(), context.references().end(), [caller_jump](const Reference& reference) {
            return reference.source == caller_jump;
        });
    ASSERT_NE(source_reference, context.references().end());
    ASSERT_EQ(source_reference->target, secondary_entry);
    ASSERT_EQ(source_reference->kind, ReferenceKind::unconditional_jump);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    std::vector<std::string> progress_phases;
    context.set_analyzer_work_progress_handler([&progress_phases](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Shared Return Calls") {
            progress_phases.push_back(progress.phase);
        }
    });
    // Java's checkAboveFunction() for the successor includes [caller_entry, successor_entry], while the callback
    // for caller_entry itself deletes its own single-range body from the scan set.
    const std::array successor_added_event{AnalysisEvent{EventKind::function_added, {*successor_entry}}};
    analyzer.analyze(context, successor_added_event, cancellation);

    std::string progress_summary;
    for (const auto& phase : progress_phases) {
        progress_summary += phase + " | ";
    }
    SCOPED_TRACE(std::format("wrapper=0x{:X}, target=0x{:X}, secondary=0x{:X}, caller=0x{:X}, successor=0x{:X}, "
                             "phases={}",
                             *wrapper_entry, target_entry, secondary_entry, *caller_entry, *successor_entry,
                             progress_summary));
    EXPECT_EQ(context.function_at(secondary_entry), nullptr)
        << "The target function already contains a conditional flow to this address";
    const Function* target_after = context.function_at(target_entry);
    ASSERT_NE(target_after, nullptr);
    EXPECT_TRUE(std::ranges::any_of(target_after->body_ranges, [secondary_entry](const AddressRange& range) {
        return range.contains(secondary_entry);
    }));
    EXPECT_NE(std::ranges::find_if(progress_phases, [](const std::string& phase) {
                  return phase.starts_with("contiguous scan complete:") &&
                         phase.find("conditional-incoming 1") != std::string::npos;
              }),
              progress_phases.end());
    const auto unchanged_jump = std::ranges::find_if(
        context.references(), [caller_jump](const Reference& reference) { return reference.source == caller_jump; });
    ASSERT_NE(unchanged_jump, context.references().end());
    EXPECT_EQ(unchanged_jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(unchanged_jump->flow_override, FlowOverride::none);
}

/// Verifies a function-added callback uses the live listing, even when related code was committed afterward.
TEST(SharedReturnCallsIntegrationTest, FunctionBoundaryCallbackSeesCurrentListingState) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address target = image_base + 0x1010U;
    constexpr Address previous_boundary = image_base + 0x1020U;
    constexpr Address source = image_base + 0x1030U;
    constexpr Address selected_boundary = image_base + 0x1040U;
    constexpr Address terminal_function = image_base + 0x1100U;
    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        previous_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        terminal_function, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(previous_boundary));
    ASSERT_TRUE(context.create_function(selected_boundary));
    ASSERT_TRUE(context.create_function(terminal_function));
    const std::uint64_t boundary_event_sequence = context.latest_mutation_sequence();

    // Model another seed in the same analyzer pass adding the target and jump after the boundary event was recorded.
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        target, sleigh_runtime::FlowKind::branch, terminal_function, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        source, sleigh_runtime::FlowKind::branch, target, false, true)));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    std::vector<std::string> progress_phases;
    context.set_analyzer_work_progress_handler([&progress_phases](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Shared Return Calls") {
            progress_phases.push_back(progress.phase);
        }
    });
    const std::array queued_boundary_event{
        AnalysisEvent{EventKind::function_added, {selected_boundary}, boundary_event_sequence}};
    analyzer.analyze(context, queued_boundary_event, cancellation);
    std::string progress_summary;
    for (const auto& phase : progress_phases) {
        progress_summary += phase + " | ";
    }
    SCOPED_TRACE(progress_summary);
    EXPECT_NE(context.function_at(target), nullptr)
        << "Ghidra's queued function callback reads the current Listing, not the earlier mutation sequence.";
}

/// Verifies new contiguous targets are invisible to later candidates until Ghidra's queued function-added pass.
TEST(SharedReturnCallsIntegrationTest, DefersNewContiguousTargetsUntilTheCandidateScanCompletes) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address first_owner = image_base + 0x1000U;
    constexpr Address second_owner = image_base + 0x1010U;
    constexpr Address later_boundary = image_base + 0x1030U;
    constexpr Address first_jump = image_base + 0x1005U;
    constexpr Address deferred_target = image_base + 0x1020U;
    constexpr Address second_jump = image_base + 0x1015U;
    constexpr Address target_only_visible_after_first_creation = image_base + 0x1028U;

    // The boundary functions have terminal one-instruction bodies, leaving both jump sources in the gaps that the
    // Java checkAboveFunction/checkBelowFunction scan set revisits.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_owner, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_owner, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(later_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(first_owner));
    ASSERT_TRUE(context.create_function(second_owner));
    ASSERT_TRUE(context.create_function(later_boundary));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(first_jump, sleigh_runtime::FlowKind::branch, deferred_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(second_jump, sleigh_runtime::FlowKind::branch,
                              target_only_visible_after_first_creation, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(deferred_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        target_only_visible_after_first_creation, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array initial_scan_events = std::array<AnalysisEvent, 0U>{};
    analyzer.analyze(context, initial_scan_events, cancellation);

    // Creating deferred_target inline would make it the next function after second_owner and incorrectly promote
    // target_only_visible_after_first_creation in this same scan. Ghidra queues that function command until return.
    ASSERT_NE(context.function_at(deferred_target), nullptr);
    EXPECT_FALSE(context.function_at(target_only_visible_after_first_creation));
    const auto second_jump_reference = std::find_if(context.references().begin(), context.references().end(),
                                                    [second_jump](const Reference& reference) {
                                                        return reference.source == second_jump;
                                                    });
    ASSERT_NE(second_jump_reference, context.references().end());
    EXPECT_EQ(second_jump_reference->kind, ReferenceKind::unconditional_jump);

    // The queued function-added notification starts a later callback whose selected scan interval now includes the
    // second jump and whose neighbor lookup correctly sees deferred_target as a function boundary.
    const std::array first_target_event{AnalysisEvent{EventKind::function_added, {deferred_target}}};
    analyzer.analyze(context, first_target_event, cancellation);
    ASSERT_NE(context.function_at(target_only_visible_after_first_creation), nullptr);

    const std::array second_target_event{
        AnalysisEvent{EventKind::function_added, {target_only_visible_after_first_creation}}};
    analyzer.analyze(context, second_target_event, cancellation);
    const auto converted_second_jump = std::find_if(context.references().begin(), context.references().end(),
                                                    [second_jump](const Reference& reference) {
                                                        return reference.source == second_jump;
                                                    });
    ASSERT_NE(converted_second_jump, context.references().end());
    EXPECT_EQ(converted_second_jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted_second_jump->flow_override, FlowOverride::call_return);
}

/// Verifies Java's above-boundary interval retains a one-range preceding function when only its successor is selected.
TEST(SharedReturnCallsIntegrationTest, ScansPrecedingSingleRangeBodyForSelectedBoundaryFunction) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source = owner_entry + 5U;
    constexpr Address selected_boundary = image_base + 0x1010U;
    constexpr Address missing_target = image_base + 0x1020U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        owner_entry, sleigh_runtime::FlowKind::conditional_branch, jump_source, true, false)));
    ASSERT_TRUE(context.create_function(owner_entry));
    for (Address address = owner_entry + 1U; address < jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        jump_source, sleigh_runtime::FlowKind::branch, missing_target, false, true)));
    // The intentionally non-executable mapping prevents incidental decoding beyond the prepared body; keep the
    // explicit branch relation so the test still exercises Ghidra's reference-driven jump scan.
    const bool jump_was_discovered = std::ranges::any_of(context.references(), [=](const Reference& reference) {
        return reference.source == jump_source && reference.target == missing_target &&
               reference.kind == ReferenceKind::unconditional_jump;
    });
    if (!jump_was_discovered) {
        // Decoding now records direct flow automatically; only add a relation here when the fixture instruction did
        // not provide one, so this setup remains valid for both synthetic and decoded flow paths.
        ASSERT_TRUE(context.add_reference(Reference{jump_source, missing_target, ReferenceKind::unconditional_jump,
                                                    std::nullopt, std::nullopt, FlowOverride::none, false}));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(selected_boundary));
    ASSERT_TRUE(context.rebuild_function_body(owner_entry));
    ASSERT_EQ(context.functions().at(owner_entry).body_ranges.size(), 1U);
    ASSERT_TRUE(context.functions().at(owner_entry).instruction_starts.contains(jump_source));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));

    std::string final_scan_phase;
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& snapshot) {
        if (snapshot.analyzer == "Shared Return Calls" && snapshot.phase.starts_with("contiguous scan complete:")) {
            final_scan_phase = snapshot.phase;
        }
    });
    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array boundary_event{AnalysisEvent{EventKind::function_added, {selected_boundary}, 1U, false}};
    analyzer.analyze(context, boundary_event, cancellation);

    ASSERT_NE(context.function_at(missing_target), nullptr) << final_scan_phase;
    const std::array discovered_target_event{
        AnalysisEvent{EventKind::function_added, {missing_target}, 2U, false}};
    analyzer.analyze(context, discovered_target_event, cancellation);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [jump_source](const Reference& reference) {
                                            return reference.source == jump_source;
                                        });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies the default Java option rejects an unconditional candidate with conditional incoming flow.
TEST(SharedReturnCallsIntegrationTest, SkipsContiguousTargetWithConditionalJumpIncomingFlowByDefault) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address conditional_jump_source = owner_entry + 4U;
    constexpr Address jump_source = owner_entry + 5U;
    constexpr Address selected_boundary = image_base + 0x1010U;
    constexpr Address missing_target = image_base + 0x1020U;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        owner_entry, sleigh_runtime::FlowKind::conditional_branch, jump_source, true, false)));
    ASSERT_TRUE(context.create_function(owner_entry));
    for (Address address = owner_entry + 1U; address < conditional_jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        conditional_jump_source, sleigh_runtime::FlowKind::conditional_branch, missing_target, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, missing_target, false, true)));
    /// Preserves a direct flow relation when instruction insertion has not already indexed it.
    /// @param source Address of the candidate control-flow instruction.
    /// @param kind Expected direct flow category emitted by that instruction.
    /// @param target Destination address represented by the relation.
    /// @return True when the relation already exists or its explicit fixture insertion succeeds.
    const auto ensure_jump_reference = [&context](Address source, ReferenceKind kind, Address target) {
        const bool already_discovered = std::ranges::any_of(context.references(), [=](const Reference& reference) {
            return reference.source == source && reference.target == target && reference.kind == kind;
        });
        return already_discovered || context.add_reference(
                                         Reference{source, target, kind, std::nullopt, std::nullopt,
                                                   FlowOverride::none, false});
    };
    // Direct branches are normally indexed by define_instruction; retain an explicit insertion fallback for any
    // synthetic decoder fixture that only supplies flow metadata.
    ASSERT_TRUE(ensure_jump_reference(conditional_jump_source, ReferenceKind::conditional_jump, missing_target));
    ASSERT_TRUE(ensure_jump_reference(jump_source, ReferenceKind::unconditional_jump, missing_target));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(selected_boundary));
    ASSERT_TRUE(context.rebuild_function_body(owner_entry));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(std::ranges::any_of(context.references(), [missing_target](const Reference& reference) {
        return reference.target == missing_target && reference.kind == ReferenceKind::conditional_jump;
    }));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array boundary_event{AnalysisEvent{EventKind::function_added, {selected_boundary}, 1U, false}};
    analyzer.analyze(context, boundary_event, cancellation);

    EXPECT_EQ(context.function_at(missing_target), nullptr)
        << "SharedReturnAnalysisCmd skips a destination that has any conditional incoming flow when "
           "Allow Conditional Jumps is disabled";

    const auto conditional_jump = std::find_if(
        context.references().begin(), context.references().end(), [conditional_jump_source](const Reference& reference) {
            return reference.source == conditional_jump_source;
        });
    ASSERT_NE(conditional_jump, context.references().end());
    EXPECT_EQ(conditional_jump->kind, ReferenceKind::conditional_jump);
    EXPECT_EQ(conditional_jump->flow_override, FlowOverride::none);
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);
}

/// Verifies a queued function callback queries the live ReferenceManager, including later conditional flow edges.
TEST(SharedReturnCallsIntegrationTest, FunctionAddedCallbackUsesLiveConditionalReferences) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U, false);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address late_conditional_source = owner_entry + 4U;
    constexpr Address candidate_jump_source = owner_entry + 5U;
    constexpr Address selected_boundary = image_base + 0x1010U;
    constexpr Address candidate_target = image_base + 0x1020U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::conditional_branch, candidate_jump_source,
                              true, false)));
    ASSERT_TRUE(context.create_function(owner_entry));
    for (Address address = owner_entry + 1U; address < late_conditional_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_jump_source, sleigh_runtime::FlowKind::branch, candidate_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        late_conditional_source, sleigh_runtime::FlowKind::conditional_branch, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(selected_boundary));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.rebuild_function_body(owner_entry));

    // The source instruction belongs to the original event, while a later analyzer adds its destination edge.
    const std::uint64_t callback_sequence = context.latest_mutation_sequence();
    ASSERT_LE(context.instructions().at(late_conditional_source).code_added_sequence, callback_sequence);
    ASSERT_TRUE(context.add_reference(Reference{late_conditional_source, candidate_target,
                                                ReferenceKind::conditional_jump, std::nullopt, std::nullopt,
                                                FlowOverride::none, false}));
    ASSERT_TRUE(std::ranges::any_of(context.references(), [candidate_target](const Reference& reference) {
        return reference.target == candidate_target && reference.kind == ReferenceKind::conditional_jump;
    }));
    const auto late_reference = std::ranges::find_if(
        context.references(), [late_conditional_source, candidate_target](const Reference& reference) {
            return reference.source == late_conditional_source && reference.target == candidate_target &&
                   reference.kind == ReferenceKind::conditional_jump;
        });
    ASSERT_NE(late_reference, context.references().end());
    ASSERT_GT(late_reference->reference_added_sequence, callback_sequence);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array callback_event{AnalysisEvent{
        .kind = EventKind::function_added,
        .addresses = {selected_boundary},
        .sequence = callback_sequence,
        .last_sequence = callback_sequence,
    }};
    analyzer.analyze(context, callback_event, cancellation);

    EXPECT_EQ(context.function_at(candidate_target), nullptr)
        << "The queued function callback evaluates the current ReferenceManager, including later conditional edges";
}

/// Verifies coalescing preserves the independent callback scopes that Ghidra uses for new instructions.
TEST(SharedReturnCallsIntegrationTest, DoesNotMixDistinctCodeAddedCallbackScopes) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address selected_entry = image_base + 0x2000U;
    constexpr Address next_entry = image_base + 0x3000U;
    constexpr Address delayed_jump_source = image_base + 0x1800U;
    constexpr Address delayed_jump_target = image_base + 0x2800U;
    constexpr Address known_target_jump_source = image_base + 0x4000U;

    // Both contexts contain the final Listing, while event sequences model which code was visible to each callback.
    const auto make_context = [=] {
        auto context = make_executable_context(image_base, 0x10000U);
        context.options().seed_provider_functions = false;
        context.options().shared_return_calls = true;
        context.options().shared_return_assume_contiguous_functions_only = true;
        EXPECT_TRUE(context.define_instruction(
            synthetic_instruction(previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        EXPECT_TRUE(context.define_instruction(
            synthetic_instruction(selected_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        EXPECT_TRUE(context.define_instruction(
            synthetic_instruction(next_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        EXPECT_TRUE(context.create_function(previous_entry));
        EXPECT_TRUE(context.create_function(selected_entry));
        EXPECT_TRUE(context.create_function(next_entry));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            known_target_jump_source, sleigh_runtime::FlowKind::branch, selected_entry, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            delayed_jump_source, sleigh_runtime::FlowKind::branch, delayed_jump_target, false, true)));
        EXPECT_TRUE(context.define_instruction(
            synthetic_instruction(delayed_jump_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
        return context;
    };

    auto split_context = make_context();
    const auto first_sequence = split_context.instructions().at(known_target_jump_source).code_added_sequence;
    const auto second_sequence = split_context.instructions().at(delayed_jump_source).code_added_sequence;
    ASSERT_LT(first_sequence, second_sequence);

    const std::array first_callback{AnalysisEvent{
        .kind = EventKind::code_added,
        .addresses = {known_target_jump_source},
        .sequence = first_sequence,
        .last_sequence = first_sequence,
        .address_batches = {AnalysisEventAddressBatch{0U, 1U, first_sequence, first_sequence}},
    }};
    const std::array second_callback{AnalysisEvent{
        .kind = EventKind::code_added,
        .addresses = {delayed_jump_source},
        .sequence = second_sequence,
        .last_sequence = second_sequence,
        .address_batches = {AnalysisEventAddressBatch{0U, 1U, second_sequence, second_sequence}},
    }};
    SharedReturnCallsAnalyzer split_analyzer;
    CancellationToken split_cancellation;
    split_analyzer.analyze(split_context, first_callback, split_cancellation);
    EXPECT_EQ(split_context.function_at(delayed_jump_target), nullptr)
        << "The earlier known-target callback must not inspect a jump instruction added later";
    split_analyzer.analyze(split_context, second_callback, split_cancellation);
    EXPECT_EQ(split_context.function_at(delayed_jump_target), nullptr)
        << "A later jump to an unknown target must not create a base-command scope by itself";

    auto coalesced_context = make_context();
    const auto coalesced_first_sequence =
        coalesced_context.instructions().at(known_target_jump_source).code_added_sequence;
    const auto coalesced_second_sequence = coalesced_context.instructions().at(delayed_jump_source).code_added_sequence;
    ASSERT_LT(coalesced_first_sequence, coalesced_second_sequence);
    const std::array coalesced_callbacks{AnalysisEvent{
        .kind = EventKind::code_added,
        .addresses = {known_target_jump_source, delayed_jump_source},
        .sequence = coalesced_first_sequence,
        .source_event_count = 2U,
        .last_sequence = coalesced_second_sequence,
        .address_batches = {
            AnalysisEventAddressBatch{0U, 1U, coalesced_first_sequence, coalesced_first_sequence},
            AnalysisEventAddressBatch{1U, 1U, coalesced_second_sequence, coalesced_second_sequence},
        },
    }};
    SharedReturnCallsAnalyzer coalesced_analyzer;
    CancellationToken coalesced_cancellation;
    coalesced_analyzer.analyze(coalesced_context, coalesced_callbacks, coalesced_cancellation);

    EXPECT_EQ(coalesced_context.function_at(delayed_jump_target), nullptr)
        << "The manager's merged event must not let an earlier selected function scope consume a later callback's "
           "unknown-target jump";
}

/// Verifies AnalysisContext retains separate flow-decode callbacks when their mutations share one queued event.
TEST(SharedReturnCallsIntegrationTest, KeepsSeparateFlowDecodeCallbacksInContextEventBatch) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address earlier_boundary = image_base + 0x1000U;
    constexpr Address existing_target = image_base + 0x1100U;
    constexpr Address later_boundary = image_base + 0x1200U;
    constexpr Address first_jump_source = image_base + 0x1080U;
    constexpr Address late_jump_source = image_base + 0x1150U;
    constexpr Address late_jump_target = image_base + 0x0800U;

    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    // The selected destination's neighboring interval contains the later jump, but its callback must not see it.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(earlier_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(existing_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(later_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_jump_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(earlier_boundary));
    ASSERT_TRUE(context.create_function(existing_target));
    ASSERT_TRUE(context.create_function(later_boundary));

    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<SharedReturnCodeEventCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);
    captured->captured_events.clear();

    // Each new control-flow instruction emits a reference mutation between code callbacks. The later jump targets
    // unowned code, so only the first callback can select the existing destination function.
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        first_jump_source, sleigh_runtime::FlowKind::branch, existing_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        late_jump_source, sleigh_runtime::FlowKind::branch, late_jump_target, false, true)));
    ASSERT_TRUE(manager.analyze().completed);
    ASSERT_EQ(captured->captured_events.size(), 1U);
    const auto& code_event = captured->captured_events.front();
    ASSERT_EQ(code_event.addresses, (std::vector<Address>{first_jump_source, late_jump_source}));
    ASSERT_EQ(code_event.address_batches.size(), 2U);
    EXPECT_LT(code_event.address_batches[0].last_sequence, code_event.address_batches[1].first_sequence);

    EXPECT_EQ(context.function_at(late_jump_target), nullptr)
        << "The later decode callback must not inherit the earlier target function's contiguous scan interval";
}

/// Verifies a delayed function callback uses the live function table when its captured address scope is replayed.
TEST(SharedReturnCallsIntegrationTest, UsesCurrentFunctionBoundaryWhenReplayingFunctionCallback) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address body_owner = image_base + 0x1000U;
    constexpr Address shared_target = image_base + 0x1008U;
    constexpr Address late_boundary = image_base + 0x1010U;
    constexpr Address jump_source = image_base + 0x1020U;
    constexpr Address selected_next_boundary = image_base + 0x1040U;

    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    // Keep the destination outside all bodies so the test isolates callback-time neighbor lookup from overlap rules.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(body_owner, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(shared_target, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(body_owner));
    ASSERT_EQ(context.function_at(shared_target), nullptr);
    ASSERT_EQ(context.function_containing(shared_target), nullptr);

    // The later function is an isolated return so its body cannot absorb the jump source or target.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, shared_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        selected_next_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(selected_next_boundary));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const auto original_callback_sequence = context.latest_mutation_sequence();
    const std::array original_callback{AnalysisEvent{
        .kind = EventKind::function_added,
        .addresses = {selected_next_boundary},
        .sequence = original_callback_sequence,
        .last_sequence = original_callback_sequence,
    }};

    // With only the old boundary, the backward jump target is after the previous entry and Ghidra skips it.
    analyzer.analyze(context, original_callback, cancellation);
    EXPECT_EQ(context.function_at(shared_target), nullptr);

    // Ghidra's SharedReturnAnalysisCmd resolves neighboring functions from Program while applyTo() runs, not from the
    // captured address set. Model a callback delayed until after another analyzer creates this boundary.
    ASSERT_TRUE(context.create_function(late_boundary));
    const auto late_boundary_sequence = context.latest_mutation_sequence();
    ASSERT_GT(late_boundary_sequence, original_callback_sequence);

    // The original callback's code/reference sequence is retained, but its function-neighbor lookup follows the live
    // FunctionManager state, so the target now lies before the nearest function boundary.
    analyzer.analyze(context, original_callback, cancellation);
    EXPECT_NE(context.function_at(shared_target), nullptr)
        << "Ghidra queries getFunctionBefore() while the command executes, so a later live boundary changes this "
           "replayed callback's decision";
}

/// Verifies one merged function callback can reintroduce a new function's body through its selected successor.
TEST(SharedReturnCallsIntegrationTest, CoalescedFunctionAndCodeEventsReintroduceNewBoundaryBody) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address first_boundary = image_base + 0x1040U;
    constexpr Address first_jump_source = image_base + 0x1048U;
    constexpr Address owner_entry = image_base + 0x1050U;
    constexpr Address owned_target = image_base + 0x1058U;
    constexpr Address new_boundary = image_base + 0x1060U;
    constexpr Address later_jump_source = image_base + 0x1070U;
    constexpr Address instruction_trigger = image_base + 0x1075U;
    constexpr Address next_boundary = image_base + 0x1080U;

    /// Builds the same body ownership and jump graph for batched and split callback histories.
    /// @return Analysis context with four initial functions, one disjoint owner body, and three unowned jump sources.
    /// @sideeffects Defines synthetic Listing instructions and commits the initial function bodies.
    const auto make_context = [=] {
        auto context = make_executable_context(image_base, 0x10000U);
        context.options().seed_provider_functions = false;
        context.options().shared_return_calls = true;
        context.options().shared_return_assume_contiguous_functions_only = true;

        // These terminal boundaries isolate each candidate interval from unrelated fallthrough.
        EXPECT_TRUE(context.define_instruction(
            synthetic_instruction(previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            first_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            first_jump_source, sleigh_runtime::FlowKind::branch, new_boundary, false, true)));
        // An internal unconditional edge keeps a disjoint target range in the owner without making it a thunk.
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            owner_entry, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        constexpr Address owner_body_jump = owner_entry + 4U;
        for (Address address = owner_entry + 1U; address < owner_body_jump; ++address) {
            EXPECT_TRUE(context.define_instruction(synthetic_instruction(
                address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        }
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            owner_body_jump, sleigh_runtime::FlowKind::branch, owned_target, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            owned_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
        for (Address address = new_boundary; address < later_jump_source; ++address) {
            EXPECT_TRUE(context.define_instruction(
                synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
        }
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            later_jump_source, sleigh_runtime::FlowKind::branch, owned_target, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            instruction_trigger, sleigh_runtime::FlowKind::branch, next_boundary, false, true)));
        EXPECT_TRUE(context.define_instruction(synthetic_instruction(
            next_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

        EXPECT_TRUE(context.create_function(previous_entry));
        EXPECT_TRUE(context.create_function(first_boundary));
        EXPECT_TRUE(context.create_function(owner_entry));
        EXPECT_TRUE(context.create_function(next_boundary));
        return context;
    };

    auto coalesced_context = make_context();
    ASSERT_NE(coalesced_context.function_containing(owned_target), nullptr);
    EXPECT_EQ(coalesced_context.function_at(owned_target), nullptr);
    ASSERT_GT(coalesced_context.functions().at(owner_entry).body_ranges.size(), 1U);
    SharedReturnCallsAnalyzer coalesced_analyzer;
    CancellationToken coalesced_cancellation;

    // The earlier function callback discovers the new boundary, while its own one-range body remains intact.
    const std::array discover_boundary_event{AnalysisEvent{EventKind::function_added, {first_boundary}}};
    coalesced_analyzer.analyze(coalesced_context, discover_boundary_event, coalesced_cancellation);
    ASSERT_NE(coalesced_context.function_at(new_boundary), nullptr);
    ASSERT_EQ(coalesced_context.functions().at(new_boundary).body_ranges.size(), 1U);
    ASSERT_TRUE(coalesced_context.functions().at(new_boundary).body_ranges.front().contains(later_jump_source));
    EXPECT_EQ(coalesced_context.function_at(owned_target), nullptr);

    // A later merged callback contains the new function, its successor, and the code event selecting that successor.
    // The successor's checkAbove interval re-adds the new function's body, so the backward edge sees the new boundary.
    const std::array coalesced_events{
        AnalysisEvent{EventKind::function_added, {new_boundary, next_boundary}},
        AnalysisEvent{EventKind::code_added, {instruction_trigger}},
    };
    coalesced_analyzer.analyze(coalesced_context, coalesced_events, coalesced_cancellation);
    EXPECT_NE(coalesced_context.function_at(owned_target), nullptr)
        << "The merged scan set includes the later source after the successor re-adds the new boundary body";

    auto split_context = make_context();
    SharedReturnCallsAnalyzer split_analyzer;
    CancellationToken split_cancellation;

    // Ghidra can run the successor and instruction callbacks before the new function notification arrives.
    const std::array earlier_successor_events{
        AnalysisEvent{EventKind::function_added, {next_boundary}},
        AnalysisEvent{EventKind::code_added, {instruction_trigger}},
    };
    split_analyzer.analyze(split_context, earlier_successor_events, split_cancellation);
    EXPECT_EQ(split_context.function_at(owned_target), nullptr)
        << "Without the new boundary, the destination lies after the current previous-function entry";

    // When the new function is later reported alone, its single-range body deletion excludes the jump source.
    ASSERT_TRUE(split_context.create_function(new_boundary));
    const std::array new_boundary_event{AnalysisEvent{EventKind::function_added, {new_boundary}}};
    split_analyzer.analyze(split_context, new_boundary_event, split_cancellation);
    EXPECT_EQ(split_context.function_at(owned_target), nullptr)
        << "The isolated boundary callback deletes its own body and does not revisit the later jump source";
}

/// Verifies an earlier callback does not consume a jump edge added to an already decoded source afterward.
TEST(SharedReturnCallsIntegrationTest, IgnoresIncomingReferenceAddedAfterSelectedTargetCallback) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address selected_target = image_base + 0x1000U;
    constexpr Address late_reference_source = image_base + 0x2000U;
    constexpr Address callback_source = image_base + 0x3000U;

    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = false;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(selected_target));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        late_reference_source, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        callback_source, sleigh_runtime::FlowKind::branch, selected_target, false, true)));

    // Model a computed flow edge that Reference analysis publishes after the callback's event-time snapshot.
    const std::uint64_t callback_sequence = context.instructions().at(callback_source).code_added_sequence;
    ASSERT_TRUE(context.add_reference(Reference{late_reference_source, selected_target, ReferenceKind::computed_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    const auto late_reference = std::ranges::find_if(
        context.references(), [=](const Reference& reference) {
            return reference.source == late_reference_source && reference.target == selected_target;
        });
    ASSERT_NE(late_reference, context.references().end());
    ASSERT_GT(late_reference->reference_added_sequence, callback_sequence);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array callback_event{AnalysisEvent{
        .kind = EventKind::code_added,
        .addresses = {callback_source},
        .sequence = callback_sequence,
        .last_sequence = callback_sequence,
        .address_batches = {AnalysisEventAddressBatch{0U, 1U, callback_sequence, callback_sequence}},
    }};
    analyzer.analyze(context, callback_event, cancellation);

    const auto callback_reference = std::ranges::find_if(
        context.references(), [=](const Reference& reference) {
            return reference.source == callback_source && reference.target == selected_target;
        });
    ASSERT_NE(callback_reference, context.references().end());
    EXPECT_EQ(callback_reference->flow_override, FlowOverride::call_return)
        << "The selected-target callback must still process the reference that existed at its boundary";
    const auto late_reference_after_callback = std::ranges::find_if(
        context.references(), [=](const Reference& reference) {
            return reference.source == late_reference_source && reference.target == selected_target;
        });
    ASSERT_NE(late_reference_after_callback, context.references().end());
    EXPECT_EQ(late_reference_after_callback->flow_override, FlowOverride::none)
        << "The callback must not observe a computed jump added after its ReferenceManager snapshot";
}

/// Verifies the current ReferenceManager is visible when a queued code-added callback finally executes.
TEST(SharedReturnCallsIntegrationTest, LateJumpReferencePublishedBeforeCallbackExecutionIsVisible) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr Address previous_boundary = image_base + 0x1000U;
    constexpr Address selected_target = image_base + 0x1020U;
    constexpr Address candidate_source = image_base + 0x1030U;
    constexpr Address late_reference_source = image_base + 0x1038U;
    constexpr Address next_boundary = image_base + 0x1040U;
    constexpr Address missing_target = image_base + 0x0FF0U;

    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    // The selected function's neighboring scan interval contains a backward jump that should only be examined
    // when a function-selection reference existed at the code callback boundary.
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(previous_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_source, sleigh_runtime::FlowKind::branch, missing_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(previous_boundary));
    ASSERT_TRUE(context.create_function(selected_target));
    ASSERT_TRUE(context.create_function(next_boundary));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(late_reference_source, sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false,
                             true)));

    // The code event is queued first, then Reference analysis publishes the indirect flow edge before the
    // Shared Return callback executes. Ghidra's callback reads the live ReferenceManager for the queued address set.
    const auto callback_sequence = context.instructions().at(late_reference_source).code_added_sequence;
    ASSERT_TRUE(context.add_reference(Reference{late_reference_source, selected_target, ReferenceKind::computed_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    const auto late_reference = std::ranges::find_if(
        context.references(), [=](const Reference& reference) {
            return reference.source == late_reference_source && reference.target == selected_target;
        });
    ASSERT_NE(late_reference, context.references().end());
    ASSERT_GT(late_reference->reference_added_sequence, callback_sequence);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array queued_code_callback{AnalysisEvent{
        .kind = EventKind::code_added,
        .addresses = {late_reference_source},
        .sequence = callback_sequence,
        .last_sequence = callback_sequence,
    }};
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&progress](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    analyzer.analyze(context, queued_code_callback, cancellation);

    const auto selected_targets = std::ranges::find_if(progress, [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase == "processing callback-local selected target functions";
    });
    const auto contiguous_scan = std::ranges::find_if(progress, [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase.starts_with("contiguous scan complete:");
    });
    EXPECT_NE(selected_targets, progress.end())
        << "The callback should select the existing destination using current reference state";
    EXPECT_NE(contiguous_scan, progress.end())
        << "A queued code event with a now-visible target reference should run the contiguous scan";
    EXPECT_NE(context.function_at(missing_target), nullptr)
        << "The selected scan should discover the earlier backward-jump target";
    const auto late_reference_after_callback = std::ranges::find_if(
        context.references(), [=](const Reference& reference) {
            return reference.source == late_reference_source && reference.target == selected_target;
        });
    ASSERT_NE(late_reference_after_callback, context.references().end());
    EXPECT_EQ(late_reference_after_callback->flow_override, FlowOverride::call_return)
        << "The merged callback reads the now-current incoming jump reference";
}

/// Verifies an unconditional computed jump in a scanned inter-function gap can create a missing target function.
TEST(SharedReturnCallsIntegrationTest, CreatesContiguousTargetFromComputedJump) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;
    constexpr Address owner_entry = 0x140001000ULL;
    constexpr Address boundary_entry = 0x140001010ULL;
    constexpr Address jump_source = 0x140001005ULL;
    constexpr Address missing_target = 0x140001020ULL;
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        jump_source, sleigh_runtime::FlowKind::indirect_branch, missing_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.create_function(boundary_entry));
    ASSERT_TRUE(context.create_function(owner_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_NE(context.function_at(missing_target), nullptr);
    const auto converted = std::find_if(context.references().begin(), context.references().end(),
                                        [jump_source](const Reference& reference) {
                                            return reference.source == jump_source;
                                        });
    ASSERT_NE(converted, context.references().end());
    EXPECT_EQ(converted->kind, ReferenceKind::computed_call);
    EXPECT_EQ(converted->flow_original_kind, ReferenceKind::computed_jump);
    EXPECT_EQ(converted->flow_override, FlowOverride::call_return);
}

/// Verifies repeated Shared Return body walks reuse stable instruction iterators without changing the exact body.
TEST(SharedReturnCallsIntegrationTest, ReusesBoundedInstructionLookupCacheAcrossCandidateBodyWalk) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source = image_base + 0x1005U;
    constexpr Address boundary_entry = image_base + 0x1010U;
    constexpr Address candidate_entry = image_base + 0x2000U;
    constexpr std::size_t candidate_instruction_count = 4097U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, candidate_entry, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    // A single linear block ending in one back-edge keeps CFG construction bounded while the body walk's final flow
    // lookup hits the first iterator inserted during this traversal.
    for (std::size_t offset = 0U; offset < candidate_instruction_count; ++offset) {
        const Address address = candidate_entry + offset;
        const bool is_last = offset + 1U == candidate_instruction_count;
        const auto kind = is_last ? sleigh_runtime::FlowKind::branch : sleigh_runtime::FlowKind::none;
        const std::optional<Address> target = is_last ? std::optional<Address>{candidate_entry} : std::nullopt;
        ASSERT_TRUE(context.define_instruction(synthetic_instruction(address, kind, target, !is_last, false)));
    }
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));

    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    const auto& function = context.functions().at(candidate_entry);
    EXPECT_EQ(function.body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + candidate_instruction_count - 1U}}));
    // Positive cache membership is stored on each stable instruction record so later overlapping body walks can
    // avoid a redundant unordered-map insertion probe while retaining the same exact function body.
    EXPECT_TRUE(context.instructions().at(candidate_entry).shared_return_instruction_iterator_cached);
    EXPECT_TRUE(context.instructions()
                    .at(candidate_entry + candidate_instruction_count - 1U)
                    .shared_return_instruction_iterator_cached);
    const auto cached_walk = std::find_if(progress.rbegin(), progress.rend(), [](const auto& snapshot) {
        return snapshot.phase.starts_with("following candidate") &&
               snapshot.phase.find("target cache 1 hits") != std::string::npos;
    });
    ASSERT_NE(cached_walk, progress.rend());
    EXPECT_EQ(cached_walk->instructions_examined, candidate_instruction_count);
}

/// Verifies exact page-overlap results survive independent body additions and remain reusable for a shared tail.
TEST(SharedReturnCallsIntegrationTest, KeepsPageOverlapCacheCurrentAcrossSharedTailCandidates) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x20000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source_one = image_base + 0x1005U;
    constexpr Address jump_source_two = image_base + 0x1006U;
    constexpr Address boundary_entry = image_base + 0x1010U;
    constexpr Address candidate_one = image_base + 0x2000U;
    constexpr Address candidate_two = image_base + 0x4000U;
    constexpr Address shared_tail = image_base + 0x8000U;
    constexpr std::size_t candidate_prefix_instruction_count = 4096U;

    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source_one, sleigh_runtime::FlowKind::branch, candidate_one, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source_two, sleigh_runtime::FlowKind::branch, candidate_two, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    // Each long candidate has a separate page-local prefix and the same one-byte tail page, so the second overlap
    // query can reuse that tail page's exact cached ranges after the first function is inserted.
    for (const Address candidate_entry : {candidate_one, candidate_two}) {
        for (std::size_t offset = 0U; offset < candidate_prefix_instruction_count; ++offset) {
            const Address address = candidate_entry + offset;
            const bool is_last = offset + 1U == candidate_prefix_instruction_count;
            const auto kind = is_last ? sleigh_runtime::FlowKind::branch : sleigh_runtime::FlowKind::none;
            const std::optional<Address> target = is_last ? std::optional<Address>{shared_tail} : std::nullopt;
            ASSERT_TRUE(context.define_instruction(synthetic_instruction(address, kind, target, !is_last, false)));
        }
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(shared_tail, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));

    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_NE(context.function_at(candidate_one), nullptr);
    EXPECT_NE(context.function_at(candidate_two), nullptr);
    const auto reused_overlap_page = std::find_if(progress.begin(), progress.end(), [](const auto& snapshot) {
        return snapshot.phase.find("page-local exact overlap query") != std::string::npos &&
               snapshot.phase.find("1 cached") != std::string::npos;
    });
    ASSERT_NE(reused_overlap_page, progress.end());
    EXPECT_GE(reused_overlap_page->instructions_examined, candidate_prefix_instruction_count);
}

/// Verifies Ghidra's jump scan retains a cross-boundary jump when its owner body has multiple disjoint ranges.
TEST(SharedReturnCallsIntegrationTest, CreatesTargetFromCrossBoundaryJumpInMultiRangeFunction) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = 0x140001000ULL;
    constexpr Address jump_source = owner_entry + 9U;
    constexpr Address boundary_entry = 0x140001010ULL;
    constexpr Address missing_target = 0x140001020ULL;
    for (Address address = owner_entry; address < jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, missing_target, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(missing_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));
    ASSERT_GT(context.functions().at(owner_entry).body_ranges.size(), 1U);
    ASSERT_NE(context.function_containing(jump_source), nullptr);

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    ASSERT_NE(context.function_at(missing_target), nullptr);
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [&](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(jump->flow_override, FlowOverride::call_return);
}

/// Verifies the Java scan interval can use an orphan JMP between function entries to discover a remote target.
TEST(SharedReturnCallsIntegrationTest, CreatesTargetFromOrphanJumpInGapBeforeSelectedFunction) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address previous_entry = image_base + 0x1100U;
    constexpr Address jump_source = image_base + 0x1108U;
    constexpr Address selected_boundary = image_base + 0x1110U;
    constexpr Address unseeded_target = image_base + 0x1120U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(previous_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, unseeded_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(selected_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unseeded_target, sleigh_runtime::FlowKind::none, std::nullopt, false, false)));
    ASSERT_TRUE(context.create_function(previous_entry));
    ASSERT_TRUE(context.create_function(selected_boundary));
    ASSERT_EQ(context.function_at(jump_source), nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array boundary_event{AnalysisEvent{EventKind::function_added, {selected_boundary}}};
    analyzer.analyze(context, boundary_event, cancellation);

    ASSERT_NE(context.function_at(unseeded_target), nullptr);
    auto jump = std::find_if(context.references().begin(), context.references().end(),
                             [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);

    // Ghidra's queued CreateFunctionCmd produces a second function-added callback after the boundary scan.
    const std::array target_event{AnalysisEvent{EventKind::function_added, {unseeded_target}}};
    analyzer.analyze(context, target_event, cancellation);
    jump = std::find_if(context.references().begin(), context.references().end(),
                        [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(jump->flow_override, FlowOverride::call_return);
}

/// Verifies Ghidra's manager reruns function analysis after a body change and can discover an unowned JMP target.
TEST(SharedReturnCallsIntegrationTest, ProcessesFunctionBodyChangedCallbackForContiguousTargetDiscovery) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source = owner_entry + 0x20U;
    constexpr Address boundary_entry = image_base + 0x1030U;
    constexpr Address thunk_entry = image_base + 0x1040U;
    constexpr Address thunked_function_entry = image_base + 0x1060U;
    for (Address address = owner_entry; address < jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, thunk_entry, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(thunk_entry, sleigh_runtime::FlowKind::branch, thunked_function_entry, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(thunked_function_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));
    ASSERT_TRUE(context.create_function(thunked_function_entry));
    const auto& owner = context.functions().at(owner_entry);
    ASSERT_GT(owner.body_ranges.size(), 1U)
        << "body instruction count=" << owner.instruction_starts.size()
        << "; contains jump source=" << owner.instruction_starts.contains(jump_source)
        << "; contains thunk target=" << owner.instruction_starts.contains(thunk_entry)
        << "; target function already created=" << (context.function_at(thunk_entry) != nullptr);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array changed_function_body{AnalysisEvent{EventKind::function_body_changed, {owner_entry}}};
    analyzer.analyze(context, changed_function_body, cancellation);
    const auto* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr)
        << "AutoAnalysisManager.handleFunctionAddedOrBodyChanged routes the updated function entry to "
           "functionDefined(), which schedules SharedReturnAnalyzer again";
    EXPECT_TRUE(thunk->thunk);
    ASSERT_TRUE(thunk->thunk_target.has_value());
    EXPECT_EQ(*thunk->thunk_target, thunked_function_entry);
    const auto* thunk_owner = context.function_containing(thunk_entry);
    ASSERT_NE(thunk_owner, nullptr);
    EXPECT_EQ(thunk_owner->entry, thunk_entry)
        << "Creating the thunk must carve its instruction bytes out of the prior owner's extra body range";
    const std::array new_thunk_event{AnalysisEvent{EventKind::function_added, {thunk_entry}}};
    analyzer.analyze(context, new_thunk_event, cancellation);
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [jump_source](const Reference& reference) {
                                       return reference.source == jump_source;
                                   });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(jump->flow_override, FlowOverride::call_return);
}

/// Verifies mapped-memory events cannot widen the Shared Return scope to every provider function in the block.
TEST(SharedReturnCallsIntegrationTest, IgnoresMemoryAddedEventsOutsideGhidraTriggerContract) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source = image_base + 0x1005U;
    constexpr Address next_boundary = image_base + 0x1010U;
    constexpr Address unrelated_target = image_base + 0x1020U;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, unrelated_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(next_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unrelated_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(next_boundary));

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    const std::array mapped_memory_event{AnalysisEvent{
        EventKind::memory_added, {owner_entry}, 1U, false, 1U, 1U,
        {AddressRange{owner_entry, next_boundary}}}};
    analyzer.analyze(context, mapped_memory_event, cancellation);

    EXPECT_EQ(context.function_at(unrelated_target), nullptr)
        << "Ghidra's Shared Return analyzers are scheduled by new code or function creation, not memory mapping";
}

/// Verifies a function-added event cannot widen its Java-compatible scan scope to an unrelated existing owner.
TEST(SharedReturnCallsIntegrationTest, DoesNotRescanUnselectedMultiRangeOwnersOnFunctionAddedEvent) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = image_base + 0x1000U;
    constexpr Address jump_source = owner_entry + 0x20U;
    constexpr Address boundary_entry = image_base + 0x1030U;
    constexpr Address thunk_entry = image_base + 0x1040U;
    constexpr Address unrelated_added_function = image_base + 0x1060U;
    for (Address address = owner_entry; address < jump_source; ++address) {
        ASSERT_TRUE(context.define_instruction(
            synthetic_instruction(address, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    }
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, thunk_entry, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(thunk_entry, sleigh_runtime::FlowKind::branch, unrelated_added_function, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(unrelated_added_function, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));
    ASSERT_TRUE(context.create_function(unrelated_added_function));
    ASSERT_GT(context.functions().at(owner_entry).body_ranges.size(), 1U);
    const auto* original_owner = context.function_containing(thunk_entry);
    ASSERT_NE(original_owner, nullptr);
    ASSERT_EQ(original_owner->entry, owner_entry);

    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&progress](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    const std::array unrelated_event{
        AnalysisEvent{EventKind::function_added, {unrelated_added_function}}};
    analyzer.analyze(context, unrelated_event, cancellation);

    EXPECT_EQ(context.function_at(thunk_entry), nullptr)
        << "A distant function-added event must not make the analyzer scan the unrelated owner's jump source";
    const auto contiguous_summary = std::ranges::find_if(progress, [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase.starts_with("contiguous scan complete:");
    });
    ASSERT_NE(contiguous_summary, progress.end());
    EXPECT_NE(contiguous_summary->phase.find("deferred 0"), std::string::npos);
}

/// Verifies Java rejects a gap target when an adjacent decoded instruction can fall through to it.
TEST(SharedReturnCallsIntegrationTest, RejectsContiguousTargetReachableByFallthrough) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = 0x140001000ULL;
    constexpr Address jump_source = 0x140001005ULL;
    constexpr Address boundary_entry = 0x140001010ULL;
    constexpr Address predecessor = 0x14000101fULL;
    constexpr Address candidate_target = 0x140001020ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, candidate_target, false, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(predecessor, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(candidate_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_EQ(context.function_at(candidate_target), nullptr);
}

/// Verifies Ghidra conservatively defers a terminal target even when no predecessor instruction falls through to it.
TEST(SharedReturnCallsIntegrationTest, RejectsTerminalTargetWithoutFallthroughPredecessor) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address owner_entry = 0x140001000ULL;
    constexpr Address jump_source = 0x140001005ULL;
    constexpr Address boundary_entry = 0x140001010ULL;
    constexpr Address terminal_target = 0x140001020ULL;
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(owner_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(jump_source, sleigh_runtime::FlowKind::branch, terminal_target, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(boundary_entry, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(terminal_target, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.create_function(boundary_entry));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

    EXPECT_EQ(context.function_at(terminal_target), nullptr);
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [jump_source](const Reference& reference) {
                                       return reference.source == jump_source;
                                   });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);
}

/// Verifies two gap jumps reuse one contiguous target and both receive CALL_RETURN without changing caller bodies.
TEST(SharedReturnCallsIntegrationTest, ReusesEarlierContiguousTargetForLaterJumps) {
    auto context = load_fixture("shared_return_calls");
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address first_owner = 0x140001000ULL;
    constexpr Address first_jump = 0x140001005ULL;
    constexpr Address first_boundary = 0x140001010ULL;
    constexpr Address second_owner = 0x140001020ULL;
    constexpr Address second_jump = 0x140001025ULL;
    constexpr Address second_boundary = 0x140001030ULL;
    constexpr Address shared_target = 0x140001040ULL;

    // Each caller is a one-instruction body; its shared-return jump resides in the uncovered gap before the next entry.
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        first_owner, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        first_jump, sleigh_runtime::FlowKind::branch, shared_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        first_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        second_owner, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        second_jump, sleigh_runtime::FlowKind::branch, shared_target, false, true)));
    ASSERT_TRUE(context.define_instruction(synthetic_instruction(
        second_boundary, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));

    // The destination is decoded only after its surrounding function map is seeded, keeping it a gap candidate.
    ASSERT_TRUE(context.create_function(first_owner));
    ASSERT_TRUE(context.create_function(first_boundary));
    ASSERT_TRUE(context.create_function(second_owner));
    ASSERT_TRUE(context.create_function(second_boundary));
    ASSERT_TRUE(context.define_instruction(
        synthetic_instruction(shared_target, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    const auto first_owner_body = context.functions().at(first_owner).body;
    const auto first_owner_ranges = context.functions().at(first_owner).body_ranges;
    const auto second_owner_body = context.functions().at(second_owner).body;
    const auto second_owner_ranges = context.functions().at(second_owner).body_ranges;

    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    ScopedAnalyzerJsonlTraceRoot trace_root{
        std::filesystem::temp_directory_path() / std::format("recode-shared-return-duplicate-target-{}", token)};
    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);

    ASSERT_NE(context.function_at(shared_target), nullptr);
    EXPECT_EQ(context.functions().at(first_owner).body, first_owner_body);
    EXPECT_EQ(context.functions().at(first_owner).body_ranges, first_owner_ranges);
    EXPECT_EQ(context.functions().at(second_owner).body, second_owner_body);
    EXPECT_EQ(context.functions().at(second_owner).body_ranges, second_owner_ranges);
    for (const Address source : {first_jump, second_jump}) {
        const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                       [source](const Reference& reference) { return reference.source == source; });
        ASSERT_NE(jump, context.references().end());
        EXPECT_EQ(jump->kind, ReferenceKind::unconditional_call);
        EXPECT_EQ(jump->flow_override, FlowOverride::call_return);
    }

    ASSERT_FALSE(result.jsonl_trace_directory.empty());
    const auto command_lines = read_jsonl_lines(
        std::filesystem::path{result.jsonl_trace_directory} / "deferred-function-creations.jsonl");
    const std::string target_entry = std::format("\"entries\":[\"0x{:X}\"]", shared_target);
    EXPECT_EQ(std::ranges::count_if(command_lines, [&](const std::string& line) {
                  return line.find("\"record_type\":\"function_creation_command_started\"") !=
                             std::string::npos &&
                         line.find("\"producer\":\"Shared Return Calls\"") != std::string::npos &&
                         line.find(target_entry) != std::string::npos;
              }),
              2)
        << "Ghidra queues one CreateFunctionCmd for each eligible gap jump, even if both commands target one entry";
}

} // namespace
} // namespace recode::analyzer::tests
