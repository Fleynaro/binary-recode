// Module purpose: This integration module checks pool-indexed receiver analysis across object lifetime epochs.
// It supplies only Low P-code, ABI facts, and immutable table relocations, then verifies that vptr-driven Vehicle
// and Ped views at a reused pool slot remain distinct while the slot's affine index and stride stay explicit.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.pool_lifetime_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.function;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::pool_lifetime_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Verifies that affine pool membership does not collapse two object lifetimes or their vptr interpretations.
/// The driver chooses one slot using a 32-byte stride, dispatches through a Vehicle vptr, crosses an unresolved
/// lifetime boundary, then reuses that slot with a Ped vptr. Reports retain the raw expression and both semantic
/// field/dispatch views so a reader can distinguish index identity from runtime-object and nominal-type identity.
TEST(ClassRecoveryPoolLifetimeIntegration, KeepsReusedPoolSlotVptrViewsInSeparateLifetimeEpochs) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    constexpr std::uint64_t driver_entry = 0xd67000U;
    constexpr std::uint64_t vehicle_method_entry = 0xd67100U;
    constexpr std::uint64_t ped_method_entry = 0xd67200U;
    constexpr std::uint64_t external_reuse_entry = 0xf16700U;
    constexpr std::uint64_t vehicle_vtable = 0x8e0000U;
    constexpr std::uint64_t ped_vtable = 0x8e0100U;
    constexpr std::int64_t pool_stride = 0x20;
    const std::string driver_name{"pool_slot_lifetime_dispatcher"};
    const std::string vehicle_name{"vehicle_pool_slot_reader"};
    const std::string ped_name{"ped_pool_slot_reader"};
    const auto pool_base = storage("register", 0x08U, 8U);
    const auto pool_index = storage("register", 0x10U, 4U);
    const auto slot = storage("unique", driver_entry + 0x100U, 8U);
    const auto vehicle_vptr = storage("unique", driver_entry + 0x108U, 8U);
    const auto vehicle_method_slot = storage("unique", driver_entry + 0x110U, 8U);
    const auto vehicle_target = storage("unique", driver_entry + 0x118U, 8U);
    const auto vehicle_field_address = storage("unique", driver_entry + 0x120U, 8U);
    const auto vehicle_field_value = storage("unique", driver_entry + 0x128U, 4U);
    const auto ped_vptr = storage("unique", driver_entry + 0x130U, 8U);
    const auto ped_method_slot = storage("unique", driver_entry + 0x138U, 8U);
    const auto ped_target = storage("unique", driver_entry + 0x140U, 8U);
    const auto ped_field_address = storage("unique", driver_entry + 0x148U, 8U);
    const auto ped_field_value = storage("unique", driver_entry + 0x150U, 4U);
    const auto combined_field_value = storage("unique", driver_entry + 0x158U, 4U);

    std::vector<recode::core::Instruction> driver_instructions;
    std::uint64_t next_driver_instruction = driver_entry;
    /// Appends one machine-addressed P-code operation and returns its instruction address for later provenance checks.
    /// @param pcode Exact Low P-code operation used to construct or observe the selected pool slot.
    /// @param flow Optional provider control-flow fact, required for indirect calls and function return.
    /// @return The unique instruction address assigned to this operation.
    /// @invariants Appended addresses increase in instruction order, preserving the fixture's lifetime chronology.
    const auto append_driver = [&](recode::core::PcodeOp pcode, recode::core::FlowInfo flow = {}) {
        const auto address = next_driver_instruction++;
        driver_instructions.push_back(one_operation_instruction(
            driver_name, "ram", address, std::move(pcode), std::move(flow)));
        return address;
    };

    const auto slot_calculation = append_driver(operation(
        PcodeOpcode::ptradd, slot,
        {pool_base, pool_index, storage("const", static_cast<std::uint64_t>(pool_stride), 8U)}));
    const auto vehicle_vptr_store = append_driver(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), slot, storage("const", vehicle_vtable, 8U)}, memory_space("ram")));
    const auto vehicle_vptr_load = append_driver(operation(
        PcodeOpcode::load, vehicle_vptr,
        {storage("const", 1U, 8U), slot}, memory_space("ram")));
    append_driver(operation(PcodeOpcode::int_add, vehicle_method_slot,
                            {vehicle_vptr, storage("const", 0x08U, 8U)}));
    append_driver(operation(PcodeOpcode::load, vehicle_target,
                            {storage("const", 1U, 8U), vehicle_method_slot}, memory_space("ram")));
    append_driver(operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {slot}));
    const auto vehicle_call = append_driver(
        operation(PcodeOpcode::call_ind, std::nullopt, {vehicle_target}),
        recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt, vehicle_target, true, false});
    append_driver(operation(PcodeOpcode::int_add, vehicle_field_address,
                            {slot, storage("const", 0x18U, 8U)}));
    const auto vehicle_field_load = append_driver(operation(
        PcodeOpcode::load, vehicle_field_value,
        {storage("const", 1U, 8U), vehicle_field_address}, memory_space("ram")));
    const auto possible_lifetime_end = append_driver(operation(
        PcodeOpcode::call, std::nullopt,
        {storage("const", external_reuse_entry, 8U), slot}));
    const auto ped_vptr_store = append_driver(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), slot, storage("const", ped_vtable, 8U)}, memory_space("ram")));
    const auto ped_vptr_load = append_driver(operation(
        PcodeOpcode::load, ped_vptr,
        {storage("const", 1U, 8U), slot}, memory_space("ram")));
    append_driver(operation(PcodeOpcode::int_add, ped_method_slot,
                            {ped_vptr, storage("const", 0x08U, 8U)}));
    append_driver(operation(PcodeOpcode::load, ped_target,
                            {storage("const", 1U, 8U), ped_method_slot}, memory_space("ram")));
    append_driver(operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {slot}));
    const auto ped_call = append_driver(
        operation(PcodeOpcode::call_ind, std::nullopt, {ped_target}),
        recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt, ped_target, true, false});
    append_driver(operation(PcodeOpcode::int_add, ped_field_address,
                            {slot, storage("const", 0x1cU, 8U)}));
    const auto ped_field_load = append_driver(operation(
        PcodeOpcode::load, ped_field_value,
        {storage("const", 1U, 8U), ped_field_address}, memory_space("ram")));
    append_driver(operation(PcodeOpcode::int_add, combined_field_value,
                            {vehicle_field_value, ped_field_value}));
    append_driver(operation(PcodeOpcode::copy, storage("register", 0U, 4U), {combined_field_value}));
    const auto return_address = append_driver(
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow());

    auto driver = function_input(driver_name, "ram", driver_entry, std::move(driver_instructions));
    driver.calling_convention_profile = profile;
    const auto driver_graph = global_dfg->build_function(driver);
    ASSERT_TRUE(driver_graph) << driver_graph.error().message;

    /// Builds one ABI-compatible method that reads its class-specific field and returns the loaded value.
    /// @param name Installed function identity shown in machine and semantic reports.
    /// @param entry Exact function entry used by the vtable relocation.
    /// @param field_offset Class-specific byte offset read from the RCX receiver.
    /// @return Function input containing the receiver-relative LOAD and a normal return.
    /// @pre The caller's selected vtable relocation names this entry and passes the slot in RCX.
    /// @post The method body contains no lifetime-changing operation or source-level type metadata.
    const auto make_method = [&](std::string name, std::uint64_t entry, std::uint64_t field_offset) {
        const auto address = storage("unique", entry + 0x100U, 8U);
        const auto value = storage("unique", entry + 0x108U, 4U);
        auto method = function_input(name, "ram", entry, {
            one_operation_instruction(name, "ram", entry,
                operation(PcodeOpcode::int_add, address,
                          {storage("register", 0x08U, 8U), storage("const", field_offset, 8U)})),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::load, value,
                          {storage("const", 1U, 8U), address}, memory_space("ram"))),
            one_operation_instruction(name, "ram", entry + 2U,
                operation(PcodeOpcode::copy, storage("register", 0U, 4U), {value})),
            one_operation_instruction(name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        });
        method.calling_convention_profile = profile;
        return method;
    };
    auto vehicle_method = make_method(vehicle_name, vehicle_method_entry, 0x18U);
    auto ped_method = make_method(ped_name, ped_method_entry, 0x1cU);
    const std::vector<GlobalDfgFunctionInput> method_inputs{vehicle_method, ped_method};
    const auto method_graphs = global_dfg->build_functions(method_inputs);
    ASSERT_TRUE(method_graphs) << method_graphs.error().message;

    /// Creates a read-only table whose only function-pointer evidence is its absolute slot relocation.
    /// @param address Table address point named by the corresponding vptr STORE.
    /// @return A mapped immutable region large enough for the method slot at byte offset +0x08.
    /// @invariants Executable targets are supplied only by relocation metadata, never table payload guesses.
    const auto make_vtable_region = [](std::uint64_t address) {
        return GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, address},
                                          std::vector<std::uint8_t>(0x10U, 0U), true, false, false};
    };
    const std::vector<GlobalDfgMachineDataRegion> table_regions{
        make_vtable_region(vehicle_vtable), make_vtable_region(ped_vtable)};
    const std::vector<GlobalDfgMachineDataRelocation> table_relocations{
        {Address{AddressSpaceId{"ram"}, vehicle_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, ped_method_entry}, 0, GlobalDfgRelocationKind::absolute},
    };
    const auto image_revision = global_dfg->replace_machine_data(table_regions, table_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = service->build(*global_dfg, "pool-slot-vptr-lifetime-epochs-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    /// Finds a local operation at a raw instruction coordinate without relying on generation-local IDs.
    /// @param graph Immutable function graph containing the expected operation.
    /// @param address Machine instruction address captured while emitting Low P-code.
    /// @param opcode Expected canonical P-code opcode.
    /// @return Operation record, or graph.operations.end() when the fixture omitted the machine operation.
    /// @pre graph is the exact graph built from this test's function input.
    const auto find_operation = [](const GlobalDfgLocalGraph& graph, std::uint64_t address,
                                   PcodeOpcode opcode) {
        return std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.instruction_address.offset == address && candidate.low_pcode.opcode == opcode;
        });
    };
    /// Maps one graph-local node to the model's durable dense occurrence for the exact function generation.
    /// @param function Function identity owning the local graph node.
    /// @param kind Node category separating value and operation ID spaces.
    /// @param local_id Function-local Global DFG node ID to resolve.
    /// @return Model occurrence index, or no value when the build omitted this exact source node.
    /// @pre The model was built from the same installed function graph revisions used by this fixture.
    const auto model_occurrence = [&](const FunctionKey& function, SemanticNodeKind kind,
                                      GlobalDfgId local_id) -> std::optional<std::uint32_t> {
        const auto function_index = std::ranges::find(model.functions, function,
                                                       &SemanticFunctionManifest::function);
        if (function_index == model.functions.end())
            return std::nullopt;
        const auto index = static_cast<std::uint32_t>(std::distance(model.functions.begin(), function_index));
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == index && candidate.kind == kind && candidate.local_id == local_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::distance(model.occurrences.begin(), occurrence));
    };

    const auto vehicle_call_operation = find_operation(**driver_graph, vehicle_call, PcodeOpcode::call_ind);
    const auto ped_call_operation = find_operation(**driver_graph, ped_call, PcodeOpcode::call_ind);
    const auto vehicle_vptr_store_operation = find_operation(**driver_graph, vehicle_vptr_store, PcodeOpcode::store);
    const auto ped_vptr_store_operation = find_operation(**driver_graph, ped_vptr_store, PcodeOpcode::store);
    const auto vehicle_vptr_load_operation = find_operation(**driver_graph, vehicle_vptr_load, PcodeOpcode::load);
    const auto ped_vptr_load_operation = find_operation(**driver_graph, ped_vptr_load, PcodeOpcode::load);
    const auto vehicle_field_operation = find_operation(**driver_graph, vehicle_field_load, PcodeOpcode::load);
    const auto ped_field_operation = find_operation(**driver_graph, ped_field_load, PcodeOpcode::load);
    ASSERT_NE(vehicle_call_operation, (*driver_graph)->operations.end());
    ASSERT_NE(ped_call_operation, (*driver_graph)->operations.end());
    ASSERT_NE(vehicle_vptr_store_operation, (*driver_graph)->operations.end());
    ASSERT_NE(ped_vptr_store_operation, (*driver_graph)->operations.end());
    ASSERT_NE(vehicle_vptr_load_operation, (*driver_graph)->operations.end());
    ASSERT_NE(ped_vptr_load_operation, (*driver_graph)->operations.end());
    ASSERT_NE(vehicle_field_operation, (*driver_graph)->operations.end());
    ASSERT_NE(ped_field_operation, (*driver_graph)->operations.end());
    EXPECT_LT(slot_calculation, vehicle_vptr_store);
    EXPECT_LT(vehicle_vptr_store, vehicle_call);
    EXPECT_LT(vehicle_call, possible_lifetime_end);
    EXPECT_LT(possible_lifetime_end, ped_vptr_store);
    EXPECT_LT(ped_vptr_store, ped_call);
    EXPECT_LT(ped_call, return_address);

    const auto vehicle_call_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, vehicle_call_operation->id);
    const auto ped_call_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, ped_call_operation->id);
    const auto vehicle_store_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, vehicle_vptr_store_operation->id);
    const auto ped_store_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, ped_vptr_store_operation->id);
    const auto vehicle_vptr_load_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, vehicle_vptr_load_operation->id);
    const auto ped_vptr_load_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, ped_vptr_load_operation->id);
    const auto vehicle_field_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, vehicle_field_operation->id);
    const auto ped_field_occurrence = model_occurrence(
        driver.function.key, SemanticNodeKind::operation, ped_field_operation->id);
    ASSERT_TRUE(vehicle_call_occurrence);
    ASSERT_TRUE(ped_call_occurrence);
    ASSERT_TRUE(vehicle_store_occurrence);
    ASSERT_TRUE(ped_store_occurrence);
    ASSERT_TRUE(vehicle_vptr_load_occurrence);
    ASSERT_TRUE(ped_vptr_load_occurrence);
    ASSERT_TRUE(vehicle_field_occurrence);
    ASSERT_TRUE(ped_field_occurrence);

    /// Finds the resolved indirect-target fact associated with one exact CALLIND occurrence.
    /// @param occurrence Durable operation occurrence for the driver's CALLIND.
    /// @return Target fact iterator, or model.indirect_call_targets.end() when no resolver fact was published.
    /// @pre occurrence identifies a CALLIND operation in the current model generation.
    const auto target_for_call = [&](std::uint32_t occurrence) {
        return std::ranges::find(model.indirect_call_targets, occurrence,
                                 &SemanticIndirectCallTargetFact::call_occurrence);
    };
    const auto vehicle_target_fact = target_for_call(*vehicle_call_occurrence);
    const auto ped_target_fact = target_for_call(*ped_call_occurrence);
    ASSERT_NE(vehicle_target_fact, model.indirect_call_targets.end());
    ASSERT_NE(ped_target_fact, model.indirect_call_targets.end());
    ASSERT_EQ(vehicle_target_fact->candidate_entries.size(), 1U);
    ASSERT_EQ(ped_target_fact->candidate_entries.size(), 1U);
    const Address expected_vehicle_target{AddressSpaceId{"ram"}, vehicle_method_entry};
    const Address expected_ped_target{AddressSpaceId{"ram"}, ped_method_entry};
    EXPECT_EQ(vehicle_target_fact->candidate_entries.front(), expected_vehicle_target);
    EXPECT_EQ(ped_target_fact->candidate_entries.front(), expected_ped_target);
    EXPECT_TRUE(vehicle_target_fact->residual_unknown);
    EXPECT_TRUE(ped_target_fact->residual_unknown)
        << "Exact vtable relocations provide candidates without proving the pool's runtime target set closed.";
    /// Checks that one target candidate is backed by the exact immutable method slot expected for its phase.
    /// @param target Resolved target fact for one of the driver's CALLIND operations.
    /// @param expected_slot Absolute address of the relocation-backed function-pointer slot.
    /// @return True when this target fact cites a read-only absolute relocation at expected_slot.
    /// @pre The target's image-read indexes refer to the current model's machine_data_reads table.
    const auto has_expected_table_slot = [&](const SemanticIndirectCallTargetFact& target,
                                             std::uint64_t expected_slot) {
        return std::ranges::any_of(target.image_read_indexes, [&](std::uint32_t read_index) {
            if (read_index >= model.machine_data_reads.size())
                return false;
            const auto& read = model.machine_data_reads[read_index];
            return read.address.offset == expected_slot && read.width_bytes == 8U && read.read_only &&
                   read.relocation_kind == GlobalDfgRelocationKind::absolute &&
                   read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
        });
    };
    EXPECT_TRUE(has_expected_table_slot(*vehicle_target_fact, vehicle_vtable + 0x08U));
    EXPECT_TRUE(has_expected_table_slot(*ped_target_fact, ped_vtable + 0x08U));
    for (const auto [store_occurrence, load_occurrence, target_fact] : {
             std::tuple{*vehicle_store_occurrence, *vehicle_vptr_load_occurrence, vehicle_target_fact},
             std::tuple{*ped_store_occurrence, *ped_vptr_load_occurrence, ped_target_fact}}) {
        EXPECT_TRUE(std::ranges::any_of(target_fact->value_flow_edges, [&](const auto& edge) {
            return edge.source_occurrence == store_occurrence && edge.destination_occurrence == load_occurrence &&
                   edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load;
        })) << "Each vptr interpretation must retain its exact STORE-to-LOAD provenance.";
    }

    /// Finds one field observation by its exact machine LOAD occurrence.
    /// @param occurrence Durable model operation occurrence for the selected LOAD.
    /// @return Matching field observation, or model.fields.end() when the LOAD is not a field access.
    /// @pre occurrence belongs to the just-built immutable semantic model.
    const auto field_for_occurrence = [&](std::uint32_t occurrence) {
        return std::ranges::find(model.fields, occurrence, &SemanticFieldObservation::operation_occurrence);
    };
    const auto vehicle_field = field_for_occurrence(*vehicle_field_occurrence);
    const auto ped_field = field_for_occurrence(*ped_field_occurrence);
    ASSERT_NE(vehicle_field, model.fields.end());
    ASSERT_NE(ped_field, model.fields.end());
    EXPECT_EQ(vehicle_field->byte_offset, 0x18);
    EXPECT_EQ(ped_field->byte_offset, 0x1c);
    EXPECT_EQ(vehicle_field->access_width_bytes, 4U);
    EXPECT_EQ(ped_field->access_width_bytes, 4U);
    EXPECT_NE(vehicle_field->owner_group, ped_field->owner_group)
        << "The object view after the unknown release boundary must not reuse the prior pool occupant's group.";
    for (const auto* field : {&*vehicle_field, &*ped_field}) {
        EXPECT_TRUE(std::ranges::any_of(field->address_terms, [](const SemanticAddressIndexTerm& term) {
            return term.stride_bytes == pool_stride;
        })) << "The field address must preserve the pool slot's 0x20 index stride.";
    }
    ASSERT_LT(ped_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[ped_field->owner_group].incomplete);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "object_lifetime_may_have_changed" &&
               frontier.object_group == ped_field->owner_group;
    })) << "The reused slot's view must explain its possible lifetime boundary.";

    const auto& vehicle_roots = model.object_groups[vehicle_field->owner_group].root_occurrences;
    const auto& ped_roots = model.object_groups[ped_field->owner_group].root_occurrences;
    EXPECT_FALSE(vehicle_roots.empty());
    EXPECT_FALSE(ped_roots.empty());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::same_type)
            return false;
        return (std::ranges::find(vehicle_roots, relation.source_occurrence) != vehicle_roots.end() &&
                std::ranges::find(ped_roots, relation.destination_occurrence) != ped_roots.end()) ||
               (std::ranges::find(ped_roots, relation.source_occurrence) != ped_roots.end() &&
                std::ranges::find(vehicle_roots, relation.destination_occurrence) != vehicle_roots.end());
    })) << "Reusing a pool address and field offsets does not establish nominal Vehicle/Ped type equality.";
    EXPECT_FALSE(std::ranges::any_of(model.object_groups[vehicle_field->owner_group].related_object_groups,
                                     [&](std::uint32_t group) { return group == ped_field->owner_group; }))
        << "A new lifetime is not an object/subobject view of the previous pool occupant.";
    EXPECT_FALSE(std::ranges::any_of(model.object_groups[ped_field->owner_group].related_object_groups,
                                     [&](std::uint32_t group) { return group == vehicle_field->owner_group; }))
        << "The relation is symmetric only when independently justified; address reuse alone creates no reverse link.";

    /// Resolves a method's ABI receiver entry to its durable value occurrence for cross-epoch relation checks.
    /// @param method_graph Local graph containing one of the two vtable-selected method bodies.
    /// @param function Key identifying the corresponding function manifest.
    /// @return Model value occurrence for the local RCX entry, or no value if ABI graph construction failed.
    /// @pre method_graph was built with the Microsoft x64 profile used by the driver.
    const auto receiver_entry_occurrence = [&](const GlobalDfgLocalGraph& method_graph,
                                               const FunctionKey& function)
        -> std::optional<std::uint32_t> {
        const auto receiver = std::ranges::find_if(method_graph.values, [](const GlobalDfgValue& value) {
            return value.storage == storage("register", 0x08U, 8U) &&
                   value.kind == GlobalDfgValueKind::local_entry && !value.defining_operation;
        });
        if (receiver == method_graph.values.end())
            return std::nullopt;
        return model_occurrence(function, SemanticNodeKind::value, receiver->id);
    };
    const auto vehicle_receiver = receiver_entry_occurrence(*(*method_graphs)[0], vehicle_method.function.key);
    const auto ped_receiver = receiver_entry_occurrence(*(*method_graphs)[1], ped_method.function.key);
    ASSERT_TRUE(vehicle_receiver);
    ASSERT_TRUE(ped_receiver);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *vehicle_receiver && relation.destination_occurrence == *ped_receiver) ||
                (relation.source_occurrence == *ped_receiver && relation.destination_occurrence == *vehicle_receiver));
    })) << "The two callsite-bound receiver values must not be unified as one runtime object.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((relation.source_occurrence == *vehicle_receiver && relation.destination_occurrence == *ped_receiver) ||
                (relation.source_occurrence == *ped_receiver && relation.destination_occurrence == *vehicle_receiver));
    })) << "Different lifetime occupants do not become nominally equal because one pool index addresses both.";

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                               &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const auto& attribute) {
        return attribute.key == "class_recovery.possible_lifetime_boundary_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) >= 1;
    })) << "The pool-slot reuse boundary remains visible in bounded build telemetry.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery";
    }));

    /// Resolves a selected SSA output by storage slice for report traversal without using source type labels.
    /// @param selected Exact storage range assigned to the expected driver output.
    /// @return Defining graph value, or null when that output is absent from the built local graph.
    /// @pre selected names one value emitted by the driver Low P-code fixture.
    const auto graph_value = [&](const StorageLocation& selected) -> const GlobalDfgValue* {
        const auto value = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected && candidate.defining_operation.has_value();
        });
        return value == (*driver_graph)->values.end() ? nullptr : &*value;
    };
    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    for (const auto& selected : std::array{
             slot, vehicle_target, vehicle_field_value, ped_target, ped_field_value}) {
        const auto* value = graph_value(selected);
        ASSERT_NE(value, nullptr);
        traversal_origins.push_back(GlobalDfgSliceOrigin{
            driver.function.key, value->id, false, (*driver_graph)->graph_version});
    }
    const std::vector<GlobalDfgMachineDataRegion> report_regions = table_regions;
    const std::vector<GlobalDfgMachineDataRelocation> report_relocations = table_relocations;
    const std::vector<SemanticReportFunction> report_functions{
        {driver, *driver_graph,
         "struct VehicleSlot { void **vptr; unsigned char reserved[0x10]; unsigned int vehicle_value; };\n"
         "struct PedSlot { void **vptr; unsigned char reserved[0x14]; unsigned int ped_value; };\n"
         "unsigned int inspect_pool(void *pool, unsigned int index) {\n"
         "    unsigned char *slot = (unsigned char *)pool + index * 0x20;\n"
         "    *(void ***)slot = Vehicle_vtable;\n"
         "    ((VehicleSlot *)slot)->vptr[1](slot);\n"
         "    unsigned vehicle_value = ((VehicleSlot *)slot)->vehicle_value;\n"
         "    opaque_release(slot); // May end this occupant's lifetime.\n"
         "    *(void ***)slot = Ped_vtable; // Same indexed storage, later lifetime.\n"
         "    ((PedSlot *)slot)->vptr[1](slot);\n"
         "    unsigned ped_value = ((PedSlot *)slot)->ped_value;\n"
         "    return vehicle_value + ped_value;\n"
         "}\n",
         report_regions, report_relocations},
        {vehicle_method, (*method_graphs)[0],
         "unsigned vehicle_query(VehicleSlot *self) { return self->vehicle_value; }"},
        {ped_method, (*method_graphs)[1],
         "unsigned ped_query(PedSlot *self) { return self->ped_value; }"},
    };
    verify_semantic_reports(
        *global_dfg, "PoolPointerVptrLifetimeEpochs",
        "A runtime pool index selects one 0x20-byte slot. The machine code installs a Vehicle vptr and dispatches, "
        "then crosses an unresolved possible lifetime boundary before installing a Ped vptr at the same indexed "
        "storage. The semantic model keeps affine slot membership, exact dispatch provenance, and distinct occupant "
        "views without turning address reuse into SameObject or SameType evidence.",
        report_functions, model,
        {"PTRADD preserves the original 32-bit pool index with an exact 0x20-byte stride.",
         "The first indirect call resolves to the Vehicle method and the second resolves to the Ped method using "
         "their respective vptr STOREs and immutable vtable relocations; receiver transfers stay scoped to their "
         "individual callsite boundaries.",
         "The Vehicle +0x18 and Ped +0x1c field reads belong to separate object groups and carry the pool stride."},
        {"The release target is opaque, so it may end the current occupant's lifetime and leave the reused view "
         "incomplete even though the later vptr and method candidate are exact."},
        {"The two occupants are the same live object, or the Vehicle and Ped interpretations have equal nominal "
         "types because they reuse one indexed address or share a layout prefix."},
        {}, std::move(traversal_origins),
        {"The raw graph connects the ABI index and pool base through PTRADD, then shows each vptr STORE-to-LOAD "
         "route, vtable relocation, CALLIND, and field access in chronological order.",
         "The unresolved external call is the only lifetime boundary between the two phase-specific table stores."});
}

} // namespace recode::services::class_recovery::pool_lifetime_tests
