module;

#include <gtest/gtest.h>

export module shared_return_calls_tests;

import analyzer_shared_return_calls;
import analyzer_test_support;
import analyzer_types;
import std;

namespace recode::analyzer::tests {
namespace {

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

/// Verifies the fixture's seeded destination-function scenario changes only the jump flow.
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

/// Verifies reference-only changes are ignored while a code-change event still scopes the Java jump analyzer.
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
            progress.phase == "processing selected target functions") {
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

    // Scalar facts can share a source with control flow but cannot change the analyzer's jump candidate set.
    ASSERT_TRUE(context.add_reference(Reference{source, target + 1U, ReferenceKind::scalar, std::nullopt,
                                                std::nullopt, FlowOverride::none, true}));
    const std::array scalar_event{AnalysisEvent{EventKind::reference_added, {source},
                                               context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, scalar_event, cancellation);
    EXPECT_EQ(selected_target_checkpoints, initial_checkpoint_count);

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
    EXPECT_EQ(selected_target_checkpoints, initial_checkpoint_count);

    // Ghidra invokes SharedReturnJumpAnalyzer when its source instruction is added; that event discovers the target.
    const std::array code_event{AnalysisEvent{EventKind::code_added, {later_source},
                                             context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, code_event, cancellation);
    EXPECT_GT(selected_target_checkpoints, initial_checkpoint_count);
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
            snapshot.phase == "processing selected target functions") {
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

/// Verifies an unconditional candidate with a conditional sibling edge still seeds Java's cached previous boundary,
/// so a later backward jump cannot use the newer owner entry to create the same target.
TEST(SharedReturnCallsIntegrationTest, PreservesCachedPreviousFunctionAcrossForwardJump) {
    constexpr Address image_base = 0x140000000ULL;
    auto context = make_executable_context(image_base, 0x10000U);
    context.options().seed_provider_functions = false;
    context.options().shared_return_calls = true;
    context.options().shared_return_assume_contiguous_functions_only = true;

    constexpr Address previous_entry = image_base + 0x1000U;
    constexpr Address candidate_target = previous_entry + 0x20U;
    constexpr Address conditional_incoming_source = previous_entry + 0x30U;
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
        conditional_incoming_source, sleigh_runtime::FlowKind::conditional_branch, candidate_target, true, false)));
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
    ASSERT_TRUE(std::ranges::any_of(context.references(), [conditional_incoming_source, candidate_target](
                                                               const Reference& reference) {
        return reference.source == conditional_incoming_source && reference.target == candidate_target &&
               reference.kind == ReferenceKind::conditional_jump;
    }));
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
        << "Ghidra retains the earlier previous-function cache after the forward jump advances only the next entry";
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
    const auto provider_analysis = provider_manager.analyze();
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
    analyzer.analyze(context, std::span<const AnalysisEvent>{}, cancellation);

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

/// Verifies the default option filters conditional jump sources without vetoing a separate unconditional target.
TEST(SharedReturnCallsIntegrationTest, CreatesContiguousTargetDespiteConditionalJumpIncomingFlow) {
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

    EXPECT_NE(context.function_at(missing_target), nullptr)
        << "Ghidra applies the option to the candidate jump source; an unrelated conditional incoming edge does not "
           "veto the unconditional contiguous candidate";
    const auto jump = std::find_if(context.references().begin(), context.references().end(),
                                   [jump_source](const Reference& reference) { return reference.source == jump_source; });
    ASSERT_NE(jump, context.references().end());
    EXPECT_EQ(jump->kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(jump->flow_override, FlowOverride::none);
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

/// Verifies a selected body-change callback rescans its multi-range body and creates a missing JMP thunk target.
TEST(SharedReturnCallsIntegrationTest, CreatesThunkTargetFromFunctionBodyChangedCallbackAndMultiRangeBody) {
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
    std::vector<AnalyzerWorkProgressSnapshot> progress;
    context.set_analyzer_work_progress_handler(
        [&progress](const AnalyzerWorkProgressSnapshot& snapshot) { progress.push_back(snapshot); });
    const std::array changed_function_body{AnalysisEvent{EventKind::function_body_changed, {owner_entry}}};
    analyzer.analyze(context, changed_function_body, cancellation);

    const auto contiguous_summary = std::ranges::find_if(progress, [](const AnalyzerWorkProgressSnapshot& snapshot) {
        return snapshot.phase.starts_with("contiguous scan complete:");
    });
    const auto* thunk = context.function_at(thunk_entry);
    ASSERT_NE(thunk, nullptr)
        << "A selected owner entry must contribute its multi-range body to Java's contiguous scan; scan evidence: "
        << (contiguous_summary == progress.end() ? "no contiguous-scan summary" : contiguous_summary->phase);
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
        << "Ghidra's Shared Return analyzers are scheduled by code or function-body changes, not memory mapping";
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

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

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
}

} // namespace
} // namespace recode::analyzer::tests
