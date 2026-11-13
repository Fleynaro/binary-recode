// Module purpose: This module tests the Program Semantic Model's negative type-equality contract when distinct
// same-shaped machine objects flow through one untyped helper or a PHI-selected helper argument. It also verifies
// clone, wrapper, and inline-lowering provenance plus a long COPY/ADD pointer route. The tests use only Low P-code
// and public analysis services; source declarations exist solely to explain machine fixtures in paired reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.decoy_integration_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.function;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.class_recovery.fixture_oracle;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::decoy_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
namespace telemetry = recode::observability::telemetry;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Finds a graph value by its exact kind and storage slice, preventing same-width values from being confused.
/// @param graph Immutable local graph that owns the requested SSA values.
/// @param kind Required local-entry, PHI, or operation-output role.
/// @param location Exact address-space-qualified storage interval assigned to the value.
/// @return Matching value row, or null when Low P-code construction did not materialize the requested value.
[[nodiscard]] const GlobalDfgValue* find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgValueKind kind, const StorageLocation& location) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == std::optional<StorageLocation>{location};
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Finds one Low P-code operation by its exact instruction address and opcode.
/// @param graph Immutable graph containing the machine operation.
/// @param address Instruction address from the fixture definition.
/// @param opcode Canonical opcode expected at that instruction.
/// @return Matching operation row, or null if graph construction did not preserve the anchor.
[[nodiscard]] const GlobalDfgOperation* find_operation(
    const GlobalDfgLocalGraph& graph, std::uint64_t address, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
               candidate.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds a direct call boundary at one machine instruction and target entry.
/// @param graph Caller graph that owns the call site.
/// @param instruction_address Exact machine address of the call instruction.
/// @param target_entry Direct callee entry address encoded by the P-code and flow facts.
/// @return Matching boundary row, or null when the graph has no such resolved call edge.
[[nodiscard]] const GlobalDfgCallBoundary* find_direct_call(
    const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address, std::uint64_t target_entry) {
    const auto found = std::ranges::find_if(graph.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
        if (boundary.direct_target != target_entry)
            return false;
        return find_operation(graph, instruction_address, PcodeOpcode::call) != nullptr &&
               std::ranges::any_of(graph.operations, [&](const GlobalDfgOperation& operation_record) {
                   return operation_record.id == boundary.operation &&
                          operation_record.instruction_address == Address{AddressSpaceId{"ram"}, instruction_address};
               });
    });
    return found == graph.call_boundaries.end() ? nullptr : &*found;
}

/// Builds one field-reading body reused for typed readers and the untyped helper.
/// @param name Function identity shown in the machine graph and its report-only source sketch.
/// @param entry Function entry address used to qualify Low P-code operations and temporary storage.
/// @param profile Established Microsoft x64 register mapping used for the helper's RCX pointer input.
/// @return Machine-only function graph that returns one eight-byte LOAD at receiver offset +0x10 in RAX.
/// @pre The profile identifies RCX as the helper's first pointer-sized argument.
/// @post No source-language type or prototype metadata is added to the machine graph, even for typed report names.
[[nodiscard]] GlobalDfgFunctionInput machine_field_reader(
    std::string name, std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto value = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, address,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), address}, memory_space("ram"))),
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {value})),
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Emits a direct CALL with the explicit continuation required for ABI-sensitive argument resolution.
/// @param caller Name of the function whose instruction stream owns the call.
/// @param address Machine address of this call instruction.
/// @param target Entry address of the known helper body.
/// @return Low P-code call instruction and direct-call flow with a fallthrough continuation.
/// @pre The target body is included in the same Global DFG build batch.
/// @post Argument locations remain demand-driven ABI facts rather than fabricated call operands.
[[nodiscard]] recode::core::Instruction direct_helper_call(
    std::string_view caller, std::uint64_t address, std::uint64_t target) {
    FlowInfo flow;
    flow.kind = FlowKind::call;
    flow.target = Address{AddressSpaceId{"ram"}, target};
    flow.has_fallthrough = true;
    return instruction(caller, Address{AddressSpaceId{"ram"}, address},
                       {operation(PcodeOpcode::call, std::nullopt, {storage("const", target, 8U)})},
                       std::move(flow));
}

/// Builds a caller that sends distinct Account and Car sources through typed readers and one untyped helper.
/// @param entry Caller entry address used to qualify the two argument origins and call instructions.
/// @param account_entry Direct target address of the Account field reader.
/// @param car_entry Direct target address of the Car field reader.
/// @param helper_entry Direct target address of the shared generic field reader.
/// @param profile Established ABI used to model RCX, RDX, and call argument bindings.
/// @return Machine-only body that sends each separately rooted object through its matching reader and both through
///         the same generic helper.
[[nodiscard]] GlobalDfgFunctionInput two_object_helper_dispatch(
    std::uint64_t entry, std::uint64_t account_entry, std::uint64_t car_entry, std::uint64_t helper_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"s1_16_two_object_helper_dispatch"};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            // These SSA snapshots materialize the two ABI input sources before the helper calls begin.
            operation(PcodeOpcode::copy, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::copy, storage("unique", entry + 0x108U, 8U),
                      {storage("register", 0x10U, 8U)}),
        }),
        direct_helper_call(name, entry + 1U, account_entry),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            // Restore the Car pointer from its saved SSA value after the Account call's volatile-register boundary.
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", entry + 0x108U, 8U)}),
        }),
        direct_helper_call(name, entry + 3U, car_entry),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            // Re-select Account for the first generic invocation so each context has an explicit caller value.
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", entry + 0x100U, 8U)}),
        }),
        direct_helper_call(name, entry + 5U, helper_entry),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 6U}, {
            // Re-select Car for the second generic invocation, retaining separate source provenance.
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", entry + 0x108U, 8U)}),
        }),
        direct_helper_call(name, entry + 7U, helper_entry),
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds an actual branch join that selects Account or Car before invoking the same generic helper.
/// @param entry Caller entry address used to qualify the selector, branch blocks, and join values.
/// @param helper_entry Direct target address of the shared generic field reader.
/// @param profile Established Microsoft x64 ABI used by both pointer inputs and the helper call.
/// @return Machine-only body with two predecessor-edge-specific pointer alternatives at a real SSA PHI.
/// @post The source choice is not converted into a type equality; each incoming route keeps its own guard context.
[[nodiscard]] GlobalDfgFunctionInput phi_object_helper_dispatch(
    std::uint64_t entry, std::uint64_t helper_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"s1_16_phi_object_helper_dispatch"};
    const auto condition = storage("unique", entry + 0x100U, 1U);
    const auto selected = storage("unique", entry + 0x108U, 8U);
    constexpr std::uint64_t account_path = 1U;
    constexpr std::uint64_t car_path = 0x10U;
    constexpr std::uint64_t join = 0x20U;
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_equal, condition,
                      {storage("register", 0x40U, 8U), storage("const", 1U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + car_path, 8U), condition}),
        }, conditional_flow("ram", entry + car_path)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + account_path}, {
            operation(PcodeOpcode::copy, selected, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt,
                      {storage("const", entry + join, 8U)}),
        }, branch_flow("ram", entry + join)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + car_path}, {
            operation(PcodeOpcode::copy, selected, {storage("register", 0x10U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt,
                      {storage("const", entry + join, 8U)}),
        }, branch_flow("ram", entry + join)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + join}, {
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {selected}),
        }),
        direct_helper_call(name, entry + join + 1U, helper_entry),
        recode::services::global_dfg::tests::one_operation_instruction(name, "ram", entry + join + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Finds the machine COPY source behind a value returned by the call-input resolver.
/// @param graph Caller graph that owns the resolved actual value.
/// @param value_id Stable local SSA ID returned for the caller-side argument state.
/// @return The sole source value of a defining COPY, or no value if the route is not that exact shape.
[[nodiscard]] std::optional<GlobalDfgId> copied_source(
    const GlobalDfgLocalGraph& graph, GlobalDfgId value_id) {
    const auto value = std::ranges::find(graph.values, value_id, &GlobalDfgValue::id);
    if (value == graph.values.end() || !value->defining_operation)
        return std::nullopt;
    const auto definition = std::ranges::find(graph.operations, *value->defining_operation,
                                              &GlobalDfgOperation::id);
    if (definition == graph.operations.end() || definition->low_pcode.opcode != PcodeOpcode::copy ||
        definition->inputs.size() != 1U)
        return std::nullopt;
    return definition->inputs.front();
}

/// Reports whether either orientation of a must SameType or SameObject fact connects two occurrences.
/// @param model Immutable semantic generation under inspection.
/// @param kind Equality relation that must remain absent for the decoy inputs.
/// @param first First endpoint occurrence.
/// @param second Second endpoint occurrence.
/// @return True when the model contains a must-strength relation in either endpoint order.
[[nodiscard]] bool has_proven_equality(
    const ProgramSemanticModel& model, SemanticRelationKind kind,
    std::uint32_t first, std::uint32_t second) {
    return std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == kind && relation.strength == SemanticEvidenceStrength::must &&
               ((relation.source_occurrence == first && relation.destination_occurrence == second) ||
                (relation.source_occurrence == second && relation.destination_occurrence == first));
    });
}

/// Verifies common untyped-helper calls and PHI-selected calls preserve distinct source origins and avoid type union.
/// Account and Car deliberately have identical machine layouts through +0x10, so only source-side names differ in
/// the explanatory sketch. The analyzer sees the same helper body, exact caller arguments, and branch-edge PHI.
TEST(ClassRecoveryDecoyIntegration, GenericHelperAndPhiKeepAccountCarOriginsSeparate) {
    constexpr std::uint64_t helper_entry = 0xA43000U;
    constexpr std::uint64_t account_reader_entry = 0xA43040U;
    constexpr std::uint64_t car_reader_entry = 0xA43080U;
    constexpr std::uint64_t pair_entry = 0xA43100U;
    constexpr std::uint64_t phi_entry = 0xA43200U;
    constexpr std::uint64_t account_call = pair_entry + 1U;
    constexpr std::uint64_t car_call = pair_entry + 3U;
    constexpr std::uint64_t first_call = pair_entry + 5U;
    constexpr std::uint64_t second_call = pair_entry + 7U;
    constexpr std::uint64_t phi_call = phi_entry + 0x21U;
    auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    std::vector<GlobalDfgFunctionInput> inputs{
        machine_field_reader("s1_16_generic_field_reader", helper_entry, profile),
        machine_field_reader("s1_16_account_use", account_reader_entry, profile),
        machine_field_reader("s1_16_car_use", car_reader_entry, profile),
        two_object_helper_dispatch(pair_entry, account_reader_entry, car_reader_entry, helper_entry, profile),
        phi_object_helper_dispatch(phi_entry, helper_entry, profile),
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(batch) << batch.error().message;
    ASSERT_EQ(batch->size(), inputs.size());
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(batch->size());
    for (const auto& built : *batch) {
        ASSERT_TRUE(built);
        graphs.push_back(built);
    }
    const auto& helper_graph = *graphs[0];
    const auto& account_reader_graph = *graphs[1];
    const auto& car_reader_graph = *graphs[2];
    const auto& pair_graph = *graphs[3];
    const auto& phi_graph = *graphs[4];
    const auto* helper_load = find_operation(helper_graph, helper_entry + 1U, PcodeOpcode::load);
    const auto* account_load = find_operation(account_reader_graph, account_reader_entry + 1U, PcodeOpcode::load);
    const auto* car_load = find_operation(car_reader_graph, car_reader_entry + 1U, PcodeOpcode::load);
    ASSERT_NE(helper_load, nullptr);
    ASSERT_NE(account_load, nullptr);
    ASSERT_NE(car_load, nullptr);
    ASSERT_TRUE(helper_load->memory_access);
    /// Verifies one function's raw field read is the exact expected machine span before semantic modeling begins.
    /// @param graph Local graph owning the LOAD operation.
    /// @param load Exact LOAD operation anchor selected from its instruction address.
    /// @return True when its memory record is a read of eight bytes at normalized receiver offset +0x10.
    const auto is_expected_read = [](const GlobalDfgLocalGraph& graph, const GlobalDfgOperation& load) {
        if (!load.memory_access)
            return false;
        const auto access = std::ranges::find(graph.memory_accesses, *load.memory_access,
                                              &GlobalDfgMemoryAccess::id);
        return access != graph.memory_accesses.end() && access->size_bytes == 8U &&
               access->normalized_offset == 0x10 && !access->is_write;
    };
    EXPECT_TRUE(is_expected_read(helper_graph, *helper_load));
    EXPECT_TRUE(is_expected_read(account_reader_graph, *account_load));
    EXPECT_TRUE(is_expected_read(car_reader_graph, *car_load));

    const auto* account_boundary = find_direct_call(pair_graph, account_call, account_reader_entry);
    const auto* car_boundary = find_direct_call(pair_graph, car_call, car_reader_entry);
    const auto* first_boundary = find_direct_call(pair_graph, first_call, helper_entry);
    const auto* second_boundary = find_direct_call(pair_graph, second_call, helper_entry);
    const auto* phi_boundary = find_direct_call(phi_graph, phi_call, helper_entry);
    ASSERT_NE(account_boundary, nullptr);
    ASSERT_NE(car_boundary, nullptr);
    ASSERT_NE(first_boundary, nullptr);
    ASSERT_NE(second_boundary, nullptr);
    ASSERT_NE(phi_boundary, nullptr);

    const GlobalDfgLocation helper_receiver{storage("register", 0x08U, 8U), false, {}};
    const auto account_actual = global_dfg->resolve_call_input(account_boundary->id, helper_receiver);
    const auto car_typed_actual = global_dfg->resolve_call_input(car_boundary->id, helper_receiver);
    const auto first_actual = global_dfg->resolve_call_input(first_boundary->id, helper_receiver);
    const auto second_actual = global_dfg->resolve_call_input(second_boundary->id, helper_receiver);
    const auto phi_actual = global_dfg->resolve_call_input(phi_boundary->id, helper_receiver);
    ASSERT_TRUE(account_actual) << account_actual.error().message;
    ASSERT_TRUE(car_typed_actual) << car_typed_actual.error().message;
    ASSERT_TRUE(first_actual) << first_actual.error().message;
    ASSERT_TRUE(second_actual) << second_actual.error().message;
    ASSERT_TRUE(phi_actual) << phi_actual.error().message;
    ASSERT_FALSE(account_actual->has_unresolved_remainder) << account_actual->incomplete_reason;
    ASSERT_FALSE(car_typed_actual->has_unresolved_remainder) << car_typed_actual->incomplete_reason;
    ASSERT_EQ(account_actual->alternatives.size(), 1U);
    ASSERT_EQ(car_typed_actual->alternatives.size(), 1U);
    ASSERT_FALSE(first_actual->has_unresolved_remainder) << first_actual->incomplete_reason;
    ASSERT_FALSE(second_actual->has_unresolved_remainder) << second_actual->incomplete_reason;
    ASSERT_FALSE(phi_actual->has_unresolved_remainder) << phi_actual->incomplete_reason;
    ASSERT_EQ(first_actual->alternatives.size(), 1U);
    ASSERT_EQ(second_actual->alternatives.size(), 1U);
    ASSERT_EQ(phi_actual->alternatives.size(), 1U)
        << "The queried call state is one SSA value; its PHI definition carries the branch alternatives.";
    ASSERT_EQ(first_actual->alternatives.front().value.function,
              std::optional<FunctionKey>{pair_graph.function});
    ASSERT_EQ(second_actual->alternatives.front().value.function,
              std::optional<FunctionKey>{pair_graph.function});
    ASSERT_EQ(account_actual->alternatives.front().value.function,
              std::optional<FunctionKey>{pair_graph.function});
    ASSERT_EQ(car_typed_actual->alternatives.front().value.function,
              std::optional<FunctionKey>{pair_graph.function});
    ASSERT_EQ(phi_actual->alternatives.front().value.function,
              std::optional<FunctionKey>{phi_graph.function});
    /// Rebinds an implicit caller entry to its persistent local node when a query result has no value ID.
    /// @param graph Caller graph owning the query's source function.
    /// @param alternative Resolver alternative whose source endpoint is inspected.
    /// @return Persistent caller value identity when present or exactly recoverable from an implicit entry.
    /// @pre Any rebound entry uses the same complete storage slice returned by the resolver.
    const auto resolved_local_value = [](const GlobalDfgLocalGraph& graph,
                                         const GlobalDfgResolutionAlternative& alternative)
        -> std::optional<GlobalDfgId> {
        if (alternative.value.value_id)
            return alternative.value.value_id;
        if (alternative.value.kind != GlobalDfgValueKind::local_entry || !alternative.value.storage)
            return std::nullopt;
        const auto entry = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == alternative.value.storage;
        });
        if (entry == graph.values.end())
            return std::nullopt;
        return entry->id;
    };
    const auto first_actual_id = resolved_local_value(pair_graph, first_actual->alternatives.front());
    const auto second_actual_id = resolved_local_value(pair_graph, second_actual->alternatives.front());
    const auto account_actual_id = resolved_local_value(pair_graph, account_actual->alternatives.front());
    const auto car_typed_actual_id = resolved_local_value(pair_graph, car_typed_actual->alternatives.front());
    const auto phi_actual_id = resolved_local_value(phi_graph, phi_actual->alternatives.front());
    ASSERT_TRUE(account_actual_id);
    ASSERT_TRUE(car_typed_actual_id);
    ASSERT_TRUE(first_actual_id)
        << "An untouched RCX transit is intentionally implicit; rebind its exact caller local entry for provenance.";
    ASSERT_TRUE(second_actual_id);
    ASSERT_TRUE(phi_actual_id);
    const auto* car_entry = find_value(pair_graph, GlobalDfgValueKind::local_entry, storage("register", 0x10U, 8U));
    const auto* account_entry = find_value(pair_graph, GlobalDfgValueKind::local_entry,
                                           storage("register", 0x08U, 8U));
    ASSERT_NE(car_entry, nullptr);
    ASSERT_NE(account_entry, nullptr);
    EXPECT_EQ(*account_actual_id, account_entry->id)
        << "The typed Account reader sees the original Win64 RCX input.";
    const auto* saved_account = find_value(pair_graph, GlobalDfgValueKind::operation_output,
                                           storage("unique", pair_entry + 0x100U, 8U));
    const auto* saved_car = find_value(pair_graph, GlobalDfgValueKind::operation_output,
                                       storage("unique", pair_entry + 0x108U, 8U));
    ASSERT_NE(saved_account, nullptr);
    ASSERT_NE(saved_car, nullptr);
    EXPECT_EQ(copied_source(pair_graph, saved_account->id), std::optional<GlobalDfgId>{account_entry->id});
    EXPECT_EQ(copied_source(pair_graph, saved_car->id), std::optional<GlobalDfgId>{car_entry->id})
        << "The retained Car source must preserve its exact origin in the caller's RDX entry.";
    EXPECT_EQ(copied_source(pair_graph, *car_typed_actual_id), std::optional<GlobalDfgId>{saved_car->id});
    EXPECT_EQ(copied_source(pair_graph, *first_actual_id), std::optional<GlobalDfgId>{saved_account->id});
    EXPECT_EQ(copied_source(pair_graph, *second_actual_id), std::optional<GlobalDfgId>{saved_car->id});

    const auto phi_call_actual_source = copied_source(phi_graph, *phi_actual_id);
    ASSERT_TRUE(phi_call_actual_source)
        << "The helper argument must be the branch-joined pointer copied into RCX.";
    const auto phi_value = std::ranges::find_if(phi_graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::phi && value.id == *phi_call_actual_source;
    });
    ASSERT_NE(phi_value, phi_graph.values.end());
    ASSERT_EQ(phi_value->inputs.size(), 2U);
    ASSERT_EQ(phi_value->phi_incoming_edges.size(), 2U);
    EXPECT_NE(phi_value->phi_incoming_edges[0], phi_value->phi_incoming_edges[1]);
    const auto* account_phi_entry = find_value(phi_graph, GlobalDfgValueKind::local_entry,
                                               storage("register", 0x08U, 8U));
    const auto* car_phi_entry = find_value(phi_graph, GlobalDfgValueKind::local_entry,
                                           storage("register", 0x10U, 8U));
    ASSERT_NE(account_phi_entry, nullptr);
    ASSERT_NE(car_phi_entry, nullptr);
    std::set<GlobalDfgId> phi_source_values;
    for (const auto phi_input_id : phi_value->inputs) {
        const auto incoming_source = copied_source(phi_graph, phi_input_id);
        ASSERT_TRUE(incoming_source) << "Each PHI input is expected to be a branch-local pointer COPY.";
        phi_source_values.insert(*incoming_source);
    }
    EXPECT_EQ(phi_source_values,
              (std::set<GlobalDfgId>{account_phi_entry->id, car_phi_entry->id}));

    FixtureOracleManifest manifest;
    manifest.case_id = "S1.16_generic_helper_and_phi_keep_origins_separate";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, helper_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, account_reader_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, car_reader_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[3].function.key, Address{AddressSpaceId{"ram"}, account_call}, 0U},
            GlobalDfgCallKind::direct, account_reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[3].function.key, Address{AddressSpaceId{"ram"}, car_call}, 0U},
            GlobalDfgCallKind::direct, car_reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[3].function.key, Address{AddressSpaceId{"ram"}, first_call}, 0U},
            GlobalDfgCallKind::direct, helper_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[3].function.key, Address{AddressSpaceId{"ram"}, second_call}, 0U},
            GlobalDfgCallKind::direct, helper_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[4].function.key, Address{AddressSpaceId{"ram"}, phi_call}, 0U},
            GlobalDfgCallKind::direct, helper_entry},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, helper_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, account_reader_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, car_reader_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    const auto* account_pair_entry = account_entry;
    const auto* account_reader_formal = find_value(
        account_reader_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    const auto* car_reader_formal = find_value(
        car_reader_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    ASSERT_NE(account_reader_formal, nullptr);
    ASSERT_NE(car_reader_formal, nullptr);
    manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[1].function.key, SemanticNodeKind::value, account_reader_formal->id},
            FixtureNodeAnchor{inputs[2].function.key, SemanticNodeKind::value, car_reader_formal->id},
            SemanticRelationKind::same_type, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[1].function.key, SemanticNodeKind::value, account_reader_formal->id},
            FixtureNodeAnchor{inputs[2].function.key, SemanticNodeKind::value, car_reader_formal->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[3].function.key, SemanticNodeKind::value, account_pair_entry->id},
            FixtureNodeAnchor{inputs[3].function.key, SemanticNodeKind::value, car_entry->id},
            SemanticRelationKind::same_type, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[3].function.key, SemanticNodeKind::value, account_pair_entry->id},
            FixtureNodeAnchor{inputs[3].function.key, SemanticNodeKind::value, car_entry->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[4].function.key, SemanticNodeKind::value, account_phi_entry->id},
            FixtureNodeAnchor{inputs[4].function.key, SemanticNodeKind::value, car_phi_entry->id},
            SemanticRelationKind::same_type, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{inputs[4].function.key, SemanticNodeKind::value, account_phi_entry->id},
            FixtureNodeAnchor{inputs[4].function.key, SemanticNodeKind::value, car_phi_entry->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]}, {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]}, {inputs[3].function.key, graphs[3]},
        {inputs[4].function.key, graphs[4]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));
    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);

    /// Finds the model occurrence for a persisted local SSA value while respecting its owning function identity.
    /// @param function Function key that scopes the local value ID.
    /// @param value Local Global DFG value whose occurrence is requested.
    /// @return Stable semantic occurrence index, or no value if the model omitted that graph node.
    const auto occurrence_for = [&](const FunctionKey& function, GlobalDfgId value)
        -> std::optional<std::uint32_t> {
        const auto function_row = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        if (function_row == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function_row - model.functions.begin());
        const auto row = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::value && occurrence.function_index == function_index &&
                   occurrence.local_id == value;
        });
        if (row == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(row - model.occurrences.begin());
    };
    /// Finds the operation occurrence corresponding to a concrete local-graph operation identity.
    /// @param function Function key owning the local operation identity.
    /// @param operation Local DFG operation whose semantic occurrence is requested.
    /// @return Stable semantic operation-occurrence index, or no value if the model omitted that operation.
    const auto operation_occurrence_for = [&](const FunctionKey& function, GlobalDfgId operation)
        -> std::optional<std::uint32_t> {
        const auto function_row = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        if (function_row == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function_row - model.functions.begin());
        const auto row = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::operation && occurrence.function_index == function_index &&
                   occurrence.local_id == operation;
        });
        if (row == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(row - model.occurrences.begin());
    };
    const auto pair_account_occurrence = occurrence_for(pair_graph.function, account_pair_entry->id);
    const auto pair_car_occurrence = occurrence_for(pair_graph.function, car_entry->id);
    const auto phi_account_occurrence = occurrence_for(phi_graph.function, account_phi_entry->id);
    const auto phi_car_occurrence = occurrence_for(phi_graph.function, car_phi_entry->id);
    const auto phi_value_occurrence = occurrence_for(phi_graph.function, phi_value->id);
    const auto account_reader_occurrence = occurrence_for(account_reader_graph.function, account_reader_formal->id);
    const auto car_reader_occurrence = occurrence_for(car_reader_graph.function, car_reader_formal->id);
    ASSERT_TRUE(pair_account_occurrence);
    ASSERT_TRUE(pair_car_occurrence);
    ASSERT_TRUE(phi_account_occurrence);
    ASSERT_TRUE(phi_car_occurrence);
    ASSERT_TRUE(phi_value_occurrence);
    ASSERT_TRUE(account_reader_occurrence);
    ASSERT_TRUE(car_reader_occurrence);
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_type,
                                     *pair_account_occurrence, *pair_car_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_object,
                                     *pair_account_occurrence, *pair_car_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_type,
                                     *phi_account_occurrence, *phi_car_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_object,
                                     *phi_account_occurrence, *phi_car_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_type,
                                     *account_reader_occurrence, *car_reader_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_object,
                                     *account_reader_occurrence, *car_reader_occurrence));

    /// Finds the field row sourced by one exact LOAD instead of matching only its offset and width.
    /// @param function Function identity that scopes the operation occurrence.
    /// @param load Field LOAD selected by its raw machine instruction address.
    /// @return Semantic field observation attached to that LOAD, or the end iterator if it was omitted.
    const auto field_for_load = [&](const FunctionKey& function, const GlobalDfgOperation& load) {
        const auto operation_occurrence = operation_occurrence_for(function, load.id);
        if (!operation_occurrence)
            return model.fields.end();
        return std::ranges::find(model.fields, *operation_occurrence,
                                 &SemanticFieldObservation::operation_occurrence);
    };
    const auto account_field = field_for_load(account_reader_graph.function, *account_load);
    const auto car_field = field_for_load(car_reader_graph.function, *car_load);
    const auto helper_field = field_for_load(helper_graph.function, *helper_load);
    ASSERT_NE(account_field, model.fields.end());
    ASSERT_NE(car_field, model.fields.end());
    ASSERT_NE(helper_field, model.fields.end());
    for (const auto* field : {&*account_field, &*car_field, &*helper_field}) {
        EXPECT_EQ(field->byte_offset, 0x10);
        EXPECT_EQ(field->access_width_bytes, 8U);
        EXPECT_FALSE(field->is_write);
        EXPECT_EQ(field->strength, SemanticEvidenceStrength::must);
    }
    EXPECT_NE(account_field->owner_group, car_field->owner_group)
        << "Separate Account and Car LOADs must retain separate owner views even when their shape matches.";
    ASSERT_LT(account_field->owner_group, model.object_groups.size());
    ASSERT_LT(car_field->owner_group, model.object_groups.size());
    const auto& account_group = model.object_groups[account_field->owner_group];
    const auto& car_group = model.object_groups[car_field->owner_group];
    ASSERT_TRUE(account_group.observed_layout_shape);
    ASSERT_TRUE(car_group.observed_layout_shape);
    EXPECT_EQ(account_group.observed_layout_shape, car_group.observed_layout_shape)
        << "Deduplicating the measured byte shape must not merge its nominal owner groups.";
    ASSERT_LT(*account_group.observed_layout_shape, model.observed_layout_shapes.size());
    const auto& shared_shape = model.observed_layout_shapes[*account_group.observed_layout_shape];
    ASSERT_EQ(shared_shape.fields.size(), 1U);
    EXPECT_EQ(shared_shape.fields.front().byte_offset, 0x10);
    EXPECT_EQ(shared_shape.fields.front().access_width_bytes, 8U);
    EXPECT_NE(shared_shape.object_groups.end(),
              std::ranges::find(shared_shape.object_groups, account_field->owner_group));
    EXPECT_NE(shared_shape.object_groups.end(),
              std::ranges::find(shared_shape.object_groups, car_field->owner_group));
    EXPECT_NE(shared_shape.object_groups.end(),
              std::ranges::find(shared_shape.object_groups, helper_field->owner_group));
    EXPECT_NE(shared_shape.support_field_indexes.end(),
              std::ranges::find(shared_shape.support_field_indexes,
                                static_cast<std::uint32_t>(account_field - model.fields.begin())));
    EXPECT_NE(shared_shape.support_field_indexes.end(),
              std::ranges::find(shared_shape.support_field_indexes,
                                static_cast<std::uint32_t>(car_field - model.fields.begin())));
    EXPECT_NE(shared_shape.support_field_indexes.end(),
              std::ranges::find(shared_shape.support_field_indexes,
                                static_cast<std::uint32_t>(helper_field - model.fields.begin())));
    const auto local_support_count = std::ranges::count_if(
        shared_shape.support_field_indexes, [&](std::uint32_t field_index) {
            return field_index < model.fields.size() && !model.fields[field_index].projection_source_field;
        });
    const auto projected_support_count = std::ranges::count_if(
        shared_shape.support_field_indexes, [&](std::uint32_t field_index) {
            return field_index < model.fields.size() && model.fields[field_index].projection_source_field;
        });
    EXPECT_EQ(shared_shape.object_groups.size(), 6U)
        << "The candidate includes three machine-observed views and three distinct callsite-projected views.";
    EXPECT_EQ(local_support_count, 3U)
        << "Only the independent Account, Car, and helper LOADs count as source memory observations.";
    EXPECT_EQ(projected_support_count, 5U)
        << "The exact helper/caller and PHI routes remain visible as contextual field views.";
    EXPECT_EQ(shared_shape.support_field_indexes.size(), 8U)
        << "Projected rows add caller views but retain explicit provenance to the three machine LOADs.";
    for (const auto field_index : shared_shape.support_field_indexes) {
        ASSERT_LT(field_index, model.fields.size());
        const auto& field = model.fields[field_index];
        if (!field.projection_source_field)
            continue;
        ASSERT_LT(*field.projection_source_field, model.fields.size());
        const auto& source_field = model.fields[*field.projection_source_field];
        EXPECT_FALSE(source_field.projection_source_field)
            << "A contextual row must point directly to the original machine observation.";
        EXPECT_EQ(field.operation_occurrence, source_field.operation_occurrence);
    }

    const auto helper_formal = find_value(helper_graph, GlobalDfgValueKind::local_entry,
                                          storage("register", 0x08U, 8U));
    ASSERT_NE(helper_formal, nullptr);
    const auto helper_formal_occurrence = occurrence_for(helper_graph.function, helper_formal->id);
    ASSERT_TRUE(helper_formal_occurrence);
    std::string call_argument_summary;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument)
            continue;
        call_argument_summary += "source=" + std::to_string(relation.source_occurrence) +
                                 " destination=" + std::to_string(relation.destination_occurrence) +
                                 " boundary=" + (relation.boundary_occurrence
                                                       ? std::to_string(*relation.boundary_occurrence)
                                                       : std::string{"none"}) +
                                 " strength=" + std::to_string(static_cast<unsigned>(relation.strength)) + "\n";
    }
    std::vector<std::uint32_t> helper_invocation_boundaries;
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::call_argument &&
            relation.destination_occurrence == *helper_formal_occurrence && relation.boundary_occurrence)
            helper_invocation_boundaries.push_back(*relation.boundary_occurrence);
    }
    std::ranges::sort(helper_invocation_boundaries);
    helper_invocation_boundaries.erase(
        std::unique(helper_invocation_boundaries.begin(), helper_invocation_boundaries.end()),
        helper_invocation_boundaries.end());
    EXPECT_EQ(helper_invocation_boundaries.size(), 3U)
        << "Both pair-dispatch callsites and the PHI caller need distinct contextual arguments at the one shared "
           "helper formal. Expected formal occurrence "
        << *helper_formal_occurrence << "; all call_argument rows:\n" << call_argument_summary;

    /// Checks that one object origin reaches a selected callee LOAD over its exact call boundary.
    /// @param function Caller function whose pointer origin seeds the forward slice.
    /// @param graph Caller graph that owns the origin and static callsite.
    /// @param value Pointer value from that caller.
    /// @param target_graph Callee graph that owns the selected LOAD operation.
    /// @param target_load Exact LOAD that must be reached by the interprocedural slice.
    /// @param boundary Exact call boundary expected on the route.
    /// @return True when the result contains both the selected callee LOAD and its matched call context.
    const auto route_reaches_load = [&](const FunctionKey& function, const GlobalDfgLocalGraph& graph,
                                        GlobalDfgId value, const GlobalDfgLocalGraph& target_graph,
                                        const GlobalDfgOperation& target_load,
                                        const GlobalDfgCallBoundary& boundary) {
        const auto route = global_dfg->forward_slice(
            GlobalDfgSliceOrigin{function, value, false, graph.graph_version});
        const bool load_is_reached = std::ranges::any_of(route.nodes, [&](const GlobalDfgNodeRef& node) {
            return node.function == target_graph.function && node.id == target_load.id && node.is_operation;
        });
        const bool call_context_is_retained = std::ranges::any_of(route.edges, [&](const GlobalDfgSliceEdge& edge) {
            return std::ranges::find(edge.call_chain, boundary.id) != edge.call_chain.end();
        });
        return load_is_reached && call_context_is_retained;
    };
    EXPECT_TRUE(route_reaches_load(pair_graph.function, pair_graph, account_pair_entry->id,
                                   account_reader_graph, *account_load, *account_boundary))
        << "Account's typed reader must reach its own +0x10 read through the Account call context.";
    EXPECT_TRUE(route_reaches_load(pair_graph.function, pair_graph, car_entry->id,
                                   car_reader_graph, *car_load, *car_boundary))
        << "Car's typed reader must reach its own +0x10 read through the Car call context.";
    EXPECT_TRUE(route_reaches_load(pair_graph.function, pair_graph, account_pair_entry->id,
                                   helper_graph, *helper_load, *first_boundary))
        << "Account's first call must reach the shared field read through its own matched context.";
    EXPECT_TRUE(route_reaches_load(pair_graph.function, pair_graph, car_entry->id,
                                   helper_graph, *helper_load, *second_boundary))
        << "Car's second call must retain a different matched context into the same helper body.";
    EXPECT_TRUE(route_reaches_load(phi_graph.function, phi_graph, phi_value->id,
                                   helper_graph, *helper_load, *phi_boundary))
        << "The PHI-selected pointer must keep its own call context while reaching the shared helper LOAD.";
    EXPECT_TRUE(route_reaches_load(phi_graph.function, phi_graph, account_phi_entry->id,
                                   helper_graph, *helper_load, *phi_boundary))
        << "The Account PHI predecessor must have a forward route through the merge into the helper.";
    EXPECT_TRUE(route_reaches_load(phi_graph.function, phi_graph, car_phi_entry->id,
                                   helper_graph, *helper_load, *phi_boundary))
        << "The Car PHI predecessor must have a forward route through the merge into the helper.";

    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0],
         "struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long balance; };\n"
         "struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long mileage; };\n"
         "unsigned long long fx_generic_print(void *p) {\n"
         "    return *(unsigned long long *)((unsigned char *)p + 0x10);\n"
         "}"},
        {inputs[1], graphs[1],
         "struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long balance; };\n"
         "unsigned long long fx_account_use(struct fx_DecoyAccount *a) {\n"
         "    return a->balance;\n"
         "}"},
        {inputs[2], graphs[2],
         "struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long mileage; };\n"
         "unsigned long long fx_car_use(struct fx_DecoyCar *c) {\n"
         "    return c->mileage;\n"
         "}"},
        {inputs[3], graphs[3],
         "struct fx_DecoyAccount { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long balance; };\n"
         "struct fx_DecoyCar { unsigned long long id; unsigned int state; unsigned int pad; "
         "unsigned long long mileage; };\n"
         "unsigned long long fx_account_use(struct fx_DecoyAccount *a);\n"
         "unsigned long long fx_car_use(struct fx_DecoyCar *c);\n"
         "unsigned long long fx_generic_print(void *p);\n"
         "void fx_decoy_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c) {\n"
         "    fx_account_use(a);\n"
         "    fx_car_use(c);\n"
         "    fx_generic_print(a);\n"
         "    fx_generic_print(c);\n"
         "}"},
        {inputs[4], graphs[4],
         "struct fx_DecoyAccount;\n"
         "struct fx_DecoyCar;\n"
         "unsigned long long fx_generic_print(void *p);\n"
         "void fx_decoy_phi_dispatch(struct fx_DecoyAccount *a, struct fx_DecoyCar *c, bool select_car) {\n"
         "    void *selected = select_car ? (void *)c : (void *)a;\n"
         "    fx_generic_print(selected);\n"
         "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {pair_graph.function, account_pair_entry->id, false, pair_graph.graph_version},
        {pair_graph.function, car_entry->id, false, pair_graph.graph_version},
        {phi_graph.function, account_phi_entry->id, false, phi_graph.graph_version},
        {phi_graph.function, car_phi_entry->id, false, phi_graph.graph_version},
        {phi_graph.function, phi_value->id, false, phi_graph.graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S1_16GenericHelperAndPhiKeepOriginsSeparate",
        "Distinct same-shaped Account and Car origins each have a typed +0x10 read and also reach one untyped helper "
        "through two callsites and a separate PHI-selected call. The model retains separate owner views with one "
        "deduplicated observed layout shape, while all traversal routes preserve their caller and invocation contexts. "
        "Compatible layout does not prove SameType or SameObject.",
        report_functions, model,
        {"The independent Account and Car reader bodies each perform an exact eight-byte read at +0x10.",
         "Account and Car retain different owner groups while their equal +0x10/8B observations share one shape candidate.",
         "The same helper body performs one exact eight-byte read at +0x10 for each of three matched invocations.",
         "The shared shape includes callsite-projected object views while retaining only three distinct source LOADs.",
         "The first and second direct call inputs resolve to the independent RCX Account and RDX Car entries.",
         "The third helper call consumes a real two-edge PHI whose branch-local inputs trace to Account and Car.",
         "Forward traversals from both source pointers and the PHI reach the shared helper LOAD through their own call contexts.",
         "Typed Account and Car calls reach the corresponding reader body and field observation."},
        {"Account and Car retain compatible observed byte shapes across the typed reads and generic helper access."},
        {"The shared void-pointer helper proves Account and Car have the same nominal type.",
         "The helper's one static LOAD proves all invocation actuals denote one runtime object.",
         "A PHI between Account and Car collapses its predecessor provenance into a proven SameType or SameObject."},
        {}, traversal_origins,
        {"The call-input resolver binds the pair dispatch's first call to RCX and its second call to the exact COPY "
         "of RDX; the helper entry itself is reused rather than cloned.",
         "The PHI fixture retains two distinct incoming CFG edges and a callsite-specific helper traversal."});
}

/// Verifies identical cloned bodies and a wrapper retain their individual machine provenance while their measured
/// field shape is shared. The caller also contains the inline-equivalent LOAD directly, with no synthetic call.
TEST(ClassRecoveryCloneProvenanceIntegration, ClonesWrapperAndInlineLoweringKeepDistinctEvidence) {
    constexpr std::uint64_t caller_entry = 0xA44000U;
    constexpr std::uint64_t clone_a_entry = 0xA44100U;
    constexpr std::uint64_t clone_b_entry = 0xA44200U;
    constexpr std::uint64_t wrapper_entry = 0xA44300U;

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    const std::string caller_name{"s3_14_dispatch_shapes"};
    auto caller = function_input(caller_name, "ram", caller_entry, {
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x100U, 8U),
                     {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x108U, 8U),
                     {storage("register", 0x10U, 8U)}),
        }),
        direct_helper_call(caller_name, caller_entry + 1U, clone_a_entry),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", caller_entry + 0x108U, 8U)})),
        direct_helper_call(caller_name, caller_entry + 3U, clone_b_entry),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", caller_entry + 0x100U, 8U)})),
        direct_helper_call(caller_name, caller_entry + 5U, wrapper_entry),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", caller_entry + 0x100U, 8U)})),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 7U,
            operation(PcodeOpcode::int_add, storage("unique", caller_entry + 0x120U, 8U),
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x128U, 8U),
                      {storage("const", 1U, 8U), storage("unique", caller_entry + 0x120U, 8U)},
                      memory_space("ram"))),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U),
                      {storage("unique", caller_entry + 0x128U, 8U)})),
        recode::services::global_dfg::tests::one_operation_instruction(caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = profile;

    const std::string wrapper_name{"s3_14_forwarding_wrapper"};
    auto wrapper = function_input(wrapper_name, "ram", wrapper_entry, {
        direct_helper_call(wrapper_name, wrapper_entry, clone_a_entry),
        recode::services::global_dfg::tests::one_operation_instruction(wrapper_name, "ram", wrapper_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    wrapper.calling_convention_profile = profile;

    std::vector<GlobalDfgFunctionInput> inputs{
        caller,
        machine_field_reader("s3_14_clone_a", clone_a_entry, profile),
        machine_field_reader("s3_14_clone_b", clone_b_entry, profile),
        wrapper,
    };
    const auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());

    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(graph_batch->size());
    for (const auto& graph : *graph_batch) {
        ASSERT_TRUE(graph);
        graphs.push_back(graph);
    }
    const auto& caller_graph = *graphs[0];
    const auto& clone_a_graph = *graphs[1];
    const auto& clone_b_graph = *graphs[2];
    const auto& wrapper_graph = *graphs[3];

    const auto* caller_inline_load = find_operation(caller_graph, caller_entry + 8U, PcodeOpcode::load);
    const auto* clone_a_load = find_operation(clone_a_graph, clone_a_entry + 1U, PcodeOpcode::load);
    const auto* clone_b_load = find_operation(clone_b_graph, clone_b_entry + 1U, PcodeOpcode::load);
    ASSERT_NE(caller_inline_load, nullptr);
    ASSERT_NE(clone_a_load, nullptr);
    ASSERT_NE(clone_b_load, nullptr);
    EXPECT_NE(clone_a_graph.function, clone_b_graph.function)
        << "Matching operation sequences belong to separate address-qualified function identities.";
    EXPECT_EQ(clone_a_graph.operations.size(), clone_b_graph.operations.size());
    ASSERT_EQ(clone_a_graph.operations.size(), 4U);
    for (std::size_t index = 0U; index < clone_a_graph.operations.size(); ++index)
        EXPECT_EQ(clone_a_graph.operations[index].low_pcode.opcode, clone_b_graph.operations[index].low_pcode.opcode)
            << "The two clone fixtures intentionally have the same opcode shape at row " << index << ".";

    FixtureOracleManifest manifest;
    manifest.case_id = "S3.14_clone_inline_wrapper_provenance";
    manifest.abi_profile_id = profile.id;
    manifest.pointer_width_bits = 64U;
    manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 8U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, clone_a_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[2].function.key, Address{AddressSpaceId{"ram"}, clone_b_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 1U}, 0U},
            GlobalDfgCallKind::direct, clone_a_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 3U}, 0U},
            GlobalDfgCallKind::direct, clone_b_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 5U}, 0U},
            GlobalDfgCallKind::direct, wrapper_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[3].function.key, Address{AddressSpaceId{"ram"}, wrapper_entry}, 0U},
            GlobalDfgCallKind::direct, clone_a_entry},
    };
    manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 8U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, clone_a_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[2].function.key, Address{AddressSpaceId{"ram"}, clone_b_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]}, {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]}, {inputs[3].function.key, graphs[3]}};
    ASSERT_TRUE(verify_fixture_machine_manifest(manifest, oracle_graphs));

    const auto model_result = semantic_service->build(*global_dfg, manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(manifest, model, oracle_graphs);
    EXPECT_EQ(model.statistics.functions_scanned, inputs.size());

    /// Resolves one local graph operation to its function-scoped semantic occurrence for provenance assertions.
    /// @param function Function key that distinguishes equal local operation IDs from separate clones.
    /// @param operation_id Local Global DFG operation identity selected by an exact machine instruction anchor.
    /// @return Stable operation occurrence in the model, or no value if indexing omitted the operation.
    const auto operation_occurrence_for = [&](const FunctionKey& function, GlobalDfgId operation_id)
        -> std::optional<std::uint32_t> {
        const auto function_row = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        if (function_row == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function_row - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& row) {
            return row.kind == SemanticNodeKind::operation && row.function_index == function_index &&
                   row.local_id == operation_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };

    /// Finds the field evidence attached to a specific machine LOAD, not merely any matching +0x10 row.
    /// @param function Function identity owning the field observation.
    /// @param load Exact Low P-code LOAD operation whose provenance must survive.
    /// @return Field observation sourced by this operation, or the model end iterator if absent.
    const auto field_for_load = [&](const FunctionKey& function, const GlobalDfgOperation& load) {
        const auto occurrence = operation_occurrence_for(function, load.id);
        if (!occurrence)
            return model.fields.end();
        return std::ranges::find(model.fields, *occurrence, &SemanticFieldObservation::operation_occurrence);
    };
    const auto inline_field = field_for_load(caller_graph.function, *caller_inline_load);
    const auto clone_a_field = field_for_load(clone_a_graph.function, *clone_a_load);
    const auto clone_b_field = field_for_load(clone_b_graph.function, *clone_b_load);
    ASSERT_NE(inline_field, model.fields.end());
    ASSERT_NE(clone_a_field, model.fields.end());
    ASSERT_NE(clone_b_field, model.fields.end());
    std::set<std::uint32_t> field_operation_occurrences{
        inline_field->operation_occurrence, clone_a_field->operation_occurrence, clone_b_field->operation_occurrence};
    EXPECT_EQ(field_operation_occurrences.size(), 3U)
        << "Each clone and the inline-expanded instruction must retain a separate machine operation provenance row.";
    for (const auto* field : {&*inline_field, &*clone_a_field, &*clone_b_field}) {
        EXPECT_EQ(field->byte_offset, 0x10);
        EXPECT_EQ(field->access_width_bytes, 8U);
        EXPECT_FALSE(field->is_write);
    }
    EXPECT_NE(clone_a_field->owner_group, clone_b_field->owner_group)
        << "Cloned code does not merge the receiver's address-qualified object views.";
    ASSERT_LT(clone_a_field->owner_group, model.object_groups.size());
    ASSERT_LT(clone_b_field->owner_group, model.object_groups.size());
    const auto& clone_a_owner = model.object_groups[clone_a_field->owner_group];
    const auto& clone_b_owner = model.object_groups[clone_b_field->owner_group];
    ASSERT_TRUE(clone_a_owner.observed_layout_shape);
    ASSERT_TRUE(clone_b_owner.observed_layout_shape);
    EXPECT_EQ(clone_a_owner.observed_layout_shape, clone_b_owner.observed_layout_shape)
        << "The compatible +0x10/8B field layout is shared as a shape candidate, not as a nominal type.";
    const auto* caller_rcx = find_value(caller_graph, GlobalDfgValueKind::local_entry,
                                        storage("register", 0x08U, 8U));
    const auto* caller_rdx = find_value(caller_graph, GlobalDfgValueKind::local_entry,
                                        storage("register", 0x10U, 8U));
    ASSERT_NE(caller_rcx, nullptr);
    ASSERT_NE(caller_rdx, nullptr);
    /// Finds an entry-value occurrence without relying on input order in the canonically sorted model manifest.
    /// @param function Function key that owns the graph-local value ID.
    /// @param value Local SSA value whose semantic occurrence is needed for the equality check.
    /// @return Stable value occurrence, or no value if the model omitted that input.
    const auto value_occurrence_for = [&](const FunctionKey& function, GlobalDfgId value)
        -> std::optional<std::uint32_t> {
        const auto function_row = std::ranges::find(model.functions, function, &SemanticFunctionManifest::function);
        if (function_row == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function_row - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& row) {
            return row.kind == SemanticNodeKind::value && row.function_index == function_index &&
                   row.local_id == value;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };
    const auto rcx_occurrence = value_occurrence_for(caller_graph.function, caller_rcx->id);
    const auto rdx_occurrence = value_occurrence_for(caller_graph.function, caller_rdx->id);
    ASSERT_TRUE(rcx_occurrence);
    ASSERT_TRUE(rdx_occurrence);
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_type, *rcx_occurrence, *rdx_occurrence));
    EXPECT_FALSE(has_proven_equality(model, SemanticRelationKind::same_object, *rcx_occurrence, *rdx_occurrence))
        << "The two independently supplied pointer values share code shapes but not a proven allocation identity.";

    ASSERT_EQ(caller_graph.call_boundaries.size(), 3U);
    ASSERT_EQ(wrapper_graph.call_boundaries.size(), 1U);
    EXPECT_TRUE(clone_a_graph.call_boundaries.empty());
    EXPECT_TRUE(clone_b_graph.call_boundaries.empty());
    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0],
         "struct fx_CommonThing {\n"
         "    unsigned long long id;\n"
         "    unsigned int type;\n"
         "    unsigned int padding;\n"
         "    unsigned long long state;\n"
         "};\n"
         "void fx_dispatch(fx_CommonThing *a, fx_CommonThing *b) {\n"
         "    fx_clone_a(a);\n"
         "    fx_clone_b(b);\n"
         "    fx_wrapper(a);\n"
         "    observe64(read64((uintptr_t)a + 0x10)); // inlined equivalent; no CALL\n"
         "}"},
        {inputs[1], graphs[1],
         "void fx_clone_a(fx_CommonThing *p) {\n"
         "    observe64(read64((uintptr_t)p + 0x10));\n"
         "}"},
        {inputs[2], graphs[2],
         "void fx_clone_b(fx_CommonThing *p) {\n"
         "    observe64(read64((uintptr_t)p + 0x10)); // cloned Low P-code shape, distinct instructions\n"
         "}"},
        {inputs[3], graphs[3],
         "void fx_wrapper(fx_CommonThing *p) {\n"
         "    fx_clone_a(p);\n"
         "}"}};
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {caller_graph.function, caller_inline_load->output.value(), false, caller_graph.graph_version},
        {clone_a_graph.function, clone_a_load->output.value(), false, clone_a_graph.graph_version},
        {clone_b_graph.function, clone_b_load->output.value(), false, clone_b_graph.graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S3_14CloneInlineWrapperProvenance",
        "Two address-distinct functions contain cloned Low P-code field readers. A third function wraps one clone, "
        "and a dispatcher also contains the same field LOAD inline. The semantic model must preserve every machine "
        "access and call boundary while sharing only the compatible observed layout shape.",
        report_functions, model,
        {"The caller's RCX and RDX values reach separate +0x10/8-byte LOAD observations in clone A and clone B.",
         "The wrapper contains one real direct CALL to clone A; the inline-equivalent LOAD remains in the caller "
         "without a synthetic call boundary.",
         "All three exact machine reads retain distinct operation-occurrence provenance and compatible layout shape."},
        {"The matching clone shapes are a shared observed-layout candidate."},
        {"Equal Low P-code shape proves equal source methods, nominal types, or runtime object identity.",
         "Clone A and clone B field observations are collapsed into one machine-provenance row.",
         "The inline-expanded LOAD creates a synthetic CALL or CALLIND."},
        {}, traversal_origins,
        {"Function entry addresses and Low P-code operation anchors differ for the clones even though their opcode "
         "sequences match.",
         "The two caller inputs are independent ABI entries. The fixture supplies no allocation identity, source "
         "method identity, or type declaration to the analyzer.",
         "The caller's backward LOAD slice remains partial at unknown_memory_effect because no call-effect profile "
         "claims that the intervening calls preserve memory. Clone-entry backward slices include the known caller "
         "routes and keep a no_caller_for_implicit_entry frontier for possible callers outside this fixture."});
}

/// Verifies that a long pointer-valued COPY/ADD chain reaches a real field access without recursion or evidence loss.
/// The 1,024 generated operations exercise repeated traversal through a single helper-like body while the exact field
/// remains at +0x10; the route is checked in Global DFG and the resulting index operation count is audited.
TEST(ClassRecoveryScale, LongCopyAddChainRetainsFieldRoute) {
    constexpr std::uint64_t entry = 0xA45000U;
    constexpr std::size_t transfer_operation_count = 1024U;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    const std::string name{"s3_14_long_copy_add_chain"};
    const auto initial_pointer = storage("unique", entry + 0x10000U, 8U);
    std::vector<recode::core::Instruction> instructions;
    instructions.reserve(transfer_operation_count + 5U);
    instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
        name, "ram", entry, operation(PcodeOpcode::copy, initial_pointer,
                                      {storage("register", 0x08U, 8U)})));

    auto current_pointer = initial_pointer;
    for (std::size_t index = 0U; index < transfer_operation_count; ++index) {
        const auto destination = storage("unique", entry + 0x20000U + index * 8U, 8U);
        const auto instruction_address = entry + 1U + index;
        if ((index & 1U) == 0U) {
            // Adding zero preserves the complete address bits but still requires the analyzer to follow a computed
            // address-expression edge instead of mistaking every arithmetic dependency for a COPY relation.
            instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", instruction_address,
                operation(PcodeOpcode::int_add, destination, {current_pointer, storage("const", 0U, 8U)})));
        } else {
            instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", instruction_address, operation(PcodeOpcode::copy, destination, {current_pointer})));
        }
        current_pointer = destination;
    }

    const auto field_address = storage("unique", entry + 0x30000U, 8U);
    const auto field_value = storage("unique", entry + 0x30008U, 8U);
    instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
        name, "ram", entry + transfer_operation_count + 1U,
        operation(PcodeOpcode::int_add, field_address,
                  {current_pointer, storage("const", 0x10U, 8U)})));
    instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
        name, "ram", entry + transfer_operation_count + 2U,
        operation(PcodeOpcode::load, field_value, {storage("const", 1U, 8U), field_address}, memory_space("ram"))));
    instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
        name, "ram", entry + transfer_operation_count + 3U,
        operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {field_value})));
    instructions.push_back(recode::services::global_dfg::tests::one_operation_instruction(
        name, "ram", entry + transfer_operation_count + 4U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(name, "ram", entry, std::move(instructions));
    input.calling_convention_profile = **profile_result;

    const auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = **graph_result;
    ASSERT_EQ(graph.operations.size(), transfer_operation_count + 5U);
    const auto* entry_value = find_value(graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    const auto* field_load = find_operation(graph, entry + transfer_operation_count + 2U, PcodeOpcode::load);
    ASSERT_NE(entry_value, nullptr);
    ASSERT_NE(field_load, nullptr);

    telemetry::SpanCaptureScope spans;
    ClassRecoveryBuildPolicy policy;
    policy.maximum_work_items = 5000000U;
    policy.maximum_occurrences = 100000U;
    policy.maximum_pointer_transfer_depth = 4096U;
    policy.maximum_address_expression_depth = 2048U;
    policy.query.maximum_visited_states = 100000U;
    const auto model_result = semantic_service->build(*global_dfg, "S3.14-long-copy-add-chain-v1", policy);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.statistics.functions_scanned, 1U);
    EXPECT_EQ(model.statistics.operations_scanned, graph.operations.size());
    ASSERT_EQ(model.fields.size(), 1U);
    EXPECT_EQ(model.fields.front().byte_offset, 0x10);
    EXPECT_EQ(model.fields.front().access_width_bytes, 8U);
    EXPECT_FALSE(model.fields.front().is_write);

    const auto traversal = global_dfg->forward_slice(
        GlobalDfgSliceOrigin{graph.function, entry_value->id, false, graph.graph_version}, policy.query);
    EXPECT_TRUE(std::ranges::any_of(traversal.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == graph.function && node.is_operation && node.id == field_load->id;
    })) << "The source pointer must cross all generated value definitions and reach the exact field LOAD.";
    EXPECT_GE(traversal.nodes.size(), transfer_operation_count)
        << "The traversal must visit the long dependency route rather than jumping over missing definitions.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.build" || span.outcome != "ok")
            return false;
        const auto operation_count = std::ranges::find(span.attributes, "class_recovery.operation_count",
                                                        &telemetry::Field::key);
        return operation_count != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(operation_count->value) &&
               std::get<std::int64_t>(operation_count->value) ==
                   static_cast<std::int64_t>(transfer_operation_count + 5U);
    })) << "The aggregate build span must report the whole helper workload without per-operation telemetry.";
}

/// Keeps a callee input binding when the caller's sparse entry has no local graph value or identity COPY.
TEST(ClassRecoveryInterproceduralInputs, SymbolicUntouchedRegisterGetsStableSemanticPort) {
    constexpr std::uint64_t callee_entry = 0x1a000U;
    constexpr std::uint64_t caller_entry = 0x1b000U;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    auto callee_input = function_input("symbolic_entry_callee", "ram", callee_entry, {
        recode::services::global_dfg::tests::one_operation_instruction(
            "symbolic_entry_callee", "ram", callee_entry,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U),
                      {storage("register", 0x08U, 8U)})),
        recode::services::global_dfg::tests::one_operation_instruction(
            "symbolic_entry_callee", "ram", callee_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}), return_flow()),
    });
    callee_input.calling_convention_profile = profile;
    auto caller_input = function_input("symbolic_entry_caller", "ram", caller_entry, {
        recode::services::global_dfg::tests::one_operation_instruction(
            "symbolic_entry_caller", "ram", caller_entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}),
        recode::services::global_dfg::tests::one_operation_instruction(
            "symbolic_entry_caller", "ram", caller_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller_input.calling_convention_profile = profile;

    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    recode::services::class_recovery::SemanticQueryIndexSpillOptions spill_options;
    spill_options.maximum_resident_bytes = 0U;
    auto semantic_service =
        recode::services::class_recovery::make_class_recovery_service(spill_options);
    std::array inputs{callee_input, caller_input};
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), 2U);
    ASSERT_TRUE((*graph_batch)[0U]);
    ASSERT_TRUE((*graph_batch)[1U]);
    const auto& callee_graph = *(*graph_batch)[0U];
    const auto& caller_graph = *(*graph_batch)[1U];
    EXPECT_EQ(std::ranges::count_if(caller_graph.values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    }), 0U) << "The fixture must not materialize or copy the untouched caller RCX entry.";
    const auto* callee_rcx = find_value(
        callee_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    ASSERT_NE(callee_rcx, nullptr);

    const auto model_result = semantic_service->build(*global_dfg, "symbolic-implicit-entry-port-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.complete);
    ASSERT_EQ(model.implicit_entry_ports.size(), 1U);
    ASSERT_EQ(model.implicit_entry_port_address_spaces.size(), 1U);
    EXPECT_EQ(model.implicit_entry_port_address_spaces.front(), "register");
    const auto caller_manifest = std::ranges::find_if(
        model.functions, [&](const SemanticFunctionManifest& function) {
            return function.function == caller_graph.function;
        });
    const auto callee_manifest = std::ranges::find_if(
        model.functions, [&](const SemanticFunctionManifest& function) {
            return function.function == callee_graph.function;
        });
    ASSERT_NE(caller_manifest, model.functions.end());
    ASSERT_NE(callee_manifest, model.functions.end());
    const auto caller_index = static_cast<std::uint32_t>(caller_manifest - model.functions.begin());
    const auto callee_index = static_cast<std::uint32_t>(callee_manifest - model.functions.begin());
    const auto port_result = model.implicit_entry_ports.read(0U);
    ASSERT_TRUE(port_result) << port_result.error().message;
    const auto port = *port_result;
    EXPECT_TRUE(model.implicit_entry_ports.is_paged_backed())
        << "Published symbolic inputs must use the bounded fact-page cache.";
    EXPECT_TRUE(model.implicit_entry_port_address_spaces.is_paged_backed())
        << "The address-space dictionary bytes must share the port family's bounded page policy.";
    EXPECT_EQ(model.implicit_entry_port_address_spaces.resident_capacity_bytes(), 0U);
    ASSERT_LT(port.occurrence_index, model.occurrences.size());
    const auto port_occurrence = model.occurrences[port.occurrence_index];
    EXPECT_EQ(port_occurrence.kind, SemanticNodeKind::implicit_entry_port);
    EXPECT_EQ(port_occurrence.function_index, caller_index);
    EXPECT_TRUE(port_occurrence.stable_anchor.starts_with("psm-node-sha256-v1-"));
    EXPECT_EQ(semantic_implicit_entry_port_storage(model, port.occurrence_index),
              std::optional<StorageLocation>{storage("register", 0x08U, 8U)});

    const auto callee_rcx_occurrence = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == callee_index && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == callee_rcx->id;
        });
    ASSERT_NE(callee_rcx_occurrence, model.occurrences.end());
    const auto callee_rcx_occurrence_id =
        static_cast<std::uint32_t>(callee_rcx_occurrence - model.occurrences.begin());
    const auto binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.source_occurrence == port.occurrence_index &&
               relation.destination_occurrence == callee_rcx_occurrence_id;
    });
    ASSERT_NE(binding, model.relations.end())
        << "The implicit caller entry must remain connected to the callee's exact RCX input.";
    ASSERT_TRUE(binding->source_bits.has_value());
    ASSERT_TRUE(binding->destination_bits.has_value());
    EXPECT_EQ(*binding->source_bits, (SemanticBitRange{0U, 64U}));
    EXPECT_EQ(*binding->destination_bits, (SemanticBitRange{0U, 64U}));

    const auto stable_port = stable_node_reference(model, port.occurrence_index);
    ASSERT_TRUE(stable_port) << stable_port.error().message;
    EXPECT_EQ(stable_port->kind, SemanticNodeKind::implicit_entry_port);
    const auto views = semantic_service->find_node_views(model, *stable_port);
    ASSERT_TRUE(views) << views.error().message;

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->implicit_entry_ports.size(), 1U);
    const auto decoded_port = (*decoded)->implicit_entry_ports.read(0U);
    ASSERT_TRUE(decoded_port) << decoded_port.error().message;
    EXPECT_EQ(*decoded_port, port);
    EXPECT_TRUE((*decoded)->implicit_entry_ports.is_paged_backed())
        << "Snapshot reload must reapply the current bounded storage policy.";
    EXPECT_TRUE((*decoded)->implicit_entry_port_address_spaces.is_paged_backed())
        << "Snapshot reload must page the implicit-port address-space dictionary as well.";
    EXPECT_EQ((*decoded)->implicit_entry_port_address_spaces, model.implicit_entry_port_address_spaces);
    EXPECT_EQ((*decoded)->model_id, model.model_id);
    EXPECT_EQ(semantic_implicit_entry_port_storage(**decoded, port.occurrence_index),
              std::optional<StorageLocation>{storage("register", 0x08U, 8U)});
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.index_symbolic_entry_ports" && span.outcome == "ok";
    })) << "Symbolic port discovery must expose an aggregate OpenTelemetry stage.";

    verify_semantic_reports(
        *global_dfg, "SymbolicImplicitEntryPortWithoutCallerCopy",
        "The caller never reads or copies RCX locally. Global DFG therefore resolves its call input as a symbolic "
        "function-entry slice, and the semantic model must retain that exact register range as a durable endpoint "
        "linked to the callee's RCX entry value.",
        {SemanticReportFunction{callee_input, (*graph_batch)[0U], "uint64_t symbolic_entry_callee(uint64_t p) { "
                                "return p; }"},
         SemanticReportFunction{caller_input, (*graph_batch)[1U], "void symbolic_entry_caller(void) { "
                                "symbolic_entry_callee(/* incoming RCX */); }"}},
        model,
        {"No identity COPY is required in the caller to preserve the call-argument relation.",
         "The symbolic caller source is a stable semantic port with exact register:0x8:8 storage.",
         "The port's source bits map exactly to the callee's 64-bit RCX input."},
        {},
        {"A synthetic port is represented as a local Global DFG SSA value."});
}

} // namespace recode::services::class_recovery::decoy_integration_tests
