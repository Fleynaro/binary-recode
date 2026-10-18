// Module purpose: This module establishes independent source-intent oracles and deterministic ABI-level images for
// virtual-dispatch and callback-table fixtures. Analyzer inputs contain only generic Low P-code functions, ABI
// profiles, image bytes, and relocation records; source names and inheritance sketches are report-only explanations.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.virtual_family_integration_tests;

import std;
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
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.class_recovery.fixture_oracle;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::virtual_family_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Finds a local SSA value only when both its semantic role and full storage slice match.
/// @param graph Immutable function graph that owns the value namespace.
/// @param kind Required local-entry or operation-output value kind.
/// @param location Exact space, offset, and byte width of the value's storage.
/// @return Matching graph value, or null when the requested machine value was not materialized.
[[nodiscard]] const GlobalDfgValue* find_value(
    const GlobalDfgLocalGraph& graph, GlobalDfgValueKind kind, const StorageLocation& location) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == std::optional<StorageLocation>{location};
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Finds a local operation by its instruction address and canonical Low P-code opcode.
/// @param graph Immutable function graph containing the operation.
/// @param address Exact instruction address from the machine-only fixture.
/// @param opcode Expected canonical Low P-code operation.
/// @return Matching operation row, or null when graph construction changed or omitted the anchor.
[[nodiscard]] const GlobalDfgOperation* find_operation(
    const GlobalDfgLocalGraph& graph, std::uint64_t address, PcodeOpcode opcode) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
               candidate.low_pcode.opcode == opcode;
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Reads one explicitly sized little-endian scalar from an independent fixture image.
/// @param bytes Canonical image bytes being checked against the fixture oracle.
/// @param offset Byte offset within the image region.
/// @param width Number of bytes to read; the helper accepts only widths from one through eight.
/// @return Decoded unsigned value, or no value if the width or requested range is invalid.
[[nodiscard]] std::optional<std::uint64_t> read_little_endian(
    const std::vector<std::uint8_t>& bytes, std::size_t offset, std::size_t width) {
    if (width == 0U || width > sizeof(std::uint64_t) || offset > bytes.size() ||
        width > bytes.size() - offset)
        return std::nullopt;
    std::uint64_t result{};
    for (std::size_t index = 0U; index < width; ++index)
        result |= static_cast<std::uint64_t>(bytes[offset + index]) << (index * 8U);
    return result;
}

/// Writes one explicitly sized little-endian scalar into a canonical fixture image.
/// @param bytes Mutable byte vector representing one complete ABI image record.
/// @param offset Byte offset where the scalar begins.
/// @param width Number of bytes to write; the helper accepts only widths from one through eight.
/// @param value Scalar bits whose low `width * 8` bits are encoded.
/// @return True when the value fits the requested image range; false for invalid width or bounds.
[[nodiscard]] bool write_little_endian(
    std::vector<std::uint8_t>& bytes, std::size_t offset, std::size_t width, std::uint64_t value) {
    if (width == 0U || width > sizeof(std::uint64_t) || offset > bytes.size() ||
        width > bytes.size() - offset)
        return false;
    for (std::size_t index = 0U; index < width; ++index)
        bytes[offset + index] = static_cast<std::uint8_t>((value >> (index * 8U)) & 0xffU);
    return true;
}

/// Builds a generic image-backed virtual callsite without embedding a source class or method name.
/// @param name Analyzer-visible machine function label, deliberately independent of oracle type names.
/// @param entry Function entry address used to qualify P-code instruction and temporary locations.
/// @param object_address Absolute canonical object-image address whose first word is the vptr relocation.
/// @param profile Explicit Microsoft x64 ABI profile used for the indirect method receiver.
/// @return Low-P-code function that loads vptr, resolves update slot at +0x08, and executes CALLIND.
/// @post No C++ type, inheritance, vtable slot name, or source prototype is added to this function input.
[[nodiscard]] GlobalDfgFunctionInput make_image_dispatcher(
    std::string name, std::uint64_t entry, std::uint64_t object_address,
    const recode::core::AbiCallingConventionProfile& profile) {
    const auto vptr = storage("unique", entry + 0x100U, 8U);
    const auto slot_address = storage("unique", entry + 0x108U, 8U);
    const auto target = storage("unique", entry + 0x110U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::load, vptr,
                      {storage("const", 1U, 8U), storage("const", object_address, 8U)}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, slot_address, {vptr, storage("const", 8U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, target,
                      {storage("const", 1U, 8U), slot_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", object_address, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call_ind, std::nullopt, {target}),
            FlowInfo{FlowKind::indirect_call, std::nullopt, target, true, false}),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds an anonymous update target that reads one canonical derived-image payload field.
/// @param name Analyzer-visible machine function label, deliberately independent of source method names.
/// @param entry Exact code address stored by the selected vtable relocation.
/// @param field_offset Byte offset of the payload from the incoming receiver pointer.
/// @param field_width Physical LOAD width in bytes, matching the canonical object image field.
/// @param profile Explicit Microsoft x64 ABI profile used to identify RCX as the receiver.
/// @return Low-P-code body that loads the payload, returns its value in RAX, and terminates normally.
/// @pre The payload interval is contained by the canonical derived-object image.
[[nodiscard]] GlobalDfgFunctionInput make_payload_update(
    std::string name, std::uint64_t entry, std::uint64_t field_offset, std::uint32_t field_width,
    const recode::core::AbiCallingConventionProfile& profile) {
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, field_width);
    const bool narrow_result = field_width < 8U;
    const auto widened_value = storage("unique", entry + 0x110U, 8U);
    std::vector<recode::core::Instruction> instructions;
    instructions.push_back(one_operation_instruction(name, "ram", entry,
        operation(PcodeOpcode::int_add, field_address,
                  {storage("register", 0x08U, 8U), storage("const", field_offset, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
        operation(PcodeOpcode::load, field_value,
                  {storage("const", 1U, 8U), field_address}, memory_space("ram"))));
    if (narrow_result) {
        // The Ped payload is a 32-bit field; zero-extension makes its unsigned return behavior explicit.
        instructions.push_back(one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_zext, widened_value, {field_value})));
    }
    const auto result_value = narrow_result ? widened_value : field_value;
    const auto return_register_address = entry + (narrow_result ? 3U : 2U);
    instructions.push_back(one_operation_instruction(name, "ram", return_register_address,
        operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {result_value})));
    instructions.push_back(one_operation_instruction(name, "ram", return_register_address + 1U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(std::move(name), "ram", entry, std::move(instructions));
    input.calling_convention_profile = profile;
    return input;
}

/// Finds the static-dispatch target fact associated with one exact caller function.
/// @param model Completed immutable semantic generation containing resolved CALLIND candidates.
/// @param function Stable function identity of the generic machine callsite.
/// @return Matching target fact, or null when no indirect target was indexed for that caller.
[[nodiscard]] const SemanticIndirectCallTargetFact* find_target_for_function(
    const ProgramSemanticModel& model, const FunctionKey& function) {
    const auto found = std::ranges::find_if(model.indirect_call_targets, [&](const auto& fact) {
        return fact.call_occurrence < model.occurrences.size() &&
               model.occurrences[fact.call_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[fact.call_occurrence].function_index].function == function;
    });
    return found == model.indirect_call_targets.end() ? nullptr : &*found;
}

/// Checks a canonical fixture image and proves the class names stay in report-only source oracles.
/// The analyzer receives only generic Low P-code names, exact ABI slots, object/table bytes, and relocations. The
/// explicit image is deliberately separated from source inheritance because host C++ ABI layout is not the oracle.
TEST(ClassRecoveryVirtualFamilyIntegration, CanonicalObjectAndVtableImagesRemainOracleOnly) {
    constexpr std::uint64_t vehicle_object = 0xD00000U;
    constexpr std::uint64_t ped_object = 0xD00100U;
    constexpr std::uint64_t entity_vtable = 0xD01000U;
    constexpr std::uint64_t vehicle_vtable = 0xD01100U;
    constexpr std::uint64_t ped_vtable = 0xD01200U;
    constexpr std::uint64_t vehicle_callsite = 0xD10000U;
    constexpr std::uint64_t ped_callsite = 0xD10100U;
    constexpr std::uint64_t entity_destructor = 0xD20000U;
    constexpr std::uint64_t pure_virtual_trap = 0xD20100U;
    constexpr std::uint64_t entity_self = 0xD20200U;
    constexpr std::uint64_t vehicle_destructor = 0xD21000U;
    constexpr std::uint64_t vehicle_update = 0xD21100U;
    constexpr std::uint64_t vehicle_self = 0xD21200U;
    constexpr std::uint64_t ped_destructor = 0xD22000U;
    constexpr std::uint64_t ped_update = 0xD22100U;
    constexpr std::uint64_t ped_self = 0xD22200U;
    constexpr std::uint64_t vehicle_method_entry = vehicle_update;
    constexpr std::uint64_t ped_method_entry = ped_update;

    auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    std::vector<std::uint8_t> vehicle_bytes(0x28U, 0U);
    std::vector<std::uint8_t> ped_bytes(0x28U, 0U);
    ASSERT_TRUE(write_little_endian(vehicle_bytes, 0x08U, 8U, 0x1111222233334444ULL));
    ASSERT_TRUE(write_little_endian(vehicle_bytes, 0x10U, 4U, 1U));
    ASSERT_TRUE(write_little_endian(vehicle_bytes, 0x14U, 4U, 0x101U));
    ASSERT_TRUE(write_little_endian(vehicle_bytes, 0x20U, 8U, 0x200U));
    ASSERT_TRUE(write_little_endian(ped_bytes, 0x08U, 8U, 0x5555666677778888ULL));
    ASSERT_TRUE(write_little_endian(ped_bytes, 0x10U, 4U, 2U));
    ASSERT_TRUE(write_little_endian(ped_bytes, 0x14U, 4U, 0x202U));
    ASSERT_TRUE(write_little_endian(ped_bytes, 0x20U, 4U, 0x33U));
    ASSERT_TRUE(write_little_endian(ped_bytes, 0x24U, 4U, 0x44U));

    // These independent expected values pin the canonical base and derived fields before image installation.
    EXPECT_EQ(read_little_endian(vehicle_bytes, 0x08U, 8U), 0x1111222233334444ULL);
    EXPECT_EQ(read_little_endian(vehicle_bytes, 0x10U, 4U), 1U);
    EXPECT_EQ(read_little_endian(vehicle_bytes, 0x14U, 4U), 0x101U);
    EXPECT_EQ(read_little_endian(vehicle_bytes, 0x20U, 8U), 0x200U);
    EXPECT_EQ(read_little_endian(ped_bytes, 0x08U, 8U), 0x5555666677778888ULL);
    EXPECT_EQ(read_little_endian(ped_bytes, 0x10U, 4U), 2U);
    EXPECT_EQ(read_little_endian(ped_bytes, 0x14U, 4U), 0x202U);
    EXPECT_EQ(read_little_endian(ped_bytes, 0x20U, 4U), 0x33U);
    EXPECT_EQ(read_little_endian(ped_bytes, 0x24U, 4U), 0x44U);

    std::vector<GlobalDfgMachineDataRegion> regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, vehicle_object},
                                  std::move(vehicle_bytes), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, ped_object},
                                  std::move(ped_bytes), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, entity_vtable},
                                  std::vector<std::uint8_t>(0x18U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, vehicle_vtable},
                                  std::vector<std::uint8_t>(0x18U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, ped_vtable},
                                  std::vector<std::uint8_t>(0x18U, 0U), true, false, false},
    };
    std::vector<GlobalDfgMachineDataRelocation> relocations{
        {Address{AddressSpaceId{"ram"}, vehicle_object}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_object}, 8U,
         Address{AddressSpaceId{"ram"}, ped_vtable}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, entity_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, entity_destructor}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, entity_vtable + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, pure_virtual_trap}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, entity_vtable + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, entity_self}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_destructor}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_update}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, vehicle_vtable + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, vehicle_self}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable}, 8U,
         Address{AddressSpaceId{"ram"}, ped_destructor}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, ped_update}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, ped_vtable + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, ped_self}, 0, GlobalDfgRelocationKind::absolute},
    };
    ASSERT_EQ(regions.size(), 5U);
    ASSERT_EQ(relocations.size(), 11U);
    EXPECT_TRUE(std::ranges::all_of(regions, [](const GlobalDfgMachineDataRegion& region) {
        return region.read_only && !region.executable &&
               region.memory_big_endian == std::optional<bool>{false};
    })) << "Object and table images are read-only fixture data, not writable code or TLS.";

    /// Confirms one exact image relocation independently of analyzer candidate inference.
    /// @param source Absolute address of the pointer slot in the canonical object or table image.
    /// @param target Absolute address recorded by the fixture oracle for that slot.
    /// @return True only when a complete eight-byte absolute relocation has the expected endpoint.
    const auto has_absolute_relocation = [&](std::uint64_t source, std::uint64_t target) {
        return std::ranges::any_of(relocations, [&](const GlobalDfgMachineDataRelocation& relocation) {
            return relocation.place == Address{AddressSpaceId{"ram"}, source} && relocation.width_bytes == 8U &&
                   relocation.target == Address{AddressSpaceId{"ram"}, target} && relocation.addend == 0 &&
                   relocation.kind == GlobalDfgRelocationKind::absolute;
        });
    };
    EXPECT_TRUE(has_absolute_relocation(vehicle_object, vehicle_vtable));
    EXPECT_TRUE(has_absolute_relocation(ped_object, ped_vtable));
    EXPECT_TRUE(has_absolute_relocation(entity_vtable, entity_destructor));
    EXPECT_TRUE(has_absolute_relocation(entity_vtable + 8U, pure_virtual_trap));
    EXPECT_TRUE(has_absolute_relocation(entity_vtable + 0x10U, entity_self));
    EXPECT_TRUE(has_absolute_relocation(vehicle_vtable, vehicle_destructor));
    EXPECT_TRUE(has_absolute_relocation(vehicle_vtable + 8U, vehicle_update));
    EXPECT_TRUE(has_absolute_relocation(vehicle_vtable + 0x10U, vehicle_self));
    EXPECT_TRUE(has_absolute_relocation(ped_vtable, ped_destructor));
    EXPECT_TRUE(has_absolute_relocation(ped_vtable + 8U, ped_update));
    EXPECT_TRUE(has_absolute_relocation(ped_vtable + 0x10U, ped_self));

    std::vector<GlobalDfgFunctionInput> inputs{
        make_image_dispatcher("image_callsite_A", vehicle_callsite, vehicle_object, profile),
        make_image_dispatcher("image_callsite_B", ped_callsite, ped_object, profile),
        make_payload_update("image_method_A", vehicle_method_entry, 0x20U, 8U, profile),
        make_payload_update("image_method_B", ped_method_entry, 0x20U, 4U, profile),
    };
    for (const auto& input : inputs) {
        EXPECT_EQ(input.function.name.find("fx_Virtual"), std::string::npos)
            << "Source-only class names must not be embedded in analyzer function identities.";
        EXPECT_EQ(input.function.name.find("fx_Decoy"), std::string::npos);
    }

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(graph_batch->size());
    for (const auto& graph : *graph_batch) {
        ASSERT_TRUE(graph);
        graphs.push_back(graph);
    }

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S2.1_canonical_virtual_family_image_oracle";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_callsite}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load,
            AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_callsite + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load,
            AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, ped_callsite}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load,
            AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, ped_callsite + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load,
            AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_method_entry + 1U}, 0U},
            8U, false, 0x20, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[3].function.key,
                                   Address{AddressSpaceId{"ram"}, ped_method_entry + 1U}, 0U},
            4U, false, 0x20, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_callsite + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, ped_callsite + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]}, {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]}, {inputs[3].function.key, graphs[3]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    const auto image_revision = global_dfg->replace_machine_data(std::move(regions), std::move(relocations));
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 2U);
    ASSERT_EQ(model.machine_data_reads.size(), 4U)
        << "Each virtual call reads one object vptr and one update slot from its canonical table.";

    /// Checks the vptr and method-slot image reads for one already-resolved virtual call.
    /// @param fact Target fact selected by the callsite's own operation occurrence.
    /// @param object_address Canonical derived-object image address referenced by that callsite.
    /// @param table_address Canonical three-slot table address supplied by the object's vptr relocation.
    /// @param target_address Exact update entry encoded by the table's +0x08 relocation.
    /// @param target_function Machine-only function body installed at the target address.
    /// @return No value; emits GoogleTest failures when provenance, read-only image properties, or target identity differ.
    const auto verify_dispatch = [&](const SemanticIndirectCallTargetFact& fact, std::uint64_t object_address,
                                     std::uint64_t table_address, std::uint64_t target_address,
                                     const FunctionKey& target_function) {
        ASSERT_EQ(fact.candidate_entries.size(), 1U);
        EXPECT_EQ(fact.candidate_entries.front(), (Address{AddressSpaceId{"ram"}, target_address}));
        ASSERT_EQ(fact.candidate_function_indexes.size(), 1U);
        EXPECT_EQ(model.functions[fact.candidate_function_indexes.front()].function, target_function);
        EXPECT_TRUE(fact.expression_resolution_complete);
        EXPECT_TRUE(fact.residual_unknown)
            << "A resolved immutable image candidate does not prove there are no unmodeled runtime targets.";
        ASSERT_EQ(fact.image_read_indexes.size(), 2U);
        std::set<std::uint64_t> read_addresses;
        for (const auto read_index : fact.image_read_indexes) {
            ASSERT_LT(read_index, model.machine_data_reads.size());
            const auto& read = model.machine_data_reads[read_index];
            read_addresses.insert(read.address.offset);
            EXPECT_EQ(read.width_bytes, 8U);
            EXPECT_EQ(read.mapped_byte_count, 8U);
            EXPECT_TRUE(read.read_only);
            EXPECT_FALSE(read.executable);
            EXPECT_EQ(read.relocation_kind, GlobalDfgRelocationKind::absolute);
            EXPECT_EQ(read.resolution, SemanticMachineDataReadResolution::absolute_relocation);
            ASSERT_TRUE(read.image_content_id);
            EXPECT_TRUE(read.image_content_id->starts_with("psm-image-read-sha256-v1-"));
        }
        EXPECT_EQ(read_addresses, (std::set<std::uint64_t>{object_address, table_address + 8U}));
    };
    const auto* vehicle_target_fact = find_target_for_function(model, inputs[0].function.key);
    const auto* ped_target_fact = find_target_for_function(model, inputs[1].function.key);
    ASSERT_NE(vehicle_target_fact, nullptr);
    ASSERT_NE(ped_target_fact, nullptr);
    verify_dispatch(*vehicle_target_fact, vehicle_object, vehicle_vtable, vehicle_update,
                    inputs[2].function.key);
    verify_dispatch(*ped_target_fact, ped_object, ped_vtable, ped_update, inputs[3].function.key);

    const auto* vehicle_vptr_value = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", vehicle_callsite + 0x100U, 8U));
    const auto* ped_vptr_value = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", ped_callsite + 0x100U, 8U));
    ASSERT_NE(vehicle_vptr_value, nullptr);
    ASSERT_NE(ped_vptr_value, nullptr);
    // This source-only sketch makes the complete canonical ABI image reviewable without supplying
    // its type names, symbolic members, or declarations to the analyzer inputs above.
    const std::string source_image_oracle =
        "struct fx_VirtualEntity {\n"
        "    virtual ~fx_VirtualEntity();\n"
        "    virtual unsigned long long update(unsigned int delta) = 0;\n"
        "    virtual fx_VirtualEntity *get_self();\n"
        "    unsigned long long id;\n"
        "    unsigned int kind;\n"
        "    unsigned int flags;\n"
        "    void *child;\n"
        "};\n"
        "struct fx_VirtualVehicle : fx_VirtualEntity {\n"
        "    unsigned long long speed;\n"
        "    unsigned long long update(unsigned int delta) override;\n"
        "    fx_VirtualVehicle *get_self() override;\n"
        "};\n"
        "struct fx_VirtualPed : fx_VirtualEntity {\n"
        "    unsigned int stamina;\n"
        "    unsigned int pose;\n"
        "    unsigned long long update(unsigned int delta) override;\n"
        "    fx_VirtualPed *get_self() override;\n"
        "};\n"
        "// These records document fixture bytes; the host C++ compiler layout is not used.\n"
        "struct fx_EntityImage {\n"
        "    unsigned long long vfptr;\n"
        "    unsigned long long id;\n"
        "    unsigned int kind;\n"
        "    unsigned int flags;\n"
        "    unsigned long long child;\n"
        "}; // size 0x20\n"
        "struct fx_VehicleImage {\n"
        "    fx_EntityImage base;\n"
        "    unsigned long long speed; // +0x20\n"
        "};\n"
        "struct fx_PedImage {\n"
        "    fx_EntityImage base;\n"
        "    unsigned int stamina; // +0x20\n"
        "    unsigned int pose; // +0x24\n"
        "};\n"
        "struct fx_VtableImage {\n"
        "    unsigned long long deleting_destructor; // slot +0x00\n"
        "    unsigned long long update; // slot +0x08\n"
        "    unsigned long long get_self; // slot +0x10\n"
        "};\n"
        "static const fx_VtableImage VT_ENTITY = {0xD20000, 0xD20100, 0xD20200};\n"
        "static const fx_VtableImage VT_VEHICLE = {0xD21000, 0xD21100, 0xD21200};\n"
        "static const fx_VtableImage VT_PED = {0xD22000, 0xD22100, 0xD22200};\n"
        "static const fx_VehicleImage VEHICLE_IMAGE = {\n"
        "    {0xD01100, 0x1111222233334444, 1, 0x101, 0}, 0x200\n"
        "};\n"
        "static const fx_PedImage PED_IMAGE = {\n"
        "    {0xD01200, 0x5555666677778888, 2, 0x202, 0}, 0x33, 0x44\n"
        "};\n";
    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0], source_image_oracle +
         "unsigned long long call_vehicle_update(fx_VirtualVehicle *object) {\n"
         "    return object->update(1);\n"
         "}"},
        {inputs[1], graphs[1],
         source_image_oracle +
         "unsigned long long call_ped_update(fx_VirtualPed *object) {\n"
         "    return object->update(1);\n"
         "}"},
        {inputs[2], graphs[2],
         "unsigned long long fx_VirtualVehicle_update(fx_VirtualVehicle *self, unsigned int delta) {\n"
         "    return self->speed;\n"
         "}"},
        {inputs[3], graphs[3],
         "unsigned long long fx_VirtualPed_update(fx_VirtualPed *self, unsigned int delta) {\n"
         "    return (unsigned long long)self->stamina;\n"
         "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {graphs[0]->function, vehicle_vptr_value->id, false, graphs[0]->graph_version},
        {graphs[1]->function, ped_vptr_value->id, false, graphs[1]->graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S2_1CanonicalVirtualFamilyImageOracle",
        "The source-only oracle describes an Entity/Vehicle/Ped virtual family, while the analyzer receives generic "
        "machine labels and explicit fixture-defined object and three-slot table images. The reports show two update "
        "CALLINDs resolving through distinct vptr and +0x08 table-slot relocations. The host compiler's class layout "
        "and names are not analyzer inputs, and residual runtime targets remain open.",
        report_functions, model,
        {"The independent byte oracle pins Entity's 0x20-byte base image and Vehicle/Ped payloads at +0x20.",
         "Each derived image has a read-only vptr relocation to its own exact three-slot canonical table.",
         "The table's +0x08 update relocation resolves Vehicle and Ped dispatch to two distinct generic method bodies.",
         "The semantic image-read facts retain both vptr and update-slot addresses, absolute relocation kinds, and content digests."},
        {"The three-slot image is a fixture-defined ABI record, not a universal compiler vtable rule.",
         "Resolved relocation candidates retain residual unknown because these image facts do not prove all runtime dispatch paths."},
        {"The source-only names fx_VirtualEntity, fx_VirtualVehicle, and fx_VirtualPed do not appear in analyzer function identities.",
         "An exact vtable target candidate does not by itself prove a source class name or closed-world target set."},
        {}, traversal_origins,
        {"Each forward traversal follows the local vptr LOAD, the update-slot address calculation and LOAD, then CALLIND.",
         "Semantic target facts link each callsite to its own object's vptr read and table+0x08 relocation."});
}

/// Verifies that a read-only function-pointer table can resolve a CALLIND target without being promoted to a C++ vtable.
/// The fixture deliberately has the same pointer-at-zero and callback-slot shape as a simple vtable, but supplies no
/// constructor chronology, RTTI metadata, destructor convention, or inheritance evidence.
TEST(ClassRecoveryVirtualFamilyIntegration, FunctionPointerTableDispatchDoesNotProveCxxVtable) {
    constexpr std::uint64_t dispatcher_entry = 0xD30000U;
    constexpr std::uint64_t registry_address = 0xD31000U;
    constexpr std::uint64_t callback_table_address = 0xD31100U;
    constexpr std::uint64_t callback_zero_entry = 0xD32000U;
    constexpr std::uint64_t callback_one_entry = 0xD32100U;

    auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    // These generic functions model a callback registry. The `RCX` pointer is just opaque callback context; its ABI
    // position alone is not evidence that it is a C++ `this` pointer.
    std::vector<GlobalDfgFunctionInput> inputs{
        make_image_dispatcher("callback_registry_consumer", dispatcher_entry, registry_address, profile),
        make_payload_update("callback_handler_zero", callback_zero_entry, 0x08U, 8U, profile),
        make_payload_update("callback_handler_one", callback_one_entry, 0x10U, 8U, profile),
    };
    EXPECT_TRUE(std::ranges::all_of(inputs, [](const GlobalDfgFunctionInput& input) {
        return input.function.name.find("fx_") == std::string::npos;
    })) << "Source-oracle type names belong only in reports, never in analyzer-visible function identities.";

    std::vector<std::uint8_t> registry_bytes(0x18U, 0U);
    ASSERT_TRUE(write_little_endian(registry_bytes, 0x08U, 8U, 0x1122334455667788ULL));
    ASSERT_TRUE(write_little_endian(registry_bytes, 0x10U, 8U, 0x8877665544332211ULL));
    std::vector<std::uint8_t> callback_table_bytes(0x10U, 0U);
    std::vector<GlobalDfgMachineDataRegion> regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, registry_address},
                                  std::move(registry_bytes), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, callback_table_address},
                                  std::move(callback_table_bytes), true, false, false},
    };
    std::vector<GlobalDfgMachineDataRelocation> relocations{
        {Address{AddressSpaceId{"ram"}, registry_address}, 8U,
         Address{AddressSpaceId{"ram"}, callback_table_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, callback_table_address}, 8U,
         Address{AddressSpaceId{"ram"}, callback_zero_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, callback_table_address + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, callback_one_entry}, 0, GlobalDfgRelocationKind::absolute},
    };

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    std::vector<std::shared_ptr<const GlobalDfgLocalGraph>> graphs;
    graphs.reserve(graph_batch->size());
    for (const auto& graph : *graph_batch) {
        ASSERT_TRUE(graph);
        graphs.push_back(graph);
    }

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S2.4_callback_table_false_positive";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]},
        {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    ASSERT_EQ(relocations.size(), 3U);
    EXPECT_EQ(relocations[0].place, (Address{AddressSpaceId{"ram"}, registry_address}));
    EXPECT_EQ(relocations[0].target, (Address{AddressSpaceId{"ram"}, callback_table_address}));
    EXPECT_EQ(relocations[1].target, (Address{AddressSpaceId{"ram"}, callback_zero_entry}));
    EXPECT_EQ(relocations[2].target, (Address{AddressSpaceId{"ram"}, callback_one_entry}));
    EXPECT_TRUE(std::ranges::all_of(regions, [](const GlobalDfgMachineDataRegion& region) {
        return region.read_only && !region.executable;
    })) << "Read-only data and code-pointer relocations identify a table candidate, not its source-language role.";

    const auto image_revision = global_dfg->replace_machine_data(std::move(regions), std::move(relocations));
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 1U);
    ASSERT_EQ(model.machine_data_reads.size(), 2U);

    const auto* target_fact = find_target_for_function(model, inputs[0].function.key);
    ASSERT_NE(target_fact, nullptr);
    ASSERT_EQ(target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(target_fact->candidate_entries.front(), (Address{AddressSpaceId{"ram"}, callback_one_entry}));
    ASSERT_EQ(target_fact->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[target_fact->candidate_function_indexes.front()].function, inputs[2].function.key);
    EXPECT_TRUE(target_fact->expression_resolution_complete);
    EXPECT_TRUE(target_fact->residual_unknown)
        << "The static callback target is a supported candidate, while the image does not prove a closed runtime set.";
    ASSERT_EQ(target_fact->image_read_indexes.size(), 2U);
    std::set<std::uint64_t> image_read_addresses;
    for (const auto read_index : target_fact->image_read_indexes) {
        ASSERT_LT(read_index, model.machine_data_reads.size());
        const auto& read = model.machine_data_reads[read_index];
        image_read_addresses.insert(read.address.offset);
        EXPECT_EQ(read.width_bytes, 8U);
        EXPECT_EQ(read.mapped_byte_count, 8U);
        EXPECT_TRUE(read.read_only);
        EXPECT_FALSE(read.executable);
        EXPECT_EQ(read.relocation_kind, GlobalDfgRelocationKind::absolute);
        EXPECT_EQ(read.resolution, SemanticMachineDataReadResolution::absolute_relocation);
    }
    EXPECT_EQ(image_read_addresses,
              (std::set<std::uint64_t>{registry_address, callback_table_address + 8U}));
    EXPECT_FALSE(std::ranges::any_of(target_fact->candidate_entries, [&](const Address& entry) {
        return entry == Address{AddressSpaceId{"ram"}, callback_zero_entry};
    })) << "Only table slot +0x08 feeds this CALLIND; the unselected slot is not a call target.";

    const auto* callback_table_value = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_entry + 0x100U, 8U));
    const auto* callback_target_value = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_entry + 0x110U, 8U));
    ASSERT_NE(callback_table_value, nullptr);
    ASSERT_NE(callback_target_value, nullptr);
    const auto dispatcher_manifest = std::ranges::find(model.functions, inputs[0].function.key,
                                                         &SemanticFunctionManifest::function);
    ASSERT_NE(dispatcher_manifest, model.functions.end());
    const auto dispatcher_function_index = static_cast<std::uint32_t>(
        std::distance(model.functions.begin(), dispatcher_manifest));
    const auto target_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == dispatcher_function_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == callback_target_value->id;
    });
    ASSERT_NE(target_occurrence, model.occurrences.end());
    const auto target_occurrence_index = static_cast<std::uint32_t>(
        std::distance(model.occurrences.begin(), target_occurrence));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == target_occurrence_index &&
               evidence.kind == SemanticTypeKind::code_pointer && evidence.strength == SemanticEvidenceStrength::must;
    })) << "CALLIND establishes code-pointer use evidence without assigning a class-method role.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return (relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::subobject) &&
               (relation.source_occurrence == target_occurrence_index ||
                relation.destination_occurrence == target_occurrence_index);
    })) << "The callback target's machine role does not establish a nominal class or subobject relation.";

    const std::string consumer_source_oracle =
        "struct fx_FakeVptr {\n"
        "    unsigned long long callback_table; // +0x00\n"
        "    unsigned long long checksum;       // +0x08\n"
        "    unsigned long long generation;     // +0x10\n"
        "};\n"
        "struct fx_CallbackTable {\n"
        "    unsigned long long callback0; // +0x00\n"
        "    unsigned long long callback1; // +0x08\n"
        "};\n"
        "typedef unsigned long long (*fx_Callback)(void *context);\n"
        "static const fx_FakeVptr REGISTRY = {0xD31100, 0x1122334455667788, 0x8877665544332211};\n"
        "static const fx_CallbackTable CALLBACKS = {0xD32000, 0xD32100};\n"
        "unsigned long long fx_use_callback_table(fx_FakeVptr *p) {\n"
        "    fx_CallbackTable *table = (fx_CallbackTable *)p->callback_table;\n"
        "    fx_Callback callback = (fx_Callback)table->callback1;\n"
        "    return callback(p); // opaque callback context, not a proven C++ this pointer\n"
        "}\n";
    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0], consumer_source_oracle},
        {inputs[1], graphs[1],
         "unsigned long long fx_callback0(void *context) {\n"
         "    return ((fx_FakeVptr *)context)->checksum;\n"
         "}"},
        {inputs[2], graphs[2],
         "unsigned long long fx_callback1(void *context) {\n"
         "    return ((fx_FakeVptr *)context)->generation;\n"
         "}"},
    };
    const std::vector<GlobalDfgValueFlowOrigin> value_flow_origins{
        {graphs[0]->function, callback_table_value->id, graphs[0]->graph_version, {{0U, 64U}}},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {graphs[0]->function, callback_table_value->id, false, graphs[0]->graph_version},
        {graphs[0]->function, callback_target_value->id, false, graphs[0]->graph_version},
    };
    GlobalDfgValueFlowPolicy flow_policy;
    flow_policy.include_address_dependencies = true;
    verify_semantic_reports(
        *global_dfg, "S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable",
        "A read-only callback registry has a pointer-at-zero and a code-pointer slot, so it resembles a minimal "
        "virtual table. Global DFG and static dispatch analysis must recover the selected callback target and its "
        "image provenance while leaving its source-language role unresolved.",
        report_functions, model,
        {"The registry's +0x00 data relocation points to a two-entry callback table; the selected +0x08 slot "
         "relocation resolves to callback_handler_one.",
         "The CALLIND target has must code-pointer use evidence and an exact read-only image path."},
        {"callback_handler_one is an image-backed candidate, while residual unknown remains open for runtime changes."},
        {"A compiler-generated C++ vtable, polymorphic inheritance, or a virtual destructor is inferred from the "
         "table shape alone.",
         "The unselected callback_table[0] entry is an alternative target for this +0x08 CALLIND."},
        value_flow_origins, traversal_origins,
        {"The source sketch is report-only; analyzer inputs contain generic function names, Low P-code, and image "
         "relocations.",
         "The object field and callback-table slot are separate memory locations, and the table's first entry is not "
         "read by this callsite.",
         "Raw transparent traversal stops at the LOAD memory-content frontier because local Global DFG memory does "
         "not include image bytes; the semantic static-dispatch read separately follows the captured relocation to "
         "the callback candidate."},
        std::numeric_limits<std::size_t>::max(), flow_policy);
}

} // namespace recode::services::class_recovery::virtual_family_integration_tests
