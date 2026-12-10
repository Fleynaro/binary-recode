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
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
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
using recode::services::class_recovery::tests::schema_v57_snapshot_from_v58;
using recode::services::global_dfg::tests::storage;
namespace telemetry = recode::observability::telemetry;

/// Removes one top-level scalar property from the deterministic compact snapshot used by migration fixtures.
/// @param document JSON snapshot copied from the service encoder.
/// @param property Exact top-level property name to remove.
/// @return True when the property was found and removed without disturbing adjacent JSON values.
/// @pre The selected value is a scalar or null, as are the continuation metadata properties in this suite.
[[nodiscard]] bool erase_snapshot_scalar_property(std::string& document, std::string_view property) {
    const auto token = std::string{"\""} + std::string{property} + "\":";
    const auto token_start = document.find(token);
    if (token_start == std::string::npos)
        return false;
    const auto value_start = token_start + token.size();
    const auto value_end = document.find_first_of(",}", value_start);
    if (value_end == std::string::npos)
        return false;
    if (document[value_end] == ',') {
        document.erase(token_start, value_end - token_start + 1U);
        return true;
    }
    if (token_start == 0U || document[token_start - 1U] != ',')
        return false;
    document.erase(token_start - 1U, value_end - token_start + 1U);
    return true;
}

/// Builds a pointer-adjustment chain plus optional copy fan-out, with every loaded value contributing to the return.
/// @param entry Stable function address used for instruction and unique-space identities.
/// @param adjustment_count Number of exact pointer adjustments; must exceed a small work budget.
/// @param fanout_copy_count Number of parallel pointer copies and dereferences that stress retained adjacency state.
/// @param seed_memory True to store a known field value before dereferences, creating real current-memory facts.
/// @param publish_root_pointer True to store the pointer in a process-global slot and create durable escape facts.
/// @return Machine-only Low P-code function with no source-level type metadata.
/// @invariants Each zero-displacement adjustment preserves the same address, and parallel copies share one source.
[[nodiscard]] GlobalDfgFunctionInput pointer_adjustment_chain_fixture(std::uint64_t entry,
                                                                       std::size_t adjustment_count,
                                                                       std::size_t fanout_copy_count = 0U,
                                                                       bool seed_memory = false,
                                                                       bool publish_root_pointer = false) {
    const std::string name{"resumable_pointer_adjustment_chain"};
    std::vector<recode::core::PcodeOp> operations;
    operations.reserve(adjustment_count + fanout_copy_count * 3U + 5U);
    auto source = storage("register", 0x08U, 8U);
    const auto root_pointer = source;
    std::optional<StorageLocation> accumulated_value;
    if (seed_memory) {
        // A real preceding STORE makes the later LOADs carry current-memory evidence in this resume fixture.
        operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U, 8U), root_pointer,
                                        storage("const", 0x2aU, 4U)}, memory_space("ram")));
    }
    if (publish_root_pointer) {
        // Publishing the input pointer in a static slot creates an escape snapshot while the adjustment chain queues.
        operations.push_back(operation(PcodeOpcode::store, std::nullopt,
                                       {storage("const", 1U, 8U), storage("const", entry + 0xf000U, 8U),
                                        root_pointer}, memory_space("ram")));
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

/// Builds a noisy caller/callee pair whose local operand roles fill a small observation budget before boundary roles.
/// @param caller_entry Stable instruction address for the role-heavy caller.
/// @param callee_entry Direct call target and callee instruction address.
/// @param profile Established ABI profile used to resolve the call and its return register.
/// @return Two machine-only function inputs containing many local uses and a real direct call boundary.
/// @invariants Both function bodies are installed before semantic indexing, so their resolved relation rows are durable.
[[nodiscard]] std::pair<GlobalDfgFunctionInput, GlobalDfgFunctionInput> relation_use_budget_fixture(
    std::uint64_t caller_entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string caller_name{"relation_use_budget_caller"};
    const std::string callee_name{"relation_use_budget_callee"};
    std::vector<recode::core::PcodeOp> caller_operations;
    caller_operations.reserve(96U);
    auto current = storage("register", 0x08U, 8U);
    for (std::uint64_t index = 0U; index < 40U; ++index) {
        const auto next = storage("unique", caller_entry + 0x100U + index * 8U, 8U);
        caller_operations.push_back(operation(PcodeOpcode::int_add, next,
                                              {current, storage("const", index + 1U, 8U)}));
        current = next;
    }
    caller_operations.push_back(operation(PcodeOpcode::call, std::nullopt,
                                          {storage("const", callee_entry, 8U)}));
    auto caller = function_input(caller_name, "ram", caller_entry, {
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry}, std::move(caller_operations),
                    recode::core::FlowInfo{recode::core::FlowKind::call,
                                           Address{AddressSpaceId{"ram"}, callee_entry},
                                           std::nullopt, true, false}),
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry + 1U}, {
            operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x800U, 8U),
                      {storage("register", 0x00U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto callee = function_input(callee_name, "ram", callee_entry, {
        instruction(callee_name, Address{AddressSpaceId{"ram"}, callee_entry}, {
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {storage("const", 0x5aU, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    callee.calling_convention_profile = profile;
    return {std::move(caller), std::move(callee)};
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
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x91A000U;
    constexpr std::size_t adjustment_count = 24U;
    auto input = pointer_adjustment_chain_fixture(entry, adjustment_count, 0U, true);
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto spill_options = recode::services::class_recovery::SemanticQueryIndexSpillOptions{};
    spill_options.maximum_resident_bytes = 0U;
    spill_options.page_back_pending_dependencies = true;
    spill_options.page_back_points_to_facts = true;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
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
    ASSERT_TRUE(partial.pending_dependencies.is_backed())
        << "Zero resident capacity must map the canonical resumable cursor rows before publication.";
    ASSERT_TRUE(partial.pending_dependencies.is_paged_backed())
        << "The configured fact-page path must keep resumable cursor rows outside the resident table allocation.";
    ASSERT_FALSE(partial.points_to_facts.empty());
    ASSERT_TRUE(partial.points_to_facts.is_paged_backed())
        << "The configured page policy must also bound the canonical points-to membership rows.";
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
    EXPECT_NE(encoded->find("\"schema\":58"), std::string::npos);
    EXPECT_NE(encoded->find("\"pending_use_observation_relation_index\":null"), std::string::npos);
    EXPECT_NE(encoded->find("\"memory_state_epoch_identity\""), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_TRUE((*decoded)->pending_dependencies.is_backed());
    ASSERT_TRUE((*decoded)->pending_dependencies.is_paged_backed())
        << "Snapshot decode must rebind the canonical cursor rows to the same configured page-store policy.";
    ASSERT_TRUE((*decoded)->points_to_facts.is_paged_backed())
        << "Snapshot decode must rebind canonical points-to rows to the bounded page store.";
    ASSERT_TRUE(std::ranges::equal((*decoded)->pending_dependencies, partial.pending_dependencies));
    const auto first_points_to_row = (*decoded)->points_to_facts.read(0U);
    ASSERT_TRUE(first_points_to_row) << first_points_to_row.error().message;
    const auto queried_points_to_rows = semantic_service->query_points_to_facts(
        **decoded, first_points_to_row->pointer_occurrence);
    ASSERT_TRUE(queried_points_to_rows) << queried_points_to_rows.error().message;
    EXPECT_TRUE(std::ranges::any_of(queried_points_to_rows->rows, [&](const SemanticPointsToFact& fact) {
        return fact.pointer_occurrence == first_points_to_row->pointer_occurrence &&
               fact.region_id == first_points_to_row->region_id;
    })) << "The public points-to query must materialize provenance from a paged canonical row.";
    EXPECT_EQ((*decoded)->pending_dependency_session_identity, partial.pending_dependency_session_identity);
    EXPECT_EQ((*decoded)->memory_state_epoch_identity, partial.memory_state_epoch_identity)
        << "Snapshot reload must preserve the exact epoch that owns memory facts and queued handles.";
    EXPECT_EQ((*decoded)->pending_dependency_drain_restores_completeness,
              partial.pending_dependency_drain_restores_completeness);

    // Schema v42 persisted pointer cursors but had neither the explicit memory epoch nor relation-use cursor.
    const auto schema_v57 = schema_v57_snapshot_from_v58(*encoded);
    ASSERT_TRUE(schema_v57);
    auto schema_v42_snapshot = *schema_v57;
    const auto current_schema_marker = std::string{"\"schema\":57"};
    const auto current_schema_position = schema_v42_snapshot.find(current_schema_marker);
    ASSERT_NE(current_schema_position, std::string::npos);
    schema_v42_snapshot.replace(current_schema_position, current_schema_marker.size(), "\"schema\":42");
    ASSERT_TRUE(erase_snapshot_scalar_property(schema_v42_snapshot, "pending_use_observation_relation_index"));
    ASSERT_TRUE(erase_snapshot_scalar_property(
        schema_v42_snapshot, "pending_use_observation_drain_restores_completeness"));
    const auto epoch_property = std::string{"\"memory_state_epoch_identity\":\""} +
                                partial.memory_state_epoch_identity + "\",";
    const auto epoch_property_position = schema_v42_snapshot.find(epoch_property);
    ASSERT_NE(epoch_property_position, std::string::npos);
    schema_v42_snapshot.erase(epoch_property_position, epoch_property.size());
    const auto migrated_schema_v42 = semantic_service->decode_snapshot(schema_v42_snapshot);
    ASSERT_TRUE(migrated_schema_v42) << migrated_schema_v42.error().message;
    EXPECT_EQ((*migrated_schema_v42)->memory_state_epoch_identity,
              semantic_memory_state_epoch_identity((*migrated_schema_v42)->model_id));
    // Schema v43 had no relation-use cursor or grouped relation provenance. Its migration must derive a new identity
    // from the older information set and bind memory state to that migrated generation.
    auto schema_v43_snapshot = *schema_v57;
    const auto current_schema_marker_for_v43 = std::string{"\"schema\":57"};
    const auto current_schema_position_for_v43 = schema_v43_snapshot.find(current_schema_marker_for_v43);
    ASSERT_NE(current_schema_position_for_v43, std::string::npos);
    schema_v43_snapshot.replace(current_schema_position_for_v43, current_schema_marker_for_v43.size(),
                                "\"schema\":43");
    ASSERT_TRUE(erase_snapshot_scalar_property(schema_v43_snapshot, "pending_use_observation_relation_index"));
    ASSERT_TRUE(erase_snapshot_scalar_property(
        schema_v43_snapshot, "pending_use_observation_drain_restores_completeness"));
    const auto migrated_schema_v43 = semantic_service->decode_snapshot(schema_v43_snapshot);
    ASSERT_TRUE(migrated_schema_v43) << migrated_schema_v43.error().message;
    EXPECT_FALSE((*migrated_schema_v43)->pending_use_observation_relation_index);
    EXPECT_NE((*migrated_schema_v43)->model_id, (*decoded)->model_id);
    EXPECT_TRUE((*migrated_schema_v43)->model_id.starts_with("psm-model-sha256-v29-"));
    EXPECT_EQ((*migrated_schema_v43)->memory_state_epoch_identity,
              semantic_memory_state_epoch_identity((*migrated_schema_v43)->model_id));
    auto tampered_epoch_snapshot = *encoded;
    const auto tampered_epoch_property_position = tampered_epoch_snapshot.find(epoch_property);
    ASSERT_NE(tampered_epoch_property_position, std::string::npos);
    tampered_epoch_snapshot.replace(
        tampered_epoch_property_position, epoch_property.size(),
        "\"memory_state_epoch_identity\":\"psm-memory-state-epoch.v1/stale\",");
    EXPECT_FALSE(semantic_service->decode_snapshot(tampered_epoch_snapshot))
        << "A v46 snapshot must reject an epoch label detached from its content-addressed model ID.";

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
    ASSERT_TRUE(current->points_to_facts.is_paged_backed())
        << "Resumed generations must keep canonical points-to facts under the configured bounded cache.";
    EXPECT_TRUE(current->pending_dependency_session_identity.empty());
    EXPECT_TRUE(current->complete)
        << "Draining the only budget frontier must restore the model's pre-budget completeness.";
    EXPECT_FALSE(partial.pending_dependencies.empty())
        << "Delta processing must publish a new generation without consuming the caller's immutable snapshot.";
    EXPECT_TRUE(std::ranges::equal(partial.pending_dependencies, (*decoded)->pending_dependencies))
        << "Releasing the private resumed copy must not mutate the original source snapshot's queue.";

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
        if (std::ranges::any_of(current->points_to_facts, [&](const SemanticPointsToFactRow& fact) {
                return fact.pointer_occurrence == *occurrence;
            }))
            ++chain_values_with_targets;
    }
    EXPECT_EQ(chain_values_with_targets, adjustment_count)
        << "Every exact pointer adjustment must inherit the same reachable region after the worklist drains.";
    /// Reads an integer attribute from a captured telemetry record without accepting missing or mistyped fields.
    /// @param fields Captured span attributes or structured log fields to inspect.
    /// @param key Exact lifecycle field name required by this assertion.
    /// @return The integer field value when present and correctly typed.
    const auto integer_attribute = [](const auto& fields, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(fields, key, &telemetry::Field::key);
        if (field == fields.end() || !std::holds_alternative<std::int64_t>(field->value))
            return std::nullopt;
        return std::get<std::int64_t>(field->value);
    };
    const auto queue_handoff_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.drop_dependency_resume_table_after_deque_handoff";
        });
    ASSERT_NE(queue_handoff_span, spans.spans().end());
    const auto table_rows = integer_attribute(
        queue_handoff_span->attributes, "class_recovery.dependency_resume_table_handoff.row_count");
    const auto copied_deque_rows = integer_attribute(
        queue_handoff_span->attributes, "class_recovery.dependency_resume_table_handoff.deque_row_count");
    const auto source_resident_bytes = integer_attribute(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.source_resident_capacity_bytes");
    const auto source_backed_bytes = integer_attribute(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.source_backed_row_bytes");
    ASSERT_TRUE(table_rows);
    ASSERT_TRUE(copied_deque_rows);
    ASSERT_TRUE(source_resident_bytes);
    ASSERT_TRUE(source_backed_bytes);
    EXPECT_GT(*table_rows, 0);
    EXPECT_EQ(*table_rows, *copied_deque_rows)
        << "Every pending cursor must be owned by the work deque before the private table reference is dropped.";
    EXPECT_EQ(*source_resident_bytes, 0)
        << "The zero-resident policy should back this queue rather than retain a row vector.";
    EXPECT_GT(*source_backed_bytes, 0);
    const auto source_was_backed = std::ranges::find(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.source_was_backed", &telemetry::Field::key);
    ASSERT_NE(source_was_backed, queue_handoff_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(source_was_backed->value));
    EXPECT_TRUE(std::get<bool>(source_was_backed->value));
    const auto remaining_vector_rows = integer_attribute(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.remaining_row_count");
    const auto remaining_vector_bytes = integer_attribute(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.remaining_resident_capacity_bytes");
    ASSERT_TRUE(remaining_vector_rows);
    ASSERT_TRUE(remaining_vector_bytes);
    EXPECT_EQ(*remaining_vector_rows, 0);
    EXPECT_EQ(*remaining_vector_bytes, 0);
    const auto queue_handoff_parity = std::ranges::find(
        queue_handoff_span->attributes,
        "class_recovery.dependency_resume_table_handoff.row_count_matches_deque", &telemetry::Field::key);
    ASSERT_NE(queue_handoff_parity, queue_handoff_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(queue_handoff_parity->value));
    EXPECT_TRUE(std::get<bool>(queue_handoff_parity->value));

    const auto queue_handoff_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Dropped private dependency-resume table after deque handoff";
        });
    ASSERT_NE(queue_handoff_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "table_row_count"), table_rows);
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "deque_row_count"), copied_deque_rows);
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "source_resident_capacity_bytes"), source_resident_bytes);
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "source_backed_row_bytes"), source_backed_bytes);
    const auto logged_source_was_backed = std::ranges::find(
        queue_handoff_log->fields, "source_was_backed", &telemetry::Field::key);
    ASSERT_NE(logged_source_was_backed, queue_handoff_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<bool>(logged_source_was_backed->value));
    EXPECT_TRUE(std::get<bool>(logged_source_was_backed->value));
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "remaining_table_row_count"), 0);
    EXPECT_EQ(integer_attribute(queue_handoff_log->fields, "remaining_table_capacity_bytes"), 0);
    // Cursor uniqueness is needed only while checking the persisted queue and should be gone before delta work starts.
    const auto cursor_set_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.release_validated_dependency_resume_cursor_set" &&
                   integer_attribute(span.attributes,
                                     "class_recovery.dependency_resume_cursor_set_release.membership_count")
                       .value_or(0) > 0;
        });
    ASSERT_NE(cursor_set_span, spans.spans().end());
    const auto cursor_memberships = integer_attribute(
        cursor_set_span->attributes, "class_recovery.dependency_resume_cursor_set_release.membership_count");
    const auto cursor_payload_bytes = integer_attribute(
        cursor_set_span->attributes, "class_recovery.dependency_resume_cursor_set_release.estimated_payload_bytes");
    const auto remaining_cursor_memberships = integer_attribute(
        cursor_set_span->attributes,
        "class_recovery.dependency_resume_cursor_set_release.remaining_membership_count");
    const auto remaining_cursor_payload_bytes = integer_attribute(
        cursor_set_span->attributes,
        "class_recovery.dependency_resume_cursor_set_release.remaining_payload_bytes");
    ASSERT_TRUE(cursor_memberships);
    ASSERT_TRUE(cursor_payload_bytes);
    ASSERT_TRUE(remaining_cursor_memberships);
    ASSERT_TRUE(remaining_cursor_payload_bytes);
    EXPECT_GT(*cursor_memberships, 0);
    EXPECT_GT(*cursor_payload_bytes, 0);
    EXPECT_EQ(*remaining_cursor_memberships, 0);
    EXPECT_EQ(*remaining_cursor_payload_bytes, 0);
    const auto cursor_set_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released validated dependency-resume cursor set";
        });
    ASSERT_NE(cursor_set_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(cursor_set_log->fields, "membership_count"), cursor_memberships);
    EXPECT_EQ(integer_attribute(cursor_set_log->fields, "estimated_payload_bytes"), cursor_payload_bytes);
    EXPECT_EQ(integer_attribute(cursor_set_log->fields, "remaining_membership_count"),
              remaining_cursor_memberships);
    EXPECT_EQ(integer_attribute(cursor_set_log->fields, "remaining_payload_bytes"), remaining_cursor_payload_bytes);
    // The cursor loop's derived indexes must be populated for this chain, then disappear before model finalization.
    const auto propagation_indexes_span = std::ranges::find_if(
        spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.release_consumed_dependency_resume_indexes";
        });
    ASSERT_NE(propagation_indexes_span, spans.spans().end());
    const auto transfer_sources = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.transfer_source_count");
    const auto transfer_edges = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.transfer_edge_count");
    const auto pointer_indexes = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.points_to_index_count");
    const auto visited_pointer_states = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.visited_pointer_state_count");
    const auto index_payload_bytes = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.estimated_payload_bytes");
    const auto released_index_rows = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.container_row_count");
    const auto remaining_index_rows = integer_attribute(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.remaining_container_row_count");
    ASSERT_TRUE(transfer_sources);
    ASSERT_TRUE(transfer_edges);
    ASSERT_TRUE(pointer_indexes);
    ASSERT_TRUE(visited_pointer_states);
    ASSERT_TRUE(index_payload_bytes);
    ASSERT_TRUE(released_index_rows);
    ASSERT_TRUE(remaining_index_rows);
    EXPECT_GT(*transfer_sources, 0);
    EXPECT_GT(*transfer_edges, 0);
    EXPECT_GT(*pointer_indexes, 0);
    EXPECT_GT(*visited_pointer_states, 0);
    EXPECT_GT(*index_payload_bytes, 0);
    EXPECT_GT(*released_index_rows, 0);
    EXPECT_EQ(*remaining_index_rows, 0);
    const auto last_index_consumer = std::ranges::find(
        propagation_indexes_span->attributes,
        "class_recovery.dependency_resume_indexes_release.last_consumer", &telemetry::Field::key);
    ASSERT_NE(last_index_consumer, propagation_indexes_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(last_index_consumer->value));
    EXPECT_EQ(std::get<std::string>(last_index_consumer->value), "pointer_delta_worklist_loop");
    const auto propagation_indexes_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed dependency-resume indexes";
        });
    ASSERT_NE(propagation_indexes_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "container_row_count"), released_index_rows);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "transfer_source_count"), transfer_sources);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "transfer_edge_count"), transfer_edges);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "points_to_index_count"), pointer_indexes);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "visited_pointer_state_count"),
              visited_pointer_states);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "estimated_payload_bytes"), index_payload_bytes);
    EXPECT_EQ(integer_attribute(propagation_indexes_log->fields, "remaining_container_row_count"),
              remaining_index_rows);
    // A budget-truncated pass must publish every deque row before freeing the private queue's backing blocks.
    const auto pending_deque_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.release_published_dependency_resume_deque" &&
                   integer_attribute(span.attributes,
                                     "class_recovery.dependency_resume_deque_release.deque_row_count")
                       .value_or(0) > 0;
        });
    ASSERT_NE(pending_deque_span, spans.spans().end());
    const auto released_deque_rows = integer_attribute(
        pending_deque_span->attributes, "class_recovery.dependency_resume_deque_release.deque_row_count");
    const auto published_frontier_rows = integer_attribute(
        pending_deque_span->attributes,
        "class_recovery.dependency_resume_deque_release.published_frontier_row_count");
    const auto deque_payload_bytes = integer_attribute(
        pending_deque_span->attributes,
        "class_recovery.dependency_resume_deque_release.estimated_row_payload_bytes");
    const auto remaining_deque_rows = integer_attribute(
        pending_deque_span->attributes,
        "class_recovery.dependency_resume_deque_release.remaining_deque_row_count");
    ASSERT_TRUE(released_deque_rows);
    ASSERT_TRUE(published_frontier_rows);
    ASSERT_TRUE(deque_payload_bytes);
    ASSERT_TRUE(remaining_deque_rows);
    EXPECT_GT(*released_deque_rows, 0);
    EXPECT_EQ(*released_deque_rows, *published_frontier_rows);
    EXPECT_GT(*deque_payload_bytes, 0);
    EXPECT_EQ(*remaining_deque_rows, 0);
    const auto deque_frontier_parity = std::ranges::find(
        pending_deque_span->attributes,
        "class_recovery.dependency_resume_deque_release.row_count_matches_published_frontier",
        &telemetry::Field::key);
    ASSERT_NE(deque_frontier_parity, pending_deque_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(deque_frontier_parity->value));
    EXPECT_TRUE(std::get<bool>(deque_frontier_parity->value));
    const auto deque_budget_published = std::ranges::find(
        pending_deque_span->attributes,
        "class_recovery.dependency_resume_deque_release.budget_frontier_published",
        &telemetry::Field::key);
    ASSERT_NE(deque_budget_published, pending_deque_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(deque_budget_published->value));
    EXPECT_TRUE(std::get<bool>(deque_budget_published->value));
    const auto pending_deque_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released published dependency-resume deque";
        });
    ASSERT_NE(pending_deque_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(pending_deque_log->fields, "deque_row_count"), released_deque_rows);
    EXPECT_EQ(integer_attribute(pending_deque_log->fields, "published_frontier_row_count"),
              published_frontier_rows);
    EXPECT_EQ(integer_attribute(pending_deque_log->fields, "estimated_row_payload_bytes"), deque_payload_bytes);
    EXPECT_EQ(integer_attribute(pending_deque_log->fields, "remaining_deque_row_count"), remaining_deque_rows);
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

/// Verifies that relation-backed call and return roles resume from a snapshot after local observations use the budget.
/// @invariants The continuation uses only canonical relation rows and never asks Global DFG to reacquire graph bodies.
/// Verifies that a nonempty escape-fact snapshot is released after widening without dropping durable alternatives.
/// The fixture publishes its input pointer globally while a pointer-adjustment chain remains resumable.
TEST(ProgramSemanticModelDependencyResume, EscapeSnapshotIsReleasedAfterWidening) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x91C000U;
    constexpr std::size_t adjustment_count = 24U;
    auto input = pointer_adjustment_chain_fixture(entry, adjustment_count, 0U, true, true);
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    input.calling_convention_profile = **profile;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    SemanticQueryIndexSpillOptions spill_options;
    spill_options.maximum_resident_bytes = 0U;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ClassRecoveryBuildPolicy policy;
    policy.maximum_work_items = 60U;
    policy.allow_partial_results = true;
    const auto partial_result = semantic_service->build(*global_dfg, "escape-snapshot-resume-v1", policy);
    ASSERT_TRUE(partial_result) << partial_result.error().message;
    const auto& partial = **partial_result;
    ASSERT_FALSE(partial.pending_dependencies.empty());
    ASSERT_FALSE(partial.escape_facts.empty())
        << "A global pointer STORE must create escape facts while pointer propagation still has a resumable suffix.";
    ASSERT_TRUE(partial.escape_facts.is_backed())
        << "The canonical escape rows should join the model's mapped fact store before snapshotting.";
    ASSERT_FALSE(partial.points_to_facts.empty());
    ASSERT_TRUE(partial.points_to_facts.is_backed())
        << "Canonical points-to memberships should use the mapped fact store before snapshotting.";
    ASSERT_TRUE(partial.points_to_support_occurrences.is_backed())
        << "Points-to provenance should use its own mapped flat arena.";
    const auto original_points_to_row = std::ranges::find_if(
        partial.points_to_facts, [](const SemanticPointsToFactRow& fact) {
            return fact.support_occurrence_count != 0U;
        });
    ASSERT_NE(original_points_to_row, partial.points_to_facts.end());
    const auto original_points_to_fact = semantic_points_to_fact(partial, *original_points_to_row);
    ASSERT_FALSE(original_points_to_fact.support_occurrences.empty());
    const auto encoded = semantic_service->encode_snapshot(partial);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_TRUE((*decoded)->escape_facts.is_backed());
    ASSERT_TRUE((*decoded)->points_to_facts.is_backed());
    ASSERT_TRUE((*decoded)->points_to_support_occurrences.is_backed());
    const auto decoded_points_to_row = std::ranges::find_if(
        (*decoded)->points_to_facts, [&](const SemanticPointsToFactRow& fact) {
            return fact.pointer_occurrence == original_points_to_fact.pointer_occurrence &&
                   fact.region_id == original_points_to_fact.region_id &&
                   fact.target_object_group == original_points_to_fact.target_object_group &&
                   fact.context_id == original_points_to_fact.context_id;
        });
    ASSERT_NE(decoded_points_to_row, (*decoded)->points_to_facts.end());
    EXPECT_TRUE(std::ranges::equal(semantic_points_to_supports(**decoded, *decoded_points_to_row),
                                   original_points_to_fact.support_occurrences))
        << "Snapshot reload must preserve the flat support range referenced by each canonical points-to row.";
    const auto queried_points_to_facts = semantic_service->query_points_to_facts(
        **decoded, original_points_to_fact.pointer_occurrence);
    ASSERT_TRUE(queried_points_to_facts) << queried_points_to_facts.error().message;
    EXPECT_TRUE(std::ranges::find(queried_points_to_facts->rows, original_points_to_fact) !=
                queried_points_to_facts->rows.end())
        << "The rebuilt occurrence posting must materialize the same owning points-to query value.";
    ASSERT_FALSE((*decoded)->escape_facts.empty());
    std::vector<SemanticEscapeFact> original_escape_facts;
    original_escape_facts.reserve((*decoded)->escape_facts.size());
    for (std::size_t index = 0U; index < (*decoded)->escape_facts.size(); ++index) {
        const auto escape_fact = (*decoded)->escape_facts.read(index);
        ASSERT_TRUE(escape_fact) << escape_fact.error().message;
        original_escape_facts.push_back(*escape_fact);
    }
    const auto queried_escape_facts = semantic_service->query_escape_facts(
        **decoded, std::nullopt, original_escape_facts.front().pointer_occurrence);
    ASSERT_TRUE(queried_escape_facts) << queried_escape_facts.error().message;
    EXPECT_TRUE(std::ranges::any_of(queried_escape_facts->rows, [&](const SemanticEscapeFact& fact) {
        return fact == original_escape_facts.front();
    })) << "The occurrence posting must still address canonical escape rows after snapshot remapping.";

    auto current = *decoded;
    std::size_t resume_passes{};
    while (!current->pending_dependencies.empty() && resume_passes < 64U) {
        const auto resumed = semantic_service->resume_pending_dependencies(*current, 8U);
        ASSERT_TRUE(resumed) << resumed.error().message;
        current = *resumed;
        ++resume_passes;
    }
    ASSERT_LT(resume_passes, 64U);
    EXPECT_TRUE(current->pending_dependencies.empty());
    std::vector<SemanticEscapeFact> resumed_escape_facts;
    resumed_escape_facts.reserve(current->escape_facts.size());
    for (std::size_t index = 0U; index < current->escape_facts.size(); ++index) {
        const auto escape_fact = current->escape_facts.read(index);
        ASSERT_TRUE(escape_fact) << escape_fact.error().message;
        resumed_escape_facts.push_back(*escape_fact);
    }
    EXPECT_TRUE(std::ranges::all_of(original_escape_facts, [&](const SemanticEscapeFact& original) {
        return std::ranges::find(resumed_escape_facts, original) != resumed_escape_facts.end();
    })) << "Escape widening may append contextual alternatives, but every preexisting escape fact must remain durable.";
    const auto resumed_points_to_facts = semantic_service->query_points_to_facts(
        *current, original_points_to_fact.pointer_occurrence);
    ASSERT_TRUE(resumed_points_to_facts) << resumed_points_to_facts.error().message;
    EXPECT_TRUE(std::ranges::find(resumed_points_to_facts->rows, original_points_to_fact) !=
                resumed_points_to_facts->rows.end())
        << "Resuming and widening pointer facts must preserve each prior membership and its support provenance.";

    /// Reads an integer attribute from a captured telemetry record while rejecting missing or mistyped fields.
    /// @param fields Span attributes or structured log fields captured during the resume sequence.
    /// @param key Exact lifecycle field name required by the assertions below.
    /// @return The integer value when the field exists and uses the telemetry integer representation.
    const auto integer_attribute = [](const auto& fields, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(fields, key, &telemetry::Field::key);
        if (field == fields.end() || !std::holds_alternative<std::int64_t>(field->value))
            return std::nullopt;
        return std::get<std::int64_t>(field->value);
    };
    const auto escape_release_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "class_recovery.release_escape_widening_snapshot" &&
                   integer_attribute(span.attributes,
                                     "class_recovery.escape_widening_snapshot_release.row_count")
                       .value_or(0) > 0;
        });
    ASSERT_NE(escape_release_span, spans.spans().end());
    const auto snapshot_row_count = integer_attribute(
        escape_release_span->attributes, "class_recovery.escape_widening_snapshot_release.row_count");
    const auto snapshot_capacity_bytes = integer_attribute(
        escape_release_span->attributes,
        "class_recovery.escape_widening_snapshot_release.estimated_capacity_bytes");
    const auto remaining_snapshot_rows = integer_attribute(
        escape_release_span->attributes,
        "class_recovery.escape_widening_snapshot_release.remaining_row_count");
    const auto remaining_snapshot_bytes = integer_attribute(
        escape_release_span->attributes,
        "class_recovery.escape_widening_snapshot_release.remaining_capacity_bytes");
    ASSERT_TRUE(snapshot_row_count);
    ASSERT_TRUE(snapshot_capacity_bytes);
    ASSERT_TRUE(remaining_snapshot_rows);
    ASSERT_TRUE(remaining_snapshot_bytes);
    EXPECT_GT(*snapshot_row_count, 0);
    EXPECT_GT(*snapshot_capacity_bytes, 0);
    EXPECT_EQ(*remaining_snapshot_rows, 0);
    EXPECT_EQ(*remaining_snapshot_bytes, 0);
    const auto escape_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released escape-widening snapshot";
        });
    ASSERT_NE(escape_release_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(escape_release_log->fields, "row_count"), snapshot_row_count);
    EXPECT_EQ(integer_attribute(escape_release_log->fields, "estimated_capacity_bytes"), snapshot_capacity_bytes);
    EXPECT_EQ(integer_attribute(escape_release_log->fields, "remaining_row_count"), remaining_snapshot_rows);
    EXPECT_EQ(integer_attribute(escape_release_log->fields, "remaining_capacity_bytes"), remaining_snapshot_bytes);
}

/// Verifies that a deferred relation-use cursor advances by canonical relation row and drains after snapshot reload.
/// @test One-row resume budgets must preserve the cursor and eventually recreate every eligible use observation.
TEST(ProgramSemanticModelDependencyResume, RelationUseCursorSurvivesSnapshotAndDrainsBoundedRows) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x91A800U;
    constexpr std::uint64_t callee_entry = 0x91B800U;
    const auto profile = microsoft_x64_test_profile();
    ASSERT_TRUE(profile) << profile.error().message;
    ASSERT_TRUE(profile->has_value());
    auto [caller, callee] = relation_use_budget_fixture(caller_entry, callee_entry, **profile);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;

    ClassRecoveryBuildPolicy policy;
    // Forty arithmetic operations create more local use rows than this cap, while both function bodies remain indexed.
    policy.maximum_work_items = 64U;
    policy.allow_partial_results = true;
    const auto partial_result = semantic_service->build(*global_dfg, "relation-use-resume-v1", policy);
    ASSERT_TRUE(partial_result) << partial_result.error().message;
    const auto& partial = **partial_result;
    ASSERT_TRUE(partial.pending_use_observation_relation_index)
        << "The relation-role budget must preserve one next-row cursor when graph-derived use rows fill the table.";
    EXPECT_TRUE(partial.pending_dependencies.empty())
        << "This scalar caller/callee fixture isolates the relation-use cursor from pointer inclusion work.";
    EXPECT_TRUE(std::ranges::any_of(partial.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "use_observation_relation_budget";
    }));
    ASSERT_TRUE(std::ranges::any_of(partial.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument ||
               relation.kind == SemanticRelationKind::call_return;
    })) << "The fixture must expose a persisted interprocedural relation for resumption.";

    const auto encoded = semantic_service->encode_snapshot(partial);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":58"), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->pending_use_observation_relation_index,
              partial.pending_use_observation_relation_index);
    EXPECT_EQ((*decoded)->pending_use_observation_drain_restores_completeness,
              partial.pending_use_observation_drain_restores_completeness);

    auto current = *decoded;
    const auto first_cursor = current->pending_use_observation_relation_index;
    const auto one_step = semantic_service->resume_pending_dependencies(*current, 1U);
    ASSERT_TRUE(one_step) << one_step.error().message;
    ASSERT_TRUE((*one_step)->pending_use_observation_relation_index);
    EXPECT_EQ(*(*one_step)->pending_use_observation_relation_index, *first_cursor + 1U)
        << "One unit of resume budget must inspect exactly one canonical relation row.";
    EXPECT_EQ(current->pending_use_observation_relation_index, first_cursor)
        << "Resumption must publish a new generation without mutating the caller's snapshot.";
    current = *one_step;
    std::size_t resume_passes{};
    while (current->pending_use_observation_relation_index && resume_passes < 256U) {
        const auto resumed = semantic_service->resume_pending_dependencies(*current, 8U);
        ASSERT_TRUE(resumed) << resumed.error().message;
        ASSERT_NE((*resumed)->model_id, current->model_id);
        current = *resumed;
        ++resume_passes;
    }
    ASSERT_FALSE(current->pending_use_observation_relation_index)
        << "Repeated bounded calls must inspect every remaining relation without a graph lease.";
    EXPECT_FALSE(std::ranges::any_of(current->frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "use_observation_relation_budget";
    }));
    for (std::uint32_t index = 0U; index < current->relations.size(); ++index) {
        const auto kind = current->relations[index].kind;
        const bool role_relation = kind == SemanticRelationKind::call_argument ||
                                   kind == SemanticRelationKind::call_return ||
                                   kind == SemanticRelationKind::phi_alternative ||
                                   kind == SemanticRelationKind::external_callback_capture ||
                                   kind == SemanticRelationKind::external_callback_event;
        if (!role_relation || current->relations[index].source_occurrence >= current->occurrences.size() ||
            current->occurrences[current->relations[index].source_occurrence].kind != SemanticNodeKind::value)
            continue;
        EXPECT_TRUE(std::ranges::any_of(current->use_observations, [&](const SemanticUseObservation& observation) {
            return observation.relation_index == index;
        })) << "Relation " << index << " must have a corresponding durable use-role observation.";
    }
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resume_pending_dependencies" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.resume.pending_use_observation_relation_cursor" &&
                          std::holds_alternative<std::int64_t>(attribute.value);
               });
    })) << "The relation-use resume path must expose its durable cursor in the operation span.";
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
    ASSERT_TRUE(std::ranges::equal((*decoded)->pending_dependencies, partial.pending_dependencies));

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
        EXPECT_TRUE(std::ranges::any_of(current->points_to_facts, [&](const SemanticPointsToFactRow& fact) {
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
