// Module purpose: This integration suite verifies that a work-budget-limited semantic pointer-flow build retains
// actionable, contextual dependencies in its value-only snapshot and can continue the delta pass after reload.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.dependency_resume_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::dependency_resume_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;
namespace telemetry = recode::runtime::telemetry;

/// Builds a pointer-adjustment chain whose final value is dereferenced to seed one supported object view.
/// @param entry Stable function address used for instruction and unique-space identities.
/// @param adjustment_count Number of exact pointer adjustments; must exceed a small work budget.
/// @return Machine-only Low P-code function with one dereference and no source-level type metadata.
/// @invariants Each zero-displacement adjustment preserves the same address while exposing one resumable relation.
[[nodiscard]] GlobalDfgFunctionInput pointer_adjustment_chain_fixture(std::uint64_t entry,
                                                                       std::size_t adjustment_count) {
    const std::string name{"resumable_pointer_adjustment_chain"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(adjustment_count + 2U);
    auto source = storage("register", 0x08U, 8U);
    for (std::size_t index = 0U; index < adjustment_count; ++index) {
        const auto destination = storage("unique", entry + 0x100U + index * 8U, 8U);
        operations.push_back(operation(PcodeOpcode::int_add, destination,
                                       {source, storage("const", 0U, 8U)}));
        source = destination;
    }
    const auto loaded = storage("unique", entry + 0x100U + adjustment_count * 8U, 4U);
    operations.push_back(operation(PcodeOpcode::load, loaded,
                                   {storage("const", 1U, 8U), source}, memory_space("ram")));
    operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {loaded}));
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, std::move(operations), return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Resolves one exact SSA occurrence by function and local value ID after durable snapshot rebinding.
/// @param model Semantic generation owning the requested occurrence.
/// @param function_index Function-manifest row that scopes the local ID.
/// @param local_id Graph-local value identity from the fixture's Low P-code graph.
/// @return Dense occurrence index, or no value if the builder omitted that exact value.
[[nodiscard]] std::optional<std::uint32_t> occurrence_for_value(
    const ProgramSemanticModel& model, std::uint32_t function_index, GlobalDfgId local_id) {
    const auto found = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.kind == SemanticNodeKind::value && occurrence.function_index == function_index &&
               occurrence.local_id == local_id;
    });
    if (found == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(found - model.occurrences.begin());
}

/// Verifies queue identity, persistence, and fixed-point continuation after the original graph build is complete.
/// The low work budget forces a real partial dependency frontier, while repeated small resume passes prove that each
/// queued exact pointer relation is processed once and does not rely on a retained graph body.
TEST(ProgramSemanticModelDependencyResume, SnapshotPreservesAndDrainsPointerDeltaWorklist) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x91A000U;
    constexpr std::size_t adjustment_count = 24U;
    auto input = pointer_adjustment_chain_fixture(entry, adjustment_count);
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    ClassRecoveryBuildPolicy policy;
    // This value clears graph and memory staging, but leaves the longer transfer queue for the delta API.
    policy.maximum_work_items = 60U;
    policy.allow_partial_results = true;
    const auto partial_result = semantic_service->build(*global_dfg, "pointer-worklist-resume-v1", policy);
    ASSERT_TRUE(partial_result) << partial_result.error().message;
    const auto& partial = **partial_result;
    ASSERT_FALSE(partial.pending_dependencies.empty())
        << "A bounded pointer delta pass must preserve queued relations instead of only publishing a budget frontier. "
        << "points_to=" << partial.points_to_facts.size() << ", relations=" << partial.relations.size()
        << ", type_evidence=" << partial.type_evidence.size() << ", frontiers=" << partial.frontiers.size();
    ASSERT_FALSE(partial.pending_dependency_session_identity.empty());
    EXPECT_FALSE(partial.complete);
    EXPECT_TRUE(std::ranges::any_of(partial.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "points_to_propagation_budget";
    }));
    EXPECT_TRUE(partial.pending_dependency_drain_restores_completeness)
        << "The pointer queue is the only expected blocker in this fixture, so draining it should restore completeness.";

    const auto encoded = semantic_service->encode_snapshot(partial);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":41"), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->pending_dependencies, partial.pending_dependencies);
    EXPECT_EQ((*decoded)->pending_dependency_session_identity, partial.pending_dependency_session_identity);
    EXPECT_EQ((*decoded)->pending_dependency_drain_restores_completeness,
              partial.pending_dependency_drain_restores_completeness);
    const auto zero_budget = semantic_service->resume_pending_dependencies(**decoded, 0U);
    EXPECT_FALSE(zero_budget) << "A resumable delta pass must reject a zero work budget instead of spinning.";
    auto stale_generation = **decoded;
    stale_generation.model_id = "stale-semantic-generation";
    const auto stale_resume = semantic_service->resume_pending_dependencies(stale_generation, 8U);
    EXPECT_FALSE(stale_resume) << "A stale model digest must not resume relation handles from another generation.";

    auto current = *decoded;
    std::size_t resume_passes{};
    while (!current->pending_dependencies.empty() && resume_passes < 64U) {
        const auto resumed = semantic_service->resume_pending_dependencies(*current, 8U);
        ASSERT_TRUE(resumed) << resumed.error().message;
        ASSERT_NE((*resumed)->model_id, current->model_id)
            << "A delta pass must publish a new immutable generation even when more work remains.";
        current = *resumed;
        ++resume_passes;
    }
    ASSERT_LT(resume_passes, 64U) << "The finite pointer-adjustment chain must reach a fixed point.";
    EXPECT_TRUE(current->pending_dependencies.empty());
    EXPECT_TRUE(current->pending_dependency_session_identity.empty());
    EXPECT_TRUE(current->complete)
        << "Draining the only budget frontier must restore the model's pre-budget completeness.";
    EXPECT_FALSE(partial.pending_dependencies.empty())
        << "Delta processing must publish a new generation without consuming the caller's immutable snapshot.";

    const auto function = std::ranges::find(current->functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(function, current->functions.end());
    const auto function_index = static_cast<std::uint32_t>(function - current->functions.begin());
    const auto& local_graph = **graph;
    std::size_t chain_values_with_targets{};
    for (std::size_t index = 0U; index < adjustment_count; ++index) {
        const auto value = std::ranges::find_if(local_graph.values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == std::optional<StorageLocation>{
                storage("unique", entry + 0x100U + index * 8U, 8U)};
        });
        ASSERT_NE(value, local_graph.values.end());
        const auto occurrence = occurrence_for_value(*current, function_index, value->id);
        ASSERT_TRUE(occurrence);
        if (std::ranges::any_of(current->points_to_facts, [&](const SemanticPointsToFact& fact) {
                return fact.pointer_occurrence == *occurrence;
            }))
            ++chain_values_with_targets;
    }
    EXPECT_EQ(chain_values_with_targets, adjustment_count)
        << "Every exact pointer adjustment must inherit the same reachable region after the worklist drains.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resume_pending_dependencies" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.resume.processed_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "Every resumable delta pass must expose its bounded processed-work count.";
}

} // namespace recode::services::class_recovery::dependency_resume_tests
