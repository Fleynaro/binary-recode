// Module purpose: This integration suite checks dispatch-related pointer transformations that cross function
// boundaries. Its fixtures provide only Low P-code, ABI profiles, and machine-image facts; source sketches are
// report oracles and never enter Program Semantic Model construction.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.dispatch_tests;

import std;
import recode.core.abi_calling_convention;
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
import recode.service.class_recovery.fixture_oracle;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::dispatch_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::AbiCallingConventionProfile;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::services::global_dfg::tests::branch_flow;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds a machine implementation that returns its incoming complete-object pointer unchanged in RAX.
/// @param entry Function entry used to qualify its Low P-code operation and temporary identities.
/// @param profile Established Microsoft x64 register/return convention shared with its callers.
/// @return Function input whose only returned pointer value is copied from RCX.
/// @pre The supplied ABI profile declares RCX as an argument and RAX as a pointer-sized return location.
/// @post No source-level type or prototype information is embedded in the function input.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_implementation(
    std::uint64_t entry, const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_derived_implementation"};
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("register", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a null-preserving covariant-return thunk for a secondary base at complete-object offset +0x10.
/// @param entry Thunk entry used for its machine identity and unique temporaries.
/// @param implementation_entry Direct target that returns the unadjusted derived-object pointer in RAX.
/// @param profile Established ABI contract used to resolve both the thunk input and call return.
/// @return Low P-code with a non-null-only +0x10 adjustment and a merge before the ABI return.
/// @pre The implementation body is registered at implementation_entry and uses the same return ABI.
/// @post The zero result reaches the merge unchanged; only the non-null branch executes INT_ADD +0x10.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_thunk(
    std::uint64_t entry, std::uint64_t implementation_entry,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_secondary_base_return_thunk"};
    const auto non_null_block = entry + 3U;
    const auto merge_block = entry + 2U;
    const auto adjusted = storage("unique", entry + 0x100U, 8U);
    const auto non_null = storage("unique", entry + 0x108U, 1U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", implementation_entry, 8U)}),
            operation(PcodeOpcode::int_not_equal, non_null,
                      {storage("register", 0U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", non_null_block, 8U), non_null}),
        }, conditional_flow("ram", non_null_block)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
            branch_flow("ram", merge_block)),
        one_operation_instruction(name, "ram", merge_block,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, non_null_block}, {
            operation(PcodeOpcode::int_add, adjusted,
                      {storage("register", 0U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {adjusted}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_block, 8U)}),
        }, branch_flow("ram", merge_block)),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a caller that dereferences one field through the covariantly adjusted Base pointer returned in RAX.
/// @param entry Caller entry used for its Low P-code and unique temporaries.
/// @param thunk_entry Direct target whose return is conditionally rebased to the secondary-base view.
/// @param profile Established ABI contract that identifies the call input and pointer return locations.
/// @return Function input that reads the Base field at +0x08 and returns its four-byte value.
/// @pre The thunk body is registered at thunk_entry.
/// @post The read address is derived from the thunk's returned RAX value, not from the original RCX argument.
[[nodiscard]] GlobalDfgFunctionInput covariant_return_caller(
    std::uint64_t entry, std::uint64_t thunk_entry,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"covariant_secondary_base_return_caller"};
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", thunk_entry, 8U)}),
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Resolves a function-local value or operation into the dense occurrence table used by durable semantic facts.
/// @param model Immutable model containing the complete function and occurrence manifests.
/// @param function Function identity whose body revision scopes the local ID.
/// @param kind Value or operation namespace for local_id, preventing cross-kind ID collisions.
/// @param local_id Graph-local ID assigned to the selected value or operation.
/// @return Dense occurrence index when the exact function/kind/local-ID tuple is present.
[[nodiscard]] std::optional<std::uint32_t> dispatch_model_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find_if(model.functions, [&](const auto& candidate) {
        return candidate.function == function;
    });
    if (manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
        return candidate.function_index == function_index && candidate.kind == kind &&
               candidate.local_id == local_id;
    });
    return occurrence == model.occurrences.end()
        ? std::nullopt
        : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
}

/// Verifies that a secondary-base receiver is rebased to the complete object before its virtual field implementation runs.
/// The one driver records both vfptr stores, dispatches through the secondary table, and reaches `health` at complete+0x20.
TEST(ClassRecoveryDispatchIntegration, RebasesSecondaryReceiverToCompleteObjectBeforeFieldAccess) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t driver_entry = 0xD60000U;
    constexpr std::uint64_t complete_object_address = 0x850000U;
    constexpr std::uint64_t primary_table_address = 0x851000U;
    constexpr std::uint64_t secondary_table_address = 0x851100U;
    constexpr std::uint64_t primary_method_entry = 0xD61000U;
    constexpr std::uint64_t secondary_thunk_entry = 0xD61100U;
    constexpr std::uint64_t complete_health_entry = 0xD61200U;
    constexpr std::uint64_t primary_destroy_entry = 0xD61300U;
    constexpr std::uint64_t secondary_destroy_entry = 0xD61400U;
    const std::string driver_name{"complete_object_secondary_dispatch"};

    std::vector<recode::core::Instruction> driver_instructions;
    std::uint64_t next_driver_instruction = driver_entry;

    /// Appends one ordered Low-P-code instruction while retaining its address for independent oracle checks.
    /// @param pcode Exact machine operation from the fixture; no source-level type or prototype is added.
    /// @param flow Explicit provider flow annotation, required for terminal operations and control transfers.
    /// @return Instruction address that owns the appended operation.
    /// @invariants Driver instruction addresses increase in the same order as the modeled constructor and dispatch.
    const auto append_driver_operation = [&](recode::core::PcodeOp pcode,
                                             recode::core::FlowInfo flow = {}) {
        const auto address = next_driver_instruction++;
        driver_instructions.push_back(one_operation_instruction(
            driver_name, "ram", address, std::move(pcode), std::move(flow)));
        return address;
    };

    /// Appends one raw memory access to the independent machine manifest without assuming an ABI formal argument.
    /// @param function Function identity that owns the access operation.
    /// @param address Exact instruction address assigned by the raw Low-P-code fixture.
    /// @param is_write True for STORE; false for LOAD.
    /// @param opcode Exact memory opcode expected at the anchor.
    /// @return Machine-manifest row that checks opcode, width, and memory space.
    /// @invariants Object accesses are rooted in the explicit canonical object address, not an implicit RCX argument.
    const auto expected_access = [&](const recode::core::FunctionKey& function, std::uint64_t address,
                                     bool is_write, PcodeOpcode opcode) {
        return FixtureExpectedMachineAccess{
            FixtureOperationAnchor{function, Address{AddressSpaceId{"ram"}, address}, 0U},
            8U, is_write, std::nullopt, std::nullopt, false, opcode, AddressSpaceId{"ram"}, false};
    };

    const auto secondary_view = storage("unique", driver_entry + 0x100U, 8U);
    const auto primary_vptr = storage("unique", driver_entry + 0x108U, 8U);
    const auto primary_slot = storage("unique", driver_entry + 0x110U, 8U);
    const auto primary_target = storage("unique", driver_entry + 0x118U, 8U);
    const auto secondary_vptr = storage("unique", driver_entry + 0x120U, 8U);
    const auto secondary_slot = storage("unique", driver_entry + 0x128U, 8U);
    const auto secondary_target = storage("unique", driver_entry + 0x130U, 8U);
    const auto health_address = storage("unique", driver_entry + 0x138U, 8U);

    // Constructor stores make both base-subobject vptr locations explicit before either callsite executes.
    const auto primary_vptr_store = append_driver_operation(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), storage("const", complete_object_address, 8U),
         storage("const", primary_table_address, 8U)}, memory_space("ram")));
    const auto secondary_view_definition_address = append_driver_operation(operation(
        PcodeOpcode::int_add, secondary_view,
        {storage("const", complete_object_address, 8U), storage("const", 0x10U, 8U)}));
    const auto secondary_vptr_store = append_driver_operation(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), secondary_view, storage("const", secondary_table_address, 8U)},
        memory_space("ram")));
    append_driver_operation(operation(
        PcodeOpcode::int_add, health_address,
        {storage("const", complete_object_address, 8U), storage("const", 0x20U, 8U)}));
    const auto health_initialization_store = append_driver_operation(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), health_address, storage("const", 200U, 8U)}, memory_space("ram")));

    // The primary call uses the complete-object vfptr and a slot at table offset zero.
    const auto primary_vptr_load = append_driver_operation(operation(
        PcodeOpcode::load, primary_vptr,
        {storage("const", 1U, 8U), storage("const", complete_object_address, 8U)}, memory_space("ram")));
    append_driver_operation(operation(
        PcodeOpcode::int_add, primary_slot, {primary_vptr, storage("const", 0U, 8U)}));
    const auto primary_slot_load = append_driver_operation(operation(
        PcodeOpcode::load, primary_target,
        {storage("const", 1U, 8U), primary_slot}, memory_space("ram")));
    append_driver_operation(operation(
        PcodeOpcode::copy, storage("register", 0x08U, 8U),
        {storage("const", complete_object_address, 8U)}));
    const auto primary_call = append_driver_operation(operation(
        PcodeOpcode::call_ind, std::nullopt, {primary_target}));

    // The secondary call uses the +0x10 view for both the vfptr LOAD and the indirect-call receiver.
    const auto secondary_vptr_load = append_driver_operation(operation(
        PcodeOpcode::load, secondary_vptr,
        {storage("const", 1U, 8U), secondary_view}, memory_space("ram")));
    append_driver_operation(operation(
        PcodeOpcode::int_add, secondary_slot, {secondary_vptr, storage("const", 0U, 8U)}));
    const auto secondary_slot_load = append_driver_operation(operation(
        PcodeOpcode::load, secondary_target,
        {storage("const", 1U, 8U), secondary_slot}, memory_space("ram")));
    const auto secondary_receiver_copy = append_driver_operation(operation(
        PcodeOpcode::copy, storage("register", 0x08U, 8U), {secondary_view}));
    const auto secondary_call = append_driver_operation(operation(
        PcodeOpcode::call_ind, std::nullopt, {secondary_target}));
    append_driver_operation(
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow());
    auto driver = function_input(driver_name, "ram", driver_entry, std::move(driver_instructions));
    driver.calling_convention_profile = profile;

    /// Builds a generic method whose one eight-byte LOAD exposes the requested canonical object offset.
    /// @param name Analyzer-visible machine name with no source class or member spelling.
    /// @param entry Code entry installed in one table relocation.
    /// @param offset Byte displacement from the method's incoming complete-object pointer.
    /// @return ABI-profiled Low-P-code getter returning its loaded field through RAX.
    /// @invariants The memory access remains an ordinary LOAD; its source field meaning exists only in the report oracle.
    const auto make_field_getter = [&](std::string name, std::uint64_t entry, std::uint64_t offset) {
        const auto address = storage("unique", entry + 0x100U, 8U);
        const auto value = storage("unique", entry + 0x108U, 8U);
        auto input = function_input(name, "ram", entry, {
            one_operation_instruction(name, "ram", entry,
                operation(PcodeOpcode::int_add, address,
                          {storage("register", 0x08U, 8U), storage("const", offset, 8U)})),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::load, value,
                          {storage("const", 1U, 8U), address}, memory_space("ram"))),
            one_operation_instruction(name, "ram", entry + 2U,
                operation(PcodeOpcode::copy, storage("register", 0U, 8U), {value})),
            one_operation_instruction(name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Builds the input-adjusting thunk that converts the secondary-base address into its complete-object origin.
    /// @param entry Thunk address referenced by the secondary table's first slot.
    /// @param implementation_entry Direct health-method target receiving the rebased complete-object pointer.
    /// @return Low-P-code function computing `RCX - 0x10`, passing it in RCX, and returning the callee result.
    /// @pre The complete-object implementation is included in the same Global DFG function batch.
    /// @post The adjustment is arithmetic/subobject provenance and must not be reported as ExactBits identity.
    const auto make_secondary_adjusting_thunk = [&](std::uint64_t entry, std::uint64_t implementation_entry) {
        const std::string name{"secondary_receiver_adjusting_thunk"};
        const auto complete_this = storage("unique", entry + 0x100U, 8U);
        auto input = function_input(name, "ram", entry, {
            one_operation_instruction(name, "ram", entry,
                operation(PcodeOpcode::int_sub, complete_this,
                          {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)})),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {complete_this})),
            one_operation_instruction(name, "ram", entry + 2U,
                operation(PcodeOpcode::call, std::nullopt,
                          {storage("const", implementation_entry, 8U)})),
            one_operation_instruction(name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    auto primary_method = make_field_getter("primary_field_method", primary_method_entry, 0x08U);
    auto secondary_thunk = make_secondary_adjusting_thunk(secondary_thunk_entry, complete_health_entry);
    auto health_method = make_field_getter("complete_object_health_method", complete_health_entry, 0x20U);
    const std::vector<GlobalDfgFunctionInput> inputs{driver, primary_method, secondary_thunk, health_method};
    EXPECT_TRUE(std::ranges::all_of(inputs, [](const GlobalDfgFunctionInput& input) {
        return input.function.name.find("fx_") == std::string::npos;
    })) << "Source-only inheritance names must remain absent from every analyzer function identity.";

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S2.6_secondary_vfptr_rebases_this_to_complete_object";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        expected_access(driver.function.key, primary_vptr_store, true, PcodeOpcode::store),
        expected_access(driver.function.key, secondary_vptr_store, true, PcodeOpcode::store),
        expected_access(driver.function.key, health_initialization_store, true, PcodeOpcode::store),
        expected_access(driver.function.key, primary_vptr_load, false, PcodeOpcode::load),
        expected_access(driver.function.key, primary_slot_load, false, PcodeOpcode::load),
        expected_access(driver.function.key, secondary_vptr_load, false, PcodeOpcode::load),
        expected_access(driver.function.key, secondary_slot_load, false, PcodeOpcode::load),
        expected_access(primary_method.function.key, primary_method_entry + 1U, false, PcodeOpcode::load),
        expected_access(health_method.function.key, complete_health_entry + 1U, false, PcodeOpcode::load),
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{driver.function.key, Address{AddressSpaceId{"ram"}, primary_call}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{driver.function.key, Address{AddressSpaceId{"ram"}, secondary_call}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{secondary_thunk.function.key,
                                   Address{AddressSpaceId{"ram"}, secondary_thunk_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, complete_health_entry},
    };
    machine_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{health_method.function.key,
                                   Address{AddressSpaceId{"ram"}, complete_health_entry + 1U}, 0U},
            0x20, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
    };

    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), 4U);
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(graph_batch->size());
    for (const auto& graph : *graph_batch) {
        ASSERT_TRUE(graph);
        graphs.push_back(graph);
    }
    /// Finds exactly one fixture graph by its stable function identity, keeping addresses separate from local IDs.
    /// @param function Input function identity whose completed local graph is required.
    /// @return Immutable graph for the function, or null when batch construction omitted it.
    /// @invariants The caller checks every required function explicitly before querying graph contents.
    const auto graph_for = [&](const recode::core::FunctionKey& function)
        -> std::shared_ptr<const GlobalDfgLocalGraph> {
        const auto found = std::ranges::find_if(graphs, [&](const auto& graph) {
            return graph->function == function;
        });
        return found == graphs.end() ? nullptr : *found;
    };
    const auto driver_graph = graph_for(driver.function.key);
    const auto primary_method_graph = graph_for(primary_method.function.key);
    const auto thunk_graph = graph_for(secondary_thunk.function.key);
    const auto health_method_graph = graph_for(health_method.function.key);
    ASSERT_NE(driver_graph, nullptr);
    ASSERT_NE(primary_method_graph, nullptr);
    ASSERT_NE(thunk_graph, nullptr);
    ASSERT_NE(health_method_graph, nullptr);
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {driver.function.key, driver_graph},
        {primary_method.function.key, primary_method_graph},
        {secondary_thunk.function.key, thunk_graph},
        {health_method.function.key, health_method_graph},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    // Keep object bytes writable so call targets must use runtime STORE provenance instead of immutable-image closure.
    // The two table regions remain read-only because their slot relocations are captured image facts.
    std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, complete_object_address},
                                  std::vector<std::uint8_t>(0x28U, 0U), false, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, primary_table_address},
                                  std::vector<std::uint8_t>(0x10U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, secondary_table_address},
                                  std::vector<std::uint8_t>(0x10U, 0U), true, false, false},
    };
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, complete_object_address}, 8U,
         Address{AddressSpaceId{"ram"}, primary_table_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, complete_object_address + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, secondary_table_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, primary_table_address}, 8U,
         Address{AddressSpaceId{"ram"}, primary_method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, primary_table_address + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, primary_destroy_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, secondary_table_address}, 8U,
         Address{AddressSpaceId{"ram"}, secondary_thunk_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, secondary_table_address + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, secondary_destroy_entry}, 0, GlobalDfgRelocationKind::absolute},
    };
    ASSERT_EQ(machine_data_regions.size(), 3U);
    ASSERT_EQ(machine_data_relocations.size(), 6U);
    EXPECT_FALSE(machine_data_regions.front().read_only);
    EXPECT_FALSE(machine_data_regions.front().executable);
    EXPECT_TRUE(std::ranges::all_of(machine_data_regions | std::views::drop(1), [](const auto& region) {
        return region.read_only && !region.executable;
    })) << "The writable complete-object image is separate from its immutable primary and secondary tables.";
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    const auto model_result = service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 2U);

    /// Retrieves one resolved target fact by the exact CALLIND occurrence in the driver graph.
    /// @param operation_id Driver-local operation identity for one callsite.
    /// @return Matching target fact or the end iterator if dispatch analysis omitted the site.
    /// @invariants Local operation IDs are translated to generation-wide occurrences before fact lookup.
    const auto target_for_call = [&](GlobalDfgId operation_id) {
        const auto occurrence = dispatch_model_occurrence(
            model, driver.function.key, SemanticNodeKind::operation, operation_id);
        // Keep a missing occurrence visible as an absent fact so the callsite-specific assertion diagnoses it.
        if (!occurrence)
            return model.indirect_call_targets.end();
        return std::ranges::find(model.indirect_call_targets, *occurrence,
                                 &SemanticIndirectCallTargetFact::call_occurrence);
    };
    const auto primary_call_operation = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == primary_call &&
               candidate.low_pcode.opcode == PcodeOpcode::call_ind;
    });
    const auto secondary_call_operation = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == secondary_call &&
               candidate.low_pcode.opcode == PcodeOpcode::call_ind;
    });
    ASSERT_NE(primary_call_operation, driver_graph->operations.end());
    ASSERT_NE(secondary_call_operation, driver_graph->operations.end());
    const auto primary_target_fact = target_for_call(primary_call_operation->id);
    const auto secondary_target_fact = target_for_call(secondary_call_operation->id);
    ASSERT_NE(primary_target_fact, model.indirect_call_targets.end());
    ASSERT_NE(secondary_target_fact, model.indirect_call_targets.end());
    ASSERT_EQ(primary_target_fact->candidate_entries.size(), 1U);
    ASSERT_EQ(secondary_target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(primary_target_fact->candidate_entries.front(),
              (Address{AddressSpaceId{"ram"}, primary_method_entry}));
    EXPECT_EQ(secondary_target_fact->candidate_entries.front(),
              (Address{AddressSpaceId{"ram"}, secondary_thunk_entry}));
    EXPECT_TRUE(primary_target_fact->residual_unknown);
    EXPECT_TRUE(secondary_target_fact->residual_unknown);
    ASSERT_EQ(primary_target_fact->image_read_indexes.size(), 2U);
    ASSERT_EQ(secondary_target_fact->image_read_indexes.size(), 2U);
    ASSERT_LT(primary_target_fact->image_read_indexes.front(), model.machine_data_reads.size());
    ASSERT_LT(primary_target_fact->image_read_indexes.back(), model.machine_data_reads.size());
    ASSERT_LT(secondary_target_fact->image_read_indexes.front(), model.machine_data_reads.size());
    ASSERT_LT(secondary_target_fact->image_read_indexes.back(), model.machine_data_reads.size());
    const auto primary_reads = std::array{
        model.machine_data_reads[primary_target_fact->image_read_indexes.front()],
        model.machine_data_reads[primary_target_fact->image_read_indexes.back()]};
    const auto secondary_reads = std::array{
        model.machine_data_reads[secondary_target_fact->image_read_indexes.front()],
        model.machine_data_reads[secondary_target_fact->image_read_indexes.back()]};
    EXPECT_EQ((std::set<std::uint64_t>{primary_reads[0].address.offset, primary_reads[1].address.offset}),
              (std::set<std::uint64_t>{complete_object_address, primary_table_address}));
    EXPECT_EQ((std::set<std::uint64_t>{secondary_reads[0].address.offset, secondary_reads[1].address.offset}),
              (std::set<std::uint64_t>{complete_object_address + 0x10U, secondary_table_address}));
    EXPECT_TRUE(std::ranges::any_of(primary_reads, [&](const auto& read) {
        return read.address.offset == primary_table_address &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The primary slot must be resolved from its distinct immutable table image.";
    EXPECT_TRUE(std::ranges::any_of(secondary_reads, [&](const auto& read) {
        return read.address.offset == secondary_table_address &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The secondary slot must be resolved from its distinct immutable table image.";
    EXPECT_TRUE(std::ranges::any_of(primary_reads, [&](const auto& read) {
        return read.address.offset == complete_object_address &&
               read.resolution == SemanticMachineDataReadResolution::unresolved;
    })) << "The writable object's vfptr bytes remain mutable-image evidence; reaching STORE facts resolve the call.";
    EXPECT_TRUE(std::ranges::any_of(secondary_reads, [&](const auto& read) {
        return read.address.offset == complete_object_address + 0x10U &&
               read.resolution == SemanticMachineDataReadResolution::unresolved;
    })) << "The secondary vfptr is resolved from its constructor STORE, not an immutable-image assumption.";

    const auto primary_store_op = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == primary_vptr_store &&
               candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto secondary_store_op = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == secondary_vptr_store &&
               candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto primary_load_op = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == primary_vptr_load &&
               candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto secondary_load_op = std::ranges::find_if(driver_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == secondary_vptr_load &&
               candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(primary_store_op, driver_graph->operations.end());
    ASSERT_NE(secondary_store_op, driver_graph->operations.end());
    ASSERT_NE(primary_load_op, driver_graph->operations.end());
    ASSERT_NE(secondary_load_op, driver_graph->operations.end());
    const auto primary_store_occurrence = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation, primary_store_op->id);
    const auto secondary_store_occurrence = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation, secondary_store_op->id);
    const auto primary_load_occurrence = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation, primary_load_op->id);
    const auto secondary_load_occurrence = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation, secondary_load_op->id);
    ASSERT_TRUE(primary_store_occurrence);
    ASSERT_TRUE(secondary_store_occurrence);
    ASSERT_TRUE(primary_load_occurrence);
    ASSERT_TRUE(secondary_load_occurrence);
    EXPECT_TRUE(std::ranges::any_of(primary_target_fact->value_flow_edges, [&](const auto& edge) {
        return edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load &&
               edge.source_occurrence == *primary_store_occurrence &&
               edge.destination_occurrence == *primary_load_occurrence;
    })) << "The primary CALLIND must retain its reaching primary-vfptr STORE.";
    EXPECT_TRUE(std::ranges::any_of(secondary_target_fact->value_flow_edges, [&](const auto& edge) {
        return edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load &&
               edge.source_occurrence == *secondary_store_occurrence &&
               edge.destination_occurrence == *secondary_load_occurrence;
    })) << "The secondary CALLIND must retain its separate +0x10 vfptr STORE.";

    const auto thunk_call = std::ranges::find_if(thunk_graph->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == std::optional<std::uint64_t>{complete_health_entry};
    });
    ASSERT_NE(thunk_call, thunk_graph->call_boundaries.end());
    const auto thunk_adjustment = std::ranges::find_if(thunk_graph->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::int_sub && candidate.low_pcode.output.has_value();
    });
    const auto thunk_receiver_copy = std::ranges::find_if(thunk_graph->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == secondary_thunk_entry + 1U &&
               candidate.low_pcode.opcode == PcodeOpcode::copy;
    });
    ASSERT_NE(thunk_adjustment, thunk_graph->operations.end());
    ASSERT_NE(thunk_receiver_copy, thunk_graph->operations.end());
    ASSERT_TRUE(thunk_receiver_copy->output);
    const auto adjusted_complete_value = std::ranges::find_if(thunk_graph->values, [&](const auto& value) {
        return value.defining_operation == thunk_adjustment->id;
    });
    const auto secondary_entry_value = std::ranges::find_if(thunk_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
    });
    ASSERT_NE(adjusted_complete_value, thunk_graph->values.end());
    ASSERT_NE(secondary_entry_value, thunk_graph->values.end());
    const auto thunk_implementation_input = global_dfg->resolve_call_input(
        thunk_call->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_TRUE(thunk_implementation_input) << thunk_implementation_input.error().message;
    ASSERT_EQ(thunk_implementation_input->alternatives.size(), 1U);
    EXPECT_EQ(thunk_implementation_input->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{secondary_thunk.function.key});
    EXPECT_EQ(thunk_implementation_input->alternatives.front().value.value_id,
              thunk_receiver_copy->output)
        << "The call receives the thunk's RCX COPY result; its exact-bits edge must retain the computed pointer.";
    const auto adjusted_occurrence = dispatch_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, adjusted_complete_value->id);
    const auto copied_complete_occurrence = dispatch_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, *thunk_receiver_copy->output);
    ASSERT_TRUE(adjusted_occurrence);
    ASSERT_TRUE(copied_complete_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *adjusted_occurrence &&
               relation.destination_occurrence == *copied_complete_occurrence &&
               relation.transformation == SemanticTransformationKind::exact_identity;
    })) << "COPY preserves the result of `secondary_this - 0x10` exactly before the direct health call.";

    const auto secondary_dispatch_boundary = std::ranges::find(
        driver_graph->call_boundaries, secondary_call_operation->id, &GlobalDfgCallBoundary::operation);
    ASSERT_NE(secondary_dispatch_boundary, driver_graph->call_boundaries.end());
    const auto secondary_dispatch_input = global_dfg->resolve_call_input(
        secondary_dispatch_boundary->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_TRUE(secondary_dispatch_input) << secondary_dispatch_input.error().message;
    ASSERT_EQ(secondary_dispatch_input->alternatives.size(), 1U);
    const auto secondary_receiver_operation = std::ranges::find_if(driver_graph->operations, [&](const auto& value) {
        return value.instruction_address.offset == secondary_receiver_copy &&
               value.low_pcode.opcode == PcodeOpcode::copy;
    });
    ASSERT_NE(secondary_receiver_operation, driver_graph->operations.end());
    ASSERT_TRUE(secondary_receiver_operation->output);
    EXPECT_EQ(secondary_dispatch_input->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{driver.function.key});
    EXPECT_EQ(secondary_dispatch_input->alternatives.front().value.value_id,
              secondary_receiver_operation->output)
        << "The secondary thunk must receive the computed +0x10 view, not the complete-object pointer.";

    const auto secondary_occurrence = dispatch_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, secondary_entry_value->id);
    const auto complete_occurrence = dispatch_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, adjusted_complete_value->id);
    ASSERT_TRUE(secondary_occurrence);
    ASSERT_TRUE(complete_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *complete_occurrence &&
               relation.destination_occurrence == *secondary_occurrence &&
               relation.byte_displacement == 0x10 &&
               relation.transformation == SemanticTransformationKind::address_calculation;
    })) << "The semantic view relation names the +0x10 secondary subobject from the complete-object origin.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::address_expression &&
               relation.source_occurrence == *secondary_occurrence &&
               relation.destination_occurrence == *complete_occurrence &&
               relation.byte_displacement == -0x10 &&
               relation.transformation == SemanticTransformationKind::address_calculation;
    })) << "The arithmetic route retains the signed `secondary_this - 0x10` displacement.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               ((relation.source_occurrence == *secondary_occurrence &&
                 relation.destination_occurrence == *complete_occurrence) ||
                (relation.source_occurrence == *complete_occurrence &&
                 relation.destination_occurrence == *secondary_occurrence));
    })) << "The secondary and complete-object pointers are related views, not equal pointer bits.";

    const auto health_load = std::ranges::find_if(health_method_graph->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 8U;
    });
    ASSERT_NE(health_load, health_method_graph->memory_accesses.end());
    const auto health_load_occurrence = dispatch_model_occurrence(
        model, health_method.function.key, SemanticNodeKind::operation, health_load->operation);
    ASSERT_TRUE(health_load_occurrence);
    const auto health_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *health_load_occurrence;
    });
    ASSERT_NE(health_field, model.fields.end());
    EXPECT_EQ(health_field->byte_offset, 0x20);
    EXPECT_EQ(health_field->access_width_bytes, 8U);
    EXPECT_FALSE(health_field->is_write);
    EXPECT_NE(health_field->byte_offset, 0x10)
        << "The implementation's health field is relative to complete_this, not the secondary-base origin.";

    const auto secondary_view_definition = std::ranges::find_if(
        driver_graph->operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == secondary_view_definition_address &&
                   candidate.low_pcode.opcode == PcodeOpcode::int_add;
        });
    ASSERT_NE(secondary_view_definition, driver_graph->operations.end());
    const auto secondary_value = std::ranges::find_if(driver_graph->values, [&](const auto& value) {
        return value.defining_operation == secondary_view_definition->id;
    });
    ASSERT_NE(secondary_value, driver_graph->values.end());
    const auto adjusted_value = std::ranges::find_if(thunk_graph->values, [&](const auto& value) {
        return value.defining_operation == thunk_adjustment->id;
    });
    ASSERT_NE(adjusted_value, thunk_graph->values.end());
    const auto value_flow_origins = std::vector<GlobalDfgValueFlowOrigin>{
        {secondary_thunk.function.key, adjusted_value->id, thunk_graph->graph_version, {{0U, 64U}}},
    };
    const auto health_value = std::ranges::find_if(health_method_graph->values, [&](const auto& value) {
        return value.defining_operation == health_load->operation;
    });
    ASSERT_NE(health_value, health_method_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {driver.function.key, secondary_value->id, false, driver_graph->graph_version},
        {secondary_thunk.function.key, adjusted_value->id, false, thunk_graph->graph_version},
        {health_method.function.key, health_value->id, false, health_method_graph->graph_version},
    };
    const std::string driver_source_oracle =
        "struct fx_PrimaryImage { void **vptr; unsigned long long id; }; // size 0x10\n"
        "struct fx_SecondaryImage { void **vptr; unsigned int faction; unsigned int pad; }; // size 0x10\n"
        "struct fx_MIEnemyImage { fx_PrimaryImage primary; fx_SecondaryImage secondary; "
        "unsigned long long health; }; // health +0x20\n"
        "struct fx_PrimaryTable { codeptr get_id; codeptr destroy; };\n"
        "struct fx_SecondaryTable { codeptr get_health_thunk; codeptr destroy_thunk; };\n"
        "void fx_mi_driver(fx_MIEnemyImage *p) {\n"
        "    write64((addr)p + 0x00, VT_MI_PRIMARY);\n"
        "    write64((addr)p + 0x10, VT_MI_SECONDARY);\n"
        "    write64((addr)p + 0x20, 200);\n"
        "    call_indirect(read64(read64((addr)p + 0x00) + 0x00), p);\n"
        "    fx_SecondaryImage *s = (fx_SecondaryImage *)((addr)p + 0x10);\n"
        "    call_indirect(read64(read64((addr)s + 0x00) + 0x00), s);\n"
        "}\n";
    const std::vector<SemanticReportFunction> report_functions{
        {driver, driver_graph, driver_source_oracle, machine_data_regions, machine_data_relocations},
        {primary_method, primary_method_graph,
         "u64 fx_enemy_get_id(fx_MIEnemyImage *complete_this) {\n"
         "    return read64((addr)complete_this + 0x08);\n"
         "}"},
        {secondary_thunk, thunk_graph,
         "u64 fx_enemy_secondary_get_health_thunk(fx_SecondaryImage *secondary_this) {\n"
         "    fx_MIEnemyImage *complete_this = (fx_MIEnemyImage *)((addr)secondary_this - 0x10);\n"
         "    return fx_enemy_get_health(complete_this);\n"
         "}"},
        {health_method, health_method_graph,
         "u64 fx_enemy_get_health(fx_MIEnemyImage *complete_this) {\n"
         "    return read64((addr)complete_this + 0x20);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "S2_6SecondaryVfptrAdjustsToCompleteObject",
        "A complete object has primary and secondary vfptr locations at +0x00 and +0x10. The secondary table "
        "selects an adjusting thunk that subtracts 0x10 from its receiver before the shared implementation reads "
        "health at complete-object offset +0x20.",
        report_functions, model,
        {"Two independent vptr STORE/LOAD routes select the primary method and the secondary adjusting thunk.",
         "The secondary indirect-call receiver is the complete-object address plus 0x10; the thunk's direct callee "
         "receives its computed complete-object pointer.",
         "The health LOAD is recorded at +0x20 from the rebased complete-object origin."},
        {"Both image-backed table resolutions retain residual unknown targets because the captured relocations do "
         "not prove the runtime call set exhaustive."},
        {"The primary and secondary vfptr fields are treated as one pointer field or one table identity.",
         "The secondary view and the complete object are joined by ExactBits or assigned separate allocation roots "
         "because the thunk adjusts the pointer.",
         "The complete-object health LOAD is attributed unconditionally to secondary-relative offset +0x10."},
        value_flow_origins, traversal_origins,
        {"The Low P-code driver combines constructor stores and both callsites so each table LOAD has an exact local "
         "reaching STORE.",
         "The table images are explicit read-only relocation data; source names and class declarations occur only in "
         "the report oracle.",
         "The signed `this - 0x10` operation records a secondary-to-complete address adjustment, not pointer-bit "
         "identity or a second allocation."});
}

/// Verifies a covariant return is adjusted only on its non-null path and remains matched to the caller's field read.
/// The oracle uses two direct calls and a real zero test so an unconditional pointer addition or cross-call return
/// would violate an explicit machine-backed assertion.
TEST(ClassRecoveryDispatchIntegration, PreservesNullOnCovariantSecondaryBaseReturn) {
    recode::observability::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t implementation_entry = 0xd20000U;
    constexpr std::uint64_t thunk_entry = 0xd21000U;
    constexpr std::uint64_t caller_entry = 0xd22000U;
    auto implementation = covariant_return_implementation(implementation_entry, profile);
    auto thunk = covariant_return_thunk(thunk_entry, implementation_entry, profile);
    auto caller = covariant_return_caller(caller_entry, thunk_entry, profile);
    const auto implementation_graph = global_dfg->build_function(implementation);
    ASSERT_TRUE(implementation_graph) << implementation_graph.error().message;
    const auto thunk_graph = global_dfg->build_function(thunk);
    ASSERT_TRUE(thunk_graph) << thunk_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    const auto thunk_call = std::ranges::find_if((*thunk_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == std::optional<std::uint64_t>{implementation_entry};
    });
    ASSERT_NE(thunk_call, (*thunk_graph)->call_boundaries.end());
    const auto caller_call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& call) {
        return call.direct_target == std::optional<std::uint64_t>{thunk_entry};
    });
    ASSERT_NE(caller_call, (*caller_graph)->call_boundaries.end());

    const auto implementation_return = global_dfg->resolve_call_output(
        thunk_call->id, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    ASSERT_TRUE(implementation_return) << implementation_return.error().message;
    EXPECT_FALSE(implementation_return->has_unresolved_remainder) << implementation_return->incomplete_reason;
    ASSERT_EQ(implementation_return->alternatives.size(), 1U);
    EXPECT_EQ(implementation_return->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{implementation.function.key});

    const auto output_value = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == storage("register", 0U, 8U);
    });
    ASSERT_NE(output_value, (*caller_graph)->values.end());

    const auto thunk_return = global_dfg->resolve_call_output(
        caller_call->id, GlobalDfgLocation{storage("register", 0U, 8U), false, {}});
    ASSERT_TRUE(thunk_return) << thunk_return.error().message;
    EXPECT_FALSE(thunk_return->has_unresolved_remainder) << thunk_return->incomplete_reason;
    ASSERT_EQ(thunk_return->alternatives.size(), 2U)
        << "The caller must receive one unchanged null return and one independently guarded adjusted return.";
    const auto returned_implementation_value = std::ranges::find_if(
        thunk_return->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return alternative.value.function == std::optional<recode::core::FunctionKey>{implementation.function.key};
        });
    ASSERT_NE(returned_implementation_value, thunk_return->alternatives.end());
    EXPECT_NE(returned_implementation_value->guard.find("=="), std::string::npos)
        << "The implementation's original pointer is returned only on the null branch.";
    EXPECT_EQ(returned_implementation_value->guard.find("unknown"), std::string::npos);
    const auto returned_adjusted_copy = std::ranges::find_if((*thunk_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy && operation.low_pcode.output &&
               operation.low_pcode.output->space == "register" && operation.low_pcode.output->offset == 0U;
    });
    ASSERT_NE(returned_adjusted_copy, (*thunk_graph)->operations.end());
    ASSERT_TRUE(returned_adjusted_copy->output);
    const auto adjusted_return_value = std::ranges::find_if(
        thunk_return->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return alternative.value.function == std::optional<recode::core::FunctionKey>{thunk.function.key} &&
                   alternative.value.value_id == returned_adjusted_copy->output;
        });
    ASSERT_NE(adjusted_return_value, thunk_return->alternatives.end());
    EXPECT_NE(adjusted_return_value->guard.find("!="), std::string::npos)
        << "The adjusted pointer must remain confined to the non-null branch.";
    EXPECT_EQ(adjusted_return_value->guard.find("unknown"), std::string::npos);

    const auto load = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 4U && access.normalized_offset == 0x08;
    });
    ASSERT_NE(load, (*caller_graph)->memory_accesses.end());

    const auto model_result = service->build(*global_dfg, "covariant-null-preserving-return-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto adjustment = std::ranges::find_if((*thunk_graph)->operations, [](const auto& op) {
        return op.low_pcode.opcode == PcodeOpcode::int_add && op.low_pcode.output &&
               op.low_pcode.output->space == "unique" && op.low_pcode.output->offset == thunk_entry + 0x100U;
    });
    ASSERT_NE(adjustment, (*thunk_graph)->operations.end());
    const auto local_guard = global_dfg->get_local_guard(
        thunk.function.key, adjustment->id, (*thunk_graph)->graph_version);
    ASSERT_TRUE(local_guard) << local_guard.error().message;
    ASSERT_TRUE(local_guard->typed_alternatives);
    ASSERT_TRUE(local_guard->typed_alternatives_complete);
    ASSERT_EQ(local_guard->typed_alternatives->size(), 1U);
    ASSERT_EQ(local_guard->typed_alternatives->front().atoms.size(), 1U);
    EXPECT_EQ(local_guard->typed_alternatives->front().atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::not_equal)
        << "The adjustment must retain the branch condition that the implementation result differs from null.";

    const auto source_value = std::ranges::find_if((*thunk_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == thunk_call->id &&
               value.storage == storage("register", 0U, 8U);
    });
    const auto adjusted_value = std::ranges::find_if((*thunk_graph)->values, [&](const auto& value) {
        return value.defining_operation == adjustment->id;
    });
    ASSERT_NE(source_value, (*thunk_graph)->values.end());
    ASSERT_NE(adjusted_value, (*thunk_graph)->values.end());
    const auto source_occurrence = dispatch_model_occurrence(
        model, thunk.function.key, SemanticNodeKind::value, source_value->id);
    const auto adjusted_occurrence = dispatch_model_occurrence(
        model, thunk.function.key, SemanticNodeKind::value, adjusted_value->id);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(adjusted_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *adjusted_occurrence &&
               relation.byte_displacement == 0x10 && relation.guard.find("!=") != std::string::npos;
    })) << "The +0x10 view must be conditional on the typed non-null path.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *adjusted_occurrence;
    })) << "A computed covariant pointer adjustment is not bit identity.";

    const auto load_occurrence = dispatch_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, load->operation);
    ASSERT_TRUE(load_occurrence);
    const auto field_observation = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& evidence) {
        return evidence.operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(field_observation, model.fields.end());
    constexpr std::int64_t expected_base_field_offset = 8;
    constexpr std::uint32_t expected_field_width = 4U;
    EXPECT_EQ(field_observation->byte_offset, expected_base_field_offset)
        << "The caller's read is relative to the returned Base subobject, whose own field begins at +0x08.";
    EXPECT_EQ(field_observation->access_width_bytes, expected_field_width);

    const std::vector<SemanticReportFunction> report_functions{
        {implementation, *implementation_graph,
         "struct fx_Derived { unsigned long long primary; unsigned long long prefix; unsigned long long base_id; };\n"
         "fx_Derived *derived_factory(fx_Derived *complete) { return complete; }"},
        {thunk, *thunk_graph,
         "struct fx_Base { unsigned long long reserved; unsigned int id; };\n"
         "struct fx_Derived { unsigned long long primary; unsigned long long prefix; fx_Base base; };\n"
         "fx_Base *covariant_thunk(fx_Derived *complete) {\n"
         "    fx_Derived *result = derived_factory(complete);\n"
         "    return result != nullptr ? (fx_Base *)((char *)result + 0x10) : nullptr;\n"
         "}"},
        {caller, *caller_graph,
         "unsigned int read_covariant_id(fx_Derived *complete) {\n"
         "    fx_Base *base = covariant_thunk(complete);\n"
         "    return base->id;\n"
         "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        caller.function.key, output_value->id, false, (*caller_graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "CovariantPointerReturnPreservesNullBeforeSecondaryBaseAdjustment",
        "A covariant-return thunk converts a derived pointer to a secondary-base view. The raw Low P-code tests "
        "the pointer for zero, adjusts only the non-null path by +0x10, merges both paths, and lets the caller read "
        "the base field at +0x08.",
        report_functions, model,
        {"The thunk's implementation return is matched to its own callsite and the caller's field read is based on "
         "the thunk's returned RAX value.",
         "The caller's return query retains two guarded alternatives: the unchanged implementation result for null "
         "and the +0x10 COPY result only for the non-null arm.",
         "The secondary-base view carries a +0x10 byte displacement under a typed non-null guard."},
        {"A may-strength view can remain when interprocedural target coverage is open."},
        {"The null alternative is not adjusted by +0x10.",
         "The computed return pointer is not ExactBits with the derived pointer.",
         "The caller's Base-relative +0x08 access is not rebased as a complete-object +0x18 declaration."},
        {}, traversal_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const recode::observability::telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.pointer_adjustment_reverse_requirement_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "A returned pointer's later consumer use must explain its reverse constraint over the +0x10 adjustment.";
}

/// Verifies two vbptr/vbtable routes resolve to one shared virtual-base address without equating the intermediate
/// left and right base views, then dispatches through the shared base's image-backed vptr to a method that reads its
/// field. Exact signed displacements and function pointers come from installed image facts, not source declarations.
/// Proves the source Low P-code and signed table bytes independently before classifying the shared virtual base.
/// The raw checks prevent a plausible semantic layout from masking an incorrect pointer chain or unsigned delta.
TEST(ClassRecoveryDispatchIntegration, ResolvesTwoVbtableRoutesToOneVirtualBaseView) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0xd30000U;
    constexpr std::uint64_t object_address = 0x820000U;
    constexpr std::uint64_t left_vbtable = 0x860000U;
    constexpr std::uint64_t right_vbtable = 0x860100U;
    constexpr std::uint64_t virtual_base_vtable = 0x860200U;
    constexpr std::uint64_t virtual_base_method_entry = 0xd31000U;
    constexpr std::int32_t left_vbase_delta = 0x38;
    constexpr std::int32_t right_vbase_delta = -0x18;
    constexpr std::uint64_t right_base_offset = 0x50U;
    const std::string function_name{"vbtable_diamond_shared_virtual_base"};

    const auto complete_pointer = storage("unique", entry + 0x100U, 8U);
    const auto parent_marker = storage("unique", entry + 0x108U, 4U);
    const auto left_vbptr_slot = storage("unique", entry + 0x110U, 8U);
    const auto left_vbptr = storage("unique", entry + 0x118U, 8U);
    const auto left_entry_address = storage("unique", entry + 0x120U, 8U);
    const auto left_delta32 = storage("unique", entry + 0x128U, 4U);
    const auto left_delta64 = storage("unique", entry + 0x130U, 8U);
    const auto left_vbase = storage("unique", entry + 0x138U, 8U);
    const auto left_field_address = storage("unique", entry + 0x140U, 8U);
    const auto left_field_value = storage("unique", entry + 0x148U, 4U);
    const auto right_base = storage("unique", entry + 0x150U, 8U);
    const auto right_marker = storage("unique", entry + 0x158U, 4U);
    const auto right_vbptr_slot = storage("unique", entry + 0x160U, 8U);
    const auto right_vbptr = storage("unique", entry + 0x168U, 8U);
    const auto right_entry_address = storage("unique", entry + 0x170U, 8U);
    const auto right_delta32 = storage("unique", entry + 0x178U, 4U);
    const auto right_delta64 = storage("unique", entry + 0x180U, 8U);
    const auto right_vbase = storage("unique", entry + 0x188U, 8U);
    const auto right_field_address = storage("unique", entry + 0x190U, 8U);
    const auto virtual_base_vptr = storage("unique", entry + 0x198U, 8U);
    const auto virtual_base_slot_address = storage("unique", entry + 0x1a0U, 8U);
    const auto virtual_base_method = storage("unique", entry + 0x1a8U, 8U);
    const auto virtual_base_method_receiver = storage("register", 0x08U, 8U);
    const auto written_value = storage("const", 0x777U, 4U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, complete_pointer, {storage("const", object_address, 8U)}),
            operation(PcodeOpcode::load, parent_marker, {storage("const", 1U, 8U), complete_pointer},
                      memory_space("ram")),
            operation(PcodeOpcode::int_add, left_vbptr_slot,
                      {complete_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, left_vbptr,
                      {storage("const", 1U, 8U), left_vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, left_entry_address,
                      {left_vbptr, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, left_delta32,
                      {storage("const", 1U, 8U), left_entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, left_delta64, {left_delta32}),
            operation(PcodeOpcode::int_add, left_vbase, {left_vbptr_slot, left_delta64}),
            operation(PcodeOpcode::int_add, left_field_address,
                      {left_vbase, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, left_field_value,
                      {storage("const", 1U, 8U), left_field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, right_base,
                      {complete_pointer, storage("const", right_base_offset, 8U)}),
            operation(PcodeOpcode::load, right_marker, {storage("const", 1U, 8U), right_base},
                      memory_space("ram")),
            operation(PcodeOpcode::int_add, right_vbptr_slot,
                      {right_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, right_vbptr,
                      {storage("const", 1U, 8U), right_vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, right_entry_address,
                      {right_vbptr, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, right_delta32,
                      {storage("const", 1U, 8U), right_entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, right_delta64, {right_delta32}),
            operation(PcodeOpcode::int_add, right_vbase, {right_vbptr_slot, right_delta64}),
            operation(PcodeOpcode::int_add, right_field_address,
                      {right_vbase, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), right_field_address, written_value}, memory_space("ram")),
            operation(PcodeOpcode::int_add, virtual_base_slot_address,
                      {left_vbase, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, virtual_base_vptr,
                      {storage("const", 1U, 8U), virtual_base_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, virtual_base_slot_address,
                      {virtual_base_vptr, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, virtual_base_method,
                      {storage("const", 1U, 8U), virtual_base_slot_address}, memory_space("ram")),
            // CALLIND carries its target explicitly; the receiver follows the ABI in RCX at the call boundary.
            operation(PcodeOpcode::copy, virtual_base_method_receiver, {left_vbase}),
            operation(PcodeOpcode::call_ind, std::nullopt, {virtual_base_method}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    input.calling_convention_profile = profile;

    // The indirect target is installed separately as a real method body so receiver binding is checked by Global DFG.
    const std::string method_name{"virtual_base_shared_value"};
    const auto method_field_address = storage("unique", virtual_base_method_entry + 0x100U, 8U);
    const auto method_field_value = storage("unique", virtual_base_method_entry + 0x108U, 4U);
    auto virtual_base_method_input = function_input(method_name, "ram", virtual_base_method_entry, {
        instruction(method_name, Address{AddressSpaceId{"ram"}, virtual_base_method_entry}, {
            operation(PcodeOpcode::int_add, method_field_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, method_field_value,
                      {storage("const", 1U, 8U), method_field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {method_field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    virtual_base_method_input.calling_convention_profile = profile;
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto virtual_base_method_graph = global_dfg->build_function(virtual_base_method_input);
    ASSERT_TRUE(virtual_base_method_graph) << virtual_base_method_graph.error().message;

    // The byte table carries signed i32 offsets at each ABI vbptr index; no source-layout metadata is installed.
    std::vector<std::uint8_t> table_bytes(0x108U, 0U);
    table_bytes[4U] = static_cast<std::uint8_t>(left_vbase_delta);
    const auto encoded_right_vbase_delta = static_cast<std::uint32_t>(right_vbase_delta);
    for (std::uint32_t byte_index = 0; byte_index < sizeof(right_vbase_delta); ++byte_index)
        table_bytes[0x104U + byte_index] = static_cast<std::uint8_t>(encoded_right_vbase_delta >> (byte_index * 8U));
    // Keep the data-only mutated +0x80 route inside the same installed object-image extent.
    std::vector<std::uint8_t> object_bytes(0x90U, 0U);
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_address}, object_bytes,
                                   true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, left_vbtable}, table_bytes,
                                   true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, virtual_base_vtable},
                                   std::vector<std::uint8_t>(8U, 0U), true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, object_address + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, left_vbtable}, 0,
         GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + right_base_offset + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, right_vbtable}, 0,
         GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + 0x40U}, 8U,
         Address{AddressSpaceId{"ram"}, virtual_base_vtable}, 0,
         GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, virtual_base_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, virtual_base_method_entry}, 0,
         GlobalDfgRelocationKind::absolute},
    };
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    // Validate the loader-provided bytes and relocations directly through Global DFG before asking semantic recovery
    // to interpret the table-driven pointer arithmetic as a shared virtual-base view.
    const auto read_vbtable_entry = [&](std::uint64_t address) {
        return global_dfg->read_machine_data(
            Address{AddressSpaceId{"ram"}, address}, 4U, GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    };
    const auto left_entry_bytes = read_vbtable_entry(left_vbtable + 4U);
    const auto right_entry_bytes = read_vbtable_entry(right_vbtable + 4U);
    const auto object_vbptr_bytes = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, object_address + 0x08U}, 8U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    const auto virtual_method_slot_bytes = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, virtual_base_vtable}, 8U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    ASSERT_TRUE(left_entry_bytes) << left_entry_bytes.error().message;
    ASSERT_TRUE(right_entry_bytes) << right_entry_bytes.error().message;
    ASSERT_TRUE(object_vbptr_bytes) << object_vbptr_bytes.error().message;
    ASSERT_TRUE(virtual_method_slot_bytes) << virtual_method_slot_bytes.error().message;
    ASSERT_TRUE(left_entry_bytes->complete);
    ASSERT_TRUE(right_entry_bytes->complete);
    ASSERT_TRUE(object_vbptr_bytes->complete);
    ASSERT_TRUE(virtual_method_slot_bytes->complete);
    ASSERT_EQ(left_entry_bytes->chunks.size(), 1U);
    ASSERT_EQ(right_entry_bytes->chunks.size(), 1U);
    ASSERT_EQ(object_vbptr_bytes->chunks.size(), 1U);
    ASSERT_EQ(virtual_method_slot_bytes->chunks.size(), 1U);
    EXPECT_EQ(left_entry_bytes->chunks.front().bytes, (std::vector<std::uint8_t>{0x38U, 0x00U, 0x00U, 0x00U}));
    EXPECT_EQ(right_entry_bytes->chunks.front().bytes, (std::vector<std::uint8_t>{0xe8U, 0xffU, 0xffU, 0xffU}))
        << "The second route carries the exact little-endian two's-complement encoding of -0x18.";
    ASSERT_TRUE(left_entry_bytes->chunks.front().memory_big_endian.has_value());
    EXPECT_FALSE(*left_entry_bytes->chunks.front().memory_big_endian);
    ASSERT_EQ(object_vbptr_bytes->relocations.size(), 1U);
    ASSERT_TRUE(object_vbptr_bytes->relocations.front().target.has_value());
    EXPECT_EQ(object_vbptr_bytes->relocations.front().place,
              (Address{AddressSpaceId{"ram"}, object_address + 0x08U}));
    EXPECT_EQ(*object_vbptr_bytes->relocations.front().target, (Address{AddressSpaceId{"ram"}, left_vbtable}));
    ASSERT_EQ(virtual_method_slot_bytes->relocations.size(), 1U);
    ASSERT_TRUE(virtual_method_slot_bytes->relocations.front().target.has_value());
    EXPECT_EQ(virtual_method_slot_bytes->relocations.front().place,
              (Address{AddressSpaceId{"ram"}, virtual_base_vtable}));
    EXPECT_EQ(*virtual_method_slot_bytes->relocations.front().target,
              (Address{AddressSpaceId{"ram"}, virtual_base_method_entry}));

    const auto operation_at = [&](std::uint32_t ordinal) {
        return std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.instruction_address == Address{AddressSpaceId{"ram"}, entry} &&
                   candidate.pcode_ordinal == ordinal;
        });
    };
    const auto left_delta_load = operation_at(5U);
    const auto left_sign_extend = operation_at(6U);
    const auto left_virtual_base_add = operation_at(7U);
    const auto right_delta_load = operation_at(15U);
    const auto right_sign_extend = operation_at(16U);
    const auto right_virtual_base_add = operation_at(17U);
    const auto virtual_base_vptr_address = operation_at(20U);
    const auto virtual_base_vptr_load = operation_at(21U);
    const auto virtual_method_slot_address = operation_at(22U);
    const auto virtual_method_slot_load = operation_at(23U);
    const auto virtual_method_call = operation_at(25U);
    ASSERT_NE(left_delta_load, (*graph)->operations.end());
    ASSERT_NE(left_sign_extend, (*graph)->operations.end());
    ASSERT_NE(left_virtual_base_add, (*graph)->operations.end());
    ASSERT_NE(right_delta_load, (*graph)->operations.end());
    ASSERT_NE(right_sign_extend, (*graph)->operations.end());
    ASSERT_NE(right_virtual_base_add, (*graph)->operations.end());
    ASSERT_NE(virtual_base_vptr_address, (*graph)->operations.end());
    ASSERT_NE(virtual_base_vptr_load, (*graph)->operations.end());
    ASSERT_NE(virtual_method_slot_address, (*graph)->operations.end());
    ASSERT_NE(virtual_method_slot_load, (*graph)->operations.end());
    ASSERT_NE(virtual_method_call, (*graph)->operations.end());
    EXPECT_EQ(left_delta_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(right_delta_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(left_sign_extend->low_pcode.opcode, PcodeOpcode::int_sext);
    EXPECT_EQ(right_sign_extend->low_pcode.opcode, PcodeOpcode::int_sext);
    EXPECT_EQ(left_virtual_base_add->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(right_virtual_base_add->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(virtual_base_vptr_address->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(virtual_base_vptr_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(virtual_method_slot_address->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(virtual_method_slot_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(virtual_method_call->low_pcode.opcode, PcodeOpcode::call_ind);
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U);
    EXPECT_EQ((*graph)->call_boundaries.front().operation, virtual_method_call->id);

    const auto access_for = [&](const GlobalDfgOperation& operation) {
        EXPECT_TRUE(operation.memory_access.has_value());
        return operation.memory_access
                   ? std::ranges::find((*graph)->memory_accesses, *operation.memory_access,
                                       &GlobalDfgMemoryAccess::id)
                   : (*graph)->memory_accesses.end();
    };
    const auto left_delta_access = access_for(*left_delta_load);
    const auto right_delta_access = access_for(*right_delta_load);
    ASSERT_NE(left_delta_access, (*graph)->memory_accesses.end());
    ASSERT_NE(right_delta_access, (*graph)->memory_accesses.end());
    EXPECT_EQ(left_delta_access->size_bytes, 4U);
    EXPECT_EQ(right_delta_access->size_bytes, 4U);
    EXPECT_FALSE(left_delta_access->is_write);
    EXPECT_FALSE(right_delta_access->is_write);

    const auto delta_value = [&](const StorageLocation& selected) {
        return std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected && candidate.defining_operation.has_value();
        });
    };
    const auto left_delta_value = delta_value(left_delta32);
    const auto left_extended_value = delta_value(left_delta64);
    const auto right_delta_value = delta_value(right_delta32);
    const auto right_extended_value = delta_value(right_delta64);
    const auto left_vbptr_value = delta_value(left_vbptr_slot);
    const auto right_vbptr_value = delta_value(right_vbptr_slot);
    const auto left_virtual_base_value = delta_value(left_vbase);
    const auto right_virtual_base_value = delta_value(right_vbase);
    const auto complete_pointer_machine_value = delta_value(complete_pointer);
    const auto right_base_machine_value = delta_value(right_base);
    const auto virtual_method_value = delta_value(virtual_base_method);
    ASSERT_NE(left_delta_value, (*graph)->values.end());
    ASSERT_NE(left_extended_value, (*graph)->values.end());
    ASSERT_NE(right_delta_value, (*graph)->values.end());
    ASSERT_NE(right_extended_value, (*graph)->values.end());
    ASSERT_NE(left_vbptr_value, (*graph)->values.end());
    ASSERT_NE(right_vbptr_value, (*graph)->values.end());
    ASSERT_NE(left_virtual_base_value, (*graph)->values.end());
    ASSERT_NE(right_virtual_base_value, (*graph)->values.end());
    ASSERT_NE(complete_pointer_machine_value, (*graph)->values.end());
    ASSERT_NE(right_base_machine_value, (*graph)->values.end());
    ASSERT_NE(virtual_method_value, (*graph)->values.end());
    ASSERT_TRUE(left_delta_value->storage.has_value());
    ASSERT_TRUE(left_extended_value->storage.has_value());
    ASSERT_TRUE(right_delta_value->storage.has_value());
    ASSERT_TRUE(right_extended_value->storage.has_value());
    EXPECT_EQ(left_delta_value->storage->size, 4U);
    EXPECT_EQ(left_extended_value->storage->size, 8U);
    EXPECT_EQ(right_delta_value->storage->size, 4U);
    EXPECT_EQ(right_extended_value->storage->size, 8U);
    EXPECT_EQ(left_delta_load->output, left_delta_value->id);
    EXPECT_EQ(right_delta_load->output, right_delta_value->id);
    EXPECT_EQ(left_sign_extend->inputs, (std::vector<GlobalDfgId>{left_delta_value->id}));
    EXPECT_EQ(right_sign_extend->inputs, (std::vector<GlobalDfgId>{right_delta_value->id}));
    EXPECT_EQ(left_sign_extend->output, left_extended_value->id);
    EXPECT_EQ(right_sign_extend->output, right_extended_value->id);
    EXPECT_EQ(left_virtual_base_add->output, left_virtual_base_value->id);
    EXPECT_EQ(right_virtual_base_add->output, right_virtual_base_value->id);
    EXPECT_EQ(left_virtual_base_add->inputs,
              (std::vector<GlobalDfgId>{left_vbptr_value->id, left_extended_value->id}));
    EXPECT_EQ(right_virtual_base_add->inputs,
              (std::vector<GlobalDfgId>{right_vbptr_value->id, right_extended_value->id}));
    EXPECT_EQ((*graph)->call_boundaries.front().target_value,
              std::optional<GlobalDfgId>{virtual_method_value->id});
    EXPECT_EQ(virtual_method_call->inputs, (std::vector<GlobalDfgId>{virtual_method_value->id}));
    const auto zero_constant = std::ranges::find_if((*graph)->values, [](const GlobalDfgValue& candidate) {
        return candidate.kind == GlobalDfgValueKind::constant && candidate.constant_value == 0U &&
               candidate.storage == StorageLocation{"const", 0U, 8U};
    });
    ASSERT_NE(zero_constant, (*graph)->values.end());
    ASSERT_TRUE(virtual_base_vptr_address->output.has_value());
    ASSERT_TRUE(virtual_base_vptr_load->output.has_value());
    ASSERT_TRUE(virtual_method_slot_address->output.has_value());
    // LOAD keeps its memory-space selector as input zero, so the address-producing value is the last operand.
    ASSERT_EQ(virtual_base_vptr_load->inputs.size(), 2U);
    EXPECT_EQ(virtual_base_vptr_load->inputs.back(), *virtual_base_vptr_address->output);
    EXPECT_EQ(virtual_base_vptr_address->inputs,
              (std::vector<GlobalDfgId>{left_virtual_base_value->id, zero_constant->id}));
    EXPECT_EQ(virtual_method_slot_address->inputs,
              (std::vector<GlobalDfgId>{*virtual_base_vptr_load->output,
                                        zero_constant->id}));
    ASSERT_EQ(virtual_method_slot_load->inputs.size(), 2U);
    EXPECT_EQ(virtual_method_slot_load->inputs.back(), *virtual_method_slot_address->output);
    EXPECT_EQ(virtual_method_slot_load->output, std::optional<GlobalDfgId>{virtual_method_value->id});
    ASSERT_TRUE(virtual_base_vptr_load->memory_access.has_value());
    const auto virtual_base_vptr_access = std::ranges::find(
        (*graph)->memory_accesses, *virtual_base_vptr_load->memory_access, &GlobalDfgMemoryAccess::id);
    ASSERT_NE(virtual_base_vptr_access, (*graph)->memory_accesses.end());
    EXPECT_EQ(virtual_base_vptr_access->size_bytes, 8U);
    EXPECT_FALSE(virtual_base_vptr_access->is_write);
    ASSERT_TRUE(virtual_method_slot_load->memory_access.has_value());
    const auto virtual_method_slot_access = std::ranges::find(
        (*graph)->memory_accesses, *virtual_method_slot_load->memory_access, &GlobalDfgMemoryAccess::id);
    ASSERT_NE(virtual_method_slot_access, (*graph)->memory_accesses.end());
    EXPECT_EQ(virtual_method_slot_access->size_bytes, 8U);
    EXPECT_FALSE(virtual_method_slot_access->is_write);

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "signed-vbtable-shared-virtual-base";
    machine_manifest.plan_case_id = "S2.8";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 5U},
            4U, false, 0x04, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 15U},
            4U, false, 0x04, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 9U},
            4U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 19U},
            4U, true, std::nullopt, std::nullopt, false, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{virtual_base_method_input.function.key,
                                   Address{AddressSpaceId{"ram"}, virtual_base_method_entry}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_machine_functions{
        {input.function.key, *graph}, {virtual_base_method_input.function.key, *virtual_base_method_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, raw_machine_functions));

    // Find the SSA definition for one fixture location so assertions address the canonical DFG value, not a label.
    const auto find_output = [&](const StorageLocation& selected) -> const GlobalDfgValue* {
        const auto value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected && candidate.defining_operation.has_value();
        });
        return value == (*graph)->values.end() ? nullptr : &*value;
    };
    const auto* left_vbase_value = find_output(left_vbase);
    const auto* right_vbase_value = find_output(right_vbase);
    ASSERT_NE(left_vbase_value, nullptr);
    ASSERT_NE(right_vbase_value, nullptr);
    const auto receiver_actual_value = std::ranges::find_if(
        (*graph)->values, [&](const GlobalDfgValue& value) {
            return value.storage == virtual_base_method_receiver && value.defining_operation.has_value();
        });
    ASSERT_NE(receiver_actual_value, (*graph)->values.end());
    const auto method_field_output = std::ranges::find_if(
        (**virtual_base_method_graph).values, [&](const GlobalDfgValue& value) {
            return value.storage == method_field_value && value.defining_operation.has_value();
        });
    ASSERT_NE(method_field_output, (**virtual_base_method_graph).values.end());
    const auto* method_field = &*method_field_output;
    const auto model_result = service->build(*global_dfg, "vbtable-diamond-shared-virtual-base-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    machine_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{virtual_base_method_input.function.key,
                                   Address{AddressSpaceId{"ram"}, virtual_base_method_entry}, 1U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    machine_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, left_virtual_base_value->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, right_virtual_base_value->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::must, true},
        FixtureExpectedRelation{
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, complete_pointer_machine_value->id},
            FixtureNodeAnchor{input.function.key, SemanticNodeKind::value, right_base_machine_value->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not},
    };
    machine_manifest.frontiers = {
        FixtureExpectedFrontier{"call_target_residual_unknown", input.function.key},
    };
    verify_fixture_semantic_manifest(machine_manifest, model, raw_machine_functions);

    const auto left_vbase_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, left_vbase_value->id);
    const auto right_vbase_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, right_vbase_value->id);
    const auto receiver_actual_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, receiver_actual_value->id);
    const auto method_field_occurrence = dispatch_model_occurrence(
        model, virtual_base_method_input.function.key, SemanticNodeKind::value, method_field->id);
    ASSERT_TRUE(left_vbase_occurrence);
    ASSERT_TRUE(right_vbase_occurrence);
    ASSERT_TRUE(receiver_actual_occurrence);
    ASSERT_TRUE(method_field_occurrence);
    const auto indirect_call_operation = std::ranges::find_if(
        (*graph)->operations, [](const GlobalDfgOperation& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::call_ind;
        });
    ASSERT_NE(indirect_call_operation, (*graph)->operations.end());
    const auto indirect_call_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, indirect_call_operation->id);
    ASSERT_TRUE(indirect_call_occurrence);
    const auto indirect_target = std::ranges::find_if(
        model.indirect_call_targets, [&](const SemanticIndirectCallTargetFact& candidate) {
            return candidate.call_occurrence == *indirect_call_occurrence;
        });
    ASSERT_NE(indirect_target, model.indirect_call_targets.end());
    EXPECT_TRUE(indirect_target->expression_resolution_complete);
    EXPECT_TRUE(indirect_target->residual_unknown)
        << "The read-only slot supplies a concrete candidate, while runtime mutation and unmodeled alternatives stay open.";
    EXPECT_TRUE(std::ranges::find(indirect_target->candidate_entries,
                                  Address{AddressSpaceId{"ram"}, virtual_base_method_entry}) !=
                indirect_target->candidate_entries.end())
        << "The virtual-base receiver must resolve through its vbtable-adjusted address, vptr, and table slot.";
    const auto method_receiver = std::ranges::find_if(
        (**virtual_base_method_graph).values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == StorageLocation{"register", 0x08U, 8U};
        });
    ASSERT_NE(method_receiver, (**virtual_base_method_graph).values.end());
    const auto method_receiver_occurrence = dispatch_model_occurrence(
        model, virtual_base_method_input.function.key, SemanticNodeKind::value, method_receiver->id);
    ASSERT_TRUE(method_receiver_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.source_occurrence == *receiver_actual_occurrence &&
               relation.destination_occurrence == *method_receiver_occurrence &&
               relation.boundary_occurrence == indirect_call_occurrence;
    })) << "The indirect call must bind the RCX SSA value to the method receiver entry.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *left_vbase_occurrence &&
               relation.destination_occurrence == *receiver_actual_occurrence;
    })) << "The RCX call argument must be copied from the exact table-resolved virtual-base pointer.";
    const auto method_load_occurrence = dispatch_model_occurrence(
        model, virtual_base_method_input.function.key, SemanticNodeKind::operation,
        *method_field->defining_operation);
    ASSERT_TRUE(method_load_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *method_load_occurrence && field.byte_offset == 0x08 &&
               field.access_width_bytes == 4U && !field.is_write;
    })) << "The method's virtual-base field read stays relative to the matched receiver entry.";
    // Resolve an occurrence to its object interpretation while keeping missing group membership observable.
    const auto object_group_for = [&](std::uint32_t occurrence) {
        return std::ranges::find_if(model.object_groups, [&](const SemanticObjectGroup& group) {
            return std::ranges::find(group.root_occurrences, occurrence) != group.root_occurrences.end();
        });
    };
    const auto left_group = object_group_for(*left_vbase_occurrence);
    const auto right_group = object_group_for(*right_vbase_occurrence);
    ASSERT_NE(left_group, model.object_groups.end());
    ASSERT_NE(right_group, model.object_groups.end());
    EXPECT_EQ(left_group->id, right_group->id)
        << "Both independently computed pointers must designate the one table-resolved virtual-base address.";
    const auto complete_address_root = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == object_address;
    });
    ASSERT_NE(complete_address_root, (*graph)->values.end());
    const auto complete_address_root_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_address_root->id);
    ASSERT_TRUE(complete_address_root_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *complete_address_root_occurrence &&
               relation.destination_occurrence == *left_vbase_occurrence &&
               relation.byte_displacement == std::optional<std::int64_t>{0x40};
    })) << "The left vbptr slot at +0x08 plus signed table delta +0x38 resolves to complete +0x40.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *left_vbase_occurrence &&
                 relation.destination_occurrence == *right_vbase_occurrence) ||
                (relation.source_occurrence == *right_vbase_occurrence &&
                 relation.destination_occurrence == *left_vbase_occurrence));
    })) << "The exact equal-address proof must be visible as a same-object relation.";
    // SameObject must cite the table-entry LOADs that produced both signed adjustments, not only the pointer endpoints.
    const auto* left_table_delta_value = find_output(left_delta32);
    const auto* right_table_delta_value = find_output(right_delta32);
    ASSERT_NE(left_table_delta_value, nullptr);
    ASSERT_NE(right_table_delta_value, nullptr);
    ASSERT_TRUE(left_table_delta_value->defining_operation);
    ASSERT_TRUE(right_table_delta_value->defining_operation);
    const auto left_table_load_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, *left_table_delta_value->defining_operation);
    const auto right_table_load_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, *right_table_delta_value->defining_operation);
    ASSERT_TRUE(left_table_load_occurrence);
    ASSERT_TRUE(right_table_load_occurrence);
    const auto shared_virtual_base_relation = std::ranges::find_if(
        model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::same_object &&
                   ((relation.source_occurrence == *left_vbase_occurrence &&
                     relation.destination_occurrence == *right_vbase_occurrence) ||
                    (relation.source_occurrence == *right_vbase_occurrence &&
                     relation.destination_occurrence == *left_vbase_occurrence));
        });
    ASSERT_NE(shared_virtual_base_relation, model.relations.end());
    EXPECT_NE(std::ranges::find(shared_virtual_base_relation->support_occurrences, *left_table_load_occurrence),
              shared_virtual_base_relation->support_occurrences.end());
    EXPECT_NE(std::ranges::find(shared_virtual_base_relation->support_occurrences, *right_table_load_occurrence),
              shared_virtual_base_relation->support_occurrences.end());
    const auto* complete_pointer_value = find_output(complete_pointer);
    const auto* right_base_value = find_output(right_base);
    ASSERT_NE(complete_pointer_value, nullptr);
    ASSERT_NE(right_base_value, nullptr);
    const auto complete_pointer_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_pointer_value->id);
    const auto right_base_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, right_base_value->id);
    ASSERT_TRUE(complete_pointer_occurrence);
    ASSERT_TRUE(complete_address_root_occurrence);
    ASSERT_TRUE(right_base_occurrence);
    const auto complete_group = object_group_for(*complete_pointer_occurrence);
    const auto right_base_group = object_group_for(*right_base_occurrence);
    ASSERT_NE(complete_group, model.object_groups.end());
    ASSERT_NE(right_base_group, model.object_groups.end());
    EXPECT_NE(complete_group->id, right_base_group->id)
        << "The secondary right-base view must remain a distinct pointer view from the complete object.";
    EXPECT_NE(right_base_group->id, left_group->id)
        << "Neither intermediate base view is the shared virtual-base subobject.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject && relation.byte_displacement == right_base_offset &&
               relation.source_occurrence == *complete_pointer_occurrence &&
               relation.destination_occurrence == *right_base_occurrence;
    })) << "The right base must keep its independent +0x50 complete-object displacement.";
    const auto right_virtual_base_relation = std::ranges::find_if(
        model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::subobject &&
                   relation.source_occurrence == *complete_address_root_occurrence &&
                   relation.destination_occurrence == *right_vbase_occurrence;
        });
    ASSERT_NE(right_virtual_base_relation, model.relations.end())
        << "The table-derived right route must resolve from complete object address occurrence "
        << *complete_address_root_occurrence << " to virtual-base occurrence " << *right_vbase_occurrence << '.';
    EXPECT_EQ(right_virtual_base_relation->byte_displacement, std::optional<std::int64_t>{0x40});
    EXPECT_EQ(right_virtual_base_relation->transformation, SemanticTransformationKind::address_calculation);
    EXPECT_EQ(right_virtual_base_relation->strength, SemanticEvidenceStrength::must);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *right_base_occurrence &&
                 relation.destination_occurrence == *right_vbase_occurrence) ||
                (relation.source_occurrence == *right_vbase_occurrence &&
                 relation.destination_occurrence == *right_base_occurrence));
    })) << "The secondary-base pointer and virtual-base pointer remain distinct views despite the address route.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *complete_pointer_occurrence &&
                 relation.destination_occurrence == *right_base_occurrence) ||
                (relation.source_occurrence == *right_base_occurrence &&
                 relation.destination_occurrence == *complete_pointer_occurrence) ||
                (relation.source_occurrence == *right_base_occurrence &&
                 relation.destination_occurrence == *left_vbase_occurrence) ||
                (relation.source_occurrence == *left_vbase_occurrence &&
                 relation.destination_occurrence == *right_base_occurrence));
    })) << "Byte-relative base and virtual-base views are not bit-identical objects.";

    // Map an output definition back to its memory observation for exact owner/offset/width assertions.
    std::deque<SemanticFieldObservation> retained_left_field_rows;
    const auto find_field = [&](const StorageLocation& output) -> const SemanticFieldObservation* {
        const auto* value = find_output(output);
        if (!value)
            return nullptr;
        const auto operation_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, *value->defining_operation);
        if (!operation_occurrence)
            return nullptr;
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence == *operation_occurrence;
        });
        if (field == model.fields.end())
            return nullptr;
        retained_left_field_rows.push_back(*field);
        return &retained_left_field_rows.back();
    };
    const auto* left_field = find_field(left_field_value);
    ASSERT_NE(left_field, nullptr);
    EXPECT_EQ(left_field->byte_offset, 0x08);
    EXPECT_EQ(left_field->access_width_bytes, 4U);
    EXPECT_FALSE(left_field->is_write);
    const auto written_constant = std::ranges::find_if((*graph)->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == 0x777U;
    });
    ASSERT_NE(written_constant, (*graph)->values.end());
    const auto right_store = std::ranges::find_if((*graph)->memory_accesses, [&](const auto& access) {
        return access.is_write && access.size_bytes == 4U &&
               access.content_value == std::optional<GlobalDfgId>{written_constant->id};
    });
    ASSERT_NE(right_store, (*graph)->memory_accesses.end());
    const auto right_store_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, right_store->operation);
    ASSERT_TRUE(right_store_occurrence);
    const auto right_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
        return candidate.operation_occurrence == *right_store_occurrence;
    });
    ASSERT_NE(right_field, model.fields.end());
    EXPECT_EQ(right_field->byte_offset, 0x08);
    EXPECT_EQ(right_field->access_width_bytes, 4U);
    EXPECT_TRUE(right_field->is_write);
    EXPECT_EQ(left_field->owner_group, right_field->owner_group)
        << "The left-side read and right-side write must aggregate on the shared virtual-base view.";

    EXPECT_GE(model.machine_data_reads.size(), 6U)
        << "The vbase vptr and virtual-slot relocations add two exact reads to the four vbptr/vbtable reads.";
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const auto& read) {
        return read.address.offset == object_address + 0x08U && read.width_bytes == 8U && read.read_only &&
               read.relocation_kind == GlobalDfgRelocationKind::absolute &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const auto& read) {
        return read.address.offset == object_address + right_base_offset + 0x08U &&
               read.width_bytes == 8U && read.read_only &&
               read.relocation_kind == GlobalDfgRelocationKind::absolute &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const auto& read) {
        return read.address.offset == object_address + 0x40U && read.width_bytes == 8U && read.read_only &&
               read.relocation_kind == GlobalDfgRelocationKind::absolute &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The virtual method's receiver vptr is read at the shared virtual-base address.";
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const auto& read) {
        return read.address.offset == virtual_base_vtable && read.width_bytes == 8U && read.read_only &&
               read.relocation_kind == GlobalDfgRelocationKind::absolute &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The function target is loaded from the virtual-base vtable slot, not from an object field.";
    for (const auto expected_table_read : {left_vbtable + 4U, right_vbtable + 4U}) {
        EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const auto& read) {
            return read.address.offset == expected_table_read && read.width_bytes == 4U &&
                   read.mapped_byte_count == 4U && read.read_only &&
                   read.resolution == SemanticMachineDataReadResolution::read_only_bytes;
        }));
    }
    // Exact image entries and address arithmetic should leave no unresolved generic-address frontier.
    EXPECT_FALSE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "opaque_address_root";
    })) << "Successful vbtable evaluation must remove the opaque-root frontier for both field accesses.";

    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {input.function.key, left_vbase_value->id, false, (*graph)->graph_version},
        {input.function.key, right_vbase_value->id, false, (*graph)->graph_version},
        {virtual_base_method_input.function.key, method_field->id, false,
         (**virtual_base_method_graph).graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {input, *graph,
         "struct fx_VirtualBase { virtual unsigned int get_shared_value(void); unsigned int shared_value; };\n"
         "struct fx_Left : virtual fx_VirtualBase { unsigned long long left_value; };\n"
         "struct fx_Right : virtual fx_VirtualBase { unsigned long long right_value; };\n"
         "struct fx_Diamond : fx_Left, fx_Right { unsigned int tail; };\n"
         "void inspect_diamond(void) {\n"
         "    fx_Diamond *complete = (fx_Diamond *)0x820000;\n"
         "    // The left and right signed vbtable routes converge on one virtual base at complete+0x40.\n"
         "    fx_VirtualBase *from_left = (fx_VirtualBase *)((char *)complete + 0x08 + 0x38);\n"
         "    fx_VirtualBase *from_right = (fx_VirtualBase *)((char *)complete + 0x50 + 0x08 - 0x18);\n"
         "    unsigned int read_value = from_left->get_shared_value();\n"
         "    from_right->shared_value = 0x777;\n"
         "}\n",
         machine_data_regions, machine_data_relocations},
        {virtual_base_method_input, *virtual_base_method_graph,
         "unsigned int fx_VirtualBase::get_shared_value(void) {\n"
         "    return ((fx_VirtualBase *)this)->shared_value;\n"
         "}\n",
         machine_data_regions, machine_data_relocations},
    };
    verify_semantic_reports(
        *global_dfg, "VbtableRoutesResolveOneSharedVirtualBase",
        "A virtual-inheritance diamond has two distinct base views whose vbptr/vbtable routes resolve to one shared "
         "virtual-base address. A virtual call then follows that resolved object's vptr and read-only table slot to a "
         "method that reads the shared field; source sketches are explanatory oracles only.",
        report_functions, model,
        {"The left route reads signed displacement +0x38 from its vbptr slot at complete+0x08, reaching complete+0x40.",
         "The right route sign-extends signed displacement -0x18 from its vbptr slot at complete+0x58, also reaching "
         "complete+0x40, then writes the same four-byte virtual-base field at +0x08.",
         "Both computed virtual-base roots resolve to one object group and retain exact table-byte provenance.",
         "A CALLIND through the shared base's vptr resolves the method slot, binds that exact receiver, and records the "
         "method's four-byte field read at virtual-base-relative +0x08."},
        {"Each object vbptr resolves through its exact absolute relocation; each displacement comes from the "
         "corresponding read-only vbtable bytes, including the right table's little-endian E8 FF FF FF entry."},
         {"The left and right intermediate base views are not asserted to be the same object.",
          "The table-loaded address calculation is not ExactBits identity.",
          "The vtable slot and receiver field remain separate memory objects even though the vptr routes to code."},
        {}, traversal_origins,
        {"The canonical Low P-code includes two LOADs per route before the field access: one for the vbptr-backed "
         "table pointer and one for the signed vbtable entry.",
         "The image report shows both absolute vbptr relocations and exact little-endian bytes at vbtable offsets "
          "+0x04 and +0x104; the latter encodes -0x18."});

    // Replacing only one signed table entry changes the data-derived virtual-base identity without rebuilding code.
    auto mutated_table_bytes = table_bytes;
    constexpr std::int32_t mutated_right_vbase_delta = 0x28;
    const auto encoded_mutated_right_vbase_delta = static_cast<std::uint32_t>(mutated_right_vbase_delta);
    for (std::uint32_t byte_index = 0; byte_index < sizeof(mutated_right_vbase_delta); ++byte_index)
        mutated_table_bytes[0x104U + byte_index] =
            static_cast<std::uint8_t>(encoded_mutated_right_vbase_delta >> (byte_index * 8U));
    const std::vector<GlobalDfgMachineDataRegion> mutated_machine_data_regions{
        machine_data_regions.front(),
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, left_vbtable}, mutated_table_bytes,
                                   true, false, false},
        machine_data_regions.back()};
    const auto mutated_image_revision = global_dfg->replace_machine_data(
        mutated_machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(mutated_image_revision) << mutated_image_revision.error().message;
    const auto mutated_model_result = service->build(*global_dfg, "vbtable-diamond-table-mutated-v1");
    ASSERT_TRUE(mutated_model_result) << mutated_model_result.error().message;
    const auto& mutated_model = **mutated_model_result;
    EXPECT_EQ(mutated_model.machine_data_snapshot_version, *mutated_image_revision);
    const auto mutated_left_occurrence = dispatch_model_occurrence(
        mutated_model, input.function.key, SemanticNodeKind::value, left_vbase_value->id);
    const auto mutated_right_occurrence = dispatch_model_occurrence(
        mutated_model, input.function.key, SemanticNodeKind::value, right_vbase_value->id);
    ASSERT_TRUE(mutated_left_occurrence);
    ASSERT_TRUE(mutated_right_occurrence);
    // Resolve roots against the new generation, not the still-live original object-group indexes.
    const auto mutated_object_group_for = [&](std::uint32_t occurrence) {
        return std::ranges::find_if(mutated_model.object_groups, [&](const SemanticObjectGroup& group) {
            return std::ranges::find(group.root_occurrences, occurrence) != group.root_occurrences.end();
        });
    };
    const auto mutated_left_group = mutated_object_group_for(*mutated_left_occurrence);
    const auto mutated_right_group = mutated_object_group_for(*mutated_right_occurrence);
    ASSERT_NE(mutated_left_group, mutated_model.object_groups.end());
    ASSERT_NE(mutated_right_group, mutated_model.object_groups.end());
    EXPECT_NE(mutated_left_group->id, mutated_right_group->id)
        << "The unchanged Low P-code must stop proving one shared virtual-base address after a table-only edit.";
    const auto mutated_left_field = std::ranges::find_if(
        mutated_model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence == left_field->operation_occurrence;
        });
    const auto mutated_right_field = std::ranges::find_if(
        mutated_model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence == right_field->operation_occurrence;
        });
    ASSERT_NE(mutated_left_field, mutated_model.fields.end());
    ASSERT_NE(mutated_right_field, mutated_model.fields.end());
    EXPECT_NE(mutated_left_field->owner_group, mutated_right_field->owner_group)
        << "Field observations must follow the table-derived addresses instead of stale shared-base evidence.";
    EXPECT_FALSE(std::ranges::any_of(mutated_model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *mutated_left_occurrence &&
                 relation.destination_occurrence == *mutated_right_occurrence) ||
                (relation.source_occurrence == *mutated_right_occurrence &&
                 relation.destination_occurrence == *mutated_left_occurrence));
    })) << "The new generation must retract the old equal-address proof.";
    EXPECT_EQ(left_group->id, right_group->id)
        << "The previously published model remains immutable after the underlying image revision changes.";

    const std::vector<SemanticReportFunction> mutated_report_functions{
        {input, *graph,
         "struct fx_VirtualBase { virtual unsigned int get_shared_value(void); unsigned int shared_value; };\n"
         "struct fx_Left : virtual fx_VirtualBase { unsigned long long left_value; };\n"
         "struct fx_Right : virtual fx_VirtualBase { unsigned long long right_value; };\n"
         "struct fx_Diamond : fx_Left, fx_Right { unsigned int tail; };\n"
         "void inspect_diamond_after_table_edit(void) {\n"
         "    fx_Diamond *complete = (fx_Diamond *)0x820000;\n"
         "    fx_VirtualBase *from_left = (fx_VirtualBase *)((char *)complete + 0x08 + 0x38);\n"
         "    fx_VirtualBase *from_right = (fx_VirtualBase *)((char *)complete + 0x58 + 0x28);\n"
         "    unsigned int read_value = from_left->get_shared_value();\n"
         "    from_right->shared_value = 0x777;\n"
         "}\n",
         mutated_machine_data_regions, machine_data_relocations},
        {virtual_base_method_input, *virtual_base_method_graph,
         "unsigned int fx_VirtualBase::get_shared_value(void) {\n"
         "    return ((fx_VirtualBase *)this)->shared_value;\n"
         "}\n",
         machine_data_regions, machine_data_relocations},
    };
    verify_semantic_reports(
        *global_dfg, "VbtableDataMutationRetractsSharedVirtualBase",
        "The same function body and vbptr relocations are analyzed after only the right signed vbtable entry changes. "
        "The left route remains at complete+0x40, while the right route now resolves to complete+0x80.",
        mutated_report_functions, mutated_model,
        {"The left virtual-base pointer still resolves through signed table value +0x38 to complete+0x40.",
         "The right virtual-base pointer now resolves through signed table value +0x28 from its slot at +0x58 to "
         "complete+0x80.",
         "The read and write fields now belong to different object groups, with no SameObject relation between "
         "the virtual-base roots."},
        {"The only image-content mutation is the four-byte right table entry at vbtable+0x104."},
        {"The previous table generation's equal-address proof is not reused in the rebuilt model."},
        {}, traversal_origins,
        {"Both reports retain identical canonical Low P-code and CFG operation sequences; only the installed "
         "read-only image bytes differ."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
    const auto build_span = std::ranges::find(
        spans.spans(), "class_recovery.build", &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto relation_count = std::ranges::find(
        build_span->attributes, "class_recovery.table_backed_subobject_relation_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(relation_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(relation_count->value));
    EXPECT_EQ(std::get<std::int64_t>(relation_count->value), 2);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "table_backed_subobject_relation_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 2;
               });
    })) << "The build log should count accepted virtual-base relations without recording image bytes.";
}

/// Verifies the canonical positive-displacement virtual-diamond layout with the right-hand route analyzed first.
/// Both vbptrs and signed table entries come from image relocations and bytes; the reversed Low P-code route order
/// guards against accidentally relying on left-before-right discovery when joining the shared virtual-base view.
TEST(ClassRecoveryDispatchIntegration, ResolvesCanonicalPositiveVbtableRoutesInReverseOrder) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0xd32000U;
    constexpr std::uint64_t object_address = 0x880000U;
    constexpr std::uint64_t left_vbtable = 0x8a0000U;
    constexpr std::uint64_t right_vbtable = 0x8a0100U;
    constexpr std::int32_t left_vbase_delta = 0x38;
    constexpr std::int32_t right_vbase_delta = 0x20;
    const std::string function_name{"canonical_vbtable_diamond_right_route_first"};

    const auto complete_pointer = storage("unique", entry + 0x100U, 8U);
    const auto right_base = storage("unique", entry + 0x108U, 8U);
    const auto right_vbptr_slot = storage("unique", entry + 0x110U, 8U);
    const auto right_vbptr = storage("unique", entry + 0x118U, 8U);
    const auto right_entry_address = storage("unique", entry + 0x120U, 8U);
    const auto right_delta32 = storage("unique", entry + 0x128U, 4U);
    const auto right_delta64 = storage("unique", entry + 0x130U, 8U);
    const auto right_virtual_base = storage("unique", entry + 0x138U, 8U);
    const auto right_field_address = storage("unique", entry + 0x140U, 8U);
    const auto right_field_value = storage("unique", entry + 0x148U, 4U);
    const auto left_vbptr_slot = storage("unique", entry + 0x150U, 8U);
    const auto left_vbptr = storage("unique", entry + 0x158U, 8U);
    const auto left_entry_address = storage("unique", entry + 0x160U, 8U);
    const auto left_delta32 = storage("unique", entry + 0x168U, 4U);
    const auto left_delta64 = storage("unique", entry + 0x170U, 8U);
    const auto left_virtual_base = storage("unique", entry + 0x178U, 8U);
    const auto left_field_address = storage("unique", entry + 0x180U, 8U);
    const auto left_field_value = storage("unique", entry + 0x188U, 4U);

    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, complete_pointer, {storage("const", object_address, 8U)}),
            // The canonical right base starts at +0x18 and owns its vbptr at complete-object +0x20.
            operation(PcodeOpcode::int_add, right_base,
                      {complete_pointer, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::int_add, right_vbptr_slot,
                      {right_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, right_vbptr,
                      {storage("const", 1U, 8U), right_vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, right_entry_address,
                      {right_vbptr, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, right_delta32,
                      {storage("const", 1U, 8U), right_entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, right_delta64, {right_delta32}),
            operation(PcodeOpcode::int_add, right_virtual_base,
                      {right_vbptr_slot, right_delta64}),
            operation(PcodeOpcode::int_add, right_field_address,
                      {right_virtual_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, right_field_value,
                      {storage("const", 1U, 8U), right_field_address}, memory_space("ram")),
            // The left route is intentionally later in the stream but resolves to the same complete+0x40 address.
            operation(PcodeOpcode::int_add, left_vbptr_slot,
                      {complete_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, left_vbptr,
                      {storage("const", 1U, 8U), left_vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, left_entry_address,
                      {left_vbptr, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, left_delta32,
                      {storage("const", 1U, 8U), left_entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, left_delta64, {left_delta32}),
            operation(PcodeOpcode::int_add, left_virtual_base,
                      {left_vbptr_slot, left_delta64}),
            operation(PcodeOpcode::int_add, left_field_address,
                      {left_virtual_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, left_field_value,
                      {storage("const", 1U, 8U), left_field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    // Install only concrete bytes and relocations: the source names and the fixture declaration stay report-only.
    std::vector<std::uint8_t> left_table_bytes(8U, 0U);
    left_table_bytes[4U] = static_cast<std::uint8_t>(left_vbase_delta);
    std::vector<std::uint8_t> right_table_bytes(8U, 0U);
    right_table_bytes[4U] = static_cast<std::uint8_t>(right_vbase_delta);
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        {Address{AddressSpaceId{"ram"}, object_address}, std::vector<std::uint8_t>(0x50U, 0U),
         true, false, false},
        {Address{AddressSpaceId{"ram"}, left_vbtable}, left_table_bytes, true, false, false},
        {Address{AddressSpaceId{"ram"}, right_vbtable}, right_table_bytes, true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, object_address + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, left_vbtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + 0x20U}, 8U,
         Address{AddressSpaceId{"ram"}, right_vbtable}, 0, GlobalDfgRelocationKind::absolute}};
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    // The independent raw oracle pins signed table bytes, exact LOAD ordinals, and the two vbptr relocations.
    /// Reads one signed four-byte entry from the currently installed machine image.
    /// @param address Absolute RAM address of the entry's first byte.
    /// @return The bounded machine-data read result tied to this fixture's image revision.
    /// @pre The installed fixture image contains the complete four-byte entry at `address`.
    const auto read_table_entry = [&](std::uint64_t address) {
        return global_dfg->read_machine_data(
            Address{AddressSpaceId{"ram"}, address}, 4U, GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    };
    const auto left_entry_bytes = read_table_entry(left_vbtable + 4U);
    const auto right_entry_bytes = read_table_entry(right_vbtable + 4U);
    ASSERT_TRUE(left_entry_bytes) << left_entry_bytes.error().message;
    ASSERT_TRUE(right_entry_bytes) << right_entry_bytes.error().message;
    ASSERT_TRUE(left_entry_bytes->complete);
    ASSERT_TRUE(right_entry_bytes->complete);
    EXPECT_EQ(left_entry_bytes->chunks.front().bytes, (std::vector<std::uint8_t>{0x38U, 0x00U, 0x00U, 0x00U}));
    EXPECT_EQ(right_entry_bytes->chunks.front().bytes, (std::vector<std::uint8_t>{0x20U, 0x00U, 0x00U, 0x00U}));
    const auto right_slot_bytes = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, object_address + 0x20U}, 8U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    ASSERT_TRUE(right_slot_bytes) << right_slot_bytes.error().message;
    ASSERT_EQ(right_slot_bytes->relocations.size(), 1U);
    ASSERT_TRUE(right_slot_bytes->relocations.front().target.has_value());
    EXPECT_EQ(*right_slot_bytes->relocations.front().target, (Address{AddressSpaceId{"ram"}, right_vbtable}));

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "canonical-positive-vbtable-diamond-reversed-route-order";
    machine_manifest.abi_profile_id = (**profile_result).id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 5U},
            4U, false, 0x04, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 13U},
            4U, false, 0x04, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> machine_graphs{{input.function.key, *graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, machine_graphs));

    // Select stable SSA records so semantic assertions and report traversals refer to exact route outputs.
    /// Finds the output SSA value for one fixture storage location.
    /// @param selected Storage location assigned by the selected Low P-code operation.
    /// @return The matching output value, or null when the graph has no definition for that location.
    /// @pre `graph` is the successfully built graph for `input`.
    const auto find_output = [&](const StorageLocation& selected) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected && candidate.defining_operation.has_value();
        });
        return found == (*graph)->values.end() ? nullptr : &*found;
    };
    const auto* right_virtual_base_value = find_output(right_virtual_base);
    const auto* left_virtual_base_value = find_output(left_virtual_base);
    const auto* right_field_value_record = find_output(right_field_value);
    const auto* left_field_value_record = find_output(left_field_value);
    ASSERT_NE(right_virtual_base_value, nullptr);
    ASSERT_NE(left_virtual_base_value, nullptr);
    ASSERT_NE(right_field_value_record, nullptr);
    ASSERT_NE(left_field_value_record, nullptr);

    const auto model_result = service->build(*global_dfg, "canonical-vbtable-diamond-positive-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    const auto right_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, right_virtual_base_value->id);
    const auto left_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, left_virtual_base_value->id);
    ASSERT_TRUE(right_occurrence);
    ASSERT_TRUE(left_occurrence);
    /// Locates the object group whose root set contains one exact value occurrence.
    /// @param occurrence Semantic occurrence for one computed virtual-base pointer.
    /// @return The matching group iterator, or the end iterator when the occurrence has no object view.
    /// @pre `occurrence` is an occurrence ID from `model`.
    const auto group_for_occurrence = [&](std::uint32_t occurrence) {
        return std::ranges::find_if(model.object_groups, [&](const SemanticObjectGroup& group) {
            return std::ranges::find(group.root_occurrences, occurrence) != group.root_occurrences.end();
        });
    };
    const auto right_group = group_for_occurrence(*right_occurrence);
    const auto left_group = group_for_occurrence(*left_occurrence);
    ASSERT_NE(right_group, model.object_groups.end());
    ASSERT_NE(left_group, model.object_groups.end());
    EXPECT_EQ(right_group->id, left_group->id)
        << "The signed +0x20 and +0x38 table entries both resolve to complete-object +0x40.";
    const auto complete_address_root = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == object_address;
    });
    ASSERT_NE(complete_address_root, (*graph)->values.end());
    const auto complete_address_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_address_root->id);
    ASSERT_TRUE(complete_address_occurrence);
    for (const auto virtual_base_occurrence : {*right_occurrence, *left_occurrence}) {
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::subobject &&
                   relation.source_occurrence == *complete_address_occurrence &&
                   relation.destination_occurrence == virtual_base_occurrence &&
                   relation.byte_displacement == std::optional<std::int64_t>{0x40} &&
                   relation.transformation == SemanticTransformationKind::address_calculation &&
                   relation.strength == SemanticEvidenceStrength::must;
        })) << "Each table-backed route must explain the exact complete-object +0x40 adjustment.";
    }
    const auto shared_relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *right_occurrence &&
                 relation.destination_occurrence == *left_occurrence) ||
                (relation.source_occurrence == *left_occurrence &&
                 relation.destination_occurrence == *right_occurrence));
    });
    ASSERT_NE(shared_relation, model.relations.end());
    EXPECT_EQ(shared_relation->strength, SemanticEvidenceStrength::must);
    // The equal-address proof must cite both independent table LOADs, rather than only matching final constants.
    const auto* right_delta_value = find_output(right_delta32);
    const auto* left_delta_value = find_output(left_delta32);
    ASSERT_NE(right_delta_value, nullptr);
    ASSERT_NE(left_delta_value, nullptr);
    ASSERT_TRUE(right_delta_value->defining_operation);
    ASSERT_TRUE(left_delta_value->defining_operation);
    const auto right_delta_load_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, *right_delta_value->defining_operation);
    const auto left_delta_load_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, *left_delta_value->defining_operation);
    ASSERT_TRUE(right_delta_load_occurrence);
    ASSERT_TRUE(left_delta_load_occurrence);
    EXPECT_NE(std::ranges::find(shared_relation->support_occurrences, *right_delta_load_occurrence),
              shared_relation->support_occurrences.end());
    EXPECT_NE(std::ranges::find(shared_relation->support_occurrences, *left_delta_load_occurrence),
              shared_relation->support_occurrences.end());

    const auto* right_base_value = find_output(right_base);
    ASSERT_NE(right_base_value, nullptr);
    const auto right_base_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, right_base_value->id);
    ASSERT_TRUE(right_base_occurrence);
    const auto right_base_group = group_for_occurrence(*right_base_occurrence);
    ASSERT_NE(right_base_group, model.object_groups.end());
    EXPECT_NE(right_base_group->id, right_group->id)
        << "The right intermediate base at complete-object +0x18 remains distinct from the shared base at +0x40.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *right_base_occurrence &&
                 relation.destination_occurrence == *right_occurrence) ||
                (relation.source_occurrence == *right_occurrence &&
                 relation.destination_occurrence == *right_base_occurrence));
    }));

    /// Maps one exact LOAD output back to the field observation owned by that operation.
    /// @param value SSA value produced by the field LOAD; it must belong to the current function graph.
    /// @return The field row for that LOAD, or null when the graph value cannot be mapped into this model.
    /// @pre The semantic model was built from the same Global DFG graph as `value`.
    std::deque<SemanticFieldObservation> retained_field_rows;
    const auto field_for_value = [&](const GlobalDfgValue* value) -> const SemanticFieldObservation* {
        // Missing definitions are rejected so a formal input or constant cannot masquerade as a memory access.
        if (!value || !value->defining_operation)
            return nullptr;
        const auto operation_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, *value->defining_operation);
        if (!operation_occurrence)
            return nullptr;
        const auto found = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.operation_occurrence == *operation_occurrence;
        });
        if (found == model.fields.end())
            return nullptr;
        retained_field_rows.push_back(*found);
        return &retained_field_rows.back();
    };
    const auto* right_field = field_for_value(right_field_value_record);
    const auto* left_field = field_for_value(left_field_value_record);
    ASSERT_NE(right_field, nullptr);
    ASSERT_NE(left_field, nullptr);
    EXPECT_EQ(right_field->byte_offset, 0x08);
    EXPECT_EQ(left_field->byte_offset, 0x08);
    EXPECT_EQ(right_field->access_width_bytes, 4U);
    EXPECT_EQ(left_field->access_width_bytes, 4U);
    EXPECT_EQ(right_field->owner_group, left_field->owner_group);
    EXPECT_EQ(right_field->owner_group, right_group->id);
    EXPECT_FALSE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "opaque_address_root";
    }));

    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {input.function.key, right_virtual_base_value->id, false, (*graph)->graph_version},
        {input.function.key, left_virtual_base_value->id, false, (*graph)->graph_version}};
    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct fx_VBaseImage {\n"
        "    void *vfptr;\n"
        "    unsigned int shared_value;\n"
        "};\n"
        "struct fx_VLeftImage {\n"
        "    void *vfptr;\n"
        "    void *vbptr;\n"
        "    unsigned long long left_value;\n"
        "};\n"
        "struct fx_VRightImage {\n"
        "    void *vfptr;\n"
        "    void *vbptr;\n"
        "    unsigned long long right_value;\n"
        "};\n"
        "struct fx_VDiamondImage {\n"
        "    fx_VLeftImage left;\n"
        "    fx_VRightImage right;\n"
        "    unsigned long long own_value;\n"
        "    unsigned long long reserved;\n"
        "    fx_VBaseImage shared;\n"
        "};\n"
        "void inspect_canonical_diamond(void) {\n"
        "    fx_VDiamondImage *d = (fx_VDiamondImage *)0x880000;\n"
        "    int right_delta = *(int *)((char *)*(void ***)((char *)d + 0x20) + 0x04);\n"
        "    int left_delta = *(int *)((char *)*(void ***)((char *)d + 0x08) + 0x04);\n"
        "    fx_VBaseImage *right = (fx_VBaseImage *)((char *)d + 0x20 + right_delta);\n"
        "    fx_VBaseImage *left = (fx_VBaseImage *)((char *)d + 0x08 + left_delta);\n"
        "    unsigned int right_value = right->shared_value;\n"
        "    unsigned int left_value = left->shared_value;\n"
        "}\n",
        machine_data_regions, machine_data_relocations}};
    verify_semantic_reports(
        *global_dfg, "VbtableCanonicalPositiveRoutesConverge",
        "The canonical image places the left and right vbptr slots at complete-object +0x08 and +0x20. Their signed "
        "table entries are +0x38 and +0x20, so both routes reach one shared base at +0x40 and read its +0x08 field. "
        "The right route appears first in Low P-code to verify discovery order does not choose the identity.",
        report_functions, model,
        {"The right subobject starts at +0x18, so its vbptr slot is complete-object +0x20.",
         "The right +0x20 displacement and left +0x38 displacement are read from exact signed i32 table entries.",
         "Both virtual-base roots and both four-byte field observations resolve to the same shared object view."},
        {"The raw machine manifest pins the two entry LOAD ordinals and the installed relocation at object+0x20."},
        {"The route order does not promote the right or left intermediate base view to the shared base."},
        {}, traversal_origins,
        {"The raw bytes encode the positive displacements as little-endian 38 00 00 00 and 20 00 00 00.",
         "Backward raw-DFG traversal marks image-backed memory dependencies as unmodeled; exact relocation and "
         "table-byte evidence is shown separately in the machine-image and static-read sections."});

    const auto captured_spans = spans.spans();
    const auto captured_logs = logs.logs();
    const auto build_span = std::ranges::find(
        captured_spans, "class_recovery.build", &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_spans.end());
    const auto relation_count = std::ranges::find(
        build_span->attributes, "class_recovery.table_backed_subobject_relation_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(relation_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(relation_count->value));
    EXPECT_EQ(std::get<std::int64_t>(relation_count->value), 2);
    EXPECT_TRUE(std::ranges::any_of(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "table_backed_subobject_relation_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 2;
               });
    }));
    /// Reads one signed integer metric from a completed build-stage span.
    /// @param span Captured span that owns the lifecycle attribute.
    /// @param key Fully qualified, bounded telemetry attribute name.
    /// @return The attribute value, or no value when it is absent or not an integer.
    /// @pre The span is an immutable copy from the active capture scope.
    /// @post Neither the span nor capture state is changed.
    const auto integer_stage_attribute = [](const recode::observability::telemetry::CapturedSpanRecord& span,
                                            std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(span.attributes, key,
                                                 &recode::observability::telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    // This two-route fixture materializes an exact SameObject proof supported by both independent vbtable loads.
    // At least one release span must therefore show consumed address-support rows and a populated runtime-address
    // lookup while the returned relation above remains durable in the model.
    /// Selects a release record that carried both runtime-address grouping and its support provenance.
    /// @param span Completed captured span candidate from either immutable-image build in this fixture.
    /// @return True only when object-view release consumed support occurrences and runtime-address keys.
    /// @pre `captured_spans` contains owned copies of this test's stage records.
    /// @post Neither telemetry data nor the durable semantic model is modified.
    const auto support_release = std::ranges::find_if(captured_spans, [&](
        const recode::observability::telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.release_consumed_object_view_staging" &&
               integer_stage_attribute(
                   span, "class_recovery.object_view_staging_release.resolved_address_support_occurrence_count")
                       .value_or(0) > 0 &&
               integer_stage_attribute(
                   span, "class_recovery.object_view_staging_release.resolved_runtime_address_group_entry_count")
                       .value_or(0) > 0;
    });
    ASSERT_NE(support_release, captured_spans.end());
    EXPECT_GT(integer_stage_attribute(
                  *support_release,
                  "class_recovery.object_view_staging_release.resolved_address_support_root_count").value_or(0), 0);
    EXPECT_EQ(integer_stage_attribute(
                  *support_release,
                  "class_recovery.object_view_staging_release.remaining_row_count"),
              std::optional<std::int64_t>{0});
    const auto compact_field_index_span = std::ranges::find(
        captured_spans, "class_recovery.compact_field_index",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(compact_field_index_span, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), support_release),
              std::ranges::distance(captured_spans.begin(), compact_field_index_span));
    const auto runtime_index_log = std::ranges::find_if(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Released consumed object-view staging" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "resolved_runtime_address_group_entry_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) > 0;
               });
    });
    ASSERT_NE(runtime_index_log, captured_logs.end());
    const auto logged_runtime_group_count = std::ranges::find(
        runtime_index_log->fields, "resolved_runtime_address_group_entry_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(logged_runtime_group_count, runtime_index_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(logged_runtime_group_count->value));
    EXPECT_EQ(integer_stage_attribute(
                  *support_release,
                  "class_recovery.object_view_staging_release.resolved_runtime_address_group_entry_count"),
              std::optional<std::int64_t>{std::get<std::int64_t>(logged_runtime_group_count->value)});
}

/// Verifies indirect calls through left, right, and shared-virtual-base views preserve their distinct receiver values.
/// Each image-backed table slot intentionally selects one shared implementation, so target identity cannot stand in
/// for receiver identity; exact call-boundary argument edges must bind all three pointers to the same RCX formal.
TEST(ClassRecoveryDispatchIntegration, CallsThroughEachDiamondViewKeepDistinctReceivers) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    constexpr std::uint64_t entry = 0xd34000U;
    constexpr std::uint64_t method_entry = 0xd35000U;
    constexpr std::uint64_t object_address = 0x8c0000U;
    constexpr std::uint64_t left_vtable = 0x8d0000U;
    constexpr std::uint64_t right_vtable = 0x8d0100U;
    constexpr std::uint64_t virtual_base_vtable = 0x8d0200U;
    constexpr std::uint64_t right_vbtable = 0x8d0300U;
    const std::string function_name{"diamond_dispatch_from_left_right_and_vbase"};
    const std::string method_name{"diamond_shared_virtual_method"};

    const auto complete_pointer = storage("unique", entry + 0x100U, 8U);
    const auto right_base = storage("unique", entry + 0x108U, 8U);
    const auto right_vbptr_slot = storage("unique", entry + 0x110U, 8U);
    const auto vbtable_pointer = storage("unique", entry + 0x118U, 8U);
    const auto vbtable_entry_address = storage("unique", entry + 0x120U, 8U);
    const auto vbtable_delta32 = storage("unique", entry + 0x128U, 4U);
    const auto vbtable_delta64 = storage("unique", entry + 0x130U, 8U);
    const auto virtual_base_pointer = storage("unique", entry + 0x138U, 8U);
    const auto left_vptr = storage("unique", entry + 0x140U, 8U);
    const auto left_slot_address = storage("unique", entry + 0x148U, 8U);
    const auto left_target = storage("unique", entry + 0x150U, 8U);
    const auto right_vptr = storage("unique", entry + 0x158U, 8U);
    const auto right_slot_address = storage("unique", entry + 0x160U, 8U);
    const auto right_target = storage("unique", entry + 0x168U, 8U);
    const auto virtual_base_vptr = storage("unique", entry + 0x170U, 8U);
    const auto virtual_base_slot_address = storage("unique", entry + 0x178U, 8U);
    const auto virtual_base_target = storage("unique", entry + 0x180U, 8U);
    const auto receiver_register = storage("register", 0x08U, 8U);

    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, complete_pointer, {storage("const", object_address, 8U)}),
            operation(PcodeOpcode::int_add, right_base,
                      {complete_pointer, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::int_add, right_vbptr_slot,
                      {right_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, vbtable_pointer,
                      {storage("const", 1U, 8U), right_vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, vbtable_entry_address,
                      {vbtable_pointer, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, vbtable_delta32,
                      {storage("const", 1U, 8U), vbtable_entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, vbtable_delta64, {vbtable_delta32}),
            operation(PcodeOpcode::int_add, virtual_base_pointer,
                      {right_vbptr_slot, vbtable_delta64}),
            // Resolve every table target before any unknown call effect can make later image reads uncertain.
            operation(PcodeOpcode::int_add, left_slot_address,
                      {complete_pointer, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, left_vptr,
                      {storage("const", 1U, 8U), left_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, left_slot_address,
                      {left_vptr, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, left_target,
                      {storage("const", 1U, 8U), left_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, right_slot_address,
                      {right_base, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, right_vptr,
                      {storage("const", 1U, 8U), right_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, right_slot_address,
                      {right_vptr, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, right_target,
                      {storage("const", 1U, 8U), right_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, virtual_base_slot_address,
                      {virtual_base_pointer, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, virtual_base_vptr,
                      {storage("const", 1U, 8U), virtual_base_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, virtual_base_slot_address,
                      {virtual_base_vptr, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, virtual_base_target,
                      {storage("const", 1U, 8U), virtual_base_slot_address}, memory_space("ram")),
            // Each call now consumes an independently computed receiver and its already resolved target value.
            operation(PcodeOpcode::copy, receiver_register, {complete_pointer}),
            operation(PcodeOpcode::call_ind, std::nullopt, {left_target}),
            operation(PcodeOpcode::copy, receiver_register, {right_base}),
            operation(PcodeOpcode::call_ind, std::nullopt, {right_target}),
            operation(PcodeOpcode::copy, receiver_register, {virtual_base_pointer}),
            operation(PcodeOpcode::call_ind, std::nullopt, {virtual_base_target}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    auto method_input = function_input(method_name, "ram", method_entry, {
        instruction(method_name, Address{AddressSpaceId{"ram"}, method_entry}, {
            operation(PcodeOpcode::copy, storage("unique", method_entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {storage("const", 0U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    method_input.calling_convention_profile = profile;
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto method_graph = global_dfg->build_function(method_input);
    ASSERT_TRUE(method_graph) << method_graph.error().message;

    // Three distinct tables intentionally target one implementation; receiver identity remains callsite-specific.
    std::vector<std::uint8_t> right_vbtable_bytes(8U, 0U);
    right_vbtable_bytes[4U] = 0x20U;
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        {Address{AddressSpaceId{"ram"}, object_address}, std::vector<std::uint8_t>(0x50U, 0U),
         true, false, false},
        {Address{AddressSpaceId{"ram"}, left_vtable}, std::vector<std::uint8_t>(8U, 0U),
         true, false, false},
        {Address{AddressSpaceId{"ram"}, right_vtable}, std::vector<std::uint8_t>(8U, 0U),
         true, false, false},
        {Address{AddressSpaceId{"ram"}, virtual_base_vtable}, std::vector<std::uint8_t>(8U, 0U),
         true, false, false},
        {Address{AddressSpaceId{"ram"}, right_vbtable}, right_vbtable_bytes, true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, object_address + 0x00U}, 8U,
         Address{AddressSpaceId{"ram"}, left_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + 0x18U}, 8U,
         Address{AddressSpaceId{"ram"}, right_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + 0x20U}, 8U,
         Address{AddressSpaceId{"ram"}, right_vbtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_address + 0x40U}, 8U,
         Address{AddressSpaceId{"ram"}, virtual_base_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, left_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, right_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, virtual_base_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, method_entry}, 0, GlobalDfgRelocationKind::absolute}};
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    // Independently validate the exact table slot relocations and the signed displacement before recovery runs.
    for (const auto table_address : {left_vtable, right_vtable, virtual_base_vtable}) {
        const auto slot = global_dfg->read_machine_data(
            Address{AddressSpaceId{"ram"}, table_address}, 8U,
            GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
        ASSERT_TRUE(slot) << slot.error().message;
        ASSERT_EQ(slot->relocations.size(), 1U);
        ASSERT_TRUE(slot->relocations.front().target.has_value());
        EXPECT_EQ(*slot->relocations.front().target, (Address{AddressSpaceId{"ram"}, method_entry}));
    }
    const auto vbtable_entry = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, right_vbtable + 4U}, 4U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    ASSERT_TRUE(vbtable_entry) << vbtable_entry.error().message;
    ASSERT_TRUE(vbtable_entry->complete);
    EXPECT_EQ(vbtable_entry->chunks.front().bytes, (std::vector<std::uint8_t>{0x20U, 0U, 0U, 0U}));

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "diamond-distinct-receivers-through-three-vfptrs";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 5U},
            4U, false, 0x04, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 11U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 15U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 19U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    machine_manifest.machine_calls = {
        {FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 21U},
         GlobalDfgCallKind::indirect, std::nullopt},
        {FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 23U},
         GlobalDfgCallKind::indirect, std::nullopt},
        {FixtureOperationAnchor{input.function.key, Address{AddressSpaceId{"ram"}, entry}, 25U},
         GlobalDfgCallKind::indirect, std::nullopt},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_functions{
        {input.function.key, *graph}, {method_input.function.key, *method_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, raw_functions));

    const auto model_result = service->build(*global_dfg, "diamond-three-receiver-vfptr-routes-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    /// Looks up one operation by its source P-code ordinal for identity-based evidence checks below.
    /// @param ordinal Zero-based ordinal inside the single instruction in the driver fixture.
    /// @return The immutable operation row, or null when the requested ordinal is absent.
    /// @pre `graph` is the successfully built driver graph for this test.
    const auto operation_at = [&](std::uint32_t ordinal) -> const GlobalDfgOperation* {
        const auto found = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address == Address{AddressSpaceId{"ram"}, entry} &&
                   operation.pcode_ordinal == ordinal;
        });
        return found == (*graph)->operations.end() ? nullptr : &*found;
    };
    /// Resolves an operation's output ID to its immutable local SSA record.
    /// @param operation Low P-code operation that defines the selected output.
    /// @return The output value, or null when the operation has no output or the graph lacks the value row.
    /// @pre `operation` belongs to the driver graph.
    const auto output_value_for = [&](const GlobalDfgOperation* operation) -> const GlobalDfgValue* {
        if (!operation || !operation->output)
            return nullptr;
        const auto found = std::ranges::find((*graph)->values, *operation->output, &GlobalDfgValue::id);
        return found == (*graph)->values.end() ? nullptr : &*found;
    };
    const auto* left_call_operation = operation_at(21U);
    const auto* right_call_operation = operation_at(23U);
    const auto* virtual_base_call_operation = operation_at(25U);
    const auto* left_receiver_value = output_value_for(operation_at(20U));
    const auto* right_receiver_value = output_value_for(operation_at(22U));
    const auto* virtual_base_receiver_value = output_value_for(operation_at(24U));
    const auto* right_base_value = output_value_for(operation_at(1U));
    const auto* virtual_base_value = output_value_for(operation_at(7U));
    const auto* complete_pointer_value = output_value_for(operation_at(0U));
    ASSERT_NE(left_call_operation, nullptr);
    ASSERT_NE(right_call_operation, nullptr);
    ASSERT_NE(virtual_base_call_operation, nullptr);
    ASSERT_NE(left_receiver_value, nullptr);
    ASSERT_NE(right_receiver_value, nullptr);
    ASSERT_NE(virtual_base_receiver_value, nullptr);
    ASSERT_NE(right_base_value, nullptr);
    ASSERT_NE(virtual_base_value, nullptr);
    ASSERT_NE(complete_pointer_value, nullptr);
    EXPECT_NE(left_receiver_value->id, right_receiver_value->id);
    EXPECT_NE(right_receiver_value->id, virtual_base_receiver_value->id);
    EXPECT_NE(left_receiver_value->id, virtual_base_receiver_value->id);

    const auto method_receiver = std::ranges::find_if(
        (**method_graph).values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == StorageLocation{"register", 0x08U, 8U};
        });
    ASSERT_NE(method_receiver, (**method_graph).values.end());
    const auto method_receiver_occurrence = dispatch_model_occurrence(
        model, method_input.function.key, SemanticNodeKind::value, method_receiver->id);
    ASSERT_TRUE(method_receiver_occurrence);

    const auto complete_address_root = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == object_address;
    });
    ASSERT_NE(complete_address_root, (*graph)->values.end());
    const auto complete_constant_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_address_root->id);
    const auto complete_address_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_pointer_value->id);
    const auto right_base_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, right_base_value->id);
    const auto virtual_base_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, virtual_base_value->id);
    ASSERT_TRUE(complete_constant_occurrence);
    ASSERT_TRUE(complete_address_occurrence);
    ASSERT_TRUE(right_base_occurrence);
    ASSERT_TRUE(virtual_base_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *complete_constant_occurrence &&
               relation.destination_occurrence == *complete_address_occurrence;
    })) << "The complete-object pointer is an exact COPY of the independent constant root.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *complete_address_occurrence &&
               relation.destination_occurrence == *right_base_occurrence &&
               relation.byte_displacement == std::optional<std::int64_t>{0x18} &&
               relation.transformation == SemanticTransformationKind::address_calculation &&
               relation.strength == SemanticEvidenceStrength::must;
    }));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               ((relation.source_occurrence == *right_base_occurrence &&
                 relation.destination_occurrence == *virtual_base_occurrence) ||
                (relation.source_occurrence == *virtual_base_occurrence &&
                 relation.destination_occurrence == *right_base_occurrence));
    })) << "The intermediate VRight view at +0x18 must not be merged with VBase at +0x40.";
    const auto virtual_base_relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *complete_constant_occurrence &&
               relation.destination_occurrence == *virtual_base_occurrence &&
               relation.byte_displacement == std::optional<std::int64_t>{0x40} &&
               relation.transformation == SemanticTransformationKind::address_calculation &&
               relation.strength == SemanticEvidenceStrength::must;
    });
    ASSERT_NE(virtual_base_relation, model.relations.end());
    const auto* vbtable_entry_load_operation = operation_at(5U);
    ASSERT_NE(vbtable_entry_load_operation, nullptr);
    const auto vbtable_entry_load_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, vbtable_entry_load_operation->id);
    ASSERT_TRUE(vbtable_entry_load_occurrence);
    EXPECT_NE(std::ranges::find(virtual_base_relation->support_occurrences, *vbtable_entry_load_occurrence),
              virtual_base_relation->support_occurrences.end())
        << "The +0x40 virtual-base view must retain the exact signed vbtable-entry LOAD as provenance.";

    const auto method_target_occurrence = Address{AddressSpaceId{"ram"}, method_entry};
    const std::array<std::pair<std::uint32_t, std::uint32_t>, 3U> receiver_copy_routes{{
        {0U, 20U}, {1U, 22U}, {7U, 24U}}};
    for (const auto [source_ordinal, receiver_ordinal] : receiver_copy_routes) {
        const auto* source_value = output_value_for(operation_at(source_ordinal));
        const auto* receiver_value = output_value_for(operation_at(receiver_ordinal));
        ASSERT_NE(source_value, nullptr);
        ASSERT_NE(receiver_value, nullptr);
        const auto source_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::value, source_value->id);
        const auto receiver_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::value, receiver_value->id);
        ASSERT_TRUE(source_occurrence);
        ASSERT_TRUE(receiver_occurrence);
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   relation.source_occurrence == *source_occurrence &&
                   relation.destination_occurrence == *receiver_occurrence &&
                   relation.strength == SemanticEvidenceStrength::must;
        })) << "Each RCX COPY must preserve exactly its own base-view pointer before the call.";
    }
    const std::array<std::pair<std::uint32_t, std::uint32_t>, 3U> call_routes{{
        {21U, 20U}, {23U, 22U}, {25U, 24U}}};
    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    for (const auto [call_ordinal, receiver_ordinal] : call_routes) {
        const auto* call_operation = operation_at(call_ordinal);
        const auto* receiver_value = output_value_for(operation_at(receiver_ordinal));
        ASSERT_NE(call_operation, nullptr);
        ASSERT_NE(receiver_value, nullptr);
        const auto call_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, call_operation->id);
        const auto receiver_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::value, receiver_value->id);
        ASSERT_TRUE(call_occurrence);
        ASSERT_TRUE(receiver_occurrence);
        const auto target_fact = std::ranges::find_if(
            model.indirect_call_targets, [&](const SemanticIndirectCallTargetFact& target) {
                return target.call_occurrence == *call_occurrence;
            });
        ASSERT_NE(target_fact, model.indirect_call_targets.end());
        EXPECT_TRUE(target_fact->expression_resolution_complete)
            << "All three target values are captured from image-backed table slots before any call effect.";
        EXPECT_TRUE(target_fact->residual_unknown);
        EXPECT_NE(std::ranges::find(target_fact->candidate_entries, method_target_occurrence),
                  target_fact->candidate_entries.end());
        const auto call_argument = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::call_argument &&
                   relation.source_occurrence == *receiver_occurrence &&
                   relation.destination_occurrence == *method_receiver_occurrence &&
                   relation.boundary_occurrence == call_occurrence;
        });
        ASSERT_NE(call_argument, model.relations.end());
        EXPECT_EQ(call_argument->strength, SemanticEvidenceStrength::may)
            << "The concrete target is a supported candidate, but the residual unknown alternative keeps this "
               "interprocedural receiver transfer conditional.";
        traversal_origins.push_back(
            {input.function.key, receiver_value->id, false, (*graph)->graph_version});
    }

    const std::vector<SemanticReportFunction> report_functions{
        {input, *graph,
         "struct fx_VBaseImage {\n"
         "    void **vfptr;\n"
         "    unsigned int shared_value;\n"
         "};\n"
         "struct fx_VLeftImage {\n"
         "    void **vfptr;\n"
         "    void **vbptr;\n"
         "};\n"
         "struct fx_VRightImage {\n"
         "    void **vfptr;\n"
         "    void **vbptr;\n"
         "};\n"
         "struct fx_VDiamondImage {\n"
         "    fx_VLeftImage left;                 // +0x00\n"
         "    unsigned long long gap_10;          // +0x10\n"
         "    fx_VRightImage right;                // +0x18\n"
         "    unsigned long long own_value;        // +0x28\n"
         "    unsigned long long reserved_30;      // +0x30\n"
         "    unsigned long long reserved_38;      // +0x38\n"
         "    fx_VBaseImage shared;                // +0x40\n"
         "};\n"
         "unsigned int fx_shared_method(void *self);\n"
         "void call_each_view(fx_VDiamondImage *d) {\n"
         "    fx_VLeftImage *left = &d->left;\n"
         "    fx_VRightImage *right = &d->right;\n"
         "    fx_VBaseImage *base = (fx_VBaseImage *)((char *)d + 0x20 + 0x20);\n"
         "    left->vfptr[0](left);\n"
         "    right->vfptr[0](right);\n"
         "    base->vfptr[0](base);\n"
         "}\n",
         machine_data_regions, machine_data_relocations},
        {method_input, *method_graph,
         "unsigned int fx_shared_method(void *self) {\n"
         "    (void)self;\n"
         "    return 0;\n"
         "}\n"},
    };
    verify_semantic_reports(
        *global_dfg, "DiamondDispatchKeepsThreeReceiverViewsDistinct",
        "Three independent vfptr routes call one shared method body through VLeft*, VRight*, and the table-resolved "
        "VBase*. Their RCX actuals are complete-object +0x00, +0x18, and +0x40; each callsite keeps a distinct "
        "candidate receiver-to-formal relation even though all three image-backed slots identify the same code address.",
        report_functions, model,
        {"The VLeft call uses the complete-object address, the VRight call uses the +0x18 subobject view, and the "
         "VBase call uses the vbtable-resolved +0x40 shared-base view.",
         "The three independently computed receiver SSA values are copied into RCX immediately before their own "
         "CALLIND operations; each concrete callsite-to-formal edge remains conditional because the target set "
         "retains an unknown alternative."},
        {"All three target expressions are read from image-backed tables before any call effect, so candidate "
         "discovery is complete. The concrete shared-method candidate is still not treated as the only possible "
         "runtime target, and its receiver transfer is therefore a may relation."},
        {"Shared code identity proves that the three receiver pointers have equal addresses or are one subobject.",
         "The right intermediate base at +0x18 is merged with the shared base at +0x40."},
        {}, traversal_origins,
        {"The raw report keeps the three vfptr relocations, three slot relocations, and the signed right vbtable "
         "entry visible beside the call-boundary traversals. Backward traversal from VBase stops partially at an "
         "image-backed LOAD dependency because raw Global DFG traversal does not turn the external image snapshot "
         "into a local SSA input edge; the paired semantic model records a MUST +0x40 view relation supported by "
         "that exact table-entry LOAD and the captured bytes. "
         "Forward traversals show the may call-input edge into the shared method and retain an unmodeled-relation "
         "frontier rather than claiming a complete interprocedural walk."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery";
    }));
}

/// Verifies constructor-phase vbptr STOREs select each phase's own vbtable and shared-base dispatch target.
/// The same vbptr slot is overwritten after the base-phase call; exact STORE-to-LOAD provenance must select the
/// derived-phase table without erasing the shared virtual-base address or claiming a closed indirect target set.
TEST(ClassRecoveryDispatchIntegration, TracksVbptrTableSelectionAcrossConstructionPhases) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    constexpr std::uint64_t entry = 0xd6a000U;
    constexpr std::uint64_t object_address = 0x8e0000U;
    constexpr std::uint64_t base_vbtable = 0x8f0000U;
    constexpr std::uint64_t derived_vbtable = 0x8f0100U;
    constexpr std::uint64_t base_vtable = 0x8f0200U;
    constexpr std::uint64_t derived_vtable = 0x8f0300U;
    constexpr std::uint64_t base_phase_method_entry = 0xd6b000U;
    constexpr std::uint64_t derived_phase_method_entry = 0xd6c000U;
    const std::string driver_name{"vbptr_construction_phase_dispatch"};
    const std::string base_method_name{"vbase_base_constructor_query"};
    const std::string derived_method_name{"vbase_derived_constructor_query"};

    std::vector<recode::core::Instruction> driver_instructions;
    std::uint64_t next_instruction = entry;

    /// Appends one ordered Low P-code operation so store and load chronology remains explicit in the fixture.
    /// @param pcode Exact machine operation that supplies the next phase event.
    /// @param flow Provider flow information; terminal operations pass their return marker here.
    /// @return Instruction address used by the raw oracle and provenance assertions.
    /// @invariants Instruction addresses increase in source execution order and every helper call adds one operation.
    const auto append_driver_operation = [&](recode::core::PcodeOp pcode,
                                             recode::core::FlowInfo flow = {}) {
        const auto instruction_address = next_instruction++;
        driver_instructions.push_back(one_operation_instruction(
            driver_name, "ram", instruction_address, std::move(pcode), std::move(flow)));
        return instruction_address;
    };

    /// Stores one table pointer through the exact Low P-code lvalue used by the later vbptr LOAD.
    /// @param address Low P-code storage operand naming the writable object slot.
    /// @param table Address of the immutable phase-specific vbtable or vtable.
    /// @return Instruction address of the Low P-code STORE.
    /// @invariants The table pointer is a raw constant value; no host-side alias or source type is introduced.
    const auto append_pointer_store = [&](StorageLocation address, std::uint64_t table) {
        return append_driver_operation(operation(
            PcodeOpcode::store, std::nullopt,
            {storage("const", 1U, 8U), std::move(address), storage("const", table, 8U)},
            memory_space("ram")));
    };

    /// Retains instruction anchors from one construction phase for source-to-target proof checks.
    struct PhaseSites final {
        /// STORE that installs this phase's vbtable pointer at the shared VRight vbptr slot.
        std::uint64_t vbptr_store{};
        /// STORE that installs this phase's virtual-base vtable pointer.
        std::uint64_t vptr_store{};
        /// LOAD that reads the current vbtable pointer from the mutable object slot.
        std::uint64_t vbptr_load{};
        /// LOAD that reads the signed i32 virtual-base displacement from the current vbtable.
        std::uint64_t vbtable_entry_load{};
        /// INT_ADD instruction that computes the current virtual-base receiver.
        std::uint64_t virtual_base_pointer_definition{};
        /// LOAD that reads the current virtual-base vfptr.
        std::uint64_t virtual_base_vptr_load{};
        /// LOAD that reads the function pointer from the phase-selected vtable.
        std::uint64_t target_load{};
        /// COPY that binds the virtual-base receiver to the ABI's RCX register.
        std::uint64_t receiver_copy{};
        /// CALLIND instruction whose target and receiver belong to this phase.
        std::uint64_t call{};
    };

    const auto complete_pointer = storage("unique", entry + 0x100U, 8U);
    const auto right_base = storage("unique", entry + 0x108U, 8U);
    const auto vbptr_slot = storage("unique", entry + 0x110U, 8U);
    append_driver_operation(operation(
        PcodeOpcode::copy, complete_pointer, {storage("const", object_address, 8U)}));
    append_driver_operation(operation(
        PcodeOpcode::copy, right_base, {complete_pointer}));
    append_driver_operation(operation(
        PcodeOpcode::copy, vbptr_slot, {right_base}));

    /// Emits one vbptr/vptr constructor phase, resolves its virtual-base call, and records exact source anchors.
    /// @param phase Zero for the base constructor, one for the derived constructor; selects disjoint SSA temporaries.
    /// @param vbtable Immutable table whose signed entry describes this phase's virtual-base displacement.
    /// @param vtable Immutable virtual-function table installed for the same phase.
    /// @return STORE, LOAD, address-calculation, receiver-copy, and CALLIND instruction addresses for this phase.
    /// @invariants The same object vbptr/vptr slots are overwritten before each phase route is evaluated.
    const auto append_construction_phase = [&](std::uint32_t phase, std::uint64_t vbtable,
                                               std::uint64_t vtable) {
        const auto temporary_base = entry + 0x400U + static_cast<std::uint64_t>(phase) * 0x80U;
        const auto phase_vbptr = storage("unique", temporary_base + 0x00U, 8U);
        const auto phase_entry_address = storage("unique", temporary_base + 0x08U, 8U);
        const auto phase_delta32 = storage("unique", temporary_base + 0x10U, 4U);
        const auto phase_delta64 = storage("unique", temporary_base + 0x18U, 8U);
        const auto phase_virtual_base = storage("unique", temporary_base + 0x20U, 8U);
        const auto phase_vptr = storage("unique", temporary_base + 0x28U, 8U);
        const auto phase_slot = storage("unique", temporary_base + 0x30U, 8U);
        const auto phase_target = storage("unique", temporary_base + 0x38U, 8U);
        const auto vbptr_store = append_pointer_store(storage("const", object_address, 8U), vbtable);
        const auto vbptr_load = append_driver_operation(operation(
            PcodeOpcode::load, phase_vbptr,
            {storage("const", 1U, 8U), storage("const", object_address, 8U)}, memory_space("ram")));
        append_driver_operation(operation(
            PcodeOpcode::int_add, phase_entry_address,
            {phase_vbptr, storage("const", 4U, 8U)}));
        const auto vbtable_entry_load = append_driver_operation(operation(
            PcodeOpcode::load, phase_delta32,
            {storage("const", 1U, 8U), phase_entry_address}, memory_space("ram")));
        append_driver_operation(operation(PcodeOpcode::int_sext, phase_delta64, {phase_delta32}));
        const auto virtual_base_pointer_definition = append_driver_operation(operation(
            PcodeOpcode::int_add, phase_virtual_base, {vbptr_slot, phase_delta64}));
        // The constructor installs the phase's virtual-function table only after its vbtable selected the base view.
        const auto vptr_store = append_pointer_store(
            storage("const", object_address + 0x40U, 8U), vtable);
        const auto virtual_base_vptr_load = append_driver_operation(operation(
            PcodeOpcode::load, phase_vptr,
            {storage("const", 1U, 8U), phase_virtual_base}, memory_space("ram")));
        append_driver_operation(operation(
            PcodeOpcode::int_add, phase_slot, {phase_vptr, storage("const", 0U, 8U)}));
        const auto target_load = append_driver_operation(operation(
            PcodeOpcode::load, phase_target,
            {storage("const", 1U, 8U), phase_slot}, memory_space("ram")));
        const auto receiver_copy = append_driver_operation(operation(
            PcodeOpcode::copy, storage("register", 0x08U, 8U), {phase_virtual_base}));
        const auto call = append_driver_operation(operation(PcodeOpcode::call_ind, std::nullopt, {phase_target}));
        return PhaseSites{vbptr_store, vptr_store, vbptr_load, vbtable_entry_load,
                          virtual_base_pointer_definition, virtual_base_vptr_load, target_load,
                          receiver_copy, call};
    };

    const auto base_phase = append_construction_phase(0U, base_vbtable, base_vtable);
    const auto derived_phase = append_construction_phase(1U, derived_vbtable, derived_vtable);
    append_driver_operation(
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow());
    auto driver_input = function_input(driver_name, "ram", entry, std::move(driver_instructions));
    driver_input.calling_convention_profile = profile;

    /// Builds one ABI-profiled method that reads the same virtual-base field in either construction phase.
    /// @param name Stable function name used by the selected vtable relocation.
    /// @param function_entry Address of this method's function body.
    /// @return Method graph input with an RCX-relative four-byte field read and terminal return.
    /// @invariants The source type name is only used in report prose; the analyzer sees only Low P-code and ABI data.
    const auto make_phase_method = [&](std::string name, std::uint64_t function_entry) {
        const auto field_address = storage("unique", function_entry + 0x100U, 8U);
        const auto field_value = storage("unique", function_entry + 0x108U, 4U);
        auto body = function_input(name, "ram", function_entry, {
            one_operation_instruction(name, "ram", function_entry,
                operation(PcodeOpcode::int_add, field_address,
                          {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)})),
            one_operation_instruction(name, "ram", function_entry + 1U,
                operation(PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
            one_operation_instruction(name, "ram", function_entry + 2U,
                operation(PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        body.calling_convention_profile = profile;
        return body;
    };

    auto base_method_input = make_phase_method(base_method_name, base_phase_method_entry);
    auto derived_method_input = make_phase_method(derived_method_name, derived_phase_method_entry);
    const auto driver_graph = global_dfg->build_function(driver_input);
    ASSERT_TRUE(driver_graph) << driver_graph.error().message;
    const auto base_method_graph = global_dfg->build_function(base_method_input);
    ASSERT_TRUE(base_method_graph) << base_method_graph.error().message;
    const auto derived_method_graph = global_dfg->build_function(derived_method_input);
    ASSERT_TRUE(derived_method_graph) << derived_method_graph.error().message;

    // The mutable object region starts without trusted pointers; phase-specific Low P-code STOREs supply both.
    std::vector<std::uint8_t> object_bytes(0x50U, 0U);
    std::vector<std::uint8_t> base_vbtable_bytes(8U, 0U);
    std::vector<std::uint8_t> derived_vbtable_bytes(8U, 0U);
    base_vbtable_bytes[4U] = 0x40U;
    derived_vbtable_bytes[4U] = 0x40U;
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        {Address{AddressSpaceId{"ram"}, object_address}, object_bytes, false, false, false},
        {Address{AddressSpaceId{"ram"}, base_vbtable}, base_vbtable_bytes, true, false, false},
        {Address{AddressSpaceId{"ram"}, derived_vbtable}, derived_vbtable_bytes, true, false, false},
        {Address{AddressSpaceId{"ram"}, base_vtable}, std::vector<std::uint8_t>(8U, 0U), true, false, false},
        {Address{AddressSpaceId{"ram"}, derived_vtable}, std::vector<std::uint8_t>(8U, 0U), true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, base_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, base_phase_method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, derived_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, derived_phase_method_entry}, 0, GlobalDfgRelocationKind::absolute}};
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    /// Creates an expected machine-access row for an exact single-operation instruction anchor.
    /// @param function Function identity that owns the operation.
    /// @param address Instruction address assigned by the ordered P-code fixture.
    /// @param width Access width in bytes.
    /// @param is_write True for STORE and false for LOAD.
    /// @param opcode Exact Low P-code memory opcode expected at the anchor.
    /// @return Manifest expectation for operation, width, direction, and address space.
    /// @invariants The independent machine oracle does not infer a C++ field name or source declaration.
    const auto expected_access = [&](const recode::core::FunctionKey& function, std::uint64_t address,
                                     std::uint32_t width, bool is_write, PcodeOpcode opcode) {
        return FixtureExpectedMachineAccess{
            FixtureOperationAnchor{function, Address{AddressSpaceId{"ram"}, address}, 0U},
            width, is_write, std::nullopt, std::nullopt, false, opcode, AddressSpaceId{"ram"}, false};
    };
    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "vbptr-construction-phase-table-selection";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    for (const auto& phase : {base_phase, derived_phase}) {
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.vbptr_store, 8U, true, PcodeOpcode::store));
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.vptr_store, 8U, true, PcodeOpcode::store));
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.vbptr_load, 8U, false, PcodeOpcode::load));
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.vbtable_entry_load, 4U, false, PcodeOpcode::load));
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.virtual_base_vptr_load, 8U, false, PcodeOpcode::load));
        machine_manifest.machine_accesses.push_back(expected_access(
            driver_input.function.key, phase.target_load, 8U, false, PcodeOpcode::load));
        machine_manifest.machine_calls.push_back({
            FixtureOperationAnchor{driver_input.function.key, Address{AddressSpaceId{"ram"}, phase.call}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt});
    }
    machine_manifest.machine_accesses.push_back(expected_access(
        base_method_input.function.key, base_phase_method_entry + 1U, 4U, false, PcodeOpcode::load));
    machine_manifest.machine_accesses.push_back(expected_access(
        derived_method_input.function.key, derived_phase_method_entry + 1U, 4U, false, PcodeOpcode::load));
    const std::vector<FixtureOracleFunctionGraph> raw_functions{
        {driver_input.function.key, *driver_graph},
        {base_method_input.function.key, *base_method_graph},
        {derived_method_input.function.key, *derived_method_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, raw_functions));

    // Confirm that each immutable vbtable and vtable contains only the fixture's stated phase evidence.
    for (const auto& [table, expected_method] : {
             std::pair{base_vtable, base_phase_method_entry},
             std::pair{derived_vtable, derived_phase_method_entry}}) {
        const auto slot = global_dfg->read_machine_data(
            Address{AddressSpaceId{"ram"}, table}, 8U,
            GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
        ASSERT_TRUE(slot) << slot.error().message;
        ASSERT_EQ(slot->relocations.size(), 1U);
        ASSERT_TRUE(slot->relocations.front().target.has_value());
        EXPECT_EQ(*slot->relocations.front().target, (Address{AddressSpaceId{"ram"}, expected_method}));
    }
    for (const auto table : {base_vbtable, derived_vbtable}) {
        const auto entry_bytes = global_dfg->read_machine_data(
            Address{AddressSpaceId{"ram"}, table + 4U}, 4U,
            GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
        ASSERT_TRUE(entry_bytes) << entry_bytes.error().message;
        ASSERT_TRUE(entry_bytes->complete);
        EXPECT_EQ(entry_bytes->chunks.front().bytes, (std::vector<std::uint8_t>{0x40U, 0U, 0U, 0U}));
    }

    const auto model_result = service->build(*global_dfg, "vbptr-construction-phases-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    /// Finds the unique driver operation assigned to one single-operation instruction.
    /// @param address Instruction address retained by the phase builder.
    /// @return Operation row, or null when the expected phase event is absent.
    /// @pre The driver graph was built from the same ordered instruction vector.
    const auto operation_at = [&](std::uint64_t address) -> const GlobalDfgOperation* {
        const auto found = std::ranges::find_if((*driver_graph)->operations, [&](const GlobalDfgOperation& op) {
            return op.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   op.pcode_ordinal == 0U;
        });
        return found == (*driver_graph)->operations.end() ? nullptr : &*found;
    };
    /// Resolves one driver's defining operation to its immutable SSA output row.
    /// @param address Instruction address of the output definition.
    /// @return The defined value, or null when the operation has no output or no matching graph value.
    /// @pre address is an instruction emitted by append_driver_operation.
    const auto output_at = [&](std::uint64_t address) -> const GlobalDfgValue* {
        const auto* op = operation_at(address);
        if (!op || !op->output)
            return nullptr;
        const auto found = std::ranges::find((*driver_graph)->values, *op->output, &GlobalDfgValue::id);
        return found == (*driver_graph)->values.end() ? nullptr : &*found;
    };
    const auto* complete_pointer_value = output_at(entry);
    ASSERT_NE(complete_pointer_value, nullptr);
    const auto complete_object_occurrence = dispatch_model_occurrence(
        model, driver_input.function.key, SemanticNodeKind::value, complete_pointer_value->id);
    ASSERT_TRUE(complete_object_occurrence);
    const auto complete_address_root = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == object_address;
    });
    ASSERT_NE(complete_address_root, (*driver_graph)->values.end());
    const auto complete_address_root_occurrence = dispatch_model_occurrence(
        model, driver_input.function.key, SemanticNodeKind::value, complete_address_root->id);
    ASSERT_TRUE(complete_address_root_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *complete_address_root_occurrence &&
               relation.destination_occurrence == *complete_object_occurrence &&
               relation.strength == SemanticEvidenceStrength::must;
    })) << "The complete-object pointer seed remains an exact COPY of the explicit object address.";
    const std::array phase_routes{
        std::pair{base_phase, base_method_input.function.key},
        std::pair{derived_phase, derived_method_input.function.key}};
    const std::array expected_methods{base_phase_method_entry, derived_phase_method_entry};
    std::vector<GlobalDfgSliceOrigin> traversal_origins;

    for (std::size_t index = 0U; index < phase_routes.size(); ++index) {
        const auto& [phase, method_function] = phase_routes[index];
        const auto* call_operation = operation_at(phase.call);
        const auto* vbptr_store_operation = operation_at(phase.vbptr_store);
        const auto* vptr_store_operation = operation_at(phase.vptr_store);
        const auto* vbptr_load_operation = operation_at(phase.vbptr_load);
        const auto* table_entry_load_operation = operation_at(phase.vbtable_entry_load);
        const auto* vptr_load_operation = operation_at(phase.virtual_base_vptr_load);
        const auto* virtual_base_value = output_at(phase.virtual_base_pointer_definition);
        const auto* receiver_value = output_at(phase.receiver_copy);
        ASSERT_NE(call_operation, nullptr);
        ASSERT_NE(vbptr_store_operation, nullptr);
        ASSERT_NE(vptr_store_operation, nullptr);
        ASSERT_NE(vbptr_load_operation, nullptr);
        ASSERT_NE(table_entry_load_operation, nullptr);
        ASSERT_NE(vptr_load_operation, nullptr);
        ASSERT_NE(virtual_base_value, nullptr);
        ASSERT_NE(receiver_value, nullptr);
        const auto call_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, call_operation->id);
        const auto vbptr_store_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, vbptr_store_operation->id);
        const auto vptr_store_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, vptr_store_operation->id);
        const auto vbptr_load_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, vbptr_load_operation->id);
        const auto table_entry_load_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, table_entry_load_operation->id);
        const auto vptr_load_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, vptr_load_operation->id);
        const auto virtual_base_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::value, virtual_base_value->id);
        const auto receiver_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::value, receiver_value->id);
        ASSERT_TRUE(call_occurrence);
        ASSERT_TRUE(vbptr_store_occurrence);
        ASSERT_TRUE(vptr_store_occurrence);
        ASSERT_TRUE(vbptr_load_occurrence);
        ASSERT_TRUE(table_entry_load_occurrence);
        ASSERT_TRUE(vptr_load_occurrence);
        ASSERT_TRUE(virtual_base_occurrence);
        ASSERT_TRUE(receiver_occurrence);
        const auto target_fact = std::ranges::find(
            model.indirect_call_targets, *call_occurrence, &SemanticIndirectCallTargetFact::call_occurrence);
        ASSERT_NE(target_fact, model.indirect_call_targets.end());
        ASSERT_EQ(target_fact->candidate_entries.size(), 1U);
        EXPECT_EQ(target_fact->candidate_entries.front(),
                  (Address{AddressSpaceId{"ram"}, expected_methods[index]}))
            << "The current constructor phase must select the method installed in its current vtable.";
        EXPECT_TRUE(target_fact->residual_unknown)
            << "A resolved table candidate does not prove the runtime indirect-target set exhaustive.";
        if (index == 0U)
            EXPECT_TRUE(target_fact->expression_resolution_complete)
                << "The base-constructor route starts before any unresolved call effect.";
        else
            EXPECT_FALSE(target_fact->expression_resolution_complete)
                << "The derived route retains prior CALLIND uncertainty even after its explicit stores.";
        EXPECT_TRUE(std::ranges::any_of(target_fact->value_flow_edges, [&](const auto& edge) {
            return edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load &&
                   edge.source_occurrence == *vbptr_store_occurrence &&
                   edge.destination_occurrence == *vbptr_load_occurrence;
        })) << "The current vbptr value must come from this constructor phase's STORE.";
        EXPECT_TRUE(std::ranges::any_of(target_fact->value_flow_edges, [&](const auto& edge) {
            return edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load &&
                   edge.source_occurrence == *vptr_store_occurrence &&
                   edge.destination_occurrence == *vptr_load_occurrence;
        })) << "The phase-selected vptr LOAD must come from the corresponding constructor STORE.";

        /// Checks that this CALLIND used the expected image read without confusing it with another phase's table.
        /// @param address Expected read start in the selected phase table.
        /// @param width Expected byte width requested by the LOAD.
        /// @param resolution Required image-resolution category for the table bytes.
        /// @return True only when this call's provenance indexes contain the matching read fact.
        /// @pre Target read indexes belong to model.machine_data_reads.
        const auto has_phase_image_read = [&](std::uint64_t address, std::uint32_t width,
                                              SemanticMachineDataReadResolution resolution) {
            return std::ranges::any_of(target_fact->image_read_indexes, [&](std::uint32_t read_index) {
                return read_index < model.machine_data_reads.size() &&
                       model.machine_data_reads[read_index].address ==
                           Address{AddressSpaceId{"ram"}, address} &&
                       model.machine_data_reads[read_index].width_bytes == width &&
                       model.machine_data_reads[read_index].resolution == resolution;
            });
        };
        EXPECT_TRUE(has_phase_image_read(index == 0U ? base_vbtable + 4U : derived_vbtable + 4U,
                                         4U, SemanticMachineDataReadResolution::read_only_bytes))
            << "The signed virtual-base offset must come from the vbtable chosen by this phase's vbptr STORE.";
        EXPECT_TRUE(has_phase_image_read(index == 0U ? base_vtable : derived_vtable,
                                         8U, SemanticMachineDataReadResolution::absolute_relocation))
            << "The indirect candidate must come from the vtable installed by this phase.";

        const auto method_graph = index == 0U ? *base_method_graph : *derived_method_graph;
        const auto method_values = method_graph->values;
        const auto method_receiver = std::ranges::find_if(method_values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == StorageLocation{"register", 0x08U, 8U};
        });
        ASSERT_NE(method_receiver, method_values.end());
        const auto method_receiver_occurrence = dispatch_model_occurrence(
            model, method_function, SemanticNodeKind::value, method_receiver->id);
        ASSERT_TRUE(method_receiver_occurrence);
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::exact_bits &&
                   relation.source_occurrence == *virtual_base_occurrence &&
                   relation.destination_occurrence == *receiver_occurrence &&
                   relation.strength == SemanticEvidenceStrength::must;
        })) << "The RCX COPY must preserve this phase's computed shared-base pointer exactly.";
        const auto call_argument = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::call_argument &&
                   relation.source_occurrence == *receiver_occurrence &&
                   relation.destination_occurrence == *method_receiver_occurrence &&
                   relation.boundary_occurrence == call_occurrence;
        });
        ASSERT_NE(call_argument, model.relations.end());
        EXPECT_EQ(call_argument->strength, SemanticEvidenceStrength::may)
            << "The residual target alternative keeps this candidate receiver transfer conditional.";

        const auto virtual_base_relation = std::ranges::find_if(
            model.relations, [&](const SemanticRelationFact& relation) {
                return relation.kind == SemanticRelationKind::subobject &&
                       relation.source_occurrence == *complete_address_root_occurrence &&
                       relation.destination_occurrence == *virtual_base_occurrence &&
                       relation.byte_displacement == std::optional<std::int64_t>{0x40} &&
                       relation.strength == SemanticEvidenceStrength::must;
            });
        if (index == 0U) {
            ASSERT_NE(virtual_base_relation, model.relations.end());
            EXPECT_NE(std::ranges::find(virtual_base_relation->support_occurrences, *table_entry_load_occurrence),
                      virtual_base_relation->support_occurrences.end())
                << "The initial +0x40 view must retain its signed vbtable-entry LOAD as provenance.";
        } else {
            // The preceding CALLIND leaves an unknown memory-effect alternative. Preserve the exact target and
            // current vbptr STORE/LOAD facts, but do not elevate the later virtual-base arithmetic to MUST layout.
            EXPECT_EQ(virtual_base_relation, model.relations.end())
                << "A later phase with unresolved call effects must not inherit a stale exact subobject proof.";
            EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
                return frontier.reason == "static_dispatch_runtime_memory_incomplete";
            })) << "The report must retain why the later phase's memory-derived pointer is only partial.";
        }
        traversal_origins.push_back(
            {driver_input.function.key, virtual_base_value->id, false, (*driver_graph)->graph_version});
    }

    /// Maps one exact method LOAD to the corresponding semantic field row.
    /// @param function Function key owning the method body.
    /// @param graph Immutable graph built from that method's raw Low P-code.
    /// @param address Instruction address of its four-byte field LOAD.
    /// @return Matching field observation, or null when the analyzer omitted the access.
    /// @pre The graph and model were built from the same Global DFG revision.
    std::deque<SemanticFieldObservation> retained_phase_field_rows;
    const auto field_for_load = [&](const recode::core::FunctionKey& function,
                                    const std::shared_ptr<const GlobalDfgLocalGraph>& graph,
                                    std::uint64_t address) -> const SemanticFieldObservation* {
        const auto load = std::ranges::find_if(graph->operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   operation.low_pcode.opcode == PcodeOpcode::load;
        });
        if (load == graph->operations.end())
            return nullptr;
        const auto occurrence = dispatch_model_occurrence(
            model, function, SemanticNodeKind::operation, load->id);
        if (!occurrence)
            return nullptr;
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence == *occurrence;
        });
        if (field == model.fields.end())
            return nullptr;
        retained_phase_field_rows.push_back(*field);
        return &retained_phase_field_rows.back();
    };
    const auto* base_phase_field = field_for_load(
        base_method_input.function.key, *base_method_graph, base_phase_method_entry + 1U);
    const auto* derived_phase_field = field_for_load(
        derived_method_input.function.key, *derived_method_graph, derived_phase_method_entry + 1U);
    ASSERT_NE(base_phase_field, nullptr);
    ASSERT_NE(derived_phase_field, nullptr);
    EXPECT_EQ(base_phase_field->byte_offset, 0x08);
    EXPECT_EQ(derived_phase_field->byte_offset, 0x08);
    EXPECT_EQ(base_phase_field->access_width_bytes, 4U);
    EXPECT_EQ(derived_phase_field->access_width_bytes, 4U);
    EXPECT_FALSE(base_phase_field->is_write);
    EXPECT_FALSE(derived_phase_field->is_write);

    const std::vector<SemanticReportFunction> report_functions{
        {driver_input, *driver_graph,
         "struct fx_VBaseImage {\n"
         "    void **vfptr;                    // +0x00\n"
         "    unsigned int payload;             // +0x08\n"
         "};\n"
         "struct fx_VRightImage {\n"
         "    int *vbptr;                       // complete +0x00\n"
         "};\n"
         "struct fx_VConstructionObject {\n"
         "    fx_VRightImage right;             // +0x00\n"
         "    unsigned char reserved_08[0x38];\n"
         "    fx_VBaseImage shared;              // +0x40\n"
         "};\n"
         "extern int fx_BaseConstructionVBTable[];\n"
         "extern int fx_DerivedConstructionVBTable[];\n"
         "extern void *fx_BaseConstructionVTable[];\n"
         "extern void *fx_DerivedConstructionVTable[];\n"
         "void construct_and_query(fx_VConstructionObject *p) {\n"
         "    p->right.vbptr = fx_BaseConstructionVBTable;\n"
         "    fx_VBaseImage *base_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);\n"
         "    base_phase->vfptr = fx_BaseConstructionVTable;\n"
         "    base_phase->vfptr[0](base_phase);\n"
         "    p->right.vbptr = fx_DerivedConstructionVBTable;\n"
         "    fx_VBaseImage *derived_phase = (fx_VBaseImage *)((char *)p + p->right.vbptr[1]);\n"
         "    derived_phase->vfptr = fx_DerivedConstructionVTable;\n"
         "    derived_phase->vfptr[0](derived_phase);\n"
         "}\n"},
        {base_method_input, *base_method_graph,
         "unsigned int fx_base_constructor_query(fx_VBaseImage *self) {\n"
         "    return self->payload;\n"
         "}\n"},
        {derived_method_input, *derived_method_graph,
         "unsigned int fx_derived_constructor_query(fx_VBaseImage *self) {\n"
         "    return self->payload;\n"
         "}\n"},
    };
    verify_semantic_reports(
        *global_dfg, "VbptrConstructionPhaseTableSelection",
        "The same mutable VRight vbptr slot is written first with a base-constructor vbtable and then with a "
        "derived-constructor vbtable. Both signed entries encode +0x40 from the object origin to the shared VBase "
        "at +0x40, and each vptr store selects its phase's method candidate. The first route proves an exact "
        "SubobjectAt relation; after its CALLIND leaves an unknown memory effect, the second route keeps the exact "
        "candidate but does not claim a second MUST layout relation.",
        report_functions, model,
        {"The base-phase vbptr LOAD is supplied by the base constructor STORE and its table-entry LOAD supports "
         "SubobjectAt(+0x40).",
         "The later derived-phase STORE and LOAD still select the derived vbtable and method candidate, but the "
         "preceding CALLIND leaves memory-effect uncertainty; the model therefore does not claim a second MUST "
         "SubobjectAt relation from that route.",
         "Both method bodies observe the four-byte payload at virtual-base-relative offset +0x08; the later receiver "
         "relation remains conditional and its unresolved frontier is shown explicitly."},
        {"Both CALLINDs retain a residual unknown target alternative, and the later target expression retains the "
         "prior call's effect uncertainty despite its exact phase-specific method candidate."},
        {"The derived-phase call uses the base-constructor table or method after the later vbptr/vptr STOREs.",
         "A later phase inherits the first phase's unconditional layout certainty despite an unresolved call effect."},
        {}, traversal_origins,
        {"The raw report shows both writable object-slot STORE/LOAD routes, both little-endian vbtable entries, and "
         "both vtable relocations. Backward traversal through table data and forward traversal across the conditional "
         "CALLIND inputs remain explicitly partial at the existing memory/interprocedural relation boundaries; only "
         "the first phase has a MUST subobject relation because the next phase crosses an unresolved call effect."});

    const auto captured_spans = spans.spans();
    const auto captured_logs = logs.logs();
    const auto build_span = std::ranges::find(
        captured_spans, "class_recovery.build", &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_spans.end());
    const auto relation_staging_release = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_object_relation_staging",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(relation_staging_release, captured_spans.end());
    /// Reads one integer metric from the captured staging lifecycle span.
    /// @param span Span record that emitted the lifecycle measurement.
    /// @param key Fully qualified telemetry attribute key to inspect.
    /// @return The signed integer value, or no value when the key is absent or has a different type.
    /// @pre The record is a stable copy from the active span capture scope and the key is a bounded metric name.
    /// @post The capture record and telemetry state remain unchanged.
    const auto staging_integer_attribute = [](const recode::observability::telemetry::CapturedSpanRecord& span,
                                               std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(span.attributes, key,
                                                 &recode::observability::telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    // This fixture has one exact base-phase table route. Its proof is already durable in model.relations when the
    // discovery keys and moved-from staging row are dropped; the release metrics pin that ownership boundary.
    EXPECT_EQ(staging_integer_attribute(
                  *relation_staging_release,
                  "class_recovery.object_relation_staging_release.pending_subobject_key_count"),
              std::optional<std::int64_t>{1});
    EXPECT_EQ(staging_integer_attribute(
                  *relation_staging_release,
                  "class_recovery.object_relation_staging_release.pending_subobject_row_count"),
              std::optional<std::int64_t>{1});
    EXPECT_GT(staging_integer_attribute(
                  *relation_staging_release,
                  "class_recovery.object_relation_staging_release.estimated_payload_bytes").value_or(0), 0);
    EXPECT_EQ(staging_integer_attribute(
                  *relation_staging_release,
                  "class_recovery.object_relation_staging_release.remaining_row_count"),
              std::optional<std::int64_t>{0});
    EXPECT_TRUE(std::ranges::any_of(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Released consumed object-relation staging" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "remaining_row_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 0;
               });
    })) << "The lifecycle log must confirm all object-relation staging is released.";
    EXPECT_TRUE(std::ranges::any_of(captured_logs, [](const auto& record) {
        return record.component == "class_recovery";
    }));
}

/// Exercises base-phase and derived-phase virtual dispatch across ordered vptr stores, destruction, and address reuse.
/// Reaching-store routes must select each phase's current table target, while an unresolved deallocator wrapper chain
/// prevents later field observations from being merged into the earlier object view.
TEST(ClassRecoveryDispatchIntegration, SeparatesVptrPhasesAcrossDestructionAndAddressReuse) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    constexpr std::uint64_t entry = 0xd50000U;
    constexpr std::uint64_t object_address = 0x840000U;
    constexpr std::uint64_t initial_vtable = 0x880000U;
    constexpr std::uint64_t entity_vtable = 0x880100U;
    constexpr std::uint64_t vehicle_vtable = 0x880200U;
    constexpr std::uint64_t ped_vtable = 0x880300U;
    constexpr std::uint64_t stale_image_method_entry = 0xd51000U;
    constexpr std::uint64_t entity_destructor_entry = 0xd51100U;
    constexpr std::uint64_t vehicle_destructor_entry = 0xd51200U;
    constexpr std::uint64_t vehicle_query_entry = 0xd51300U;
    constexpr std::uint64_t ped_query_entry = 0xd51400U;
    constexpr std::uint64_t release_adapter_entry = 0xd51500U;
    constexpr std::uint64_t release_wrapper_entry = 0xd51600U;
    constexpr std::uint64_t entity_query_entry = 0xd51700U;
    constexpr std::uint64_t external_deallocator_entry = 0xf00000U;
    const std::string driver_name{"construct_destroy_reuse_image"};

    std::vector<recode::core::Instruction> driver_instructions;
    std::vector<StorageLocation> dispatch_target_locations;
    std::vector<std::array<std::uint64_t, 6U>> dispatch_sites;
    std::uint64_t next_instruction = entry;

    /// Appends one raw Low P-code operation at a unique machine address so vector order is an explicit phase order.
    /// @param pcode Exact operation to install without source-level prototype information.
    /// @param flow Provider control-flow information, including the terminal return marker when applicable.
    /// @return Instruction address used later to recover the operation occurrence and chronological order.
    /// @invariants Addresses increase in execution order and each helper call appends exactly one instruction.
    const auto append_driver_operation = [&](recode::core::PcodeOp pcode,
                                             recode::core::FlowInfo flow = {}) {
        const auto instruction_address = next_instruction++;
        driver_instructions.push_back(one_operation_instruction(
            driver_name, "ram", instruction_address, std::move(pcode), std::move(flow)));
        return instruction_address;
    };

    /// Writes one phase's vtable pointer into the same concrete object storage.
    /// @param vtable Address of the read-only table selected for this construction or destruction phase.
    /// @return Instruction address of the pointer STORE, retained as target-resolution provenance.
    /// @invariants The object address is constant while the table value changes only at this explicit STORE.
    const auto append_vptr_store = [&](std::uint64_t vtable) {
        return append_driver_operation(operation(
            PcodeOpcode::store, std::nullopt,
            {storage("const", 1U, 8U), storage("const", object_address, 8U), storage("const", vtable, 8U)},
            memory_space("ram")));
    };

    /// Loads a vptr and one slot, binds the receiver in RCX, and emits the corresponding indirect call.
    /// @param sequence Unique suffix used for this site's temporary storage identities.
    /// @param slot_offset Byte offset of the function pointer within the selected vtable.
    /// @param reaching_vptr_store Instruction address of the latest STORE expected to supply the vptr LOAD.
    /// @param expected_vtable Table whose immutable slot relocation is expected to resolve the target.
    /// @param expected_target Function entry expected at the selected vtable slot.
    /// @return Call-site and provenance coordinates used by the exact assertions below.
    /// @invariants The target value is loaded through the current object's vptr and the RCX actual is the same object.
    const auto append_dispatch = [&](std::uint32_t sequence, std::uint64_t slot_offset,
                                     std::uint64_t reaching_vptr_store, std::uint64_t expected_vtable,
                                     std::uint64_t expected_target) {
        const auto vptr = storage("unique", entry + 0x100U + sequence * 0x20U, 8U);
        const auto slot = storage("unique", entry + 0x108U + sequence * 0x20U, 8U);
        const auto target = storage("unique", entry + 0x110U + sequence * 0x20U, 8U);
        const auto vptr_load_address = append_driver_operation(operation(
            PcodeOpcode::load, vptr,
            {storage("const", 1U, 8U), storage("const", object_address, 8U)}, memory_space("ram")));
        append_driver_operation(operation(PcodeOpcode::int_add, slot, {vptr, storage("const", slot_offset, 8U)}));
        const auto slot_load_address = append_driver_operation(operation(
            PcodeOpcode::load, target, {storage("const", 1U, 8U), slot}, memory_space("ram")));
        append_driver_operation(operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                                          {storage("const", object_address, 8U)}));
        const auto call_address = append_driver_operation(
            operation(PcodeOpcode::call_ind, std::nullopt, {target}));
        dispatch_target_locations.push_back(target);
        dispatch_sites.push_back({reaching_vptr_store, vptr_load_address, slot_load_address,
                                  call_address, expected_vtable + slot_offset, expected_target});
    };

    const auto entity_construction_store = append_vptr_store(entity_vtable);
    append_dispatch(0U, 0x08U, entity_construction_store, entity_vtable, entity_query_entry);
    const auto vehicle_construction_store = append_vptr_store(vehicle_vtable);
    const auto object_pointer = storage("unique", entry + 0x2f0U, 8U);
    append_driver_operation(operation(PcodeOpcode::copy, object_pointer,
                                      {storage("const", object_address, 8U)}));
    const auto pre_reuse_field_address = storage("unique", entry + 0x300U, 8U);
    const auto pre_reuse_field_value = storage("unique", entry + 0x308U, 4U);
    append_dispatch(1U, 0x08U, vehicle_construction_store, vehicle_vtable, vehicle_query_entry);
    const auto vehicle_destruction_store = append_vptr_store(vehicle_vtable);
    append_dispatch(2U, 0U, vehicle_destruction_store, vehicle_vtable, vehicle_destructor_entry);
    const auto entity_destruction_store = append_vptr_store(entity_vtable);
    append_dispatch(3U, 0U, entity_destruction_store, entity_vtable, entity_destructor_entry);
    // Keep the pre-boundary field observation adjacent to the wrapper call so only its transitive opaque effect can
    // justify a new lifetime view for this same pointer root.
    append_driver_operation(operation(PcodeOpcode::int_add, pre_reuse_field_address,
                                      {object_pointer, storage("const", 0x20U, 8U)}));
    append_driver_operation(operation(PcodeOpcode::load, pre_reuse_field_value,
                                      {storage("const", 1U, 8U), pre_reuse_field_address}, memory_space("ram")));
    append_driver_operation(operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {object_pointer}));
    const auto deallocation_call_address = append_driver_operation(operation(
        PcodeOpcode::call, std::nullopt,
        {storage("const", release_wrapper_entry, 8U), storage("const", object_address, 8U)}));
    const auto reuse_store = append_vptr_store(ped_vtable);
    const auto post_reuse_field_address = storage("unique", entry + 0x310U, 8U);
    const auto post_reuse_field_value = storage("unique", entry + 0x318U, 4U);
    append_driver_operation(operation(PcodeOpcode::int_add, post_reuse_field_address,
                                      {object_pointer, storage("const", 0x20U, 8U)}));
    append_driver_operation(operation(PcodeOpcode::load, post_reuse_field_value,
                                      {storage("const", 1U, 8U), post_reuse_field_address}, memory_space("ram")));
    append_dispatch(4U, 0x08U, reuse_store, ped_vtable, ped_query_entry);
    append_driver_operation(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                             return_flow());
    auto driver_input = function_input(driver_name, "ram", entry, std::move(driver_instructions));
    driver_input.calling_convention_profile = profile;

    /// Builds one receiver method body whose field read distinguishes the ABI-bound object view in reports.
    /// @param name Stable function name shown in call-target and field-provenance tables.
    /// @param function_entry Function entry address used by the vtable relocation.
    /// @param field_offset Concrete byte offset read from the incoming RCX object pointer.
    /// @return ABI-profiled Low P-code function with one four-byte field observation and a return.
    /// @invariants The function body uses no source type, class name, or report oracle during model construction.
    const auto make_receiver_body = [&](std::string name, std::uint64_t function_entry,
                                        std::uint64_t field_offset) {
        const auto field_address = storage("unique", function_entry + 0x100U, 8U);
        const auto field_value = storage("unique", function_entry + 0x108U, 4U);
        auto body = function_input(name, "ram", function_entry, {
            one_operation_instruction(name, "ram", function_entry,
                operation(PcodeOpcode::int_add, field_address,
                          {storage("register", 0x08U, 8U), storage("const", field_offset, 8U)})),
            one_operation_instruction(name, "ram", function_entry + 1U,
                operation(PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
            one_operation_instruction(name, "ram", function_entry + 2U,
                operation(PcodeOpcode::copy, storage("register", 0U, 4U), {field_value})),
            one_operation_instruction(name, "ram", function_entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        });
        body.calling_convention_profile = profile;
        return body;
    };

    const auto stale_method = make_receiver_body("stale_image_virtual_method", stale_image_method_entry, 0x18U);
    const auto entity_destructor = make_receiver_body(
        "entity_virtual_destructor", entity_destructor_entry, 0x10U);
    const auto entity_query = make_receiver_body("entity_virtual_query", entity_query_entry, 0x10U);
    const auto vehicle_destructor = make_receiver_body(
        "vehicle_virtual_destructor", vehicle_destructor_entry, 0x28U);
    const auto vehicle_query = make_receiver_body("vehicle_virtual_query", vehicle_query_entry, 0x20U);
    const auto ped_query = make_receiver_body("ped_virtual_query", ped_query_entry, 0x18U);
    auto release_adapter = function_input("release_object_adapter", "ram", release_adapter_entry, {
        one_operation_instruction("release_object_adapter", "ram", release_adapter_entry,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", external_deallocator_entry, 8U), storage("register", 0x08U, 8U)})),
        one_operation_instruction("release_object_adapter", "ram", release_adapter_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    release_adapter.calling_convention_profile = profile;
    auto release_wrapper = function_input("release_object_wrapper", "ram", release_wrapper_entry, {
        one_operation_instruction("release_object_wrapper", "ram", release_wrapper_entry,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", release_adapter_entry, 8U), storage("register", 0x08U, 8U)})),
        one_operation_instruction("release_object_wrapper", "ram", release_wrapper_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    release_wrapper.calling_convention_profile = profile;
    const auto driver_graph = global_dfg->build_function(driver_input);
    ASSERT_TRUE(driver_graph) << driver_graph.error().message;
    const std::vector<GlobalDfgFunctionInput> receiver_inputs{
        stale_method, entity_destructor, entity_query, vehicle_destructor, vehicle_query, ped_query,
        release_adapter, release_wrapper};
    const auto receiver_graphs = global_dfg->build_functions(receiver_inputs);
    ASSERT_TRUE(receiver_graphs) << receiver_graphs.error().message;

    // The mutable object image begins with an unrelated stale vptr; explicit phase stores must dominate each call.
    std::vector<std::uint8_t> object_bytes(0x40U, 0U);
    /// Creates one immutable table region without embedding executable or mutable object bytes in the fixture.
    /// @param address Base address of the table whose slot contents are supplied by relocations.
    /// @return Read-only, non-executable region large enough for both virtual slots used by this scenario.
    /// @invariants Relocations remain the sole source of function-pointer targets in each table.
    const auto make_table_region = [](std::uint64_t address) {
        return GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, address},
                                          std::vector<std::uint8_t>(0x10U, 0U), true, false, false};
    };
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_address}, object_bytes,
                                   false, false, false},
        make_table_region(initial_vtable), make_table_region(entity_vtable),
        make_table_region(vehicle_vtable), make_table_region(ped_vtable)};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{
        {Address{AddressSpaceId{"ram"}, object_address}, 8U,
         Address{AddressSpaceId{"ram"}, initial_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, initial_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, stale_image_method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, entity_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, entity_destructor_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, entity_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, entity_query_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_destructor_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_query_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, entity_destructor_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, ped_query_entry}, 0, GlobalDfgRelocationKind::absolute},
    };
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = service->build(*global_dfg, "ordered-vptr-lifetimes-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    /// Finds one exact defined SSA output in the driver's canonical graph.
    /// @param selected Storage slice whose output version is requested.
    /// @return Graph value with that storage and a defining operation, or null when the fixture is malformed.
    /// @invariants An implicit input or constant cannot satisfy an output lookup.
    const auto find_driver_output = [&](const StorageLocation& selected) -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& value) {
            return value.storage == selected && value.defining_operation.has_value();
        });
        return found == (*driver_graph)->values.end() ? nullptr : &*found;
    };
    const auto* pre_reuse_value = find_driver_output(pre_reuse_field_value);
    const auto* post_reuse_value = find_driver_output(post_reuse_field_value);
    ASSERT_NE(pre_reuse_value, nullptr);
    ASSERT_NE(post_reuse_value, nullptr);
    const auto wrapper_receiver_copy = std::ranges::find_if(
        (*driver_graph)->operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address.offset + 1U == deallocation_call_address &&
                   operation.low_pcode.opcode == PcodeOpcode::copy && operation.output;
        });
    ASSERT_NE(wrapper_receiver_copy, (*driver_graph)->operations.end());
    const auto wrapper_receiver_value = std::ranges::find_if(
        (*driver_graph)->values, [&](const GlobalDfgValue& value) {
            return value.defining_operation == wrapper_receiver_copy->id &&
                   value.storage == storage("register", 0x08U, 8U);
        });
    ASSERT_NE(wrapper_receiver_value, (*driver_graph)->values.end());
    const auto wrapper_call_operation = std::ranges::find_if(
        (*driver_graph)->operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address.offset == deallocation_call_address &&
                   operation.low_pcode.opcode == PcodeOpcode::call;
        });
    ASSERT_NE(wrapper_call_operation, (*driver_graph)->operations.end());
    const auto wrapper_call_boundary = std::ranges::find(
        (*driver_graph)->call_boundaries, wrapper_call_operation->id, &GlobalDfgCallBoundary::operation);
    ASSERT_NE(wrapper_call_boundary, (*driver_graph)->call_boundaries.end());
    const auto wrapper_receiver_input = global_dfg->resolve_call_input(
        wrapper_call_boundary->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_TRUE(wrapper_receiver_input);
    ASSERT_EQ(wrapper_receiver_input->alternatives.size(), 1U);
    EXPECT_FALSE(wrapper_receiver_input->has_unresolved_remainder);
    EXPECT_EQ(wrapper_receiver_input->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(wrapper_receiver_input->alternatives.front().value.function, driver_input.function.key);
    EXPECT_EQ(wrapper_receiver_input->alternatives.front().value.value_id, wrapper_receiver_value->id)
        << "The local deallocation wrapper must receive the explicit RCX COPY prepared immediately before CALL.";
    const auto pre_reuse_load_occurrence = dispatch_model_occurrence(
        model, driver_input.function.key, SemanticNodeKind::operation, *pre_reuse_value->defining_operation);
    const auto post_reuse_load_occurrence = dispatch_model_occurrence(
        model, driver_input.function.key, SemanticNodeKind::operation, *post_reuse_value->defining_operation);
    ASSERT_TRUE(pre_reuse_load_occurrence);
    ASSERT_TRUE(post_reuse_load_occurrence);
    const auto pre_reuse_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *pre_reuse_load_occurrence;
    });
    const auto post_reuse_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *post_reuse_load_occurrence;
    });
    ASSERT_NE(pre_reuse_field, model.fields.end());
    ASSERT_NE(post_reuse_field, model.fields.end());
    EXPECT_EQ(pre_reuse_field->byte_offset, 0x20);
    EXPECT_EQ(post_reuse_field->byte_offset, 0x20);
    EXPECT_NE(pre_reuse_field->owner_group, post_reuse_field->owner_group)
        << "The unresolved deallocator separates two accesses to the same numeric address into distinct lifetime views.";
    ASSERT_LT(post_reuse_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[post_reuse_field->owner_group].incomplete)
        << "A possible lifetime transition must make the later object view visibly incomplete.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "object_lifetime_may_have_changed" &&
               frontier.object_group == post_reuse_field->owner_group;
    })) << "The new view must explain why pre-deallocation identity and vptr facts were not carried forward.";

    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    for (const auto& target_storage : dispatch_target_locations) {
        const auto* target_value = find_driver_output(target_storage);
        ASSERT_NE(target_value, nullptr);
        traversal_origins.push_back(GlobalDfgSliceOrigin{
            driver_input.function.key, target_value->id, false, (*driver_graph)->graph_version});
    }
    traversal_origins.push_back(GlobalDfgSliceOrigin{
        driver_input.function.key, pre_reuse_value->id, false, (*driver_graph)->graph_version});
    traversal_origins.push_back(GlobalDfgSliceOrigin{
        driver_input.function.key, post_reuse_value->id, false, (*driver_graph)->graph_version});

    const std::array<std::uint64_t, 5U> expected_dispatch_targets{
        entity_query_entry, vehicle_query_entry, vehicle_destructor_entry, entity_destructor_entry, ped_query_entry};
    ASSERT_EQ(dispatch_sites.size(), expected_dispatch_targets.size())
        << "The fixture must cover base construction, derived operation, both destructor phases, and address reuse.";
    EXPECT_LT(entity_construction_store, dispatch_sites[0U][3U]);
    EXPECT_LT(dispatch_sites[0U][3U], vehicle_construction_store)
        << "The Entity virtual query must execute while the base-construction table is current.";
    EXPECT_LT(vehicle_construction_store, dispatch_sites[1U][3U])
        << "The Vehicle query must execute only after the derived vptr store supersedes the base vptr.";
    for (std::size_t index = 0U; index < dispatch_sites.size(); ++index) {
        const auto& site = dispatch_sites[index];
        const auto call_operation = std::ranges::find_if(
            (*driver_graph)->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.instruction_address.offset == site[3] &&
                       candidate.low_pcode.opcode == PcodeOpcode::call_ind;
            });
        ASSERT_NE(call_operation, (*driver_graph)->operations.end());
        const auto call_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, call_operation->id);
        ASSERT_TRUE(call_occurrence);
        const auto target_fact = std::ranges::find(model.indirect_call_targets, *call_occurrence,
                                                    &SemanticIndirectCallTargetFact::call_occurrence);
        ASSERT_NE(target_fact, model.indirect_call_targets.end());
        ASSERT_EQ(target_fact->candidate_entries.size(), 1U);
        EXPECT_EQ(target_fact->candidate_entries.front().offset, expected_dispatch_targets[index])
            << "The target must follow the vptr installed for this exact construction/destruction/reuse phase.";
        EXPECT_EQ(target_fact->candidate_entries.front().offset, site[5]);
        if (index == 0U)
            EXPECT_TRUE(target_fact->expression_resolution_complete)
                << "The first post-construction call has no earlier unresolved call effect.";
        else
            EXPECT_FALSE(target_fact->expression_resolution_complete)
                << "Later phase targets retain their exact candidate but stay incomplete across unresolved prior calls.";
        EXPECT_TRUE(target_fact->residual_unknown)
            << "Static slot evidence gives a concrete candidate but does not prove the runtime target set exhaustive.";
        EXPECT_NE(target_fact->candidate_entries.front().offset, stale_image_method_entry)
            << "The object's old load-time vptr must not survive a dominating construction or reuse STORE.";

        const auto reaching_store = std::ranges::find_if(
            (*driver_graph)->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.instruction_address.offset == site[0] &&
                       candidate.low_pcode.opcode == PcodeOpcode::store;
            });
        const auto vptr_load = std::ranges::find_if(
            (*driver_graph)->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.instruction_address.offset == site[1] &&
                       candidate.low_pcode.opcode == PcodeOpcode::load;
            });
        ASSERT_NE(reaching_store, (*driver_graph)->operations.end());
        ASSERT_NE(vptr_load, (*driver_graph)->operations.end());
        const auto store_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, reaching_store->id);
        const auto vptr_load_occurrence = dispatch_model_occurrence(
            model, driver_input.function.key, SemanticNodeKind::operation, vptr_load->id);
        ASSERT_TRUE(store_occurrence);
        ASSERT_TRUE(vptr_load_occurrence);
        EXPECT_TRUE(std::ranges::any_of(target_fact->value_flow_edges, [&](const auto& edge) {
            return edge.source_occurrence == *store_occurrence &&
                   edge.destination_occurrence == *vptr_load_occurrence &&
                   edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load;
        })) << "Every phase-specific virtual target must retain the exact reaching vptr STORE route.";
        EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const SemanticMachineDataReadFact& read) {
            return read.address.offset == site[4] && read.width_bytes == 8U && read.read_only &&
                   read.relocation_kind == GlobalDfgRelocationKind::absolute &&
                   read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
        })) << "The selected function pointer must come from that phase's exact immutable table slot.";
    }
    EXPECT_EQ(std::ranges::count_if(model.indirect_call_targets, [&](const auto& target) {
        return target.candidate_entries.size() == 1U &&
               target.candidate_entries.front().offset == stale_image_method_entry;
    }), 0);
    EXPECT_LT(entity_construction_store, vehicle_construction_store);
    EXPECT_LT(vehicle_construction_store, vehicle_destruction_store);
    EXPECT_LT(vehicle_destruction_store, entity_destruction_store);
    EXPECT_LT(entity_destruction_store, deallocation_call_address);
    EXPECT_LT(deallocation_call_address, reuse_store);

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                               &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto lifetime_count = std::ranges::find(
        build_span->attributes, "class_recovery.possible_lifetime_boundary_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(lifetime_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(lifetime_count->value));
    EXPECT_GE(std::get<std::int64_t>(lifetime_count->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "possible_lifetime_boundary_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    })) << "The lifecycle uncertainty should be countable without logging object bytes or pointer payloads.";

    /// Selects the graph corresponding to one receiver body in the same order as its batch build input.
    /// @param index Zero-based receiver position in receiver_inputs and receiver_graphs.
    /// @return Immutable graph handle used by the report generator for that function.
    /// @pre The index is within receiver_graphs; the fixture creates and asserts the complete batch first.
    const auto graph_for = [&](std::size_t index) -> std::shared_ptr<const GlobalDfgLocalGraph> {
        return (*receiver_graphs)[index];
    };
    const std::vector<SemanticReportFunction> report_functions{
        {driver_input, *driver_graph,
         "struct EntityImage { void **vptr; unsigned long long id; unsigned int value; }; // value +0x10\n"
         "struct VehicleImage : EntityImage {\n"
         "    unsigned long long reserved_18;\n"
         "    unsigned int vehicle_value; // +0x20\n"
         "    unsigned int reserved_24;\n"
         "    unsigned int destructor_marker; // +0x28\n"
         "};\n"
         "struct PedImage : EntityImage { unsigned int ped_value; }; // +0x18\n"
         "void release_object_adapter(void *p) { external_deallocate(p); }\n"
         "void release_object_wrapper(void *p) { release_object_adapter(p); }\n"
         "void construct_destroy_reuse(EntityImage *p) {\n"
         "    p->vptr = VT_Entity;             // Base construction phase.\n"
         "    p->vptr[1](p);                   // Entity-phase query before derived construction.\n"
         "    p->vptr = VT_Vehicle;            // Derived construction completes.\n"
         "    p->vptr[1](p);                   // Vehicle virtual query.\n"
         "    p->vptr = VT_Vehicle;            // Derived destructor phase.\n"
         "    p->vptr[0](p);                   // Possible virtual destructor slot.\n"
         "    p->vptr = VT_Entity;             // Base destructor phase.\n"
         "    p->vptr[0](p);\n"
         "    release_object_wrapper(p);\n"
         "    p->vptr = VT_Ped;                // The same address starts another lifetime.\n"
         "    p->vptr[1](p);\n"
         "}\n",
         machine_data_regions, machine_data_relocations},
        {stale_method, graph_for(0U),
         "unsigned stale_image_virtual_method(void *raw) { return *(unsigned int *)((char *)raw + 0x18); }"},
        {entity_destructor, graph_for(1U),
         "void entity_virtual_destructor(EntityImage *p) { (void)p->value; }"},
        {entity_query, graph_for(2U),
         "unsigned entity_virtual_query(EntityImage *p) { return p->value; }"},
        {vehicle_destructor, graph_for(3U),
         "void vehicle_virtual_destructor(VehicleImage *p) { (void)p->destructor_marker; }"},
        {vehicle_query, graph_for(4U),
         "unsigned vehicle_virtual_query(VehicleImage *p) { return p->vehicle_value; }"},
        {ped_query, graph_for(5U),
         "unsigned ped_virtual_query(PedImage *p) { return p->ped_value; }"},
         {release_adapter, graph_for(6U),
          "void release_object_adapter(void *p) { external_deallocate(p); }"},
         {release_wrapper, graph_for(7U),
          "void release_object_wrapper(void *p) { release_object_adapter(p); }"},
    };
    verify_semantic_reports(
        *global_dfg, "VptrTransitionsFollowConstructionAndDestructionPhases",
        "One object address receives a base-construction vptr and dispatches an Entity query before the derived "
         "constructor replaces it with a Vehicle vptr and dispatches a Vehicle query. Later calls follow the derived "
         "and base destructor phases, an unresolved deallocation wrapper chain, and a Ped vptr installed for address "
         "reuse. Each virtual call retains its current reaching STORE and residual target uncertainty.",
        report_functions, model,
        {"The five CALLIND sites resolve respectively to Entity query, Vehicle query, Vehicle destructor, Entity "
         "destructor, and Ped query using each phase's current vptr STORE and table relocation.",
         "The Vehicle and Ped field reads at the same numeric address remain in distinct object groups after the "
         "unresolved deallocation boundary.",
         "Each target fact retains the exact reaching vptr STORE, vptr LOAD, and immutable function-slot relocation."},
         {"The deallocator is external and unresolved behind two known direct-call wrappers, so the model propagates "
          "a possible lifetime boundary to the caller while retaining residual unknown dispatch alternatives.",
         "Slot zero is a destructor candidate because it resolves to the supplied destructor bodies; the model does "
         "not prove a universal ABI rule or a closed-world target set."},
        {"The initial mutable-image vptr target is never retained after the first explicit STORE, and the earlier "
          "Entity-phase target does not remain concurrent with the later Vehicle target.",
         "The pre-deallocation and reused-object field observations are not asserted to describe one live object."},
        {}, std::move(traversal_origins),
         {"The Low P-code operation order records Entity vptr installation and dispatch before Vehicle installation, "
          "then Vehicle query and derived destructor "
          "dispatch, base destructor dispatch, a direct wrapper and adapter chain ending in an unresolved external "
          "deallocator, then Ped installation at the same address.",
         "The installed object bytes begin with a different vptr relocation; phase-specific target facts must follow "
         "the local STOREs instead of reading that stale image value."});
}

/// Verifies lifetime history follows CFG paths when a conditional opaque call reaches a lower-address merge block.
/// The fixture is laid out with the merge before the call block so a linear instruction scan would miss the effect.
TEST(ClassRecoveryDispatchIntegration, JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t entry = 0xd52000U;
    constexpr std::uint64_t opaque_target = 0xf12000U;
    const std::string function_name{"cfg_lifetime_history_join"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto before_address = storage("unique", entry + 0x100U, 8U);
    const auto before_value = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x10cU, 1U);
    const auto after_address = storage("unique", entry + 0x110U, 8U);
    const auto after_value = storage("unique", entry + 0x118U, 4U);
    const auto merge_address = entry + 0x10U;
    const auto call_block_address = entry + 0x20U;
    auto profiled_input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, before_address, {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, before_value,
                      {storage("const", 1U, 8U), before_address}, memory_space("ram")),
            operation(PcodeOpcode::int_not_equal, condition,
                      {storage("const", 1U, 1U), storage("const", 0U, 1U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", call_block_address, 8U), condition}),
        }, conditional_flow("ram", call_block_address)),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_address, 8U)}),
            branch_flow("ram", merge_address)),
        instruction(function_name, Address{AddressSpaceId{"ram"}, merge_address}, {
            operation(PcodeOpcode::int_add, after_address, {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, after_value,
                      {storage("const", 1U, 8U), after_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(function_name, Address{AddressSpaceId{"ram"}, call_block_address}, {
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", opaque_target, 8U), receiver}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", merge_address, 8U)}),
        }, branch_flow("ram", merge_address)),
    });
    profiled_input.calling_convention_profile = **profile_result;
    const auto graph = global_dfg->build_function(profiled_input);
    ASSERT_TRUE(graph) << graph.error().message;

    /// Finds one exact field LOAD by its instruction address without relying on generated local IDs.
    /// @param address Instruction address that owns the expected LOAD operation.
    /// @return Local operation ID or an empty value when the fixture lost its machine access.
    /// @pre The graph was built from profiled_input and retains canonical Low P-code operations.
    const auto load_operation_at = [&](std::uint64_t address) -> std::optional<GlobalDfgId> {
        const auto operation_record = std::ranges::find_if((*graph)->operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == address &&
                   candidate.low_pcode.opcode == PcodeOpcode::load;
        });
        if (operation_record == (*graph)->operations.end())
            return std::nullopt;
        return operation_record->id;
    };
    const auto before_load = load_operation_at(entry);
    const auto after_load = load_operation_at(merge_address);
    const auto opaque_call = std::ranges::find_if((*graph)->call_boundaries, [&](const auto& boundary) {
        const auto operation_record = std::ranges::find((*graph)->operations, boundary.operation,
                                                        &GlobalDfgOperation::id);
        return operation_record != (*graph)->operations.end() &&
               operation_record->instruction_address.offset == call_block_address;
    });
    ASSERT_TRUE(before_load);
    ASSERT_TRUE(after_load);
    ASSERT_NE(opaque_call, (*graph)->call_boundaries.end());
    const auto before_load_operation = std::ranges::find((*graph)->operations, *before_load,
                                                         &GlobalDfgOperation::id);
    const auto after_load_operation = std::ranges::find((*graph)->operations, *after_load,
                                                        &GlobalDfgOperation::id);
    const auto call_operation = std::ranges::find((*graph)->operations, opaque_call->operation,
                                                  &GlobalDfgOperation::id);
    ASSERT_NE(before_load_operation, (*graph)->operations.end());
    ASSERT_NE(after_load_operation, (*graph)->operations.end());
    ASSERT_NE(call_operation, (*graph)->operations.end());
    EXPECT_LT(after_load_operation, call_operation)
        << "The address-ordered graph intentionally lists the merge read before the opaque-call block.";

    const auto model_result = service->build(*global_dfg, "cfg-lifetime-history-join-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto before_occurrence = dispatch_model_occurrence(
        model, profiled_input.function.key, SemanticNodeKind::operation, *before_load);
    const auto after_occurrence = dispatch_model_occurrence(
        model, profiled_input.function.key, SemanticNodeKind::operation, *after_load);
    ASSERT_TRUE(before_occurrence);
    ASSERT_TRUE(after_occurrence);

    /// Locates the field evidence row associated with one exact LOAD operation occurrence.
    /// @param occurrence Model occurrence ID of the LOAD operation.
    /// @return Field observation iterator, or model.fields.end() when no layout evidence was produced.
    /// @pre The occurrence comes from the current built model.
    const auto field_for_operation = [&](std::uint32_t occurrence) {
        return std::ranges::find(model.fields, occurrence, &SemanticFieldObservation::operation_occurrence);
    };
    const auto before_field = field_for_operation(*before_occurrence);
    const auto after_field = field_for_operation(*after_occurrence);
    ASSERT_NE(before_field, model.fields.end());
    ASSERT_NE(after_field, model.fields.end());
    EXPECT_EQ(before_field->byte_offset, 0x20);
    EXPECT_EQ(after_field->byte_offset, 0x20);
    EXPECT_NE(before_field->owner_group, after_field->owner_group)
        << "The CFG path through the unresolved call must create a separate merged lifetime view.";
    ASSERT_LT(after_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[after_field->owner_group].incomplete)
        << "One predecessor has crossed an opaque lifetime boundary and the other has not.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "lifetime_history_join_is_ambiguous" &&
               frontier.occurrence == *after_occurrence && frontier.object_group == after_field->owner_group;
    })) << "The merged observation must explain that predecessor lifetime histories disagree.";

    /// Finds the value emitted by one memory LOAD while preserving the exact operation-to-value anchor.
    /// @param operation_id Local ID of the memory LOAD operation.
    /// @param selected_storage Expected output storage slice from the fixture.
    /// @return Matching graph value or null when the LOAD output was not retained.
    /// @pre operation_id identifies a LOAD in the current graph.
    const auto load_value_for = [&](GlobalDfgId operation_id,
                                    const StorageLocation& selected_storage) -> const GlobalDfgValue* {
        const auto value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected_storage && candidate.defining_operation == operation_id;
        });
        return value == (*graph)->values.end() ? nullptr : &*value;
    };
    const auto* before_value_record = load_value_for(*before_load, before_value);
    const auto* after_value_record = load_value_for(*after_load, after_value);
    ASSERT_NE(before_value_record, nullptr);
    ASSERT_NE(after_value_record, nullptr);

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                               &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const auto& attribute) {
        return attribute.key == "class_recovery.possible_lifetime_boundary_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) >= 1;
    })) << "The possible external effect remains visible in aggregate build telemetry.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               std::ranges::any_of(record.fields, [](const auto& field) {
                   return field.key == "possible_lifetime_boundary_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        profiled_input, *graph,
        "struct ReusedAddress { unsigned int value; };\n"
        "void conditional_lifetime_path(ReusedAddress *p, bool release) {\n"
        "    unsigned int before = p->value;\n"
        "    if (release) external_deallocate(p);\n"
        "    unsigned int after = p->value; // One incoming path crossed an opaque call.\n"
        "}\n"}};
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        profiled_input.function.key, before_value_record->id, false, (*graph)->graph_version}, {
        profiled_input.function.key, after_value_record->id, false, (*graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "LifetimeHistoryUsesCfgNotAddressOrder",
        "The merge block has a lower address than the conditional call block. Lifetime views must therefore follow "
        "actual CFG predecessor histories rather than assigning epochs by the graph's address-ordered operation list.",
        report_functions, model,
        {"The pre-branch and post-merge field reads both use receiver displacement +0x20.",
         "The unresolved direct call is reachable on one predecessor only, so the merged object view is incomplete."},
        {"The after-read path may refer to replacement storage when the call path releases the original object."},
        {"The post-merge access is the same complete runtime object on every predecessor."},
        {}, traversal_origins,
        {"The raw graph address order places the merge read before the call block; the semantic model must still "
         "join the effect from the call predecessor and keep the post-merge field view separate."});

    const auto captured_spans = spans.spans();
    const auto captured_logs = logs.logs();
    const auto object_view_release = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_object_view_staging",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(object_view_release, captured_spans.end());
    const auto field_index_stage = std::ranges::find(
        captured_spans, "class_recovery.compact_field_index",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(field_index_stage, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), object_view_release),
              std::ranges::distance(captured_spans.begin(), field_index_stage))
        << "Object-view certainty staging must end before the next field-index pass.";
    /// Reads a named integer metric from the captured object-view staging span.
    /// @param span Span record that emitted the lifecycle measurement.
    /// @param key Fully qualified telemetry attribute key to inspect.
    /// @return The signed integer value, or no value if the attribute is absent or not an integer.
    /// @pre The record is an owned copy from this test's active span capture scope.
    /// @post The capture record and telemetry state remain unchanged.
    const auto object_view_integer_attribute = [](
        const recode::observability::telemetry::CapturedSpanRecord& span,
        std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(span.attributes, key,
                                                 &recode::observability::telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    // The fixture proves that a branch-joined lifetime history is ambiguous; preserve its durable frontier even
    // though the temporary operation-membership and emitted-frontier deduplication keys are reclaimed.
    EXPECT_GT(object_view_integer_attribute(
                  *object_view_release,
                  "class_recovery.object_view_staging_release.lifetime_history_ambiguous_operation_count").value_or(0),
              0);
    EXPECT_GT(object_view_integer_attribute(
                  *object_view_release,
                  "class_recovery.object_view_staging_release.emitted_ambiguous_lifetime_frontier_key_count").value_or(0),
              0);
    const auto first_root_epoch_entries = object_view_integer_attribute(
        *object_view_release,
        "class_recovery.object_view_staging_release.first_root_lifetime_epoch_entry_count");
    ASSERT_TRUE(first_root_epoch_entries);
    EXPECT_GT(*first_root_epoch_entries, 0)
        << "Both accesses to the receiver root must use the first-epoch index to detect the changed lifetime view.";
    EXPECT_TRUE(object_view_integer_attribute(
                    *object_view_release,
                    "class_recovery.object_view_staging_release.resolved_address_support_root_count").has_value());
    EXPECT_GT(object_view_integer_attribute(
                  *object_view_release,
                  "class_recovery.object_view_staging_release.estimated_payload_bytes").value_or(0),
              0);
    EXPECT_EQ(object_view_integer_attribute(
                  *object_view_release,
                  "class_recovery.object_view_staging_release.remaining_row_count"),
              std::optional<std::int64_t>{0});
    EXPECT_TRUE(std::ranges::any_of(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Released consumed object-view staging" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "remaining_row_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 0;
               });
    })) << "The aggregate lifecycle log must confirm the object-view staging rows were reclaimed.";
    const auto first_root_epoch_log = std::ranges::find_if(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Released consumed object-view staging" &&
               std::ranges::any_of(record.fields, [](const recode::observability::telemetry::Field& field) {
                   return field.key == "first_root_lifetime_epoch_entry_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) > 0;
               });
    });
    ASSERT_NE(first_root_epoch_log, captured_logs.end());
    const auto logged_first_root_epoch_entries = std::ranges::find(
        first_root_epoch_log->fields, "first_root_lifetime_epoch_entry_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(logged_first_root_epoch_entries, first_root_epoch_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(logged_first_root_epoch_entries->value));
    EXPECT_EQ(*first_root_epoch_entries,
              std::get<std::int64_t>(logged_first_root_epoch_entries->value));
}

/// Verifies a lifetime-changing call in a loop converges to one explicitly incomplete abstract object view.
/// Repeated dynamic visits reuse one static call-site identity, so the model must expose iteration uncertainty.
TEST(ClassRecoveryDispatchIntegration, MarksLoopCarriedLifetimeHistoryIncomplete) {
    recode::observability::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t entry = 0xd53000U;
    constexpr std::uint64_t opaque_target = 0xf13000U;
    const std::string function_name{"loop_carried_lifetime_history"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto stable_pointer = storage("unique", entry + 0x100U, 8U);
    const auto before_address = storage("unique", entry + 0x108U, 8U);
    const auto before_value = storage("unique", entry + 0x110U, 4U);
    const auto before_consumer = storage("unique", entry + 0x114U, 4U);
    const auto after_address = storage("unique", entry + 0x118U, 8U);
    const auto after_value = storage("unique", entry + 0x120U, 4U);
    const auto repeat_condition = storage("unique", entry + 0x124U, 1U);
    auto profiled_input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, stable_pointer, {receiver}),
            operation(PcodeOpcode::int_add, before_address,
                      {stable_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, before_value,
                      {storage("const", 1U, 8U), before_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, before_consumer, {before_value}),
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", opaque_target, 8U), receiver}),
            operation(PcodeOpcode::int_add, after_address,
                      {stable_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, after_value,
                      {storage("const", 1U, 8U), after_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {after_value}),
            operation(PcodeOpcode::int_not_equal, repeat_condition,
                      {storage("const", 1U, 1U), storage("const", 0U, 1U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry, 8U), repeat_condition}),
        }, conditional_flow("ram", entry)),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    profiled_input.calling_convention_profile = **profile_result;
    const auto graph = global_dfg->build_function(profiled_input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto loop_header = std::ranges::find_if((*graph)->blocks, [&](const GlobalDfgBlock& block) {
        return std::ranges::find(block.instructions, Address{AddressSpaceId{"ram"}, entry}) !=
               block.instructions.end();
    });
    ASSERT_NE(loop_header, (*graph)->blocks.end());
    ASSERT_TRUE(loop_header->is_loop_header)
        << "The fixture must contain a real CFG self-loop so the lifetime dataflow fixed point is exercised.";

    /// Finds the memory LOAD that defines one fixture output slice without assuming its generated SSA identity.
    /// @param output_storage Exact Low P-code output storage for the desired field read.
    /// @return LOAD operation ID or an empty value when the graph does not preserve this access.
    /// @pre output_storage is one of the two explicitly declared unique-space temporaries.
    const auto load_for_storage = [&](const StorageLocation& output_storage) -> std::optional<GlobalDfgId> {
        const auto value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == output_storage && candidate.defining_operation.has_value();
        });
        if (value == (*graph)->values.end())
            return std::nullopt;
        const auto operation_record = std::ranges::find((*graph)->operations, *value->defining_operation,
                                                        &GlobalDfgOperation::id);
        if (operation_record == (*graph)->operations.end() ||
            operation_record->low_pcode.opcode != PcodeOpcode::load)
            return std::nullopt;
        return operation_record->id;
    };
    const auto before_load = load_for_storage(before_value);
    const auto after_load = load_for_storage(after_value);
    ASSERT_TRUE(before_load);
    ASSERT_TRUE(after_load);
    const auto model_result = service->build(*global_dfg, "loop-lifetime-history-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto before_occurrence = dispatch_model_occurrence(
        model, profiled_input.function.key, SemanticNodeKind::operation, *before_load);
    const auto after_occurrence = dispatch_model_occurrence(
        model, profiled_input.function.key, SemanticNodeKind::operation, *after_load);
    ASSERT_TRUE(before_occurrence);
    ASSERT_TRUE(after_occurrence);

    /// Locates one field observation by its exact LOAD operation occurrence.
    /// @param occurrence Model occurrence ID retained for the LOAD operation.
    /// @return Matching field row or model.fields.end() when no row was inferred.
    /// @pre occurrence belongs to the model generated from this loop fixture.
    const auto field_for_operation = [&](std::uint32_t occurrence) {
        return std::ranges::find(model.fields, occurrence, &SemanticFieldObservation::operation_occurrence);
    };
    const auto before_field = field_for_operation(*before_occurrence);
    const auto after_field = field_for_operation(*after_occurrence);
    ASSERT_NE(before_field, model.fields.end());
    ASSERT_NE(after_field, model.fields.end());
    EXPECT_EQ(before_field->byte_offset, 0x20);
    EXPECT_EQ(after_field->byte_offset, 0x20);
    EXPECT_EQ(before_field->owner_group, after_field->owner_group)
        << "Repeated executions of one static boundary are summarized in a bounded loop object view.";
    ASSERT_LT(after_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[after_field->owner_group].incomplete)
        << "The same call site may execute again on the back edge, so one exact dynamic lifetime is not proven.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "lifetime_history_join_is_ambiguous" &&
               frontier.object_group == after_field->owner_group;
    })) << "The loop abstraction must publish its lost lifetime-iteration precision.";

    /// Finds one exact SSA result defined by a requested memory LOAD for report traversal origins.
    /// @param selected_storage Storage slice assigned to the LOAD result.
    /// @param operation_id Defining operation ID verified by load_for_storage.
    /// @return Graph value whose stable local ID can seed a report traversal.
    /// @pre The value was verified as a LOAD result in this graph.
    const auto value_for_load = [&](const StorageLocation& selected_storage,
                                    GlobalDfgId operation_id) -> const GlobalDfgValue* {
        const auto value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == selected_storage && candidate.defining_operation == operation_id;
        });
        return value == (*graph)->values.end() ? nullptr : &*value;
    };
    const auto* before_value_record = value_for_load(before_value, *before_load);
    const auto* after_value_record = value_for_load(after_value, *after_load);
    ASSERT_NE(before_value_record, nullptr);
    ASSERT_NE(after_value_record, nullptr);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        profiled_input, *graph,
        "struct ReusedAddress { unsigned int value; };\n"
        "void repeated_lifetime(ReusedAddress *p) {\n"
        "    do {\n"
        "        unsigned int before = p->value;\n"
        "        external_deallocate(p);\n"
        "        unsigned int after = p->value;\n"
        "    } while (repeat);\n"
        "}\n"}};
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        profiled_input.function.key, before_value_record->id, false, (*graph)->graph_version}, {
        profiled_input.function.key, after_value_record->id, false, (*graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "LoopCarriedLifetimeHistoryRemainsIncomplete",
        "The function entry contains a loop back edge and an unresolved deallocation call. A finite analysis must "
        "converge without counting dynamic iterations and must keep the shared static view explicitly incomplete.",
        report_functions, model,
        {"Both LOAD operations observe the exact +0x20 field displacement from one stable pointer temporary.",
         "The loop header is a real CFG cycle and the lifetime state reaches a finite fixed point."},
        {"The static boundary can execute more than once, so different dynamic object lifetimes may share this view."},
        {"One static loop-body field group proves one exact dynamic object instance."},
        {}, traversal_origins,
        {"Loop-carried lifetime uncertainty is retained as an explicit frontier instead of recursively expanding the "
         "same call boundary for every possible iteration."});
}

/// Verifies an exact vbptr relocation cannot make an absent vbtable entry appear to be a known virtual-base offset.
/// The field access remains visible for analysis, but no equal-address or subobject proof is allowed without bytes.
TEST(ClassRecoveryDispatchIntegration, KeepsUnmappedVirtualBaseTableEntryUnresolved) {
    recode::observability::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0xd40000U;
    constexpr std::uint64_t object_address = 0x830000U;
    constexpr std::uint64_t external_vbtable = 0x870000U;
    const std::string function_name{"unmapped_vbtable_entry_stays_symbolic"};
    const auto complete_pointer = storage("unique", entry + 0x100U, 8U);
    const auto vbptr_slot = storage("unique", entry + 0x108U, 8U);
    const auto vbptr = storage("unique", entry + 0x110U, 8U);
    const auto entry_address = storage("unique", entry + 0x118U, 8U);
    const auto delta32 = storage("unique", entry + 0x120U, 4U);
    const auto delta64 = storage("unique", entry + 0x128U, 8U);
    const auto virtual_base = storage("unique", entry + 0x130U, 8U);
    const auto field_address = storage("unique", entry + 0x138U, 8U);
    const auto field_value = storage("unique", entry + 0x140U, 4U);
    const auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, complete_pointer, {storage("const", object_address, 8U)}),
            operation(PcodeOpcode::int_add, vbptr_slot,
                      {complete_pointer, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, vbptr,
                      {storage("const", 1U, 8U), vbptr_slot}, memory_space("ram")),
            operation(PcodeOpcode::int_add, entry_address,
                      {vbptr, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, delta32,
                      {storage("const", 1U, 8U), entry_address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, delta64, {delta32}),
            operation(PcodeOpcode::int_add, virtual_base, {vbptr_slot, delta64}),
            operation(PcodeOpcode::int_add, field_address,
                      {virtual_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    // The object pointer is known, but its vbptr resolves outside the installed image and the table bytes are absent.
    const std::vector<std::uint8_t> object_bytes(0x10U, 0U);
    const std::vector<GlobalDfgMachineDataRegion> machine_data_regions{{
        Address{AddressSpaceId{"ram"}, object_address}, object_bytes, true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations{{
        Address{AddressSpaceId{"ram"}, object_address + 0x08U}, 8U,
        Address{AddressSpaceId{"ram"}, external_vbtable}, 0, GlobalDfgRelocationKind::absolute}};
    const auto image_revision = global_dfg->replace_machine_data(machine_data_regions, machine_data_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    // Select the computed pointer SSA version as the stable traversal origin for the partial resolution report.
    const auto* virtual_base_value = [&]() -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
            return value.storage == virtual_base && value.defining_operation.has_value();
        });
        return found == (*graph)->values.end() ? nullptr : &*found;
    }();
    ASSERT_NE(virtual_base_value, nullptr);
    const auto model_result = service->build(*global_dfg, "unmapped-vbtable-entry-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    const auto virtual_base_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, virtual_base_value->id);
    ASSERT_TRUE(virtual_base_occurrence);

    // Keep the source object occurrence separate from the unresolved virtual-base pointer for the negative proof.
    const auto* complete_pointer_value = [&]() -> const GlobalDfgValue* {
        const auto found = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
            return value.storage == complete_pointer && value.defining_operation.has_value();
        });
        return found == (*graph)->values.end() ? nullptr : &*found;
    }();
    ASSERT_NE(complete_pointer_value, nullptr);
    const auto complete_pointer_occurrence = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, complete_pointer_value->id);
    ASSERT_TRUE(complete_pointer_occurrence);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool endpoints_match =
            (relation.source_occurrence == *complete_pointer_occurrence &&
             relation.destination_occurrence == *virtual_base_occurrence) ||
            (relation.source_occurrence == *virtual_base_occurrence &&
             relation.destination_occurrence == *complete_pointer_occurrence);
        return endpoints_match && (relation.kind == SemanticRelationKind::same_object ||
                                   relation.kind == SemanticRelationKind::subobject);
    })) << "The unresolved table load cannot prove the computed pointer equals or adjusts the complete object.";
    EXPECT_FALSE(model.frontiers.empty())
        << "The missing table bytes must remain an explicit analysis frontier instead of a fabricated offset.";
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [&](const SemanticMachineDataReadFact& read) {
        return read.address.offset == object_address + 0x08U && read.width_bytes == 8U && read.read_only &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The known vbptr relocation remains available even though its target table is absent.";
    EXPECT_FALSE(std::ranges::any_of(model.machine_data_reads, [&](const SemanticMachineDataReadFact& read) {
        return read.address.offset == external_vbtable + 4U &&
               read.resolution == SemanticMachineDataReadResolution::read_only_bytes;
    })) << "No read-only-byte fact may be invented for the unmapped signed table entry.";
    const auto field_value_record = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == field_value && value.defining_operation.has_value();
    });
    ASSERT_NE(field_value_record, (*graph)->values.end());
    const auto field_operation = dispatch_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, *field_value_record->defining_operation);
    ASSERT_TRUE(field_operation);
    const auto unresolved_field = std::ranges::find_if(
        model.fields, [&](const SemanticFieldObservation& candidate) {
            return candidate.operation_occurrence == *field_operation;
        });
    ASSERT_NE(unresolved_field, model.fields.end());
    EXPECT_EQ(unresolved_field->byte_offset, 0x08)
        << "The +0x08 access is exact relative to its computed pointer even while that pointer's owner is unknown.";
    EXPECT_EQ(unresolved_field->access_width_bytes, 4U);
    ASSERT_LT(unresolved_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[unresolved_field->owner_group].incomplete);
    EXPECT_TRUE(!model.object_groups[unresolved_field->owner_group].origin ||
                model.object_groups[unresolved_field->owner_group].origin->kind == SemanticObjectOriginKind::unknown)
        << "The relative field row must not silently acquire the complete object's absolute origin.";

    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        input.function.key, virtual_base_value->id, false, (*graph)->graph_version}};
    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct fx_VirtualBase { unsigned long long identity; unsigned int shared_value; };\n"
        "struct fx_Derived : virtual fx_VirtualBase { unsigned int own_value; };\n"
        "void inspect_unknown_table(void) {\n"
        "    fx_Derived *object = (fx_Derived *)0x830000;\n"
        "    void **vbtable = *(void ***)((char *)object + 0x08);\n"
        "    int signed_delta = *(int *)((char *)vbtable + 0x04); // The table is outside the captured image.\n"
        "    fx_VirtualBase *base = (fx_VirtualBase *)((char *)object + 0x08 + signed_delta);\n"
        "    unsigned int value = base->shared_value;\n"
        "}\n",
        machine_data_regions, machine_data_relocations}};
    verify_semantic_reports(
        *global_dfg, "UnmappedVbtableEntryRemainsUnresolved",
        "An exact vbptr relocation points to an external address, but no bytes for its signed vbtable entry are "
        "installed. The service must preserve the address dependency and mark the derived field owner unresolved.",
        report_functions, model,
        {"The object vbptr slot resolves to ram:0x870000 through an exact absolute relocation.",
         "The table-entry LOAD at ram:0x870004 has no captured bytes, so no exact virtual-base address is known."},
        {"A virtual-base displacement may exist at runtime, but its value and resulting object identity are unknown."},
        {"No fixed virtual-base offset or must-strength SameObject relation is inferred from the missing table entry; "
         "the exact field +0x08 remains relative only to the unresolved computed pointer view."},
        {}, traversal_origins,
        {"The image section lists the known object relocation and leaves the external table unmapped; traversal "
         "ends at the table-entry dependency frontier rather than a guessed constant."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
}

/// Verifies that a trusted exact-address summary controls only lifetime-history splitting for an external call.
/// The identical Low P-code body is analyzed twice so the test can distinguish a proven no-end summary from a
/// possible lifetime-ending effect while keeping unknown memory effects outside this narrow contract.
TEST(ClassRecoveryDispatchIntegration, AppliesExternalLifetimeEffectContracts) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0xd54000U;
    constexpr std::uint64_t external_target = 0xf14000U;
    const std::string function_name{"external_lifetime_contract_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto stable_pointer = storage("unique", entry + 0xf8U, 8U);
    const auto before_address = storage("unique", entry + 0x100U, 8U);
    const auto before_value = storage("unique", entry + 0x108U, 4U);
    const auto before_consumer = storage("unique", entry + 0x10cU, 4U);
    const auto after_address = storage("unique", entry + 0x110U, 8U);
    const auto after_value = storage("unique", entry + 0x118U, 4U);
    const auto after_consumer = storage("unique", entry + 0x11cU, 4U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, stable_pointer, {receiver}),
            operation(PcodeOpcode::int_add, before_address,
                      {stable_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, before_value,
                      {storage("const", 1U, 8U), before_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, before_consumer, {before_value}),
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", external_target, 8U), receiver}),
            operation(PcodeOpcode::int_add, after_address,
                      {stable_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, after_value,
                      {storage("const", 1U, 8U), after_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, after_consumer, {after_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    // The service must canonicalize contracts without cloning their owning strings into a staging vector.
    // Reversing provider order must leave both compact table order and the durable model identity unchanged.
    ClassRecoveryBuildPolicy contract_order_policy;
    contract_order_policy.external_lifetime_effect_contracts = {
        SemanticExternalLifetimeEffectContract{
            "external.lifetime.later.v1", Address{AddressSpaceId{"ram"}, external_target + 0x10U}, true},
        SemanticExternalLifetimeEffectContract{
            "external.lifetime.earlier.v1", Address{AddressSpaceId{"ram"}, external_target}, false},
    };
    contract_order_policy.external_memory_no_write_contracts = {
        SemanticExternalMemoryNoWriteContract{
            "external.no_write.later.v1", Address{AddressSpaceId{"ram"}, external_target + 0x30U}},
        SemanticExternalMemoryNoWriteContract{
            "external.no_write.earlier.v1", Address{AddressSpaceId{"ram"}, external_target + 0x20U}},
    };
    const auto ordered_contract_model =
        service->build(*global_dfg, "external-effect-contract-ordering", contract_order_policy);
    ASSERT_TRUE(ordered_contract_model) << ordered_contract_model.error().message;
    ASSERT_EQ((*ordered_contract_model)->external_lifetime_effect_contracts.size(), 2U);
    ASSERT_EQ((*ordered_contract_model)->external_memory_no_write_contracts.size(), 2U);
    EXPECT_EQ((*ordered_contract_model)->external_lifetime_effect_contracts.get(0U).contract_id,
              "external.lifetime.earlier.v1");
    EXPECT_EQ((*ordered_contract_model)->external_lifetime_effect_contracts.get(1U).contract_id,
              "external.lifetime.later.v1");
    EXPECT_EQ((*ordered_contract_model)->external_memory_no_write_contracts.get(0U).contract_id,
              "external.no_write.earlier.v1");
    EXPECT_EQ((*ordered_contract_model)->external_memory_no_write_contracts.get(1U).contract_id,
              "external.no_write.later.v1");

    std::ranges::reverse(contract_order_policy.external_lifetime_effect_contracts);
    std::ranges::reverse(contract_order_policy.external_memory_no_write_contracts);
    const auto reversed_contract_model =
        service->build(*global_dfg, "external-effect-contract-ordering", contract_order_policy);
    ASSERT_TRUE(reversed_contract_model) << reversed_contract_model.error().message;
    EXPECT_EQ((*reversed_contract_model)->model_id, (*ordered_contract_model)->model_id);

    /// Returns the semantic field row created by one known Low P-code LOAD destination.
    /// @param model Model built from input using one external lifetime contract.
    /// @param load_output Storage assigned to the selected LOAD result.
    /// @return Field row for that LOAD, or no value when address ownership was not recovered.
    /// @pre model was built from the graph and the LOAD output is an exact SSA value in that graph.
    std::deque<SemanticFieldObservation> retained_contract_field_rows;
    const auto field_for_load = [&](const ProgramSemanticModel& model,
                                    const StorageLocation& load_output) -> const SemanticFieldObservation* {
        const auto value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.storage == load_output && candidate.defining_operation.has_value();
        });
        if (value == (*graph)->values.end())
            return nullptr;
        const auto operation_occurrence = dispatch_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, *value->defining_operation);
        if (!operation_occurrence)
            return nullptr;
        const auto field = std::ranges::find(model.fields, *operation_occurrence,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return nullptr;
        retained_contract_field_rows.push_back(*field);
        return &retained_contract_field_rows.back();
    };

    ClassRecoveryBuildPolicy no_end_policy;
    no_end_policy.external_lifetime_effect_contracts.push_back(SemanticExternalLifetimeEffectContract{
        "external.reader.no-object-lifetime-change.v1",
        Address{AddressSpaceId{"ram"}, external_target}, false});
    const auto no_end_model = service->build(*global_dfg, "external-lifetime-contract-no-end-v1", no_end_policy);
    ASSERT_TRUE(no_end_model) << no_end_model.error().message;
    ASSERT_EQ((*no_end_model)->external_lifetime_effect_contracts.size(), 1U);
    const auto* no_end_before = field_for_load(**no_end_model, before_value);
    const auto* no_end_after = field_for_load(**no_end_model, after_value);
    ASSERT_NE(no_end_before, nullptr);
    ASSERT_NE(no_end_after, nullptr);
    EXPECT_EQ(no_end_before->byte_offset, 0x20);
    EXPECT_EQ(no_end_after->byte_offset, 0x20);
    EXPECT_EQ(no_end_before->owner_group, no_end_after->owner_group)
        << "A complete no-lifetime-change contract keeps the same object view across this external call.";
    EXPECT_EQ((*no_end_model)->statistics.functions_scanned, 1U);

    ClassRecoveryBuildPolicy may_end_policy;
    may_end_policy.external_lifetime_effect_contracts.push_back(SemanticExternalLifetimeEffectContract{
        "external.reader.may-end-object-lifetime.v1",
        Address{AddressSpaceId{"ram"}, external_target}, true});
    const auto may_end_model = service->build(*global_dfg, "external-lifetime-contract-may-end-v1", may_end_policy);
    ASSERT_TRUE(may_end_model) << may_end_model.error().message;
    ASSERT_EQ((*may_end_model)->external_lifetime_effect_contracts.size(), 1U);
    const auto* may_end_before = field_for_load(**may_end_model, before_value);
    const auto* may_end_after = field_for_load(**may_end_model, after_value);
    ASSERT_NE(may_end_before, nullptr);
    ASSERT_NE(may_end_after, nullptr);
    EXPECT_EQ(may_end_before->byte_offset, 0x20);
    EXPECT_EQ(may_end_after->byte_offset, 0x20);
    EXPECT_NE(may_end_before->owner_group, may_end_after->owner_group)
        << "An explicit possible-ending effect starts a distinct lifetime view.";
    ASSERT_LT(may_end_after->owner_group, (*may_end_model)->object_groups.size());
    EXPECT_TRUE((*may_end_model)->object_groups[may_end_after->owner_group].incomplete);
    EXPECT_TRUE(std::ranges::any_of((*may_end_model)->frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "object_lifetime_may_have_changed" &&
               frontier.object_group == may_end_after->owner_group;
    })) << "The new view explains that the trusted external summary permits an object lifetime end.";

    // Reusing a caller session label for a new semantic generation must not reuse the old Global DFG query-cache key.
    constexpr std::string_view shared_memory_overlay_session{"external-lifetime-shared-overlay-session-v1"};
    const auto no_end_overlay = service->create_memory_region_overlay(
        **no_end_model, *global_dfg, shared_memory_overlay_session);
    ASSERT_TRUE(no_end_overlay) << no_end_overlay.error().message;
    const auto may_end_overlay = service->create_memory_region_overlay(
        **may_end_model, *global_dfg, shared_memory_overlay_session);
    ASSERT_TRUE(may_end_overlay) << may_end_overlay.error().message;
    const auto no_end_overlay_repeat = service->create_memory_region_overlay(
        **no_end_model, *global_dfg, shared_memory_overlay_session);
    ASSERT_TRUE(no_end_overlay_repeat) << no_end_overlay_repeat.error().message;
    EXPECT_NE((*no_end_overlay)->session_identity, (*may_end_overlay)->session_identity)
        << "One session label must not let changed lifetime/memory views alias in Global DFG's cache key.";
    EXPECT_EQ((*no_end_overlay)->session_identity, (*no_end_overlay_repeat)->session_identity)
        << "The same immutable model generation should still produce a deterministic query-view identity.";
    EXPECT_EQ((*no_end_overlay)->epoch, 1U);
    EXPECT_EQ((*may_end_overlay)->epoch, 1U);

    const auto encoded = service->encode_snapshot(**may_end_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->external_lifetime_effect_contracts.size(), 1U);
    EXPECT_EQ((*decoded)->external_lifetime_effect_contracts.front(),
              (*may_end_model)->external_lifetime_effect_contracts.front());
    EXPECT_EQ((*decoded)->model_id, (*may_end_model)->model_id);
    EXPECT_NE((*no_end_model)->model_id, (*may_end_model)->model_id)
        << "Different trusted effect inputs must produce different durable model identities.";
    const auto captured_spans = spans.spans();
    const auto build_spans = std::ranges::count_if(captured_spans, [](const auto& span) {
        return span.name == "class_recovery.build";
    });
    EXPECT_EQ(build_spans, 4U);
    EXPECT_TRUE(std::ranges::all_of(captured_spans, [](const auto& span) {
        if (span.name != "class_recovery.build")
            return true;
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "class_recovery.external_lifetime_contract_count" &&
                   std::holds_alternative<std::int64_t>(attribute.value) &&
                   (std::get<std::int64_t>(attribute.value) == 1 ||
                    std::get<std::int64_t>(attribute.value) == 2);
        });
    })) << "The request span records the bounded count of explicitly supplied lifetime contracts.";
    const auto contract_handoff_spans = std::ranges::count_if(captured_spans, [](const auto& span) {
        return span.name == "class_recovery.external_effect_contract_handoff";
    });
    EXPECT_EQ(contract_handoff_spans, 4U);
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&ordered_contract_model](const auto& span) {
        if (span.name != "class_recovery.external_effect_contract_handoff")
            return false;
        const auto has_integer = [&span](std::string_view key, std::int64_t expected) {
            return std::ranges::any_of(span.attributes, [key, expected](const auto& attribute) {
                const auto* value = std::get_if<std::int64_t>(&attribute.value);
                return attribute.key == key && value && *value == expected;
            });
        };
        const auto integer_value = [&span](std::string_view key) -> std::optional<std::int64_t> {
            const auto attribute = std::ranges::find_if(span.attributes, [key](const auto& candidate) {
                return candidate.key == key && std::holds_alternative<std::int64_t>(candidate.value);
            });
            return attribute == span.attributes.end()
                ? std::nullopt : std::optional<std::int64_t>{std::get<std::int64_t>(attribute->value)};
        };
        const auto has_positive_integer = [&span](std::string_view key) {
            return std::ranges::any_of(span.attributes, [key](const auto& attribute) {
                const auto* value = std::get_if<std::int64_t>(&attribute.value);
                return attribute.key == key && value && *value > 0;
            });
        };
        const auto has_strategy = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            const auto* value = std::get_if<std::string>(&attribute.value);
            return attribute.key == "class_recovery.external_effect_contract_handoff.strategy" && value &&
                   *value == "sorted_non_owning_source_ordinals";
        });
        const auto has_no_write_release_boundary = std::ranges::any_of(
            span.attributes, [](const auto& attribute) {
                const auto* value = std::get_if<std::string>(&attribute.value);
                return attribute.key ==
                           "class_recovery.external_effect_contract_handoff.no_write_last_consumer" &&
                       value && *value == "compact_contract_row_handoff";
            });
        const auto lifetime_order_bytes = integer_value(
            "class_recovery.external_effect_contract_handoff.lifetime_order_bytes");
        const auto retained_lifetime_order_bytes = integer_value(
            "class_recovery.external_effect_contract_handoff.lifetime_order_retained_bytes");
        const auto no_write_order_bytes = integer_value(
            "class_recovery.external_effect_contract_handoff.no_write_order_bytes");
        const auto released_order_bytes = integer_value(
            "class_recovery.external_effect_contract_handoff.released_order_bytes");
        return has_integer("class_recovery.external_effect_contract_handoff.lifetime_contract_count", 2) &&
            has_integer("class_recovery.external_effect_contract_handoff.no_write_contract_count", 2) &&
            has_integer("class_recovery.external_effect_contract_handoff.lifetime_row_text_bytes",
                        static_cast<std::int64_t>((*ordered_contract_model)->external_lifetime_effect_contracts
                                                      .payload_bytes())) &&
            has_integer("class_recovery.external_effect_contract_handoff.no_write_row_text_bytes",
                        static_cast<std::int64_t>((*ordered_contract_model)->external_memory_no_write_contracts
                                                      .payload_bytes())) &&
            lifetime_order_bytes && retained_lifetime_order_bytes == lifetime_order_bytes &&
            no_write_order_bytes && released_order_bytes == no_write_order_bytes &&
            has_positive_integer("class_recovery.external_effect_contract_handoff.lifetime_order_bytes") &&
            has_positive_integer("class_recovery.external_effect_contract_handoff.no_write_order_bytes") &&
            has_strategy && has_no_write_release_boundary;
    })) << "The contract handoff span reports canonical counts, compact payload sizes, and its non-owning strategy.";
    const auto lifetime_lookup_release_spans = std::ranges::count_if(captured_spans, [](const auto& span) {
        return span.name == "class_recovery.release_external_lifetime_contract_lookup_index";
    });
    EXPECT_EQ(lifetime_lookup_release_spans, 4U);
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "class_recovery.release_external_lifetime_contract_lookup_index")
            return false;
        const auto has_integer = [&span](std::string_view key, std::int64_t expected) {
            return std::ranges::any_of(span.attributes, [key, expected](const auto& attribute) {
                const auto* value = std::get_if<std::int64_t>(&attribute.value);
                return attribute.key == key && value && *value == expected;
            });
        };
        const auto has_string = [&span](std::string_view key, std::string_view expected) {
            return std::ranges::any_of(span.attributes, [key, expected](const auto& attribute) {
                const auto* value = std::get_if<std::string>(&attribute.value);
                return attribute.key == key && value && *value == expected;
            });
        };
        return has_integer("class_recovery.external_lifetime_contract_lookup_release.contract_count", 2) &&
               has_integer("class_recovery.external_lifetime_contract_lookup_release.remaining_bytes", 0) &&
               has_string("class_recovery.external_lifetime_contract_lookup_release.last_consumer",
                          "per_operation_lifetime_epoch_assignment");
    })) << "The exact-target lookup directory remains until its final call-boundary consumer, then reports release.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        return span.name == "class_recovery.create_memory_region_overlay" && std::ranges::any_of(
            span.attributes, [](const auto& attribute) {
                return attribute.key == "class_recovery.memory_overlay.model_generation_bound" &&
                       std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
            });
    })) << "Overlay telemetry must state that query-cache identity includes the semantic model generation.";
    const auto captured_logs = logs.logs();
    EXPECT_TRUE(std::ranges::any_of(captured_logs, [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Built compact external effect contract rows" &&
               std::ranges::any_of(record.fields, [](const auto& field) {
                   return field.key == "strategy" && std::holds_alternative<std::string>(field.value) &&
                       std::get<std::string>(field.value) == "sorted_non_owning_source_ordinals";
               });
    })) << "The compact contract handoff should also be visible in structured logs.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, *graph,
        "struct fx_Object { unsigned int value; };\n"
        "void inspect_external_call(fx_Object *p) {\n"
        "    unsigned int before = p->value;\n"
        "    external_call(p); // The external body is unavailable; only its narrow effect contract is supplied.\n"
        "    unsigned int after = p->value;\n"
        "}\n"}};
    const auto raw_before_value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
        return candidate.storage == before_value;
    });
    const auto raw_after_value = std::ranges::find_if((*graph)->values, [&](const GlobalDfgValue& candidate) {
        return candidate.storage == after_value;
    });
    ASSERT_NE(raw_before_value, (*graph)->values.end());
    ASSERT_NE(raw_after_value, (*graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> origins{{
        input.function.key, raw_before_value->id, false, (*graph)->graph_version}, {
        input.function.key, raw_after_value->id, false, (*graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "ExternalLifetimeContractDeclaresNoEnd",
        "An exact-address external effect contract states that the call cannot end an existing object lifetime. The "
        "semantic view remains continuous while unrelated unknown memory effects stay outside this contract.",
        report_functions, **no_end_model,
        {"Both +0x20 reads share one candidate object view under the explicit no-end contract."},
        {"The external call can still have unmodeled memory effects because the contract covers lifetime only."},
        {"The contract proves allocation behavior, memory contents, a source class name, or a function prototype."},
        {}, origins,
        {"The report compares two builds of identical Low P-code under distinct exact-address lifetime summaries."});
    verify_semantic_reports(
        *global_dfg, "ExternalLifetimeContractAllowsLifetimeEnd",
        "The same external target has a complete summary that permits lifetime termination. The following field "
        "access receives a separate incomplete view and an explicit boundary frontier.",
        report_functions, **may_end_model,
        {"The call site starts a possible lifetime boundary and the later +0x20 read belongs to a new view."},
        {"The second view may refer to replacement storage at the same runtime address."},
        {"The address reuse proves the pre-call and post-call observations belong to one live object."},
        {}, origins,
        {"The external lifetime summary is preserved in the durable model manifest and changes its content identity.",
         "Reusing one caller session label still yields a distinct Global DFG memory-overlay identity for this model generation."});
}

/// Verifies that a callee reached through an image-backed CALLIND can expose a second CALLIND target.
/// The driver first loads the address of A from an exact relocation; A writes B's address into a mutable global
/// slot; the driver then loads that slot and calls B, whose body reads an object field through the original receiver.
/// This scenario requires more than one immutable query-overlay epoch and forbids manual target publication.
TEST(ClassRecoveryDispatchIntegration, VtableDiscoveryUnlocksMoreDiscovery) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    constexpr std::uint64_t driver_entry = 0xd62000U;
    constexpr std::uint64_t writer_entry = 0xd62100U;
    constexpr std::uint64_t reader_entry = 0xd62200U;
    constexpr std::uint64_t image_target_slot = 0x8a0000U;
    constexpr std::uint64_t shared_target_slot = 0x8a0100U;
    const std::string driver_name{"feedback_dispatch_driver"};
    const std::string writer_name{"feedback_target_writer_A"};
    const std::string reader_name{"feedback_field_reader_B"};
    const auto saved_receiver = storage("register", 0x18U, 8U);
    const auto first_target = storage("unique", driver_entry + 0x100U, 8U);
    const auto second_target = storage("unique", driver_entry + 0x108U, 8U);
    const auto second_receiver = storage("register", 0x08U, 8U);
    auto driver = function_input(driver_name, "ram", driver_entry, {
        instruction(driver_name, Address{AddressSpaceId{"ram"}, driver_entry}, {
            operation(PcodeOpcode::copy, saved_receiver, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::load, first_target,
                      {storage("const", 1U, 8U), storage("const", image_target_slot, 8U)},
                      memory_space("ram")),
        }),
        one_operation_instruction(
            driver_name, "ram", driver_entry + 1U,
            operation(PcodeOpcode::call_ind, std::nullopt, {first_target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   first_target, true, false}),
        instruction(driver_name, Address{AddressSpaceId{"ram"}, driver_entry + 2U}, {
            operation(PcodeOpcode::copy, second_receiver, {saved_receiver}),
            operation(PcodeOpcode::load, second_target,
                      {storage("const", 1U, 8U), storage("const", shared_target_slot, 8U)},
                      memory_space("ram")),
        }),
        one_operation_instruction(
            driver_name, "ram", driver_entry + 3U,
            operation(PcodeOpcode::call_ind, std::nullopt, {second_target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   second_target, true, false}),
        one_operation_instruction(
            driver_name, "ram", driver_entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    driver.calling_convention_profile = profile;

    auto writer = function_input(writer_name, "ram", writer_entry, {
        instruction(writer_name, Address{AddressSpaceId{"ram"}, writer_entry}, {
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", shared_target_slot, 8U),
                       storage("const", reader_entry, 8U)}, memory_space("ram")),
        }),
        one_operation_instruction(
            writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    writer.calling_convention_profile = profile;

    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", reader_entry + 0x100U, 8U);
    const auto field_value = storage("unique", reader_entry + 0x108U, 4U);
    const auto returned_field_copy = storage("unique", reader_entry + 0x110U, 4U);
    auto reader = function_input(reader_name, "ram", reader_entry, {
        one_operation_instruction(
            reader_name, "ram", reader_entry,
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(
            reader_name, "ram", reader_entry + 1U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
        one_operation_instruction(
            reader_name, "ram", reader_entry + 2U,
            operation(PcodeOpcode::copy, returned_field_copy, {field_value})),
        one_operation_instruction(
            reader_name, "ram", reader_entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    reader.calling_convention_profile = profile;

    const auto driver_graph = global_dfg->build_function(driver);
    const auto writer_graph = global_dfg->build_function(writer);
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(driver_graph) << driver_graph.error().message;
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    ASSERT_EQ((*driver_graph)->call_boundaries.size(), 2U);

    const auto image_revision = global_dfg->replace_machine_data(
        {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, image_target_slot},
                                    std::vector<std::uint8_t>(8U, 0U), true, false, false},
         GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, shared_target_slot},
                                    std::vector<std::uint8_t>(8U, 0U), false, false, false}},
        {{Address{AddressSpaceId{"ram"}, image_target_slot}, 8U,
          Address{AddressSpaceId{"ram"}, writer_entry}, 0, GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    // Read image bytes and relocation provenance directly before semantic recovery adds any target candidates.
    // The immutable image slot names A; the writable shared slot is mapped but initially contains no target.
    const auto first_slot_read = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, image_target_slot}, 8U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    const auto second_slot_read = global_dfg->read_machine_data(
        Address{AddressSpaceId{"ram"}, shared_target_slot}, 8U,
        GlobalDfgMachineDataReadPolicy{4096U, *image_revision});
    ASSERT_TRUE(first_slot_read) << first_slot_read.error().message;
    ASSERT_TRUE(second_slot_read) << second_slot_read.error().message;
    ASSERT_TRUE(first_slot_read->complete);
    ASSERT_TRUE(second_slot_read->complete);
    ASSERT_EQ(first_slot_read->chunks.size(), 1U);
    ASSERT_EQ(second_slot_read->chunks.size(), 1U);
    EXPECT_TRUE(first_slot_read->chunks.front().read_only);
    EXPECT_FALSE(second_slot_read->chunks.front().read_only);
    ASSERT_EQ(first_slot_read->relocations.size(), 1U);
    ASSERT_TRUE(first_slot_read->relocations.front().target.has_value());
    EXPECT_EQ(*first_slot_read->relocations.front().target, (Address{AddressSpaceId{"ram"}, writer_entry}));
    EXPECT_EQ(first_slot_read->relocations.front().place,
              (Address{AddressSpaceId{"ram"}, image_target_slot}));
    EXPECT_EQ(first_slot_read->relocations.front().width_bytes, 8U);
    EXPECT_EQ(second_slot_read->relocations.size(), 0U);
    EXPECT_EQ(second_slot_read->chunks.front().bytes, (std::vector<std::uint8_t>(8U, 0U)));

    // Independently establish the raw Low P-code route: each absolute slot LOAD supplies the target operand of one
    // unresolved CALLIND, while the target body contains the exact receiver-relative field access.
    const auto driver_operation_at = [&](std::uint64_t address, std::uint32_t ordinal) {
        return std::ranges::find_if((*driver_graph)->operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   candidate.pcode_ordinal == ordinal;
        });
    };
    const auto first_load = driver_operation_at(driver_entry, 1U);
    const auto first_call = driver_operation_at(driver_entry + 1U, 0U);
    const auto second_load = driver_operation_at(driver_entry + 2U, 1U);
    const auto second_call = driver_operation_at(driver_entry + 3U, 0U);
    ASSERT_NE(first_load, (*driver_graph)->operations.end());
    ASSERT_NE(first_call, (*driver_graph)->operations.end());
    ASSERT_NE(second_load, (*driver_graph)->operations.end());
    ASSERT_NE(second_call, (*driver_graph)->operations.end());
    EXPECT_EQ(first_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(second_load->low_pcode.opcode, PcodeOpcode::load);
    EXPECT_EQ(first_call->low_pcode.opcode, PcodeOpcode::call_ind);
    EXPECT_EQ(second_call->low_pcode.opcode, PcodeOpcode::call_ind);
    EXPECT_EQ((*driver_graph)->call_boundaries[0].operation, first_call->id);
    EXPECT_EQ((*driver_graph)->call_boundaries[1].operation, second_call->id);
    EXPECT_TRUE((*driver_graph)->call_boundaries[0].residual_unknown_target);
    EXPECT_TRUE((*driver_graph)->call_boundaries[1].residual_unknown_target);
    const auto first_target_value = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == first_target && value.defining_operation == first_load->id;
    });
    const auto second_target_value = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == second_target && value.defining_operation == second_load->id;
    });
    ASSERT_NE(first_target_value, (*driver_graph)->values.end());
    ASSERT_NE(second_target_value, (*driver_graph)->values.end());
    EXPECT_EQ(first_call->inputs, (std::vector<GlobalDfgId>{first_target_value->id}));
    EXPECT_EQ(second_call->inputs, (std::vector<GlobalDfgId>{second_target_value->id}));
    ASSERT_EQ((*reader_graph)->memory_accesses.size(), 1U);
    EXPECT_EQ((*reader_graph)->memory_accesses.front().size_bytes, 4U);
    EXPECT_FALSE((*reader_graph)->memory_accesses.front().is_write);
    EXPECT_EQ((*reader_graph)->memory_accesses.front().normalized_offset, 0x20);

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "two-stage-indirect-target-feedback";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{driver.function.key, Address{AddressSpaceId{"ram"}, driver_entry}, 1U},
            8U, false, 0, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{driver.function.key, Address{AddressSpaceId{"ram"}, driver_entry + 2U}, 1U},
            8U, false, 0, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{writer.function.key, Address{AddressSpaceId{"ram"}, writer_entry}, 0U},
            8U, true, 0, std::nullopt, false, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{reader.function.key,
                                   Address{AddressSpaceId{"ram"}, reader_entry + 1U}, 0U},
            4U, false, 0x20, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    const std::vector<FixtureOracleFunctionGraph> raw_machine_functions{
        {driver.function.key, *driver_graph}, {writer.function.key, *writer_graph}, {reader.function.key, *reader_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, raw_machine_functions));

    const auto model_result = service->build(*global_dfg, "vtable-feedback-two-step-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.indirect_call_targets.size(), 2U);
    machine_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{reader.function.key,
                                   Address{AddressSpaceId{"ram"}, reader_entry + 1U}, 0U},
            0x20, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    machine_manifest.frontiers = {
        FixtureExpectedFrontier{"call_target_residual_unknown", driver.function.key},
    };
    verify_fixture_semantic_manifest(machine_manifest, model, raw_machine_functions);

    /// Locates the target fact by its source CALLIND operation's stable model occurrence.
    /// @param call Low-P-code call boundary whose target is being verified.
    /// @return Target fact created by automatic discovery for call, or the end iterator if it was omitted.
    /// @pre call belongs to the driver's pinned local graph and model was built from that graph generation.
    const auto target_fact_for = [&](const GlobalDfgCallBoundary& call) {
        const auto operation_occurrence = dispatch_model_occurrence(
            model, driver.function.key, SemanticNodeKind::operation, call.operation);
        if (!operation_occurrence)
            return model.indirect_call_targets.end();
        return std::ranges::find(model.indirect_call_targets, *operation_occurrence,
                                 &SemanticIndirectCallTargetFact::call_occurrence);
    };
    const auto first_target_fact = target_fact_for((*driver_graph)->call_boundaries[0]);
    const auto second_target_fact = target_fact_for((*driver_graph)->call_boundaries[1]);
    ASSERT_NE(first_target_fact, model.indirect_call_targets.end());
    ASSERT_NE(second_target_fact, model.indirect_call_targets.end());
    ASSERT_EQ(first_target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(first_target_fact->candidate_entries.front(), (Address{AddressSpaceId{"ram"}, writer_entry}));
    ASSERT_EQ(second_target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(second_target_fact->candidate_entries.front(), (Address{AddressSpaceId{"ram"}, reader_entry}))
        << "The second target must come from A's interprocedural global STORE, not a manual target row.";
    ASSERT_EQ(first_target_fact->candidate_function_indexes.size(), 1U);
    ASSERT_EQ(second_target_fact->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[first_target_fact->candidate_function_indexes.front()].function, writer.function.key);
    EXPECT_EQ(model.functions[second_target_fact->candidate_function_indexes.front()].function, reader.function.key);
    const auto second_call_occurrence = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation,
        (*driver_graph)->call_boundaries[1].operation);
    ASSERT_TRUE(second_call_occurrence);
    const auto reader_receiver_entry = std::ranges::find_if((*reader_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == receiver;
    });
    ASSERT_NE(reader_receiver_entry, (*reader_graph)->values.end());
    const auto reader_receiver_occurrence = dispatch_model_occurrence(
        model, reader.function.key, SemanticNodeKind::value, reader_receiver_entry->id);
    ASSERT_TRUE(reader_receiver_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == *reader_receiver_occurrence &&
               relation.boundary_occurrence == *second_call_occurrence;
    })) << "The discovered B target must participate in receiver binding at the second callsite.";
    EXPECT_FALSE(model.complete) << "The two candidates are known, while both CALLIND residuals remain conservative.";

    const auto reader_load = std::ranges::find_if((*reader_graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == field_value && value.defining_operation.has_value();
    });
    ASSERT_NE(reader_load, (*reader_graph)->values.end());
    const auto reader_load_occurrence = dispatch_model_occurrence(
        model, reader.function.key, SemanticNodeKind::operation, *reader_load->defining_operation);
    ASSERT_TRUE(reader_load_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *reader_load_occurrence && field.byte_offset == 0x20 &&
               field.access_width_bytes == 4U;
    })) << "The newly exposed B body must contribute its exact +0x20/4 field observation.";

    const auto first_shared_snapshot = global_dfg->get_call_site_snapshot(
        (*driver_graph)->call_boundaries[0].id);
    const auto second_shared_snapshot = global_dfg->get_call_site_snapshot(
        (*driver_graph)->call_boundaries[1].id);
    ASSERT_TRUE(first_shared_snapshot) << first_shared_snapshot.error().message;
    ASSERT_TRUE(second_shared_snapshot) << second_shared_snapshot.error().message;
    EXPECT_TRUE(first_shared_snapshot->targets.functions.empty());
    EXPECT_TRUE(second_shared_snapshot->targets.functions.empty())
        << "Feedback targets belong to this build's immutable overlay and must not leak into shared Global DFG state.";

    // The relocation and feedback reads remain durable after their temporary interning directory is released.
    ASSERT_FALSE(model.machine_data_reads.empty());
    const auto captured_dispatch_spans = spans.spans();
    const auto machine_read_index_release = std::ranges::find(
        captured_dispatch_spans, "class_recovery.release_consumed_machine_read_fact_index",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    const auto metadata_probe = std::ranges::find(
        captured_dispatch_spans, "class_recovery.probe_virtual_table_metadata",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(machine_read_index_release, captured_dispatch_spans.end());
    ASSERT_NE(metadata_probe, captured_dispatch_spans.end());
    EXPECT_LT(std::ranges::distance(captured_dispatch_spans.begin(), machine_read_index_release),
              std::ranges::distance(captured_dispatch_spans.begin(), metadata_probe));
    const auto read_index_entries = std::ranges::find(
        machine_read_index_release->attributes,
        "class_recovery.machine_read_fact_index_release.entry_count", &recode::observability::telemetry::Field::key);
    const auto read_index_bytes = std::ranges::find(
        machine_read_index_release->attributes,
        "class_recovery.machine_read_fact_index_release.estimated_payload_bytes",
        &recode::observability::telemetry::Field::key);
    const auto read_index_remaining = std::ranges::find(
        machine_read_index_release->attributes,
        "class_recovery.machine_read_fact_index_release.remaining_entry_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(read_index_entries, machine_read_index_release->attributes.end());
    ASSERT_NE(read_index_bytes, machine_read_index_release->attributes.end());
    ASSERT_NE(read_index_remaining, machine_read_index_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(read_index_entries->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(read_index_bytes->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(read_index_remaining->value));
    EXPECT_EQ(std::get<std::int64_t>(read_index_entries->value),
              static_cast<std::int64_t>(model.machine_data_reads.size()));
    EXPECT_GT(std::get<std::int64_t>(read_index_bytes->value), 0);
    EXPECT_EQ(std::get<std::int64_t>(read_index_remaining->value), 0);
    const auto captured_dispatch_logs = logs.logs();
    const auto read_index_release_log = std::ranges::find_if(
        captured_dispatch_logs, [](const auto& record) {
            return record.component == "class_recovery" &&
                   record.message == "Released consumed machine-read fact index";
        });
    ASSERT_NE(read_index_release_log, captured_dispatch_logs.end());
    EXPECT_TRUE(std::ranges::any_of(read_index_release_log->fields, [&](const auto& field) {
        return field.key == "entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) ==
                   static_cast<std::int64_t>(model.machine_data_reads.size());
    }));
    EXPECT_TRUE(std::ranges::any_of(read_index_release_log->fields, [](const auto& field) {
        return field.key == "remaining_entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));

    const auto build_span = std::ranges::find(captured_dispatch_spans, "class_recovery.build",
                                               &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_dispatch_spans.end());
    /// Looks up one named attribute on the captured semantic-build span.
    /// @param name Bounded OpenTelemetry attribute key emitted by the Class Recovery build stage.
    /// @return Matching captured attribute, or the end iterator if instrumentation omitted it.
    const auto span_attribute = [&](std::string_view name) {
        return std::ranges::find(build_span->attributes, name, &recode::observability::telemetry::Field::key);
    };
    const auto productive_rounds = span_attribute(
        "class_recovery.static_dispatch_feedback_productive_round_count");
    const auto total_rounds = span_attribute("class_recovery.static_dispatch_feedback_round_count");
    const auto round_budget = span_attribute("class_recovery.static_dispatch_feedback_round_budget_exhausted");
    const auto evaluation_budget = span_attribute(
        "class_recovery.static_dispatch_feedback_evaluation_budget_exhausted");
    ASSERT_NE(productive_rounds, build_span->attributes.end());
    ASSERT_NE(total_rounds, build_span->attributes.end());
    ASSERT_NE(round_budget, build_span->attributes.end());
    ASSERT_NE(evaluation_budget, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(productive_rounds->value));
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(total_rounds->value));
    ASSERT_TRUE(std::holds_alternative<bool>(round_budget->value));
    ASSERT_TRUE(std::holds_alternative<bool>(evaluation_budget->value));
    EXPECT_GE(std::get<std::int64_t>(productive_rounds->value), 2);
    EXPECT_GE(std::get<std::int64_t>(total_rounds->value), 3);
    EXPECT_FALSE(std::get<bool>(round_budget->value));
    EXPECT_FALSE(std::get<bool>(evaluation_budget->value));
    EXPECT_FALSE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "static_dispatch_feedback_round_budget";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {driver, *driver_graph,
         "unsigned run_dispatches(Object *object) {\n"
         "    void (*first)(Object *) = *(void (**)(Object *))0x8a0000;\n"
         "    first(object); // The exact read-only image relocation selects A.\n"
         "    void (*second)(Object *) = *(void (**)(Object *))0x8a0100;\n"
         "    second(object); // A stores this slot's target during the first call.\n"
         "    return 0;\n"
         "}"},
        {writer, *writer_graph,
         "void feedback_target_writer_A(void) {\n"
         "    *(void **)0x8a0100 = feedback_field_reader_B;\n"
         "}"},
        {reader, *reader_graph,
         "unsigned feedback_field_reader_B(Object *object) {\n"
         "    return object->field_0x20;\n"
         "}"}};
    const auto reader_value = std::ranges::find_if((*reader_graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == field_value;
    });
    ASSERT_NE(reader_value, (*reader_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        reader.function.key, reader_value->id, false, (*reader_graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "VtableDiscoveryUnlocksMoreDiscovery",
        "An image-backed first CALLIND resolves to A. A writes B's entry address to a global target slot; a later "
        "LOAD and CALLIND in the original driver can resolve only after Global DFG evaluates that call under the "
        "current immutable target overlay. B then contributes an exact object field observation.",
        report_functions, model,
        {"The first target is A from a read-only absolute relocation.",
         "A's STORE to ram:0x8a0100 supplies the second CALLIND target B in a later productive overlay round.",
         "B's body is included in the model and its receiver-relative +0x20/4 read is retained."},
        {"Both candidate target rows remain MAY with residual unknown because dispatch exhaustiveness is not proven."},
        {"B is not installed by an explicit analysis target update or a source-level function-pointer declaration.",
         "The discovered targets do not mutate the shared Global DFG target registry."},
        {}, traversal_origins,
        {"The report presents all three Low P-code bodies, the image relocation, the two CALLIND target facts, "
         "and the receiver field route from B."});
}

/// Builds a caller that repeatedly invokes one indirect callsite using a writable dispatch slot. The initially
/// preserving target replaces that slot with a mutator, so a later dynamic visit may change the discriminator.
/// @param entry Caller entry used to qualify all local Low P-code values and operations.
/// @param image_target_slot Read-only relocation slot that selects the initially preserving callee.
/// @param feedback_target_slot Writable global slot populated by the first callee with the later mutator address.
/// @param profile Established Microsoft x64 ABI used to bind the receiver at both indirect callsites.
/// @return Caller function with an exact initial tag write, a historical guard, and one loop-carried CALLIND.
/// @pre Both target slots are mapped before construction; the ABI maps the receiver to RCX and preserves RBX.
/// @post The payload read remains after repeated calls under the historical pre-call guard.
[[nodiscard]] GlobalDfgFunctionInput late_may_target_invalidation_driver(
    std::uint64_t entry, std::uint64_t image_target_slot, std::uint64_t feedback_target_slot,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"late_may_target_driver"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto iteration_register = storage("register", 0x18U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto initial_tag = storage("unique", entry + 0x108U, 4U);
    const auto initial_guard = storage("unique", entry + 0x10cU, 1U);
    const auto saved_receiver = storage("unique", entry + 0x110U, 8U);
    const auto initial_target = storage("register", 0x00U, 8U);
    const auto repeat_condition = storage("unique", entry + 0x130U, 1U);
    const auto incremented_iteration = storage("unique", entry + 0x138U, 8U);
    const auto payload_address = storage("unique", entry + 0x140U, 8U);
    const auto payload = storage("unique", entry + 0x148U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), tag_address, storage("const", 1U, 4U)}, memory_space("ram")),
            operation(PcodeOpcode::load, initial_tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, initial_guard,
                      {initial_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), initial_guard}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::load, initial_target,
                      {storage("const", 1U, 8U), storage("const", image_target_slot, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", feedback_target_slot, 8U), initial_target},
                      memory_space("ram")),
            operation(PcodeOpcode::copy, saved_receiver, {receiver}),
            operation(PcodeOpcode::copy, iteration_register, {storage("const", 0U, 8U)}),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 4U, 8U)}),
        }, branch_flow("ram", entry + 4U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(PcodeOpcode::copy, receiver, {saved_receiver}),
            operation(PcodeOpcode::call_ind, std::nullopt, {initial_target}),
        }, recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                  initial_target, true, false}),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 5U}, {
            operation(PcodeOpcode::int_equal, repeat_condition,
                      {iteration_register, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::int_add, incremented_iteration,
                      {iteration_register, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::copy, iteration_register, {incremented_iteration}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 8U, 8U), repeat_condition}),
        }, conditional_flow("ram", entry + 8U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 6U}, {
            operation(PcodeOpcode::copy, receiver, {saved_receiver}),
            operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 8U}, {
            operation(PcodeOpcode::load, initial_target,
                      {storage("const", 1U, 8U), storage("const", feedback_target_slot, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::branch, std::nullopt, {storage("const", entry + 4U, 8U)}),
        }, branch_flow("ram", entry + 4U)),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds the initially discovered callee that leaves the receiver untouched and installs a later mutator in a
/// writable global dispatch slot.
/// @param entry Callee entry that forms the first indirect target.
/// @param feedback_target_slot Writable address read by each visit to the caller's one CALLIND.
/// @param mutator_entry Address written into the global target slot for the next loop iteration.
/// @param profile Established ABI profile used by the caller and both candidate function manifests.
/// @return Low P-code that stores the mutator address to the global slot and returns without changing the receiver.
/// @pre The caller reaches this body through an image relocation and the slot is visible to Global DFG memory queries.
/// @post The loop-carried target load can resolve the mutator only after this body participates in overlay feedback.
[[nodiscard]] GlobalDfgFunctionInput late_may_target_preserving_callee(
    std::uint64_t entry, std::uint64_t feedback_target_slot, std::uint64_t mutator_entry,
    const AbiCallingConventionProfile& profile) {
    const std::string name{"late_may_target_preserving_A"};
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", feedback_target_slot, 8U),
                       storage("const", mutator_entry, 8U)}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds the later-discovered indirect target that changes the object's discriminator from one to two.
/// @param entry Mutator entry that must be found by automatic feedback from the preserving callee's STORE.
/// @param profile Established ABI profile mapping the object receiver to RCX.
/// @return Low P-code storing the constant discriminator value two at receiver offset zero.
/// @pre The caller restores the original receiver before the indirect call.
/// @post The object field is observed as a machine write even though the indirect target set remains MAY/open.
[[nodiscard]] GlobalDfgFunctionInput late_may_target_mutating_callee(
    std::uint64_t entry, const AbiCallingConventionProfile& profile) {
    const std::string name{"late_may_target_mutator_B"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), tag_address, storage("const", 2U, 4U)}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Verifies that a mutator discovered in a later indirect-target feedback epoch does not leave stale must-state.
/// The first target preserves the object but writes a second target into a shared slot; that second target changes
/// the guarded tag before the payload read. Candidate targets and the historical guard remain visible, while the
/// model must not certify the pre-call tag STORE as the current value.
TEST(ClassRecoveryDispatchIntegration, NewMayTargetInvalidatesGuarantee) {
    recode::observability::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t driver_entry = 0xd63000U;
    constexpr std::uint64_t preserving_entry = 0xd63100U;
    constexpr std::uint64_t mutating_entry = 0xd63200U;
    constexpr std::uint64_t image_target_slot = 0x8a0200U;
    constexpr std::uint64_t feedback_target_slot = 0x8a0300U;
    auto driver = late_may_target_invalidation_driver(
        driver_entry, image_target_slot, feedback_target_slot, profile);
    auto preserving = late_may_target_preserving_callee(
        preserving_entry, feedback_target_slot, mutating_entry, profile);
    auto mutating = late_may_target_mutating_callee(mutating_entry, profile);

    const auto driver_graph = global_dfg->build_function(driver);
    const auto preserving_graph = global_dfg->build_function(preserving);
    const auto mutating_graph = global_dfg->build_function(mutating);
    ASSERT_TRUE(driver_graph) << driver_graph.error().message;
    ASSERT_TRUE(preserving_graph) << preserving_graph.error().message;
    ASSERT_TRUE(mutating_graph) << mutating_graph.error().message;
    ASSERT_EQ((*driver_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE((*driver_graph)->call_boundaries.front().target_value);
    const auto dispatch_phi = std::ranges::find(
        (*driver_graph)->values, *(*driver_graph)->call_boundaries.front().target_value, &GlobalDfgValue::id);
    ASSERT_NE(dispatch_phi, (*driver_graph)->values.end());
    EXPECT_EQ(dispatch_phi->kind, GlobalDfgValueKind::phi)
        << "The call target must be the canonical SSA PHI that joins the first visit and loop backedge.";
    ASSERT_GE(dispatch_phi->inputs.size(), 2U);

    const auto machine_revision = global_dfg->replace_machine_data(
        {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, image_target_slot},
                                    std::vector<std::uint8_t>(8U, 0U), true, false, false},
         GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, feedback_target_slot},
                                    std::vector<std::uint8_t>(8U, 0U), false, false, false}},
        {{Address{AddressSpaceId{"ram"}, image_target_slot}, 8U,
          Address{AddressSpaceId{"ram"}, preserving_entry}, 0, GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(machine_revision) << machine_revision.error().message;

    const auto model_result = service->build(*global_dfg, "late-may-target-invalidates-guarantee-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Locates the automatic target fact that corresponds to one caller CALLIND boundary.
    /// @param call Boundary whose operation occurrence identifies its durable target row.
    /// @return Matching target fact, or the target table's end iterator when none was produced.
    /// @pre call belongs to the already-built driver graph and model was built from the same graph inventory.
    const auto target_fact_for = [&](const GlobalDfgCallBoundary& call) {
        const auto occurrence = dispatch_model_occurrence(
            model, driver.function.key, SemanticNodeKind::operation, call.operation);
        if (!occurrence)
            return model.indirect_call_targets.end();
        return std::ranges::find(model.indirect_call_targets, *occurrence,
                                 &SemanticIndirectCallTargetFact::call_occurrence);
    };
    const auto dispatch_target = target_fact_for((*driver_graph)->call_boundaries.front());
    ASSERT_NE(dispatch_target, model.indirect_call_targets.end());
    ASSERT_EQ(dispatch_target->candidate_entries.size(), 2U);
    EXPECT_TRUE(std::ranges::find(dispatch_target->candidate_entries,
                                  Address{AddressSpaceId{"ram"}, preserving_entry}) !=
                dispatch_target->candidate_entries.end())
        << "The first loop visit uses the address copied from the exact read-only image relocation.";
    EXPECT_TRUE(std::ranges::find(dispatch_target->candidate_entries,
                                  Address{AddressSpaceId{"ram"}, mutating_entry}) !=
                dispatch_target->candidate_entries.end())
        << "A later dynamic visit to the same CALLIND is discovered from A's global STORE.";
    EXPECT_TRUE(dispatch_target->residual_unknown)
        << "The known candidates do not establish a closed effect set for repeated indirect dispatch.";
    ASSERT_EQ(dispatch_target->candidate_function_indexes.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(dispatch_target->candidate_function_indexes, [&](std::uint32_t index) {
        return model.functions[index].function == preserving.function.key;
    }));
    EXPECT_TRUE(std::ranges::any_of(dispatch_target->candidate_function_indexes, [&](std::uint32_t index) {
        return model.functions[index].function == mutating.function.key;
    }));

    const auto payload_access = std::ranges::find_if((*driver_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
    });
    ASSERT_NE(payload_access, (*driver_graph)->memory_accesses.end());
    const auto payload_operation = dispatch_model_occurrence(
        model, driver.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_operation);
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *payload_operation && field.byte_offset == 8 &&
               field.access_width_bytes == 4U;
    })) << "The payload remains a machine-observed field under the historical guard.";
    EXPECT_FALSE(std::ranges::any_of(model.memory_state_facts, [&](const SemanticMemoryStateFact& state) {
        return state.byte_offset == 0 && state.access_operation_occurrence == *payload_operation &&
               state.complete && state.strength == SemanticEvidenceStrength::must;
    })) << "The initial tag STORE cannot remain a must-current value after a newly discovered open mutator call.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "call_target_residual_unknown" &&
               frontier.occurrence == std::optional<std::uint32_t>{dispatch_target->call_occurrence};
    })) << "The model must retain an explicit open-effect frontier at this exact loop-carried callsite.";
    EXPECT_FALSE(model.complete);

    const auto mutator_store = std::ranges::find_if((*mutating_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.normalized_offset == std::optional<std::int64_t>{0} &&
               access.size_bytes == 4U;
    });
    ASSERT_NE(mutator_store, (*mutating_graph)->memory_accesses.end());
    const auto mutator_store_operation = dispatch_model_occurrence(
        model, mutating.function.key, SemanticNodeKind::operation, mutator_store->operation);
    ASSERT_TRUE(mutator_store_operation);
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *mutator_store_operation && field.is_write &&
               field.byte_offset == 0 && field.access_width_bytes == 4U;
    })) << "The discovered callee's tag mutation remains an indexed write observation.";

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                               &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto productive_rounds = std::ranges::find(
        build_span->attributes, "class_recovery.static_dispatch_feedback_productive_round_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(productive_rounds, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(productive_rounds->value));
    EXPECT_GE(std::get<std::int64_t>(productive_rounds->value), 2);

    ASSERT_TRUE(payload_access->content_value);
    const auto guarded_tag_value = std::ranges::find_if((*driver_graph)->values, [&](const GlobalDfgValue& value) {
        return value.storage == storage("unique", driver_entry + 0x108U, 4U) &&
               value.defining_operation.has_value();
    });
    ASSERT_NE(guarded_tag_value, (*driver_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        driver.function.key, guarded_tag_value->id, false, (*driver_graph)->graph_version}, {
        driver.function.key, dispatch_phi->id, false, (*driver_graph)->graph_version}};
    const std::vector<SemanticReportFunction> report_functions{
        {driver, *driver_graph,
         "struct MutableTag { unsigned int kind; unsigned int payload; };\n"
         "void driver(MutableTag *object) {\n"
         "    object->kind = 1;\n"
         "    if (object->kind == 1) {\n"
         "        void **dispatch_slot = (void **)0x8a0300;\n"
         "        *dispatch_slot = *(void **)0x8a0200; // The image relocation initially selects A.\n"
         "        do { ((void (*)(MutableTag *))*dispatch_slot)(object); } while (repeat_once);\n"
         "        consume(object->payload);\n"
         "    }\n"
         "}"},
        {preserving, *preserving_graph,
         "void preserving_target(MutableTag *object) {\n"
         "    feedback_slot = mutating_target;\n"
         "}"},
        {mutating, *mutating_graph,
         "void mutating_target_B(MutableTag *object) {\n"
         "    object->kind = 2;\n"
         "}"}};
    verify_semantic_reports(
        *global_dfg, "NewMayTargetInvalidatesGuarantee",
        "One CALLIND executes in a loop. Its writable target slot is initialized from an exact image relocation to "
        "the preserving callee; that body writes the mutator address back to the slot. The canonical SSA PHI at the "
        "loop header merges the initial RAX target with the target reloaded on the backedge, so the same static "
        "callsite can reach the mutator on a later visit. The payload access remains visible under the historical "
        "kind == 1 branch, while the target/effect remainder stays open.",
        report_functions, model,
        {"The CALLIND target is a canonical PHI value joining the exact first target and the loop-carried reload.",
         "The one loop-carried CALLIND includes the initially selected preserving target and the later mutator.",
         "The mutating candidate is discovered automatically from A's interprocedural global STORE.",
         "The discovered B body writes the discriminator at +0x00/4, while the driver payload read remains at +0x08/4.",
         "No complete MUST current-state fact promotes the pre-loop kind=1 STORE across the open mutating call."},
        {"Known candidates remain MAY because the single loop-carried CALLIND retains residual unknown effects.",
         "Historical branch context survives even though current discriminator state is unresolved."},
        {"The first candidate's preservation is treated as universal after a later mutator is discovered at the same static callsite.",
         "The tag STORE before dispatch is reported as complete current state after CALLIND.",
         "The unresolved candidate/effect remainder causes the observed payload field to disappear."},
        {}, traversal_origins,
        {"The report traverses both the pre-call discriminator and the target PHI, then shows both discovered targets "
         "for that one loop-carried callsite, B's tag STORE, the driver's guarded payload read, and the absence of a "
         "must-current discriminator certificate after dispatch."});
}

/// Verifies that two identity-call results independently reach their own image-backed vptr and virtual method.
/// The caller keeps both returned addresses live across both calls, then performs one indirect dispatch through
/// each result. The exact call resolutions, target facts, and forward value-flow routes jointly detect accidental
/// cross-return or cross-receiver binding.
TEST(ClassRecoveryDispatchIntegration, ReturnedPointersReachTheirMatchedVirtualDispatches) {
    recode::observability::telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t bridge_entry = 0xd94000U;
    constexpr std::uint64_t vehicle_method_entry = 0xd94100U;
    constexpr std::uint64_t ped_method_entry = 0xd94200U;
    constexpr std::uint64_t caller_entry = 0xd94300U;
    constexpr std::uint64_t vehicle_object = 0x8b0000U;
    constexpr std::uint64_t ped_object = 0x8b0100U;
    constexpr std::uint64_t vehicle_vtable = 0x8b1000U;
    constexpr std::uint64_t ped_vtable = 0x8b1100U;
    const std::string bridge_name{"return_virtual_receiver"};
    const std::string vehicle_method_name{"vehicle_virtual_update"};
    const std::string ped_method_name{"ped_virtual_update"};
    const std::string caller_name{"dispatch_returned_receivers"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0U, 8U);

    // The bridge has one static RAX producer; each call boundary must bind it to a different caller effect.
    auto bridge = function_input(bridge_name, "ram", bridge_entry, {
        one_operation_instruction(bridge_name, "ram", bridge_entry,
            operation(PcodeOpcode::copy, rax, {rcx})),
        one_operation_instruction(bridge_name, "ram", bridge_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    bridge.calling_convention_profile = profile;

    /// Builds one candidate method whose field shape proves which receiver context reached its body.
    /// @param method_name Stable function name retained in the graph and generated reports.
    /// @param entry Exact function entry selected by one immutable vtable slot relocation.
    /// @param field_offset Receiver-relative payload offset that distinguishes the selected method.
    /// @param field_width Physical width of the method's payload read in bytes.
    /// @return Low-P-code method body that reads its selected field and returns the loaded payload in RAX.
    /// @pre The Microsoft x64 profile describes RCX as the explicit receiver and RAX as the result register.
    /// @post The method body contains no source type metadata; its field evidence comes only from the address chain.
    const auto make_method = [&](std::string method_name, std::uint64_t entry,
                                 std::uint64_t field_offset, std::uint32_t field_width) {
        const auto field_address = storage("unique", entry + 0x100U, 8U);
        const auto field_value = storage("unique", entry + 0x108U, field_width);
        auto method = function_input(method_name, "ram", entry, {
            one_operation_instruction(method_name, "ram", entry,
                operation(PcodeOpcode::int_add, field_address,
                          {rcx, storage("const", field_offset, 8U)})),
            one_operation_instruction(method_name, "ram", entry + 1U,
                operation(PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
            one_operation_instruction(method_name, "ram", entry + 2U,
                operation(PcodeOpcode::copy, rax, {field_value})),
            one_operation_instruction(method_name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        });
        method.calling_convention_profile = profile;
        return method;
    };
    auto vehicle_method = make_method(vehicle_method_name, vehicle_method_entry, 0x10U, 8U);
    auto ped_method = make_method(ped_method_name, ped_method_entry, 0x18U, 4U);

    const auto saved_vehicle = storage("register", 0x30U, 8U);
    const auto saved_ped = storage("register", 0x38U, 8U);
    const auto vehicle_vptr_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto vehicle_vptr = storage("unique", caller_entry + 0x108U, 8U);
    const auto vehicle_slot_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto vehicle_target = storage("unique", caller_entry + 0x118U, 8U);
    const auto ped_vptr_address = storage("unique", caller_entry + 0x120U, 8U);
    const auto ped_vptr = storage("unique", caller_entry + 0x128U, 8U);
    const auto ped_slot_address = storage("unique", caller_entry + 0x130U, 8U);
    const auto ped_target = storage("unique", caller_entry + 0x138U, 8U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, rcx, {storage("const", vehicle_object, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", bridge_entry, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::copy, saved_vehicle, {rax})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::copy, rcx, {storage("const", ped_object, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", bridge_entry, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::copy, saved_ped, {rax})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, rcx, {saved_vehicle})),
        one_operation_instruction(caller_name, "ram", caller_entry + 7U,
            operation(PcodeOpcode::int_add, vehicle_vptr_address, {rcx, storage("const", 0U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::load, vehicle_vptr,
                      {storage("const", 1U, 8U), vehicle_vptr_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::int_add, vehicle_slot_address,
                      {vehicle_vptr, storage("const", 0x08U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::load, vehicle_target,
                      {storage("const", 1U, 8U), vehicle_slot_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 11U,
            operation(PcodeOpcode::call_ind, std::nullopt, {vehicle_target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   vehicle_target, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 12U,
            operation(PcodeOpcode::copy, rcx, {saved_ped})),
        one_operation_instruction(caller_name, "ram", caller_entry + 13U,
            operation(PcodeOpcode::int_add, ped_vptr_address, {rcx, storage("const", 0U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 14U,
            operation(PcodeOpcode::load, ped_vptr,
                      {storage("const", 1U, 8U), ped_vptr_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 15U,
            operation(PcodeOpcode::int_add, ped_slot_address, {ped_vptr, storage("const", 0x08U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 16U,
            operation(PcodeOpcode::load, ped_target,
                      {storage("const", 1U, 8U), ped_slot_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 17U,
            operation(PcodeOpcode::call_ind, std::nullopt, {ped_target}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   ped_target, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 18U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = profile;

    const auto bridge_graph = global_dfg->build_function(bridge);
    const auto vehicle_method_graph = global_dfg->build_function(vehicle_method);
    const auto ped_method_graph = global_dfg->build_function(ped_method);
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(bridge_graph) << bridge_graph.error().message;
    ASSERT_TRUE(vehicle_method_graph) << vehicle_method_graph.error().message;
    ASSERT_TRUE(ped_method_graph) << ped_method_graph.error().message;
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    const std::vector<GlobalDfgMachineDataRegion> image_regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, vehicle_object},
                                   std::vector<std::uint8_t>(0x20U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, ped_object},
                                   std::vector<std::uint8_t>(0x20U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, vehicle_vtable},
                                   std::vector<std::uint8_t>(0x10U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, ped_vtable},
                                   std::vector<std::uint8_t>(0x10U, 0U), true, false, false}};
    const std::vector<GlobalDfgMachineDataRelocation> image_relocations{
        {Address{AddressSpaceId{"ram"}, vehicle_object}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_object}, 8U,
         Address{AddressSpaceId{"ram"}, ped_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_method_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable + 0x08U}, 8U,
         Address{AddressSpaceId{"ram"}, ped_method_entry}, 0, GlobalDfgRelocationKind::absolute}};
    const auto image_revision = global_dfg->replace_machine_data(image_regions, image_relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    const auto model_result = service->build(*global_dfg, "s2-3-returned-pointer-dispatch-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 4U);
    const std::array<const GlobalDfgCallBoundary*, 2U> direct_calls{
        &(*caller_graph)->call_boundaries[0], &(*caller_graph)->call_boundaries[1]};
    const std::array<const GlobalDfgCallBoundary*, 2U> indirect_calls{
        &(*caller_graph)->call_boundaries[2], &(*caller_graph)->call_boundaries[3]};
    EXPECT_EQ(direct_calls[0]->kind, GlobalDfgCallKind::direct);
    EXPECT_EQ(direct_calls[1]->kind, GlobalDfgCallKind::direct);
    EXPECT_EQ(direct_calls[0]->direct_target, std::optional<std::uint64_t>{bridge_entry});
    EXPECT_EQ(direct_calls[1]->direct_target, std::optional<std::uint64_t>{bridge_entry});
    EXPECT_EQ(indirect_calls[0]->kind, GlobalDfgCallKind::indirect);
    EXPECT_EQ(indirect_calls[1]->kind, GlobalDfgCallKind::indirect);

    /// Resolves the exact caller-side CALL effect for one ABI return register and call boundary.
    /// @param call Direct bridge call whose RAX effect must remain unique to its static callsite.
    /// @return Iterator to that call's RAX effect value, or caller_graph.values.end() if absent.
    /// @pre call belongs to the already-built caller graph.
    const auto return_effect_for = [&](const GlobalDfgCallBoundary& call) {
        return std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.call_site == call.id &&
                   value.storage == rax;
        });
    };
    const auto vehicle_return_effect = return_effect_for(*direct_calls[0]);
    const auto ped_return_effect = return_effect_for(*direct_calls[1]);
    ASSERT_NE(vehicle_return_effect, (*caller_graph)->values.end());
    ASSERT_NE(ped_return_effect, (*caller_graph)->values.end());
    EXPECT_NE(vehicle_return_effect->id, ped_return_effect->id)
        << "The same bridge RAX definition must instantiate as separate caller-side return effects.";

    const auto vehicle_return = global_dfg->resolve_call_output(
        direct_calls[0]->id, GlobalDfgLocation{rax, false, {}});
    const auto ped_return = global_dfg->resolve_call_output(
        direct_calls[1]->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(vehicle_return) << vehicle_return.error().message;
    ASSERT_TRUE(ped_return) << ped_return.error().message;
    ASSERT_EQ(vehicle_return->alternatives.size(), 1U);
    ASSERT_EQ(ped_return->alternatives.size(), 1U);
    EXPECT_FALSE(vehicle_return->has_unresolved_remainder) << vehicle_return->incomplete_reason;
    EXPECT_FALSE(ped_return->has_unresolved_remainder) << ped_return->incomplete_reason;
    EXPECT_EQ(vehicle_return->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{bridge.function.key});
    EXPECT_EQ(ped_return->alternatives.front().value.function,
              std::optional<recode::core::FunctionKey>{bridge.function.key});
    EXPECT_EQ(vehicle_return->alternatives.front().value.value_id,
              ped_return->alternatives.front().value.value_id)
        << "Both caller effects must map to the bridge's one static RCX-to-RAX copy.";

    /// Finds one durable indirect-target fact using the exact CALLIND operation occurrence.
    /// @param call Caller boundary representing one vtable call reached from a returned pointer.
    /// @return Matching target fact or the model's end iterator if no discovery was recorded.
    /// @pre call is one of the caller's indirect boundaries and model was built from this graph snapshot.
    const auto target_fact_for = [&](const GlobalDfgCallBoundary& call) {
        const auto occurrence = dispatch_model_occurrence(
            model, caller.function.key, SemanticNodeKind::operation, call.operation);
        if (!occurrence)
            return model.indirect_call_targets.end();
        return std::ranges::find(model.indirect_call_targets, *occurrence,
                                 &SemanticIndirectCallTargetFact::call_occurrence);
    };
    const auto vehicle_target_fact = target_fact_for(*indirect_calls[0]);
    const auto ped_target_fact = target_fact_for(*indirect_calls[1]);
    ASSERT_NE(vehicle_target_fact, model.indirect_call_targets.end());
    ASSERT_NE(ped_target_fact, model.indirect_call_targets.end());
    ASSERT_EQ(vehicle_target_fact->candidate_entries.size(), 1U);
    ASSERT_EQ(ped_target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(vehicle_target_fact->candidate_entries.front(),
              (Address{AddressSpaceId{"ram"}, vehicle_method_entry}));
    EXPECT_EQ(ped_target_fact->candidate_entries.front(), (Address{AddressSpaceId{"ram"}, ped_method_entry}));
    EXPECT_TRUE(vehicle_target_fact->residual_unknown);
    EXPECT_TRUE(ped_target_fact->residual_unknown);
    ASSERT_EQ(vehicle_target_fact->candidate_function_indexes.size(), 1U);
    ASSERT_EQ(ped_target_fact->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[vehicle_target_fact->candidate_function_indexes.front()].function,
              vehicle_method.function.key);
    EXPECT_EQ(model.functions[ped_target_fact->candidate_function_indexes.front()].function, ped_method.function.key);

    // Feed the class-recovery discoveries back into Global DFG as open target sets. This models the intended
    // iterative pipeline: candidate ABI facts can explain preserved registers, while residual targets remain open.
    const auto feedback_revision = global_dfg->replace_analysis_call_targets(
        "s2-3-returned-pointer-dispatch-v1",
        {{indirect_calls[0]->id, {vehicle_method.function.key}, {}, true},
         {indirect_calls[1]->id, {ped_method.function.key}, {}, true}});
    ASSERT_TRUE(feedback_revision);
    const auto vehicle_feedback = global_dfg->get_call_targets(indirect_calls[0]->id);
    const auto ped_feedback = global_dfg->get_call_targets(indirect_calls[1]->id);
    ASSERT_TRUE(vehicle_feedback) << vehicle_feedback.error().message;
    ASSERT_TRUE(ped_feedback) << ped_feedback.error().message;
    EXPECT_TRUE(vehicle_feedback->explicit_overlay);
    EXPECT_TRUE(ped_feedback->explicit_overlay);
    EXPECT_TRUE(vehicle_feedback->residual_unknown);
    EXPECT_TRUE(ped_feedback->residual_unknown);
    EXPECT_EQ(vehicle_feedback->functions, (std::vector<recode::core::FunctionKey>{vehicle_method.function.key}));
    EXPECT_EQ(ped_feedback->functions, (std::vector<recode::core::FunctionKey>{ped_method.function.key}));

    // Refresh the semantic model after target publication so report queries pin the same coherent revision.
    const auto feedback_model_result = service->build(*global_dfg, "s2-3-returned-pointer-dispatch-feedback-v1");
    ASSERT_TRUE(feedback_model_result) << feedback_model_result.error().message;
    const auto& feedback_model = **feedback_model_result;

    /// Locates the exact canonical CALLIND operation associated with one local call boundary.
    /// @param call Boundary whose operation identity is already pinned to caller_graph.
    /// @return Operation iterator, or caller_graph.operations.end() if the graph lost that boundary's operation.
    /// @pre call was read from caller_graph.call_boundaries.
    const auto indirect_operation_for = [&](const GlobalDfgCallBoundary& call) {
        return std::ranges::find((*caller_graph)->operations, call.operation, &GlobalDfgOperation::id);
    };
    const auto vehicle_dispatch = indirect_operation_for(*indirect_calls[0]);
    const auto ped_dispatch = indirect_operation_for(*indirect_calls[1]);
    ASSERT_NE(vehicle_dispatch, (*caller_graph)->operations.end());
    ASSERT_NE(ped_dispatch, (*caller_graph)->operations.end());
    ASSERT_EQ(vehicle_dispatch->inputs.size(), 1U);
    ASSERT_EQ(ped_dispatch->inputs.size(), 1U);
    const GlobalDfgNodeRef vehicle_target_value_ref{
        caller.function.key, (*caller_graph)->graph_version, vehicle_dispatch->inputs.front(), false};
    const GlobalDfgNodeRef ped_target_value_ref{
        caller.function.key, (*caller_graph)->graph_version, ped_dispatch->inputs.front(), false};

    // Address dependencies are enabled because the returned receiver selects which object memory a LOAD observes.
    GlobalDfgValueFlowPolicy returned_receiver_flow_policy;
    returned_receiver_flow_policy.include_address_dependencies = true;
    const auto vehicle_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{caller.function.key, vehicle_return_effect->id,
                                 (*caller_graph)->graph_version, {}}, returned_receiver_flow_policy);
    const auto ped_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{caller.function.key, ped_return_effect->id,
                                 (*caller_graph)->graph_version, {}}, returned_receiver_flow_policy);
    /// Formats one caller-local range route so a failed destination assertion identifies its last reached value.
    /// @param flow Traversal result whose endpoint coverage is being diagnosed.
    /// @return Bounded operation/value labels and the service's first frontier reason.
    /// @pre Every returned node is expected to belong to the already-built caller graph.
    const auto flow_summary = [&](const GlobalDfgValueFlowResult& flow) {
        std::string summary = "states=" + std::to_string(flow.visited_states) +
                              ", transitions=" + std::to_string(flow.transitions.size()) +
                              ", incomplete=" + flow.incomplete_reason + ", nodes=";
        for (const auto& node : flow.nodes) {
            if (node.is_operation) {
                const auto operation = std::ranges::find((*caller_graph)->operations, node.id,
                                                         &GlobalDfgOperation::id);
                if (operation != (*caller_graph)->operations.end())
                    summary += " O" + std::to_string(node.id) + ":" +
                               std::string{recode::core::pcode_opcode_name(operation->low_pcode.opcode)} + ";";
            } else {
                const auto reached = std::ranges::find((*caller_graph)->values, node.id, &GlobalDfgValue::id);
                if (reached != (*caller_graph)->values.end())
                    summary += " V" + std::to_string(node.id) + ":kind=" +
                               std::to_string(static_cast<unsigned>(reached->kind)) + ":" +
                               (reached->storage ? reached->storage->space.name() + ":" +
                                                       std::to_string(reached->storage->offset)
                                                 : std::string{"no-storage"}) + ";";
            }
        }
        return summary;
    };
    EXPECT_TRUE(std::ranges::find(vehicle_flow.nodes, vehicle_target_value_ref) != vehicle_flow.nodes.end())
        << "The first call's returned pointer must reach the vehicle vtable slot load used by CALLIND. "
        << flow_summary(vehicle_flow);
    EXPECT_FALSE(std::ranges::find(vehicle_flow.nodes, ped_target_value_ref) != vehicle_flow.nodes.end())
        << "The first call's returned pointer must not reach the second object's dispatch target.";
    EXPECT_TRUE(std::ranges::find(ped_flow.nodes, ped_target_value_ref) != ped_flow.nodes.end())
        << "The second call's returned pointer must reach the ped vtable slot load used by CALLIND. "
        << flow_summary(ped_flow);
    EXPECT_FALSE(std::ranges::find(ped_flow.nodes, vehicle_target_value_ref) != ped_flow.nodes.end())
        << "The second call's returned pointer must not reach the first object's dispatch target.";
    /// Checks that address selection reaches a LOAD result as influence rather than as copied bit identity.
    /// @param flow Transparent traversal for one returned receiver.
    /// @return True when at least one LOAD address transition is explicitly computed and conservative.
    const auto has_computed_load_address = [](const GlobalDfgValueFlowResult& flow) {
        return std::ranges::any_of(flow.transitions, [](const GlobalDfgValueFlowTransition& transition) {
            return transition.operation == PcodeOpcode::load &&
                   transition.role == GlobalDfgValueFlowRole::address &&
                   transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
                   transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
        });
    };
    EXPECT_TRUE(has_computed_load_address(vehicle_flow));
    EXPECT_TRUE(has_computed_load_address(ped_flow));

    const auto bridge_formal = std::ranges::find_if((*bridge_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(bridge_formal, (*bridge_graph)->values.end());
    const auto vehicle_input = global_dfg->resolve_call_input(
        direct_calls[0]->id, GlobalDfgLocation{rcx, false, {}});
    const auto ped_input = global_dfg->resolve_call_input(
        direct_calls[1]->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(vehicle_input) << vehicle_input.error().message;
    ASSERT_TRUE(ped_input) << ped_input.error().message;
    ASSERT_EQ(vehicle_input->alternatives.size(), 1U);
    ASSERT_EQ(ped_input->alternatives.size(), 1U);
    ASSERT_TRUE(vehicle_input->alternatives.front().value.value_id);
    ASSERT_TRUE(ped_input->alternatives.front().value.value_id);
    EXPECT_NE(vehicle_input->alternatives.front().value.value_id,
              ped_input->alternatives.front().value.value_id)
        << "The bridge's shared RCX formal has distinct actual pointer values at the two callsites.";

    const std::vector<SemanticReportFunction> report_functions{
        {bridge, *bridge_graph,
         "template <class T> T *return_virtual_receiver(T *value) {\n"
         "    return value;\n"
         "}"},
        {vehicle_method, *vehicle_method_graph,
         "struct fx_VehicleImage { void **vptr; unsigned long long marker; unsigned long long vehicle_payload; };\n"
         "unsigned long long vehicle_virtual_update(fx_VehicleImage *self) {\n"
         "    return self->vehicle_payload; // field at +0x10\n"
         "}"},
        {ped_method, *ped_method_graph,
         "struct fx_PedImage { void **vptr; unsigned long long marker; "
         "unsigned long long reserved_0x10; unsigned int ped_payload; };\n"
         "unsigned int ped_virtual_update(fx_PedImage *self) {\n"
         "    return self->ped_payload; // field at +0x18\n"
         "}"},
        {caller, *caller_graph,
         "void dispatch_returned_receivers(void) {\n"
         "    fx_VehicleImage *vehicle = return_virtual_receiver((fx_VehicleImage *)0x8b0000); // call site 1\n"
         "    fx_PedImage *ped = return_virtual_receiver((fx_PedImage *)0x8b0100); // call site 2\n"
         "    vehicle->vptr[1](vehicle); // follows only call site's returned vehicle pointer\n"
         "    ped->vptr[1](ped);         // follows only call site's returned ped pointer\n"
         "}"}};
    verify_semantic_reports(
        *global_dfg, "ReturnedPointersReachTheirMatchedVirtualDispatches",
        "Two static callsites pass distinct object addresses through one pointer-return bridge. Each exact RAX call "
        "effect is retained across the other call and then selects its own image-backed vptr, slot, and indirect "
        "method target. The raw graph report includes both return origins so cross-return contamination is visible.",
        report_functions, feedback_model,
        {"Both direct calls resolve RCX from distinct object-image addresses and map their RAX effects to the same "
         "static bridge copy under separate callsite identities.",
         "The first returned pointer reaches only the vehicle vptr/slot target and the vehicle method candidate.",
         "The second returned pointer reaches only the ped vptr/slot target and the ped method candidate."},
        {"Both indirect target facts retain residual unknown because a concrete relocation candidate is not a proof "
         "that all runtime targets are known."},
        {"The first return reaches the second object's target LOAD or CALLIND.",
         "The second return reaches the first object's target LOAD or CALLIND.",
         "The shared bridge body implies both runtime calls returned the same object."},
        {GlobalDfgValueFlowOrigin{caller.function.key, vehicle_return_effect->id,
                                  (*caller_graph)->graph_version, {}},
         GlobalDfgValueFlowOrigin{caller.function.key, ped_return_effect->id,
                                  (*caller_graph)->graph_version, {}}},
        {GlobalDfgSliceOrigin{caller.function.key, vehicle_return_effect->id, false,
                              (*caller_graph)->graph_version},
         GlobalDfgSliceOrigin{caller.function.key, ped_return_effect->id, false,
                              (*caller_graph)->graph_version}},
        {"The vptr relocation for 0x8b0000 selects the vehicle table; the relocation for 0x8b0100 selects the ped "
         "table. Each table's +0x08 slot independently supplies one method address. Open CALLIND candidates are "
         "published back to Global DFG before the refreshed report model is captured."},
        std::numeric_limits<std::size_t>::max(), returned_receiver_flow_policy);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    })) << "The matched returned-pointer dispatch analysis must remain visible in build telemetry.";
    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto return_expansions = std::ranges::find(build_span->attributes,
        "class_recovery.static_dispatch_interprocedural_return_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(return_expansions, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(return_expansions->value));
    EXPECT_GT(std::get<std::int64_t>(return_expansions->value), 0)
        << "Static dispatch evaluation must report how many call-return effects it expanded.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.forward_value_flow" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.value_flow.preserved_call_effect_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "The forward traversal span must count ABI-preserved call-effect routes.";
}

/// Ensures the dedicated feedback-round budget cannot be disabled or exceed its hard safety ceiling.
/// The service rejects malformed policy before taking a Global DFG inventory, so the empty service is sufficient to
/// verify both boundary failures without introducing irrelevant graph facts.
TEST(ClassRecoveryDispatchIntegration, RejectsInvalidStaticDispatchFeedbackBudgets) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const std::array invalid_limits{0U, semantic_static_dispatch_feedback_round_limit + 1U};
    for (const auto limit : invalid_limits) {
        ClassRecoveryBuildPolicy policy;
        policy.maximum_static_dispatch_feedback_rounds = limit;
        const auto model = service->build(*global_dfg, "invalid-static-dispatch-feedback-budget-v1", policy);
        EXPECT_FALSE(model) << "The invalid round limit " << limit << " must fail closed.";
    }
}

/// Proves a projected field's caller and callee guards compose while retaining independent function namespaces.
/// The caller requires kind == 1, then the callee locally requires enabled != 0 before reading payload.
TEST(ClassRecoveryDispatchIntegration, ProjectsCallerAndCalleeGuardsAsScopedConjunction) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    constexpr std::uint64_t caller_entry = 0xD85000U;
    constexpr std::uint64_t callee_entry = 0xD86000U;
    const auto caller_kind_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto caller_kind = storage("unique", caller_entry + 0x108U, 4U);
    const auto caller_condition = storage("unique", caller_entry + 0x110U, 1U);
    auto caller = function_input("guard_composition_caller", "ram", caller_entry, {
        instruction("guard_composition_caller", Address{AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::int_add, caller_kind_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, caller_kind,
                      {storage("const", 1U, 8U), caller_kind_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, caller_condition,
                      {caller_kind, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", caller_entry + 2U, 8U), caller_condition}),
        }, conditional_flow("ram", caller_entry + 2U)),
        one_operation_instruction("guard_composition_caller", "ram", caller_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction("guard_composition_caller", Address{AddressSpaceId{"ram"}, caller_entry + 2U}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;

    const auto enabled_address = storage("unique", callee_entry + 0x100U, 8U);
    const auto enabled = storage("unique", callee_entry + 0x108U, 4U);
    const auto enabled_condition = storage("unique", callee_entry + 0x110U, 1U);
    const auto payload_address = storage("unique", callee_entry + 0x118U, 8U);
    const auto payload = storage("unique", callee_entry + 0x120U, 4U);
    auto callee = function_input("guard_composition_callee", "ram", callee_entry, {
        instruction("guard_composition_callee", Address{AddressSpaceId{"ram"}, callee_entry}, {
            operation(PcodeOpcode::int_add, enabled_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x0cU, 8U)}),
            operation(PcodeOpcode::load, enabled,
                      {storage("const", 1U, 8U), enabled_address}, memory_space("ram")),
            operation(PcodeOpcode::int_not_equal, enabled_condition,
                      {enabled, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", callee_entry + 2U, 8U), enabled_condition}),
        }, conditional_flow("ram", callee_entry + 2U)),
        one_operation_instruction("guard_composition_callee", "ram", callee_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction("guard_composition_callee", Address{AddressSpaceId{"ram"}, callee_entry + 2U}, {
            operation(PcodeOpcode::int_add, payload_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    callee.calling_convention_profile = profile;

    const auto caller_graph = global_dfg->build_function(caller);
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto built = service->build(*global_dfg, "interprocedural-guard-conjunction-v1");
    ASSERT_TRUE(built) << built.error().message;
    const auto& model = **built;

    const auto call_operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation_row) {
        return operation_row.low_pcode.opcode == PcodeOpcode::call &&
               operation_row.instruction_address.offset == caller_entry + 2U;
    });
    const auto payload_operation = std::ranges::find_if((*callee_graph)->operations, [&](const auto& operation_row) {
        return operation_row.low_pcode.opcode == PcodeOpcode::load &&
               operation_row.instruction_address.offset == callee_entry + 2U;
    });
    ASSERT_NE(call_operation, (*caller_graph)->operations.end());
    ASSERT_NE(payload_operation, (*callee_graph)->operations.end());
    const auto call_occurrence = dispatch_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, call_operation->id);
    const auto payload_occurrence = dispatch_model_occurrence(
        model, callee.function.key, SemanticNodeKind::operation, payload_operation->id);
    ASSERT_TRUE(call_occurrence);
    ASSERT_TRUE(payload_occurrence);
    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *payload_occurrence && field.byte_offset == 0x10 && !field.is_write;
    });
    ASSERT_NE(source_field, model.fields.end());
    ASSERT_LT(source_field->context_id, model.contexts.size());
    const auto argument_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == call_occurrence && relation.context_id < model.contexts.size();
    });
    ASSERT_NE(argument_binding, model.relations.end());
    const auto caller_context_id = argument_binding->context_id;
    const auto callee_context_id = source_field->context_id;
    ASSERT_NE(caller_context_id, callee_context_id);
    ASSERT_FALSE(model.contexts[caller_context_id].typed_predicates.empty());
    ASSERT_FALSE(model.contexts[callee_context_id].typed_predicates.empty());
    EXPECT_EQ(model.contexts[caller_context_id].function_index,
              model.occurrences[*call_occurrence].function_index);
    EXPECT_EQ(model.contexts[callee_context_id].function_index,
              model.occurrences[*payload_occurrence].function_index);

    const auto source_field_index = static_cast<std::uint32_t>(std::distance(model.fields.begin(), source_field));
    const auto projected = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
               field.projection_call_occurrence == call_occurrence;
    });
    ASSERT_NE(projected, model.fields.end());
    ASSERT_LT(projected->context_id, model.contexts.size());
    const auto& conjunction = model.contexts[projected->context_id];
    ASSERT_EQ(conjunction.conjunctive_contexts.size(), 2U);
    EXPECT_TRUE(std::ranges::find(conjunction.conjunctive_contexts, caller_context_id) !=
                conjunction.conjunctive_contexts.end());
    EXPECT_TRUE(std::ranges::find(conjunction.conjunctive_contexts, callee_context_id) !=
                conjunction.conjunctive_contexts.end());
    EXPECT_TRUE(conjunction.typed_predicates.empty());
    EXPECT_TRUE(conjunction.guard_alternatives.empty());
    EXPECT_EQ(conjunction.function_index, std::numeric_limits<std::uint32_t>::max())
        << "A composed context has no single function-local CFG namespace of its own.";
    EXPECT_NE(projected->guard.find("&&"), std::string::npos)
        << "The compatibility guard text must visibly retain caller AND callee conditions.";

    for (std::uint32_t context_index = 0U; context_index < model.contexts.size(); ++context_index) {
        const auto context = model.contexts.view(context_index);
        for (const auto& predicate : context.typed_predicates) {
            const auto expect_predicate_scope = [&](std::uint32_t occurrence, std::string_view role) {
                ASSERT_LT(occurrence, model.occurrences.size()) << "Context C" << context_index << " " << role;
                EXPECT_EQ(model.occurrences[occurrence].function_index, context.function_index)
                    << "Context C" << context_index << " F" << context.function_index << " has " << role
                    << " O" << model.occurrences[occurrence].local_id << " in F"
                    << model.occurrences[occurrence].function_index;
            };
            expect_predicate_scope(predicate.left_occurrence, "left predicate value");
            expect_predicate_scope(predicate.branch_condition_occurrence, "branch condition");
            if (predicate.right_occurrence)
                expect_predicate_scope(*predicate.right_occurrence, "right predicate value");
            if (predicate.comparison_operation_occurrence)
                expect_predicate_scope(*predicate.comparison_operation_occurrence, "comparison operation");
        }
    }

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_LT(projected->context_id, (*decoded)->contexts.size());
    EXPECT_EQ((*decoded)->contexts[projected->context_id].conjunctive_contexts,
              conjunction.conjunctive_contexts);
    EXPECT_EQ((*decoded)->model_id, model.model_id);

    const std::vector<SemanticReportFunction> report_functions{
        {caller, *caller_graph,
         "void guard_composition_caller(Object *p) {\n"
         "    if (p->kind == 1) guard_composition_callee(p);\n"
         "}\n"},
        {callee, *callee_graph,
         "unsigned int guard_composition_callee(Object *p) {\n"
         "    if (p->enabled != 0) return p->payload;\n"
         "    return 0;\n"
         "}\n"},
    };
    verify_semantic_reports(
        *global_dfg, "InterproceduralCallerAndCalleeGuardsComposeByNamespace",
        "A caller passes an object only under kind == 1; the callee reads payload only under its local enabled != 0 "
        "branch. The projected field context must require both conditions while preserving each guard's function-local "
        "SSA and CFG identity.",
        report_functions, model,
        {"The payload LOAD is projected to the caller object view with a context referencing both guard facts.",
         "Caller and callee typed predicates remain scoped to their own function manifests."},
        {"The conjunction does not prove either predicate globally outside this call route."},
        {"Caller and callee guard atoms are flattened into one function scope or treated as OR alternatives."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, false,
        "\n## Guard projection oracle\n\n"
        "The projected +0x10 payload access is valid only under caller kind == 1 AND callee enabled != 0. The "
        "context composition table links the projected context to two function-scoped typed guard rows.\n");

    // Assert the human-facing view pairs the source observation with its caller projection. This guards against a
    // report-only regression where composite context IDs hid a valid caller-relative field from the table.
    const std::vector<std::string> report_must{
        "The payload LOAD is projected to the caller object view with a context referencing both guard facts.",
        "Caller and callee typed predicates remain scoped to their own function manifests."};
    const std::vector<std::string> report_may{
        "The conjunction does not prove either predicate globally outside this call route."};
    const std::vector<std::string> report_must_not{
        "Caller and callee guard atoms are flattened into one function scope or treated as OR alternatives."};
    const auto rendered_semantic_report = render_semantic_model_report(
        "InterproceduralCallerAndCalleeGuardsComposeByNamespace",
        "A caller passes an object only under kind == 1; the callee reads payload only under its local enabled != 0 "
        "branch. The projected field context must require both conditions while preserving each guard's function-local "
        "SSA and CFG identity.",
        report_functions, model, report_must, report_may, report_must_not);
    const auto projected_field_index = static_cast<std::uint32_t>(std::distance(model.fields.begin(), projected));
    const auto source_view_prefix = "field #" + std::to_string(source_field_index) +
                                    " / local observation / guard_composition_callee";
    const auto source_view_position = rendered_semantic_report.find(source_view_prefix);
    ASSERT_NE(source_view_position, std::string::npos);
    const auto source_view_line_begin = rendered_semantic_report.rfind('\n', source_view_position);
    const auto source_view_line_end = rendered_semantic_report.find('\n', source_view_position);
    const auto source_view_line_start = source_view_line_begin == std::string::npos
        ? 0U : source_view_line_begin + 1U;
    const auto source_view_line = rendered_semantic_report.substr(
        source_view_line_start, source_view_line_end - source_view_line_start);
    EXPECT_NE(source_view_line.find("field #" + std::to_string(projected_field_index) +
                                    " / guard_composition_caller"), std::string::npos)
        << "The caller field row must be shown beside the callee observation it projects.";
    EXPECT_NE(source_view_line.find("context C" + std::to_string(projected->context_id) + ":"),
              std::string::npos)
        << "The displayed caller row must identify the composite guard context.";
    const auto caller_child_row = "| C" + std::to_string(projected->context_id) + " | C" +
                                  std::to_string(caller_context_id) + " | guard_composition_caller / F";
    const auto callee_child_row = "| C" + std::to_string(projected->context_id) + " | C" +
                                  std::to_string(callee_context_id) + " | guard_composition_callee / F";
    EXPECT_NE(rendered_semantic_report.find(caller_child_row), std::string::npos);
    EXPECT_NE(rendered_semantic_report.find(callee_child_row), std::string::npos);

    const auto projection_span = std::ranges::find(spans.spans(), "class_recovery.field_projection",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(projection_span, spans.spans().end());
    const auto composed_count = std::ranges::find(projection_span->attributes,
        "class_recovery.projected_conjunctive_context_field_count",
        &recode::observability::telemetry::Field::key);
    ASSERT_NE(composed_count, projection_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(composed_count->value));
    EXPECT_GT(std::get<std::int64_t>(composed_count->value), 0);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Composed caller invocation and callee-local guards on projected field observations";
    })) << "Guard composition must also be visible as a structured log event.";
}

} // namespace recode::services::class_recovery::dispatch_tests
