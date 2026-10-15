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

/// Builds one synthetic executable image so long traversal tests do not depend on fixture section sizes.
/// @param image_base Preferred address for the executable test mapping.
/// @param image_size Number of mapped bytes; the complete size must fit the 32-bit PE image-size field.
/// @return Analysis context with one readable, executable region and no provider functions or references.
/// @throws std::bad_alloc if the requested mapped-image backing cannot be allocated.
[[nodiscard]] AnalysisContext make_executable_context(Address image_base, std::uint32_t image_size) {
    auto storage = std::make_unique<pe::LoadedPeImage::Storage>();
    storage->coff.machine = pe::Machine::amd64;
    storage->coff.machine_raw = static_cast<std::uint16_t>(pe::Machine::amd64);
    storage->optional.magic = 0x20bU;
    storage->optional.pe32_plus = true;
    storage->optional.image_base = image_base;
    storage->optional.size_of_image = image_size;
    storage->mapped_image.resize(image_size);
    storage->memory_regions.push_back(
        pe::MemoryRegion{"synthetic-code", image_base, image_size, true, false, true, true, false, std::nullopt});
    storage->memory_region_indices_by_start.push_back(0U);
    return AnalysisContext{pe::LoadedPeImage{std::move(storage)}, "x86-64.sla"};
}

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

/// Verifies operand-only reference additions do not repeat the global jump scan, while a new jump still reopens it.
TEST(SharedReturnCallsIntegrationTest, SkipsReferenceEventsWithoutNewJumpRelations) {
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

    std::size_t jump_indexing_checkpoints{};
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot& progress) {
        if (progress.analyzer == "Shared Return Calls" && progress.phase == "indexing jump references") {
            ++jump_indexing_checkpoints;
        }
    });
    SharedReturnCallsAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(context, {}, cancellation);
    ASSERT_GT(jump_indexing_checkpoints, 0U);
    const auto initial_checkpoint_count = jump_indexing_checkpoints;

    // Scalar facts can share a source with control flow but cannot change the analyzer's jump candidate set.
    ASSERT_TRUE(context.add_reference(Reference{source, target + 1U, ReferenceKind::scalar, std::nullopt,
                                                std::nullopt, FlowOverride::none, true}));
    const std::array scalar_event{AnalysisEvent{EventKind::reference_added, {source},
                                               context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, scalar_event, cancellation);
    EXPECT_EQ(jump_indexing_checkpoints, initial_checkpoint_count);

    // A newly appended jump relation must still schedule the full ownership and contiguous-target checks.
    ASSERT_TRUE(context.add_reference(Reference{later_source, target, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    const std::array jump_event{AnalysisEvent{EventKind::reference_added, {later_source},
                                             context.latest_mutation_sequence(), false}};
    analyzer.analyze(context, jump_event, cancellation);
    EXPECT_GT(jump_indexing_checkpoints, initial_checkpoint_count);
}

/// Verifies multiple tail jumps owned by one function all reach the final CFG after the callback batches its rebuild.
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
    const auto original_body_ranges = context.functions().at(caller_entry).body_ranges;
    const auto original_instruction_starts = context.functions().at(caller_entry).instruction_starts;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<SharedReturnCallsAnalyzer>());
    ASSERT_TRUE(manager.analyze().completed);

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

/// Verifies a gap target with a real predecessor fallthrough is not promoted into a new function.
TEST(SharedReturnCallsIntegrationTest, IgnoresContiguousTargetReachableByFallthrough) {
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
