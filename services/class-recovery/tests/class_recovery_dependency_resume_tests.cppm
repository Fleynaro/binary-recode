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

/// Builds a pointer-adjustment chain plus optional copy fan-out, with every loaded value contributing to the return.
/// @param entry Stable function address used for instruction and unique-space identities.
/// @param adjustment_count Number of exact pointer adjustments; must exceed a small work budget.
/// @param fanout_copy_count Number of parallel pointer copies and dereferences that stress retained adjacency state.
/// @param seed_memory True to store a known field value before dereferences, creating real current-memory facts.
/// @return Machine-only Low P-code function with no source-level type metadata.
/// @invariants Each zero-displacement adjustment preserves the same address, and parallel copies share one source.
[[nodiscard]] GlobalDfgFunctionInput pointer_adjustment_chain_fixture(std::uint64_t entry,
                                                                       std::size_t adjustment_count,
                                                                       std::size_t fanout_copy_count = 0U,
                                                                       bool seed_memory = false) {
    const std::string name{"resumable_pointer_adjustment_chain"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(adjustment_count + fanout_copy_count * 3U + 4U);
    auto source = storage("register", 0x08U, 8U);
    const auto root_pointer = source;
    std::optional<StorageLocation> accumulated_value;
    if (seed_memory) {
        // A real preceding STORE makes the later LOADs carry current-memory evidence in this resume fixture.
        operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U, 8U), root_pointer,
                                        storage("const", 0x2aU, 4U)}, memory_space("ram")));
    }
    for (std::size_t index = 0U; index < fanout_copy_count; ++index) {
        const auto branch = storage("unique", entry + 0x1000U + index * 0x10U, 8U);
        const auto loaded = storage("unique", entry + 0x1008U + index * 0x10U, 4U);
        operations.push_back(operation(PcodeOpcode::copy, branch, {root_pointer}));
        operations.push_back(operation(PcodeOpcode::load, loaded,
                                       {storage("const", 1U, 8U), branch}, memory_space("ram")));
        if (!accumulated_value) {
            accumulated_value = loaded;
        } else {
            const auto sum = storage("unique", entry + 0x8000U + index * 4U, 4U);
            operations.push_back(operation(PcodeOpcode::int_add, sum, {*accumulated_value, loaded}));
            accumulated_value = sum;
        }
    }
    for (std::size_t index = 0U; index < adjustment_count; ++index) {
        const auto destination = storage("unique", entry + 0x100U + index * 8U, 8U);
        operations.push_back(operation(PcodeOpcode::int_add, destination,
                                       {source, storage("const", 0U, 8U)}));
        source = destination;
    }
    const auto loaded = storage("unique", entry + 0x100U + adjustment_count * 8U, 4U);
    operations.push_back(operation(PcodeOpcode::load, loaded,
                                   {storage("const", 1U, 8U), source}, memory_space("ram")));
    if (accumulated_value) {
        const auto sum = storage("unique", entry + 0x9000U, 4U);
        operations.push_back(operation(PcodeOpcode::int_add, sum, {*accumulated_value, loaded}));
        accumulated_value = sum;
    } else {
        accumulated_value = loaded;
    }
    operations.push_back(operation(PcodeOpcode::return_op, std::nullopt, {*accumulated_value}));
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
    auto input = pointer_adjustment_chain_fixture(entry, adjustment_count, 0U, true);
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    ClassRecoveryBuildPolicy policy;
    // Discovery finishes within this budget while the longer pointer-transfer queue remains for the delta API.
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
    ASSERT_FALSE(partial.pending_dependencies.empty());
    ASSERT_FALSE(partial.memory_state_facts.empty())
        << "This fixture carries memory-state evidence alongside its resumable pointer-flow frontier.";
    EXPECT_EQ(partial.memory_state_epoch_identity,
              semantic_memory_state_epoch_identity(partial.model_id))
        << "The queue and current memory facts must be owned by one durable whole-program epoch.";
    EXPECT_TRUE(std::ranges::all_of(partial.pending_dependencies, [](const SemanticPendingDependency& dependency) {
        return dependency.transfer_ordinal.has_value();
    })) << "Newly built snapshots must store adjacency cursors, not one retained row per outgoing relation.";
    EXPECT_LE(partial.pending_dependencies.size(), partial.points_to_facts.size())
        << "A current-generation cursor worklist must retain at most one row for each source membership.";
    std::set<std::tuple<std::uint32_t, std::uint32_t, std::optional<std::uint32_t>, std::uint32_t,
                        SemanticEvidenceStrength, bool, std::optional<std::int64_t>>> queued_source_memberships;
    for (const auto& dependency : partial.pending_dependencies) {
        EXPECT_TRUE(queued_source_memberships.emplace(
            dependency.source_pointer_occurrence, dependency.source_region_id,
            dependency.source_target_object_group, dependency.source_context_id,
            dependency.source_strength, dependency.source_target_set_open,
            dependency.source_byte_displacement).second)
            << "High fan-out must advance a source membership with one cursor rather than duplicate rows.";
    }
    EXPECT_FALSE(partial.complete);
    EXPECT_TRUE(std::ranges::any_of(partial.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "points_to_propagation_budget";
    }));
    EXPECT_TRUE(partial.pending_dependency_drain_restores_completeness)
        << "The pointer queue is the only expected blocker in this fixture, so draining it should restore completeness.";

    const auto encoded = semantic_service->encode_snapshot(partial);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":43"), std::string::npos);
    EXPECT_NE(encoded->find("\"memory_state_epoch_identity\""), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->pending_dependencies, partial.pending_dependencies);
    EXPECT_EQ((*decoded)->pending_dependency_session_identity, partial.pending_dependency_session_identity);
    EXPECT_EQ((*decoded)->memory_state_epoch_identity, partial.memory_state_epoch_identity)
        << "Snapshot reload must preserve the exact epoch that owns memory facts and queued handles.";
    EXPECT_EQ((*decoded)->pending_dependency_drain_restores_completeness,
              partial.pending_dependency_drain_restores_completeness);

    // Schema v42 persisted cursor rows but had no explicit epoch field; decoding must safely lift its model ID.
    auto schema_v42_snapshot = *encoded;
    const auto current_schema_marker = std::string{"\"schema\":43"};
    const auto current_schema_position = schema_v42_snapshot.find(current_schema_marker);
    ASSERT_NE(current_schema_position, std::string::npos);
    schema_v42_snapshot.replace(current_schema_position, current_schema_marker.size(), "\"schema\":42");
    const auto epoch_property = std::string{"\"memory_state_epoch_identity\":\""} +
                                partial.memory_state_epoch_identity + "\",";
    const auto epoch_property_position = schema_v42_snapshot.find(epoch_property);
    ASSERT_NE(epoch_property_position, std::string::npos);
    schema_v42_snapshot.erase(epoch_property_position, epoch_property.size());
    const auto migrated_schema_v42 = semantic_service->decode_snapshot(schema_v42_snapshot);
    ASSERT_TRUE(migrated_schema_v42) << migrated_schema_v42.error().message;
    EXPECT_EQ((*migrated_schema_v42)->memory_state_epoch_identity,
              semantic_memory_state_epoch_identity((*migrated_schema_v42)->model_id));
    auto tampered_epoch_snapshot = *encoded;
    const auto tampered_epoch_property_position = tampered_epoch_snapshot.find(epoch_property);
    ASSERT_NE(tampered_epoch_property_position, std::string::npos);
    tampered_epoch_snapshot.replace(
        tampered_epoch_property_position, epoch_property.size(),
        "\"memory_state_epoch_identity\":\"psm-memory-state-epoch.v1/stale\",");
    EXPECT_FALSE(semantic_service->decode_snapshot(tampered_epoch_snapshot))
        << "A v43 snapshot must reject an epoch label detached from its content-addressed model ID.";

    // The epoch is derived metadata, so a tampered label must fail its explicit contract even while handles remain valid.
    auto stale_memory_epoch = **decoded;
    stale_memory_epoch.memory_state_epoch_identity = "psm-memory-state-epoch.v1/stale";
    const auto stale_epoch_resume = semantic_service->resume_pending_dependencies(stale_memory_epoch, 8U);
    EXPECT_FALSE(stale_epoch_resume)
        << "A resumable relation or memory-fact index must never be consumed under another generation's epoch.";

    const auto zero_budget = semantic_service->resume_pending_dependencies(**decoded, 0U);
    EXPECT_FALSE(zero_budget) << "A resumable delta pass must reject a zero work budget instead of spinning.";
    auto stale_generation = **decoded;
    stale_generation.model_id = "stale-semantic-generation";
    stale_generation.memory_state_epoch_identity =
        semantic_memory_state_epoch_identity(stale_generation.model_id);
    const auto stale_resume = semantic_service->resume_pending_dependencies(stale_generation, 8U);
    EXPECT_FALSE(stale_resume) << "A stale model digest must not resume relation handles from another generation.";

    auto current = *decoded;
    std::size_t resume_passes{};
    while (!current->pending_dependencies.empty() && resume_passes < 64U) {
        const auto previous_memory_epoch = current->memory_state_epoch_identity;
        const auto resumed = semantic_service->resume_pending_dependencies(*current, 8U);
        ASSERT_TRUE(resumed) << resumed.error().message;
        ASSERT_NE((*resumed)->model_id, current->model_id)
            << "A delta pass must publish a new immutable generation even when more work remains.";
        EXPECT_EQ((*resumed)->memory_state_epoch_identity,
                  semantic_memory_state_epoch_identity((*resumed)->model_id));
        EXPECT_NE((*resumed)->memory_state_epoch_identity, previous_memory_epoch)
            << "Each resumed snapshot must bind remaining cursors to its newly published whole-program state.";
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
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.resume.memory_state_epoch_identity_valid" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    })) << "Every resumable delta pass must expose its bounded processed-work count.";
}

/// Verifies that one pointer with many exact-copy consumers retains only a resumable adjacency cursor.
/// Large fan-out is important because edge-per-work-item snapshots grow with relation count even when the number of
/// independently known pointer memberships stays small; every branch is still required to inherit the region.
TEST(ProgramSemanticModelDependencyResume, HighFanoutUsesOneCursorPerSourceMembership) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x91B000U;
    constexpr std::size_t adjustment_count = 8U;
    constexpr std::size_t fanout_copy_count = 48U;
    auto input = pointer_adjustment_chain_fixture(entry, adjustment_count, fanout_copy_count);
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ClassRecoveryBuildPolicy policy;
    policy.maximum_work_items = 60U;
    policy.allow_partial_results = true;
    const auto partial_result = semantic_service->build(*global_dfg, "pointer-high-fanout-resume-v1", policy);
    ASSERT_TRUE(partial_result) << partial_result.error().message;
    const auto& partial = **partial_result;
    ASSERT_FALSE(partial.pending_dependencies.empty())
        << "The bounded build budget should leave a resumable cursor in this high-fan-out fixture.";
    ASSERT_TRUE(std::ranges::all_of(partial.pending_dependencies, [](const SemanticPendingDependency& dependency) {
        return dependency.transfer_ordinal.has_value();
    }));
    EXPECT_LE(partial.pending_dependencies.size(), partial.points_to_facts.size());

    const auto function = std::ranges::find(partial.functions, input.function.key,
                                            &SemanticFunctionManifest::function);
    ASSERT_NE(function, partial.functions.end());
    const auto function_index = static_cast<std::uint32_t>(function - partial.functions.begin());
    const auto& local_graph = **graph;
    const auto root_value = std::ranges::find_if(local_graph.values, [](const GlobalDfgValue& candidate) {
        return candidate.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(root_value, local_graph.values.end());
    const auto root_occurrence = occurrence_for_value(partial, function_index, root_value->id);
    ASSERT_TRUE(root_occurrence);
    const auto root_copy_relations = std::ranges::count_if(
        partial.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   (relation.source_occurrence == *root_occurrence ||
                    relation.destination_occurrence == *root_occurrence);
        });
    EXPECT_GE(root_copy_relations, fanout_copy_count)
        << "The fixture must retain one exact-bit relation for each parallel pointer copy.";
    const auto pending_root_cursors = std::ranges::count_if(
        partial.pending_dependencies, [&](const SemanticPendingDependency& dependency) {
            return dependency.source_pointer_occurrence == *root_occurrence;
        });
    EXPECT_LE(pending_root_cursors, 1)
        << "The source pointer must have at most one cursor regardless of its outgoing exact-copy fan-out.";

    const auto encoded = semantic_service->encode_snapshot(partial);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->pending_dependencies, partial.pending_dependencies);

    auto current = *decoded;
    for (std::size_t pass = 0U; !current->pending_dependencies.empty() && pass < 256U; ++pass) {
        const auto resumed = semantic_service->resume_pending_dependencies(*current, 32U);
        ASSERT_TRUE(resumed) << resumed.error().message;
        current = *resumed;
        EXPECT_LE(current->pending_dependencies.size(), current->points_to_facts.size());
    }
    ASSERT_TRUE(current->pending_dependencies.empty())
        << "Advancing compact cursors must eventually drain all exact-copy branches.";
    for (std::size_t index = 0U; index < fanout_copy_count; ++index) {
        const auto branch = std::ranges::find_if(local_graph.values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == std::optional<StorageLocation>{
                storage("unique", entry + 0x1000U + index * 0x10U, 8U)};
        });
        ASSERT_NE(branch, local_graph.values.end());
        const auto branch_occurrence = occurrence_for_value(*current, function_index, branch->id);
        ASSERT_TRUE(branch_occurrence);
        EXPECT_TRUE(std::ranges::any_of(current->points_to_facts, [&](const SemanticPointsToFact& fact) {
            return fact.pointer_occurrence == *branch_occurrence;
        })) << "Branch " << index << " must inherit the source's object region after cursor drainage.";
    }
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resume_pending_dependencies" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.resume.cursor_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value);
               });
    })) << "Resume telemetry must report the number of retained cursor rows.";
}

} // namespace recode::services::class_recovery::dependency_resume_tests
