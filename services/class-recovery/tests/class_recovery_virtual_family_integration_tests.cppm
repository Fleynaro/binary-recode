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
import recode.observability.telemetry;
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
namespace telemetry = recode::observability::telemetry;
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
/// @param table_slot_offset_bytes Byte displacement of the selected code pointer within the loaded table.
/// @return Low-P-code function that loads the vptr, resolves the selected table slot, and executes CALLIND.
/// @post No C++ type, inheritance, vtable slot name, or source prototype is added to this function input.
[[nodiscard]] GlobalDfgFunctionInput make_image_dispatcher(
    std::string name, std::uint64_t entry, std::uint64_t object_address,
    const recode::core::AbiCallingConventionProfile& profile,
    std::uint64_t table_slot_offset_bytes = 8U) {
    const auto vptr = storage("unique", entry + 0x100U, 8U);
    const auto slot_address = storage("unique", entry + 0x108U, 8U);
    const auto target = storage("unique", entry + 0x110U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::load, vptr,
                      {storage("const", 1U, 8U), storage("const", object_address, 8U)}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, slot_address,
                      {vptr, storage("const", table_slot_offset_bytes, 8U)})),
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

/// Builds a shared ABI method body that reads one receiver field and adds its 32-bit delta argument.
/// @param name Analyzer-visible function name, independent of the report-only source method name.
/// @param entry Exact code address referenced by the selected slot in both fixture tables.
/// @param profile Calling-convention description that maps the receiver and delta to their machine registers.
/// @return Low-P-code body with one receiver-relative LOAD, an integer addition, and a return through RAX.
/// @post The function identity is shared by both callsites even though their table and slot storage are distinct.
[[nodiscard]] GlobalDfgFunctionInput make_shared_table_update(
    std::string name, std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string function_name = name;
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 8U);
    const auto widened_delta = storage("unique", entry + 0x110U, 8U);
    const auto sum = storage("unique", entry + 0x118U, 8U);
    auto input = function_input(std::move(name), "ram", entry, {
        one_operation_instruction(function_name, "ram", entry,
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x08U, 8U), storage("const", 8U, 8U)})),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::int_zext, widened_delta, {storage("register", 0x10U, 4U)})),
        one_operation_instruction(function_name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, sum, {field_value, widened_delta})),
        one_operation_instruction(function_name, "ram", entry + 4U,
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {sum})),
        one_operation_instruction(function_name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Finds the static-dispatch target fact associated with one exact caller function.
/// @param model Completed immutable semantic generation containing resolved CALLIND candidates.
/// @param function Stable function identity of the generic machine callsite.
/// @return Matching target fact, or null when no indirect target was indexed for that caller.
[[nodiscard]] std::shared_ptr<const SemanticIndirectCallTargetFact> find_target_for_function(
    const ProgramSemanticModel& model, const FunctionKey& function) {
    const auto found = std::ranges::find_if(model.indirect_call_targets, [&](const auto& fact) {
        return fact.call_occurrence < model.occurrences.size() &&
               model.occurrences[fact.call_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[fact.call_occurrence].function_index].function == function;
    });
    return found == model.indirect_call_targets.end()
        ? std::shared_ptr<const SemanticIndirectCallTargetFact>{}
        : std::make_shared<const SemanticIndirectCallTargetFact>(*found);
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
    machine_manifest.plan_case_id = "S2.1";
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
    const auto vehicle_target_fact = find_target_for_function(model, inputs[0].function.key);
    const auto ped_target_fact = find_target_for_function(model, inputs[1].function.key);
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

/// Verifies table and object offsets remain scoped to their respective address roots when their numbers collide.
/// The dispatcher selects a code pointer at table+0x20 while the target method reads instance+0x20; the model must
/// preserve a data-table pointer, a code-slot value, and the receiver's instance view as distinct semantic roles.
TEST(ClassRecoveryVirtualFamilyIntegration, KeepsVtableSlotOffsetOutOfInstanceFieldOwner) {
    constexpr std::uint64_t dispatcher_entry = 0xD50000U;
    constexpr std::uint64_t method_entry = 0xD50100U;
    constexpr std::uint64_t instance_address = 0xD52000U;
    constexpr std::uint64_t table_address = 0xD52100U;
    constexpr std::uint64_t selected_slot_offset = 0x20U;
    const std::string dispatcher_name{"table_slot_offset_collision_dispatcher"};
    const std::string method_name{"table_slot_offset_collision_method"};

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    auto dispatcher = make_image_dispatcher(
        dispatcher_name, dispatcher_entry, instance_address, profile, selected_slot_offset);
    auto method = make_payload_update(method_name, method_entry, selected_slot_offset, 4U, profile);
    const std::vector<GlobalDfgFunctionInput> inputs{dispatcher, method};

    std::vector<std::uint8_t> instance_bytes(0x28U, 0U);
    ASSERT_TRUE(write_little_endian(instance_bytes, selected_slot_offset, 4U, 0x4a31U));
    const std::vector<GlobalDfgMachineDataRegion> regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, instance_address},
                                  std::move(instance_bytes), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, table_address},
                                  std::vector<std::uint8_t>(0x28U, 0U), true, false, false},
    };
    const std::vector<GlobalDfgMachineDataRelocation> relocations{
        {Address{AddressSpaceId{"ram"}, instance_address}, 8U,
         Address{AddressSpaceId{"ram"}, table_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_address + selected_slot_offset}, 8U,
         Address{AddressSpaceId{"ram"}, method_entry}, 0, GlobalDfgRelocationKind::absolute},
    };

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    const auto dispatcher_graph = (*graph_batch)[0];
    const auto method_graph = (*graph_batch)[1];
    ASSERT_TRUE(dispatcher_graph);
    ASSERT_TRUE(method_graph);

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S3.6_vtable_slot_offset_vs_instance_field";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{dispatcher.function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{dispatcher.function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{method.function.key,
                                   Address{AddressSpaceId{"ram"}, method_entry + 1U}, 0U},
            4U, false, selected_slot_offset, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{dispatcher.function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_entry + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
    };
    machine_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{method.function.key,
                                   Address{AddressSpaceId{"ram"}, method_entry + 1U}, 0U},
            static_cast<std::int64_t>(selected_slot_offset), 4U, std::nullopt, false,
            SemanticEvidenceStrength::must},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {dispatcher.function.key, dispatcher_graph},
        {method.function.key, method_graph},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    const auto image_revision = global_dfg->replace_machine_data(regions, relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 1U);
    ASSERT_EQ(model.machine_data_reads.size(), 2U);

    /// Maps a graph-local value or operation ID into this model's kind-qualified dense occurrence table.
    /// @param function Stable function identity that owns the local graph namespace.
    /// @param kind Semantic node kind distinguishing operation IDs from value IDs.
    /// @param local_id Graph-local identity returned by the immutable Global DFG graph.
    /// @return Durable model occurrence, or no value when the source node was not retained.
    /// @pre The model was built from the exact function graphs passed to the fixture oracle.
    const auto model_occurrence_for = [&](const FunctionKey& function, SemanticNodeKind kind,
                                          GlobalDfgId local_id) -> std::optional<std::uint32_t> {
        const auto function_manifest = std::ranges::find(model.functions, function,
                                                          &SemanticFunctionManifest::function);
        if (function_manifest == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(
            std::distance(model.functions.begin(), function_manifest));
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == kind &&
                   candidate.local_id == local_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::distance(model.occurrences.begin(), occurrence));
    };

    const auto target_fact = find_target_for_function(model, dispatcher.function.key);
    ASSERT_NE(target_fact, nullptr);
    ASSERT_EQ(target_fact->candidate_entries.size(), 1U);
    EXPECT_EQ(target_fact->candidate_entries.front(), (Address{AddressSpaceId{"ram"}, method_entry}));
    ASSERT_EQ(target_fact->image_read_indexes.size(), 2U);
    std::set<std::uint64_t> selected_image_reads;
    for (const auto read_index : target_fact->image_read_indexes) {
        ASSERT_LT(read_index, model.machine_data_reads.size());
        const auto& read = model.machine_data_reads[read_index];
        selected_image_reads.insert(read.address.offset);
        EXPECT_EQ(read.width_bytes, 8U);
        EXPECT_TRUE(read.read_only);
        EXPECT_FALSE(read.executable);
        EXPECT_EQ(read.relocation_kind, GlobalDfgRelocationKind::absolute);
        EXPECT_EQ(read.resolution, SemanticMachineDataReadResolution::absolute_relocation);
    }
    EXPECT_EQ(selected_image_reads,
              (std::set<std::uint64_t>{instance_address, table_address + selected_slot_offset}));
    EXPECT_TRUE(target_fact->residual_unknown)
        << "One exact image-backed code candidate does not prove a closed runtime target set.";

    const auto* vptr_load = find_operation(*dispatcher_graph, dispatcher_entry, PcodeOpcode::load);
    const auto* table_slot_load = find_operation(*dispatcher_graph, dispatcher_entry + 2U, PcodeOpcode::load);
    const auto* instance_field_load = find_operation(*method_graph, method_entry + 1U, PcodeOpcode::load);
    ASSERT_NE(vptr_load, nullptr);
    ASSERT_NE(table_slot_load, nullptr);
    ASSERT_NE(instance_field_load, nullptr);
    const auto vptr_read_occurrence = model_occurrence_for(
        dispatcher.function.key, SemanticNodeKind::operation, vptr_load->id);
    const auto table_slot_read_occurrence = model_occurrence_for(
        dispatcher.function.key, SemanticNodeKind::operation, table_slot_load->id);
    const auto instance_field_read_occurrence = model_occurrence_for(
        method.function.key, SemanticNodeKind::operation, instance_field_load->id);
    ASSERT_TRUE(vptr_read_occurrence);
    ASSERT_TRUE(table_slot_read_occurrence);
    ASSERT_TRUE(instance_field_read_occurrence);

    /// Finds a source machine field observation by its exact Low-P-code access occurrence.
    /// @param operation_occurrence Durable operation occurrence owning the LOAD.
    /// @return Non-projected field observation, or null if the access has no direct field row.
    /// @pre operation_occurrence belongs to the current immutable semantic-model generation.
    std::deque<SemanticFieldObservation> retained_field_rows;
    const auto field_for_access = [&](std::uint32_t operation_occurrence) -> const SemanticFieldObservation* {
        const auto found = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.operation_occurrence == operation_occurrence && !field.projection_source_field;
        });
        if (found == model.fields.end())
            return nullptr;
        retained_field_rows.push_back(*found);
        return &retained_field_rows.back();
    };
    const auto* vptr_field = field_for_access(*vptr_read_occurrence);
    const auto* table_slot_field = field_for_access(*table_slot_read_occurrence);
    const auto* instance_payload_field = field_for_access(*instance_field_read_occurrence);
    ASSERT_NE(vptr_field, nullptr);
    ASSERT_NE(table_slot_field, nullptr);
    ASSERT_NE(instance_payload_field, nullptr);
    EXPECT_EQ(vptr_field->byte_offset, 0);
    EXPECT_EQ(table_slot_field->byte_offset, (static_cast<std::int64_t>(selected_slot_offset)));
    EXPECT_EQ(instance_payload_field->byte_offset, (static_cast<std::int64_t>(selected_slot_offset)));
    EXPECT_EQ(vptr_field->access_width_bytes, 8U);
    EXPECT_EQ(table_slot_field->access_width_bytes, 8U);
    EXPECT_EQ(instance_payload_field->access_width_bytes, 4U);
    EXPECT_NE(vptr_field->owner_group, table_slot_field->owner_group)
        << "The loaded data-table pointer creates a separate storage owner from the instance's vptr slot.";
    EXPECT_NE(table_slot_field->owner_group, instance_payload_field->owner_group)
        << "The table's +0x20 code slot and the instance's +0x20 payload are separate physical owners.";

    const auto* vptr_value = find_value(
        *dispatcher_graph, GlobalDfgValueKind::operation_output,
        storage("unique", dispatcher_entry + 0x100U, 8U));
    const auto* slot_address_value = find_value(
        *dispatcher_graph, GlobalDfgValueKind::operation_output,
        storage("unique", dispatcher_entry + 0x108U, 8U));
    const auto* code_slot_value = find_value(
        *dispatcher_graph, GlobalDfgValueKind::operation_output,
        storage("unique", dispatcher_entry + 0x110U, 8U));
    const auto* instance_receiver = find_value(
        *method_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    ASSERT_NE(vptr_value, nullptr);
    ASSERT_NE(slot_address_value, nullptr);
    ASSERT_NE(code_slot_value, nullptr);
    ASSERT_NE(instance_receiver, nullptr);
    const auto vptr_occurrence = model_occurrence_for(
        dispatcher.function.key, SemanticNodeKind::value, vptr_value->id);
    const auto slot_address_occurrence = model_occurrence_for(
        dispatcher.function.key, SemanticNodeKind::value, slot_address_value->id);
    const auto code_slot_occurrence = model_occurrence_for(
        dispatcher.function.key, SemanticNodeKind::value, code_slot_value->id);
    const auto instance_receiver_occurrence = model_occurrence_for(
        method.function.key, SemanticNodeKind::value, instance_receiver->id);
    ASSERT_TRUE(vptr_occurrence);
    ASSERT_TRUE(slot_address_occurrence);
    ASSERT_TRUE(code_slot_occurrence);
    ASSERT_TRUE(instance_receiver_occurrence);
    /// Checks one exact machine-use role without merging evidence across distinct pointer representations.
    /// @param occurrence Durable value occurrence whose interpretation is being checked.
    /// @param kind Data-address or code-address use expected from the selected instruction.
    /// @return True when a MUST type-use fact of the requested role is attached to this occurrence.
    /// @pre occurrence belongs to `model` and kind names a supported machine-use category.
    const auto has_must_role = [&](std::uint32_t occurrence, SemanticTypeKind kind) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == kind &&
                   evidence.strength == SemanticEvidenceStrength::must;
        });
    };
    EXPECT_TRUE(has_must_role(*vptr_occurrence, SemanticTypeKind::data_pointer))
        << "The vptr LOAD yields a data-table address, not the instance base or a method address.";
    EXPECT_TRUE(has_must_role(*slot_address_occurrence, SemanticTypeKind::data_pointer))
        << "The computed table-slot address remains a data address while it is read.";
    EXPECT_TRUE(has_must_role(*code_slot_occurrence, SemanticTypeKind::code_pointer))
        << "CALLIND consumes the selected slot contents in a code-address role.";
    EXPECT_TRUE(has_must_role(*instance_receiver_occurrence, SemanticTypeKind::data_pointer))
        << "The method's RCX entry is the instance base used for its own +0x20 field access.";
    EXPECT_FALSE(has_must_role(*code_slot_occurrence, SemanticTypeKind::data_pointer));

    const std::vector<SemanticReportFunction> report_functions{
        {dispatcher, dispatcher_graph,
         "struct InstanceImage { void **vptr; unsigned char reserved[0x18]; unsigned int payload_0x20; };\n"
         "struct TableImage { unsigned long long unused[4]; "
         "unsigned int (*method_0x20)(struct InstanceImage *); };\n"
         "void dispatch(struct InstanceImage *instance) {\n"
         "    ((TableImage *)instance->vptr)->method_0x20(instance);\n"
         "}"},
        {method, method_graph,
         "unsigned int read_payload(struct InstanceImage *instance) {\n"
         "    return instance->payload_0x20;\n"
         "}"},
    };
    ASSERT_TRUE(instance_field_load->output);
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {dispatcher.function.key, vptr_value->id, false, dispatcher_graph->graph_version},
        {dispatcher.function.key, slot_address_value->id, false, dispatcher_graph->graph_version},
        {dispatcher.function.key, code_slot_value->id, false, dispatcher_graph->graph_version},
        {method.function.key, *instance_field_load->output, false, method_graph->graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S3_6VtableSlotOffsetDoesNotBecomeInstanceField",
        "The indirect dispatcher reads an instance vptr, follows its table pointer to a code slot at +0x20, and "
        "calls the resolved method. The method separately reads the instance payload at +0x20. Equal numeric "
        "displacements must retain different physical owners and data-versus-code pointer roles.",
        report_functions, model,
        {"The vptr LOAD reads the instance image at +0x00 and resolves its relocation to the data table.",
         "The +0x20 table LOAD resolves the exact method code relocation and is the sole CALLIND target candidate.",
         "The method's +0x20/4 payload LOAD remains owned by the instance view, separate from the table slot.",
         "The vptr/table address values, code-slot contents, and method RCX receiver retain their distinct machine-use roles."},
        {"The exact image candidate does not close the runtime CALLIND set."},
        {"The table's +0x20 displacement is an instance payload field.",
         "The code-slot contents are a data pointer or instance base.",
         "A source-language C++ virtual class is proven from the image shape alone."},
        {}, traversal_origins,
        {"The table slot and instance payload deliberately share the same numeric +0x20 displacement but have "
         "different machine address roots and object groups.",
         "Raw traversals start at the vptr value, table-slot address, code-slot value, and method payload so each "
         "route can be reviewed independently."});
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

    const auto target_fact = find_target_for_function(model, inputs[0].function.key);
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

/// Verifies that two distinct read-only table and slot identities may resolve to one shared code implementation.
/// The fixture prevents a common semantic overreach: a shared function body is evidence of implementation reuse,
/// not proof that the receiver views or source-level table types are identical.
TEST(ClassRecoveryVirtualFamilyIntegration, MultipleTablesMayShareOneImplementation) {
    constexpr std::uint64_t dispatcher_a_entry = 0xD40000U;
    constexpr std::uint64_t dispatcher_b_entry = 0xD40100U;
    constexpr std::uint64_t object_a_address = 0xD41000U;
    constexpr std::uint64_t object_b_address = 0xD41008U;
    constexpr std::uint64_t table_a_address = 0xD41100U;
    constexpr std::uint64_t table_b_address = 0xD41200U;
    constexpr std::uint64_t shared_update_entry = 0xD42000U;
    constexpr std::uint64_t destroy_a_entry = 0xD42100U;
    constexpr std::uint64_t self_a_entry = 0xD42200U;
    constexpr std::uint64_t destroy_b_entry = 0xD42300U;
    constexpr std::uint64_t self_b_entry = 0xD42400U;

    auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    // Generic machine labels keep source hierarchy and vtable terminology out of analyzer-visible identities.
    std::vector<GlobalDfgFunctionInput> inputs{
        make_image_dispatcher("dispatch_view_a", dispatcher_a_entry, object_a_address, profile),
        make_image_dispatcher("dispatch_view_b", dispatcher_b_entry, object_b_address, profile),
        make_shared_table_update("shared_table_update", shared_update_entry, profile),
    };
    EXPECT_TRUE(std::ranges::all_of(inputs, [](const GlobalDfgFunctionInput& input) {
        return input.function.name.find("fx_") == std::string::npos &&
               input.function.name.find("VT_") == std::string::npos;
    })) << "Oracle-only class and table names must not bias semantic identity or target resolution.";

    std::vector<GlobalDfgMachineDataRegion> regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_a_address},
                                  std::vector<std::uint8_t>(8U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_b_address},
                                  std::vector<std::uint8_t>(8U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, table_a_address},
                                  std::vector<std::uint8_t>(0x18U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, table_b_address},
                                  std::vector<std::uint8_t>(0x18U, 0U), true, false, false},
    };
    std::vector<GlobalDfgMachineDataRelocation> relocations{
        {Address{AddressSpaceId{"ram"}, object_a_address}, 8U,
         Address{AddressSpaceId{"ram"}, table_a_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_a_address}, 8U,
         Address{AddressSpaceId{"ram"}, destroy_a_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_a_address + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, shared_update_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_a_address + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, self_a_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, object_b_address}, 8U,
         Address{AddressSpaceId{"ram"}, table_b_address}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_b_address}, 8U,
         Address{AddressSpaceId{"ram"}, destroy_b_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_b_address + 8U}, 8U,
         Address{AddressSpaceId{"ram"}, shared_update_entry}, 0, GlobalDfgRelocationKind::absolute},
        {Address{AddressSpaceId{"ram"}, table_b_address + 0x10U}, 8U,
         Address{AddressSpaceId{"ram"}, self_b_entry}, 0, GlobalDfgRelocationKind::absolute},
    };

    FixtureOracleManifest machine_manifest;
    machine_manifest.case_id = "S2.5_distinct_tables_shared_implementation";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, dispatcher_a_entry}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_a_entry + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key, Address{AddressSpaceId{"ram"}, dispatcher_b_entry}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_b_entry + 2U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, shared_update_entry + 1U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_a_entry + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, dispatcher_b_entry + 4U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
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
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]},
        {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    ASSERT_EQ(regions.size(), 4U);
    ASSERT_EQ(relocations.size(), 8U);
    EXPECT_TRUE(std::ranges::all_of(regions, [](const GlobalDfgMachineDataRegion& region) {
        return region.read_only && !region.executable;
    })) << "The separate object and table images are immutable data, distinct from method code.";
    EXPECT_EQ(relocations[0].target, (Address{AddressSpaceId{"ram"}, table_a_address}));
    EXPECT_EQ(relocations[4].target, (Address{AddressSpaceId{"ram"}, table_b_address}));
    EXPECT_NE(relocations[0].target, relocations[4].target)
        << "Different object slots retain separate table identities.";
    EXPECT_EQ(relocations[2].place, (Address{AddressSpaceId{"ram"}, table_a_address + 8U}));
    EXPECT_EQ(relocations[6].place, (Address{AddressSpaceId{"ram"}, table_b_address + 8U}));
    EXPECT_NE(relocations[2].place, relocations[6].place)
        << "Equal slot offsets do not collapse the distinct physical slot identities.";
    EXPECT_EQ(relocations[2].target, (Address{AddressSpaceId{"ram"}, shared_update_entry}));
    EXPECT_EQ(relocations[6].target, (Address{AddressSpaceId{"ram"}, shared_update_entry}))
        << "Both update slots intentionally share one exact implementation entry.";
    EXPECT_NE(relocations[1].target, relocations[5].target);
    EXPECT_NE(relocations[3].target, relocations[7].target);

    const auto image_revision = global_dfg->replace_machine_data(std::move(regions), std::move(relocations));
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 2U);
    ASSERT_EQ(model.machine_data_reads.size(), 4U);

    const auto call_a = find_target_for_function(model, inputs[0].function.key);
    const auto call_b = find_target_for_function(model, inputs[1].function.key);
    ASSERT_NE(call_a, nullptr);
    ASSERT_NE(call_b, nullptr);
    EXPECT_NE(call_a->call_occurrence, call_b->call_occurrence)
        << "The two dispatch sites remain separate semantic call facts.";
    EXPECT_EQ(call_a->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, shared_update_entry}}));
    EXPECT_EQ(call_b->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, shared_update_entry}}));
    ASSERT_EQ(call_a->candidate_function_indexes.size(), 1U);
    ASSERT_EQ(call_b->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(call_a->candidate_function_indexes.front(), call_b->candidate_function_indexes.front())
        << "One shared entry maps to one stable function implementation identity.";
    EXPECT_EQ(model.functions[call_a->candidate_function_indexes.front()].function, inputs[2].function.key);
    EXPECT_EQ(model.functions[call_b->candidate_function_indexes.front()].function, inputs[2].function.key);
    EXPECT_TRUE(call_a->expression_resolution_complete);
    EXPECT_TRUE(call_b->expression_resolution_complete);
    EXPECT_TRUE(call_a->residual_unknown);
    EXPECT_TRUE(call_b->residual_unknown);

    /// Confirms that each CALLIND keeps its own receiver and selected table slot as image-read provenance.
    /// @param target One callsite-specific resolved indirect-target fact.
    /// @param expected_reads Exact object-pointer and table-slot addresses for that callsite.
    /// @return No value; emits test failures if either provenance route is missing, aliased, or imprecise.
    const auto verify_image_path = [&](const SemanticIndirectCallTargetFact& target,
                                       const std::set<std::uint64_t>& expected_reads) {
        ASSERT_EQ(target.image_read_indexes.size(), 2U);
        std::set<std::uint64_t> actual_reads;
        for (const auto read_index : target.image_read_indexes) {
            ASSERT_LT(read_index, model.machine_data_reads.size());
            const auto& read = model.machine_data_reads[read_index];
            actual_reads.insert(read.address.offset);
            EXPECT_EQ(read.width_bytes, 8U);
            EXPECT_EQ(read.mapped_byte_count, 8U);
            EXPECT_TRUE(read.read_only);
            EXPECT_FALSE(read.executable);
            EXPECT_EQ(read.relocation_kind, GlobalDfgRelocationKind::absolute);
            EXPECT_EQ(read.resolution, SemanticMachineDataReadResolution::absolute_relocation);
        }
        EXPECT_EQ(actual_reads, expected_reads);
    };
    verify_image_path(*call_a, {object_a_address, table_a_address + 8U});
    verify_image_path(*call_b, {object_b_address, table_b_address + 8U});

    const auto* table_value_a = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_a_entry + 0x100U, 8U));
    const auto* target_value_a = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_a_entry + 0x110U, 8U));
    const auto* table_value_b = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_b_entry + 0x100U, 8U));
    const auto* target_value_b = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", dispatcher_b_entry + 0x110U, 8U));
    ASSERT_NE(table_value_a, nullptr);
    ASSERT_NE(target_value_a, nullptr);
    ASSERT_NE(table_value_b, nullptr);
    ASSERT_NE(target_value_b, nullptr);

    /// Maps a function-local value ID into the generation-wide occurrence space used by semantic relations.
    /// @param function Stable function key that owns the local graph value.
    /// @param value Local Global DFG value whose semantic occurrence is needed.
    /// @return Its model occurrence index, or no value if the expected local node was not indexed.
    const auto value_occurrence = [&](const FunctionKey& function,
                                      const GlobalDfgValue* value) -> std::optional<std::uint32_t> {
        const auto function_manifest = std::ranges::find(model.functions, function,
                                                         &SemanticFunctionManifest::function);
        if (function_manifest == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(
            std::distance(model.functions.begin(), function_manifest));
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::value &&
                   candidate.local_id == value->id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::distance(model.occurrences.begin(), occurrence));
    };
    const auto table_occurrence_a = value_occurrence(inputs[0].function.key, table_value_a);
    const auto table_occurrence_b = value_occurrence(inputs[1].function.key, table_value_b);
    const auto target_occurrence_a = value_occurrence(inputs[0].function.key, target_value_a);
    const auto target_occurrence_b = value_occurrence(inputs[1].function.key, target_value_b);
    ASSERT_TRUE(table_occurrence_a.has_value());
    ASSERT_TRUE(table_occurrence_b.has_value());
    ASSERT_TRUE(target_occurrence_a.has_value());
    ASSERT_TRUE(target_occurrence_b.has_value());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool nominal_identity = relation.kind == SemanticRelationKind::same_type ||
                                      relation.kind == SemanticRelationKind::subobject;
        const bool links_distinct_tables =
            (relation.source_occurrence == *table_occurrence_a &&
             relation.destination_occurrence == *table_occurrence_b) ||
            (relation.source_occurrence == *table_occurrence_b &&
             relation.destination_occurrence == *table_occurrence_a);
        return nominal_identity && links_distinct_tables;
    })) << "Shared code alone must not merge the two table-pointer views into one nominal receiver type.";
    for (const auto target_occurrence : {*target_occurrence_a, *target_occurrence_b}) {
        EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == target_occurrence &&
                   evidence.kind == SemanticTypeKind::code_pointer &&
                   evidence.strength == SemanticEvidenceStrength::must;
        })) << "Each indirect call independently establishes mandatory code-pointer use.";
    }

    const std::string table_oracle =
        "struct fx_VirtualSlotTable {\n"
        "    codeptr destroy; // +0x00\n"
        "    codeptr update;  // +0x08\n"
        "    codeptr self;    // +0x10\n"
        "};\n"
        "u64 fx_shared_noop_update(addr self, u32 dt) { return read64(self + 8) + dt; }\n"
        "static fx_VirtualSlotTable VT_SIBLING_A = {fx_a_destroy, fx_shared_noop_update, fx_a_self};\n"
        "static fx_VirtualSlotTable VT_SIBLING_B = {fx_b_destroy, fx_shared_noop_update, fx_b_self};\n"
        "u64 fx_dispatch_sibling_a(void) { return call_indirect(read64(read64(0xD41000) + 8), 0xD41000); }\n"
        "u64 fx_dispatch_sibling_b(void) { return call_indirect(read64(read64(0xD41008) + 8), 0xD41008); }\n";
    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0], table_oracle},
        {inputs[1], graphs[1],
         "u64 fx_dispatch_sibling_b(void) {\n"
         "    return call_indirect(read64(read64(0xD41008) + 8), 0xD41008);\n"
         "}"},
        {inputs[2], graphs[2],
         "u64 fx_shared_noop_update(addr self, u32 dt) {\n"
         "    return read64(self + 8) + dt;\n"
         "}"},
    };
    const std::vector<GlobalDfgValueFlowOrigin> value_flow_origins{
        {graphs[0]->function, table_value_a->id, graphs[0]->graph_version, {{0U, 64U}}},
        {graphs[1]->function, table_value_b->id, graphs[1]->graph_version, {{0U, 64U}}},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {graphs[0]->function, table_value_a->id, false, graphs[0]->graph_version},
        {graphs[0]->function, target_value_a->id, false, graphs[0]->graph_version},
        {graphs[1]->function, table_value_b->id, false, graphs[1]->graph_version},
        {graphs[1]->function, target_value_b->id, false, graphs[1]->graph_version},
    };
    GlobalDfgValueFlowPolicy flow_policy;
    flow_policy.include_address_dependencies = true;
    verify_semantic_reports(
        *global_dfg, "S2_5MultipleTablesShareOneImplementation",
        "Two object views use different immutable tables and different physical update slots. Both selected slots point "
        "to one implementation entry, so the model must preserve table, slot, callsite, and implementation identity "
        "without claiming that the receiver types are nominally equal.",
        report_functions, model,
        {"The object at 0xD41000 reaches table 0xD41100 and its +0x08 slot; the object at 0xD41008 reaches table "
         "0xD41200 and its separate +0x08 slot.",
         "Both selected relocations resolve to the same installed `shared_table_update` function identity.",
         "The shared body reads receiver+0x08 and adds the 32-bit delta argument; the receiver-specific call facts "
         "remain separately addressable."},
        {"Each exact immutable-image path resolves its supported target, while residual unknown remains open for "
         "runtime changes or unmodeled dispatch alternatives."},
        {"The two physical table identities or their selected slot identities are merged merely because they point "
         "to the same code address.",
         "Shared implementation reuse is treated as proof that both receiver views have the same nominal source type "
         "or inheritance relation.",
         "Two distinct virtual function implementations are invented for the two callsites even though their "
         "selected entry address is identical."},
        value_flow_origins, traversal_origins,
        {"The source sketch is report-only; analyzer inputs contain generic function names, Low P-code and explicit "
         "object/table bytes and relocations.",
         "The shared slot offset is +0x08 in each table, but the absolute slot locations differ at 0xD41108 and "
         "0xD41208.",
         "The distinct destroy/self slot relocations remain in the canonical image even though these callsites read "
         "only the update slot.",
         "The two image-read routes are attached to different CALLIND facts; raw local value flow does not include "
         "the immutable image bytes themselves."},
        std::numeric_limits<std::size_t>::max(), flow_policy);
}

/// Checks both supported optional table[-1] schemas and a mapped non-RTTI decoy using exact image provenance.
/// The fixture pins each CALLIND's real table address point through its object-vptr relocation; the call's selected
/// method slot is a separate address and must never be mistaken for table[-1]. The report-only sketches do not feed
/// any class name, ABI schema, or inheritance fact to Global DFG or the semantic analyzer.
TEST(ClassRecoveryVirtualFamilyIntegration,
     ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown) {
    constexpr std::uint64_t image_base = 0xE00000U;
    constexpr std::uint64_t image_size = 0x40000U;
    constexpr std::uint64_t object_itanium = 0xE01000U;
    constexpr std::uint64_t object_msvc = 0xE01100U;
    constexpr std::uint64_t object_decoy = 0xE01200U;
    constexpr std::uint64_t itanium_address_point = 0xE03010U;
    constexpr std::uint64_t itanium_type_info = 0xE03400U;
    constexpr std::uint64_t itanium_type_info_vftable = 0xE03500U;
    constexpr std::uint64_t itanium_name = 0xE03600U;
    constexpr std::uint64_t msvc_address_point = 0xE04008U;
    constexpr std::uint64_t msvc_locator = 0xE05000U;
    constexpr std::uint64_t msvc_hierarchy = 0xE05100U;
    constexpr std::uint64_t msvc_base_array = 0xE05200U;
    constexpr std::uint64_t msvc_base_descriptor = 0xE05300U;
    constexpr std::uint64_t msvc_type_descriptor = 0xE05400U;
    constexpr std::uint64_t msvc_type_info_vftable = 0xE05500U;
    constexpr std::uint64_t decoy_address_point = 0xE06008U;
    constexpr std::uint64_t dispatch_itanium = 0xE10000U;
    constexpr std::uint64_t dispatch_msvc = 0xE10100U;
    constexpr std::uint64_t dispatch_decoy = 0xE10200U;
    constexpr std::uint64_t target_itanium = 0xE20000U;
    constexpr std::uint64_t target_msvc = 0xE20100U;
    constexpr std::uint64_t target_decoy = 0xE20200U;
    constexpr std::uint64_t slot_zero_target = 0xE20300U;

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    /// Converts a report-oracle ASCII ABI name into image bytes with its required NUL terminator.
    /// @param text Exact encoded type-name spelling expected from the selected ABI parser.
    /// @return Byte vector containing the text and one trailing zero byte.
    const auto nul_terminated_bytes = [](std::string_view text) {
        std::vector<std::uint8_t> bytes;
        bytes.reserve(text.size() + 1U);
        for (const unsigned char character : text)
            bytes.push_back(character);
        bytes.push_back(0U);
        return bytes;
    };

    // Itanium tables place offset-to-top at [-2] and the type_info pointer at [-1] relative to the real address point.
    std::vector<std::uint8_t> itanium_table(0x20U, 0U);
    std::vector<std::uint8_t> itanium_type_info_bytes(0x10U, 0U);
    const auto itanium_name_bytes = nul_terminated_bytes("8GameHero");

    // The MSVC x64 fixture uses the image-relative Complete Object Locator and its minimal CHD/base-array chain.
    std::vector<std::uint8_t> msvc_table(0x18U, 0U);
    std::vector<std::uint8_t> msvc_locator_bytes(0x18U, 0U);
    std::vector<std::uint8_t> msvc_hierarchy_bytes(0x10U, 0U);
    std::vector<std::uint8_t> msvc_base_array_bytes(0x04U, 0U);
    std::vector<std::uint8_t> msvc_base_descriptor_bytes(0x1cU, 0U);
    const auto msvc_name_bytes = nul_terminated_bytes(".?AVMachineOnly@@");
    std::vector<std::uint8_t> msvc_type_descriptor_bytes(0x10U + msvc_name_bytes.size(), 0U);

    ASSERT_TRUE(write_little_endian(itanium_table, 0U, 8U, 0U));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 0U, 4U, 1U));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 4U, 4U, 0U));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 8U, 4U, 0U));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 12U, 4U, msvc_type_descriptor - image_base));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 16U, 4U, msvc_hierarchy - image_base));
    ASSERT_TRUE(write_little_endian(msvc_locator_bytes, 20U, 4U, msvc_locator - image_base));
    ASSERT_TRUE(write_little_endian(msvc_hierarchy_bytes, 0U, 4U, 0U));
    ASSERT_TRUE(write_little_endian(msvc_hierarchy_bytes, 4U, 4U, 0x40U));
    ASSERT_TRUE(write_little_endian(msvc_hierarchy_bytes, 8U, 4U, 1U));
    ASSERT_TRUE(write_little_endian(msvc_hierarchy_bytes, 12U, 4U, msvc_base_array - image_base));
    ASSERT_TRUE(write_little_endian(msvc_base_array_bytes, 0U, 4U, msvc_base_descriptor - image_base));
    ASSERT_TRUE(write_little_endian(msvc_base_descriptor_bytes, 0U, 4U,
                                    msvc_type_descriptor - image_base));
    ASSERT_TRUE(write_little_endian(msvc_base_descriptor_bytes, 12U, 4U, 0xffffffffU));
    ASSERT_TRUE(write_little_endian(msvc_base_descriptor_bytes, 24U, 4U, msvc_hierarchy - image_base));
    std::ranges::copy(msvc_name_bytes, msvc_type_descriptor_bytes.begin() + 0x10);

    /// Builds one immutable, non-executable image range for the independent ABI fixture.
    /// @param address Exact address of the first image byte.
    /// @param bytes Canonical bytes, with loader relocation placeholders left independent.
    /// @return Read-only little-endian machine-data region.
    const auto image_region = [](std::uint64_t address, std::vector<std::uint8_t> bytes) {
        return GlobalDfgMachineDataRegion{
            Address{AddressSpaceId{"ram"}, address}, std::move(bytes), true, false, false};
    };
    std::vector<GlobalDfgMachineDataRegion> regions{
        image_region(object_itanium, std::vector<std::uint8_t>(8U, 0U)),
        image_region(object_msvc, std::vector<std::uint8_t>(8U, 0U)),
        image_region(object_decoy, std::vector<std::uint8_t>(8U, 0U)),
        image_region(itanium_address_point - 0x10U, std::move(itanium_table)),
        image_region(itanium_type_info, std::move(itanium_type_info_bytes)),
        image_region(itanium_type_info_vftable, std::vector<std::uint8_t>(8U, 0U)),
        image_region(itanium_name, itanium_name_bytes),
        image_region(msvc_address_point - 8U, std::move(msvc_table)),
        image_region(msvc_locator, std::move(msvc_locator_bytes)),
        image_region(msvc_hierarchy, std::move(msvc_hierarchy_bytes)),
        image_region(msvc_base_array, std::move(msvc_base_array_bytes)),
        image_region(msvc_base_descriptor, std::move(msvc_base_descriptor_bytes)),
        image_region(msvc_type_descriptor, std::move(msvc_type_descriptor_bytes)),
        image_region(msvc_type_info_vftable, std::vector<std::uint8_t>(8U, 0U)),
        image_region(decoy_address_point - 8U, std::vector<std::uint8_t>(0x18U, 0U)),
    };
    ASSERT_TRUE(write_little_endian(regions.back().bytes, 0U, 8U, 0x123456789abcdef0ULL));

    /// Adds one exact eight-byte absolute relocation without inferring its source-language role.
    /// @param place Address of the encoded pointer slot in the image.
    /// @param target Address selected by the explicit fixture loader relocation.
    /// @return No value; appends an absolute relocation with a zero addend.
    std::vector<GlobalDfgMachineDataRelocation> relocations;
    const auto add_absolute_relocation = [&](std::uint64_t place, std::uint64_t target) {
        relocations.push_back(GlobalDfgMachineDataRelocation{
            Address{AddressSpaceId{"ram"}, place}, 8U,
            Address{AddressSpaceId{"ram"}, target}, 0, GlobalDfgRelocationKind::absolute});
    };
    add_absolute_relocation(object_itanium, itanium_address_point);
    add_absolute_relocation(object_msvc, msvc_address_point);
    add_absolute_relocation(object_decoy, decoy_address_point);
    add_absolute_relocation(itanium_address_point - 8U, itanium_type_info);
    add_absolute_relocation(itanium_address_point, slot_zero_target);
    add_absolute_relocation(itanium_address_point + 8U, target_itanium);
    add_absolute_relocation(itanium_type_info, itanium_type_info_vftable);
    add_absolute_relocation(itanium_type_info + 8U, itanium_name);
    add_absolute_relocation(msvc_address_point - 8U, msvc_locator);
    add_absolute_relocation(msvc_address_point, slot_zero_target);
    add_absolute_relocation(msvc_address_point + 8U, target_msvc);
    add_absolute_relocation(msvc_type_descriptor, msvc_type_info_vftable);
    add_absolute_relocation(decoy_address_point, slot_zero_target);
    add_absolute_relocation(decoy_address_point + 8U, target_decoy);

    std::vector<GlobalDfgFunctionInput> inputs{
        make_image_dispatcher("metadata_dispatch_A", dispatch_itanium, object_itanium, profile),
        make_image_dispatcher("metadata_dispatch_B", dispatch_msvc, object_msvc, profile),
        make_image_dispatcher("metadata_dispatch_C", dispatch_decoy, object_decoy, profile),
        make_payload_update("metadata_target_A", target_itanium, 0x20U, 8U, profile),
        make_payload_update("metadata_target_B", target_msvc, 0x20U, 8U, profile),
        make_payload_update("metadata_target_C", target_decoy, 0x20U, 8U, profile),
        function_input("metadata_slot_zero", "ram", slot_zero_target, {
            one_operation_instruction("metadata_slot_zero", "ram", slot_zero_target,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        }),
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
    const auto image_revision = global_dfg->replace_machine_data(regions, relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    SemanticProgramSourceManifest source_manifest;
    source_manifest.target_architecture_identity = "x86_64_optional_rtti_fixture_v1";
    source_manifest.image_set_content_id = "sha256:optional-rtti-fixture-image-set";
    source_manifest.modules.push_back(SemanticModuleImageMapping{
        "optional-rtti-fixture-module", "sha256:optional-rtti-fixture-module",
        Address{AddressSpaceId{"ram"}, image_base}, image_size});

    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    std::uint64_t successful_build_cancellation_polls{};
    auto successful_build_policy =
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy();
    successful_build_policy.is_cancelled = [&] {
        ++successful_build_cancellation_polls;
        return false;
    };
    const auto model_result = semantic_service->build(
        *global_dfg, "S2.10_optional_vtable_metadata_schemas", successful_build_policy, source_manifest);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    ASSERT_EQ(model.indirect_call_targets.size(), 3U);
    const auto describe_metadata_probe = [&] {
        std::ostringstream output;
        output << "machine_data_reads=" << model.machine_data_reads.size();
        std::size_t target_index{};
        for (const auto& target_fact : model.indirect_call_targets) {
            output << "; target[" << target_index++ << "] reads=" << target_fact.image_read_indexes.size()
                   << " candidates=" << target_fact.candidate_entries.size();
            for (const auto read_index : target_fact.image_read_indexes) {
                if (read_index >= model.machine_data_reads.size()) {
                    output << " invalid_read_index=" << read_index;
                    continue;
                }
                const auto read = model.machine_data_reads.view(read_index);
                output << " read(" << read.address_space << ":0x" << std::hex << read.address_offset
                       << "/" << std::dec << read.width_bytes << "B,res="
                       << std::to_underlying(read.resolution) << ')';
            }
        }
        const auto captured_spans = spans.spans();
        const auto metadata_probe = std::ranges::find(
            captured_spans, "class_recovery.probe_virtual_table_metadata",
            &telemetry::CapturedSpanRecord::name);
        if (metadata_probe != captured_spans.end()) {
            for (const auto& attribute : metadata_probe->attributes) {
                if (const auto* value = std::get_if<std::int64_t>(&attribute.value))
                    output << "; " << attribute.key << '=' << *value;
            }
        }
        return output.str();
    };
    ASSERT_EQ(model.virtual_table_metadata.size(), 3U)
        << "Two ABI records are schema-validated and the mapped arbitrary slot remains explicitly unresolved. "
        << describe_metadata_probe();

    /// Selects one metadata row by the exact table address point encoded in the object vptr.
    /// @param address_point Canonical address point, distinct from the selected CALLIND method slot.
    /// @return Matching model fact or the end iterator when the analyzer omitted the candidate.
    const auto find_metadata = [&](std::uint64_t address_point) {
        return std::ranges::find_if(model.virtual_table_metadata, [&](const auto& fact) {
            return fact.table_address_point == Address{AddressSpaceId{"ram"}, address_point};
        });
    };
    const auto itanium_fact = find_metadata(itanium_address_point);
    const auto msvc_fact = find_metadata(msvc_address_point);
    const auto decoy_fact = find_metadata(decoy_address_point);
    ASSERT_NE(itanium_fact, model.virtual_table_metadata.end());
    ASSERT_NE(msvc_fact, model.virtual_table_metadata.end());
    ASSERT_NE(decoy_fact, model.virtual_table_metadata.end());

    EXPECT_EQ(itanium_fact->metadata_slot, (Address{AddressSpaceId{"ram"}, itanium_address_point - 8U}));
    EXPECT_EQ(itanium_fact->metadata_record,
              (std::optional<Address>{Address{AddressSpaceId{"ram"}, itanium_type_info}}));
    EXPECT_EQ(itanium_fact->schema, SemanticVirtualTableMetadataSchema::itanium_type_info);
    EXPECT_EQ(itanium_fact->resolution, SemanticVirtualTableMetadataResolution::schema_validated);
    EXPECT_EQ(itanium_fact->encoded_type_name, std::optional<std::string>{"8GameHero"});
    EXPECT_EQ(itanium_fact->object_offset, std::optional<std::int64_t>{0});
    EXPECT_FALSE(itanium_fact->hierarchy_attributes);
    EXPECT_FALSE(itanium_fact->base_class_count);

    EXPECT_EQ(msvc_fact->metadata_slot, (Address{AddressSpaceId{"ram"}, msvc_address_point - 8U}));
    EXPECT_EQ(msvc_fact->metadata_record,
              (std::optional<Address>{Address{AddressSpaceId{"ram"}, msvc_locator}}));
    EXPECT_EQ(msvc_fact->schema, SemanticVirtualTableMetadataSchema::msvc_complete_object_locator);
    EXPECT_EQ(msvc_fact->resolution, SemanticVirtualTableMetadataResolution::schema_validated);
    EXPECT_EQ(msvc_fact->encoded_type_name, std::optional<std::string>{".?AVMachineOnly@@"});
    EXPECT_EQ(msvc_fact->object_offset, std::optional<std::int64_t>{0});
    EXPECT_EQ(msvc_fact->hierarchy_attributes, std::optional<std::uint32_t>{0x40U});
    EXPECT_EQ(msvc_fact->base_class_count, std::optional<std::uint32_t>{1U});

    EXPECT_EQ(decoy_fact->metadata_slot, (Address{AddressSpaceId{"ram"}, decoy_address_point - 8U}));
    EXPECT_EQ(decoy_fact->schema, SemanticVirtualTableMetadataSchema::unknown);
    EXPECT_EQ(decoy_fact->resolution, SemanticVirtualTableMetadataResolution::unresolved);
    EXPECT_FALSE(decoy_fact->metadata_record);
    EXPECT_FALSE(decoy_fact->encoded_type_name);
    EXPECT_EQ(decoy_fact->unresolved_reason,
              "metadata_slot_did_not_match_a_supported_schema");

    for (const auto* fact : {&*itanium_fact, &*msvc_fact}) {
        ASSERT_FALSE(fact->reads.empty());
        EXPECT_LE(fact->reads.size(), 128U);
        EXPECT_TRUE(std::ranges::all_of(fact->reads, [](const auto& read) {
            return read.image_content_id &&
                   read.image_content_id->starts_with("psm-image-read-sha256-v1-") &&
                   read.mapped_byte_count == read.width_bytes && read.read_only && !read.executable;
        })) << "Schema validation must be supported by bounded digest-only read provenance.";
    }
    ASSERT_EQ(itanium_fact->call_occurrences.size(), 1U);
    ASSERT_EQ(msvc_fact->call_occurrences.size(), 1U);
    ASSERT_EQ(decoy_fact->call_occurrences.size(), 1U);

    const auto itanium_call = find_target_for_function(model, inputs[0].function.key);
    const auto msvc_call = find_target_for_function(model, inputs[1].function.key);
    const auto decoy_call = find_target_for_function(model, inputs[2].function.key);
    ASSERT_NE(itanium_call, nullptr);
    ASSERT_NE(msvc_call, nullptr);
    ASSERT_NE(decoy_call, nullptr);
    EXPECT_EQ(itanium_fact->call_occurrences.front(), itanium_call->call_occurrence);
    EXPECT_EQ(msvc_fact->call_occurrences.front(), msvc_call->call_occurrence);
    EXPECT_EQ(decoy_fact->call_occurrences.front(), decoy_call->call_occurrence);
    EXPECT_EQ(itanium_call->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, target_itanium}}));
    EXPECT_EQ(msvc_call->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, target_msvc}}));
    EXPECT_EQ(decoy_call->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, target_decoy}}));

    const auto stable_call = stable_node_reference(model, itanium_call->call_occurrence);
    ASSERT_TRUE(stable_call) << stable_call.error().message;
    const auto explanation = semantic_service->explain(model, *stable_call, SemanticQueryPage{0U, 8U});
    ASSERT_TRUE(explanation) << explanation.error().message;
    ASSERT_EQ(explanation->virtual_table_metadata.total_count, 1U);
    EXPECT_EQ(explanation->virtual_table_metadata.rows.front(), *itanium_fact);

    const auto encoded_snapshot = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_snapshot) << encoded_snapshot.error().message;
    const auto decoded_snapshot = semantic_service->decode_snapshot(*encoded_snapshot);
    ASSERT_TRUE(decoded_snapshot) << decoded_snapshot.error().message;
    EXPECT_EQ((*decoded_snapshot)->virtual_table_metadata, model.virtual_table_metadata)
        << "Schema-v25 persistence must preserve exact metadata interpretation and read provenance.";
    const auto schema_v24_snapshot =
        recode::services::class_recovery::tests::schema_v24_snapshot_from_v25(*encoded_snapshot);
    if (schema_v24_snapshot) {
        const auto decoded_schema_v24 = semantic_service->decode_snapshot(*schema_v24_snapshot);
        ASSERT_TRUE(decoded_schema_v24) << decoded_schema_v24.error().message;
        EXPECT_EQ((*decoded_schema_v24)->virtual_table_metadata, model.virtual_table_metadata)
            << "Schema-v24 migration must retain the prior table metadata interpretation and read provenance.";
        const auto legacy_snapshot =
            recode::services::class_recovery::tests::schema_v23_snapshot_from_v24(*encoded_snapshot);
        ASSERT_TRUE(legacy_snapshot)
            << "The compatibility helpers must remove only fields introduced after schema v23.";
        const auto decoded_legacy_snapshot = semantic_service->decode_snapshot(*legacy_snapshot);
        ASSERT_TRUE(decoded_legacy_snapshot) << decoded_legacy_snapshot.error().message;
        EXPECT_TRUE((*decoded_legacy_snapshot)->virtual_table_metadata.empty())
            << "A schema-v23 snapshot cannot invent metadata facts that did not exist in its format.";
    } else {
        EXPECT_TRUE(std::ranges::any_of(model.contexts, [](const SemanticContextFact& context) {
            return !context.conjunctive_contexts.empty();
        })) << "This fixture uses cross-function context compositions that the v24 format cannot encode. The "
               "compatibility adapter must refuse the lossy downgrade instead of silently discarding the AND edges.";
        EXPECT_FALSE(recode::services::class_recovery::tests::schema_v23_snapshot_from_v24(*encoded_snapshot))
            << "The v23 adapter must preserve the same fail-closed boundary as its v24 prerequisite.";
    }

    const auto metadata_span = std::ranges::find(
        spans.spans(), "class_recovery.probe_virtual_table_metadata", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(metadata_span, spans.spans().end());
    const auto metadata_poll_count_before_scan = std::ranges::find(
        metadata_span->attributes,
        "class_recovery.virtual_table_metadata.cancellation_poll_count_before_scan", &telemetry::Field::key);
    ASSERT_NE(metadata_poll_count_before_scan, metadata_span->attributes.end());
    const auto* metadata_poll_count_value = std::get_if<std::int64_t>(&metadata_poll_count_before_scan->value);
    ASSERT_NE(metadata_poll_count_value, nullptr);
    ASSERT_GE(*metadata_poll_count_value, 0);
    EXPECT_LE(static_cast<std::uint64_t>(*metadata_poll_count_value), successful_build_cancellation_polls);
    const auto successful_build_span = std::ranges::find(
        spans.spans(), "class_recovery.build", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(successful_build_span, spans.spans().end());
    const auto successful_poll_count_attribute = std::ranges::find(
        successful_build_span->attributes, "class_recovery.cancellation_poll_count", &telemetry::Field::key);
    ASSERT_NE(successful_poll_count_attribute, successful_build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&successful_poll_count_attribute->value), nullptr);
    EXPECT_EQ(static_cast<std::uint64_t>(*std::get_if<std::int64_t>(&successful_poll_count_attribute->value)),
              successful_build_cancellation_polls);

    // Cancel at the first metadata-scan checkpoint. A one-shot callback is intentional: the build must return a
    // cancellation error immediately instead of silently breaking the scan and later publishing an incomplete model.
    const auto cancel_on_poll = static_cast<std::uint64_t>(*metadata_poll_count_value) + 1U;
    std::uint64_t cancelled_build_poll_count{};
    auto cancelled_build_policy =
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy();
    cancelled_build_policy.is_cancelled = [&] {
        ++cancelled_build_poll_count;
        return cancelled_build_poll_count == cancel_on_poll;
    };
    telemetry::SpanCaptureScope cancellation_spans;
    const auto cancelled_model = semantic_service->build(
        *global_dfg, "S2.10_optional_vtable_metadata_schemas", cancelled_build_policy, source_manifest);
    ASSERT_FALSE(cancelled_model);
    EXPECT_EQ(cancelled_model.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_EQ(cancelled_build_poll_count, cancel_on_poll)
        << "The one-shot cancellation must be observed on the first metadata-scan checkpoint.";
    const auto cancelled_metadata_span = std::ranges::find(
        cancellation_spans.spans(), "class_recovery.probe_virtual_table_metadata",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(cancelled_metadata_span, cancellation_spans.spans().end());
    EXPECT_EQ(cancelled_metadata_span->outcome, "error");
    EXPECT_TRUE(std::ranges::any_of(cancelled_metadata_span->attributes, [](const telemetry::Field& field) {
        const auto* value = std::get_if<std::string>(&field.value);
        return field.key == "recode.error.stage" && value != nullptr &&
            *value == "cancelled_during_virtual_table_metadata_probe";
    }));
    const auto metadata_poll_count_at_cancel = std::ranges::find(
        cancelled_metadata_span->attributes,
        "class_recovery.virtual_table_metadata.cancellation_poll_count_at_cancel", &telemetry::Field::key);
    ASSERT_NE(metadata_poll_count_at_cancel, cancelled_metadata_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&metadata_poll_count_at_cancel->value), nullptr);
    EXPECT_EQ(static_cast<std::uint64_t>(*std::get_if<std::int64_t>(&metadata_poll_count_at_cancel->value)),
              cancel_on_poll);
    const auto cancelled_build_span = std::ranges::find(
        cancellation_spans.spans(), "class_recovery.build", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(cancelled_build_span, cancellation_spans.spans().end());
    EXPECT_EQ(cancelled_build_span->outcome, "error");
    const auto cancelled_build_poll_count_attribute = std::ranges::find(
        cancelled_build_span->attributes, "class_recovery.cancellation_poll_count", &telemetry::Field::key);
    ASSERT_NE(cancelled_build_poll_count_attribute, cancelled_build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&cancelled_build_poll_count_attribute->value), nullptr);
    EXPECT_EQ(static_cast<std::uint64_t>(*std::get_if<std::int64_t>(&cancelled_build_poll_count_attribute->value)),
              cancel_on_poll);
    EXPECT_TRUE(std::ranges::any_of(cancelled_build_span->attributes, [](const telemetry::Field& field) {
        const auto* value = std::get_if<std::string>(&field.value);
        return field.key == "recode.error.stage" && value != nullptr &&
            *value == "cancelled_during_virtual_table_metadata_probe";
    }));
    const auto captured_spans = spans.spans();
    const auto relocation_index_release = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_relocation_probe_index",
        &telemetry::CapturedSpanRecord::name);
    const auto memory_state_projection = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(relocation_index_release, captured_spans.end());
    ASSERT_NE(memory_state_projection, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), relocation_index_release),
              std::ranges::distance(captured_spans.begin(), memory_state_projection))
        << "The image relocation lookup ends after metadata probing and before whole-program memory-state projection.";
    const auto relocation_release_metric = [&](std::string_view key) {
        return std::ranges::find(relocation_index_release->attributes, key, &telemetry::Field::key);
    };
    const auto relocation_entry_count = relocation_release_metric(
        "class_recovery.relocation_probe_index_release.entry_count");
    ASSERT_NE(relocation_entry_count, relocation_index_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&relocation_entry_count->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&relocation_entry_count->value), 0);
    const auto source_relocation_count = relocation_release_metric(
        "class_recovery.relocation_probe_index_release.source_relocation_record_count");
    ASSERT_NE(source_relocation_count, relocation_index_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&source_relocation_count->value), nullptr);
    EXPECT_GE(*std::get_if<std::int64_t>(&source_relocation_count->value),
              *std::get_if<std::int64_t>(&relocation_entry_count->value));
    const auto relocation_index_bytes = relocation_release_metric(
        "class_recovery.relocation_probe_index_release.estimated_capacity_bytes");
    ASSERT_NE(relocation_index_bytes, relocation_index_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&relocation_index_bytes->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&relocation_index_bytes->value), 0);
    const auto remaining_relocation_entries = relocation_release_metric(
        "class_recovery.relocation_probe_index_release.remaining_entry_count");
    ASSERT_NE(remaining_relocation_entries, relocation_index_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_relocation_entries->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_relocation_entries->value), 0);
    const auto relocation_index_last_consumer = relocation_release_metric(
        "class_recovery.relocation_probe_index_release.last_consumer");
    ASSERT_NE(relocation_index_last_consumer, relocation_index_release->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&relocation_index_last_consumer->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&relocation_index_last_consumer->value),
              "virtual_table_metadata_probe_loop");
    const auto relocation_index_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed relocation probe index";
        });
    ASSERT_NE(relocation_index_log, logs.logs().end());
    EXPECT_TRUE(std::ranges::any_of(relocation_index_log->fields, [&](const telemetry::Field& field) {
        return field.key == "entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) ==
                   *std::get_if<std::int64_t>(&relocation_entry_count->value);
    }));
    EXPECT_TRUE(std::ranges::any_of(relocation_index_log->fields, [](const telemetry::Field& field) {
        return field.key == "remaining_entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));
    const auto metadata_dedup_release = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_virtual_table_metadata_dedup_index",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(metadata_dedup_release, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), metadata_dedup_release),
              std::ranges::distance(captured_spans.begin(), memory_state_projection))
        << "The metadata fact-to-row directory ends before subsequent memory analysis.";
    const auto metadata_dedup_metric = [&](std::string_view key) {
        return std::ranges::find(metadata_dedup_release->attributes, key, &telemetry::Field::key);
    };
    const auto dedup_entry_count = metadata_dedup_metric(
        "class_recovery.virtual_table_metadata_dedup_release.entry_count");
    ASSERT_NE(dedup_entry_count, metadata_dedup_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&dedup_entry_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&dedup_entry_count->value),
              static_cast<std::int64_t>(model.virtual_table_metadata.size()));
    EXPECT_GT(*std::get_if<std::int64_t>(&dedup_entry_count->value), 0);
    const auto durable_metadata_fact_count = metadata_dedup_metric(
        "class_recovery.virtual_table_metadata_dedup_release.durable_fact_count");
    ASSERT_NE(durable_metadata_fact_count, metadata_dedup_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&durable_metadata_fact_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&durable_metadata_fact_count->value),
              static_cast<std::int64_t>(model.virtual_table_metadata.size()));
    const auto metadata_dedup_bytes = metadata_dedup_metric(
        "class_recovery.virtual_table_metadata_dedup_release.estimated_capacity_bytes");
    ASSERT_NE(metadata_dedup_bytes, metadata_dedup_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&metadata_dedup_bytes->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&metadata_dedup_bytes->value), 0);
    const auto metadata_dedup_remainder = metadata_dedup_metric(
        "class_recovery.virtual_table_metadata_dedup_release.remaining_entry_count");
    ASSERT_NE(metadata_dedup_remainder, metadata_dedup_release->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&metadata_dedup_remainder->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&metadata_dedup_remainder->value), 0);
    const auto metadata_dedup_consumer = metadata_dedup_metric(
        "class_recovery.virtual_table_metadata_dedup_release.last_consumer");
    ASSERT_NE(metadata_dedup_consumer, metadata_dedup_release->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&metadata_dedup_consumer->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&metadata_dedup_consumer->value),
              "virtual_table_metadata_fact_publication");
    const auto metadata_dedup_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed virtual-table metadata dedup index";
        });
    ASSERT_NE(metadata_dedup_log, logs.logs().end());
    EXPECT_TRUE(std::ranges::any_of(metadata_dedup_log->fields, [&](const telemetry::Field& field) {
        return field.key == "entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) ==
                   *std::get_if<std::int64_t>(&dedup_entry_count->value);
    }));
    EXPECT_TRUE(std::ranges::any_of(metadata_dedup_log->fields, [](const telemetry::Field& field) {
        return field.key == "remaining_entry_count" && std::holds_alternative<std::int64_t>(field.value) &&
               std::get<std::int64_t>(field.value) == 0;
    }));
    const auto metadata_result = std::ranges::find(
        metadata_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(metadata_result, metadata_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(metadata_result->value));
    EXPECT_EQ(std::get<std::string>(metadata_result->value), "schema_candidate_validated");
    const auto schema_count = std::ranges::find(
        metadata_span->attributes, "class_recovery.virtual_table_metadata_schema_validated_count",
        &telemetry::Field::key);
    ASSERT_NE(schema_count, metadata_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(schema_count->value));
    EXPECT_EQ(std::get<std::int64_t>(schema_count->value), 2);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Optional virtual-table metadata probes completed";
    })) << "The bounded lifecycle summary remains available even when only optional metadata is unresolved.";

    const std::vector<SemanticReportFunction> report_functions{
        {inputs[0], graphs[0], "void metadata_dispatch_A(void *object) { call_update(object); }"},
        {inputs[1], graphs[1], "void metadata_dispatch_B(void *object) { call_update(object); }"},
        {inputs[2], graphs[2], "void metadata_dispatch_C(void *object) { call_update(object); }"},
        {inputs[3], graphs[3], "uint64_t metadata_target_A(void *self) { return read64(self + 0x20); }"},
        {inputs[4], graphs[4], "uint64_t metadata_target_B(void *self) { return read64(self + 0x20); }"},
        {inputs[5], graphs[5], "uint64_t metadata_target_C(void *self) { return read64(self + 0x20); }"},
        {inputs[6], graphs[6], "void metadata_slot_zero(void) { return; }"},
    };
    std::vector<GlobalDfgSliceOrigin> traversal_origins;
    for (std::size_t index = 0U; index < 3U; ++index) {
        const auto* vptr = find_value(*graphs[index], GlobalDfgValueKind::operation_output,
                                      storage("unique", inputs[index].function.key.entry.offset + 0x100U, 8U));
        const auto* target = find_value(*graphs[index], GlobalDfgValueKind::operation_output,
                                        storage("unique", inputs[index].function.key.entry.offset + 0x110U, 8U));
        ASSERT_NE(vptr, nullptr);
        ASSERT_NE(target, nullptr);
        traversal_origins.push_back(
            GlobalDfgSliceOrigin{graphs[index]->function, vptr->id, false, graphs[index]->graph_version});
        traversal_origins.push_back(
            GlobalDfgSliceOrigin{graphs[index]->function, target->id, false, graphs[index]->graph_version});
    }
    verify_semantic_reports(
        *global_dfg, "S2_10OptionalVtableMetadataSchemas",
        "Three machine-only virtual-dispatch fixtures pin the real address point from an exact object-vptr "
        "relocation. One table has Itanium type_info, one has a structurally checked MSVC x64 Complete Object "
        "Locator, and one has mapped arbitrary bytes. The reports must distinguish the call's method slot from "
        "table[-1], preserve digest-only read provenance, and leave the decoy and all source-level hierarchy claims "
        "unresolved.",
        report_functions, model,
        {"The Itanium address point is exactly 0xE03010; its [-2] offset-to-top is zero and [-1] relocation resolves "
         "to a two-pointer type_info record with bounded mangled name 8GameHero.",
         "The MSVC address point is exactly 0xE04008; COL signature/self-RVA, CHD, base array, BCD and type "
         "descriptor relations validate the bounded name .?AVMachineOnly@@ and one base descriptor.",
         "Each CALLIND's selected method slot is address point +0x08, while the analyzer independently recovers "
         "table[-1] from the object's vptr relocation.",
         "The model and snapshot retain only address-qualified read digests, access properties and relocation facts."},
        {"Validated ABI metadata is optional evidence and does not by itself prove a complete source class layout or "
         "inheritance hierarchy.",
         "A mapped arbitrary table[-1] slot is represented as an unresolved candidate with no schema or name."},
        {"The method-function pointer at address point +0x00 is reported as table[-1] metadata.",
         "The mapped decoy is reported as Itanium or MSVC RTTI, or used to infer an ABI name.",
         "One resolved immutable dispatch candidate proves the runtime target set is exhaustive."},
        {}, traversal_origins,
        {"The source sketches are report-only; analyzer inputs contain generic Low P-code, explicit machine-data "
         "bytes, exact relocations, and one module map.",
         "The table address point comes from the object's exact vptr relocation and is checked against the "
         "selected method-slot address before table[-1] is probed.",
         "The schema parser rejects mapped arbitrary bytes and retains uncertainty rather than treating absence as "
         "proof that the binary has no RTTI."});
}

/// Verifies that one field retains the same machine-derived layout through direct, indirect, and inlined lowering.
/// The caller contains exactly two real calls followed by the inline LOAD; the report-only source oracle also declares
/// a dead field so the test can reject layouts that turn declaration knowledge into an invented memory observation.
TEST(ClassRecoveryVirtualFamilyIntegration, EquivalentFieldEvidenceSurvivesDirectIndirectAndInlineLowering) {
    constexpr std::uint64_t caller_entry = 0xD50000U;
    constexpr std::uint64_t direct_reader_entry = 0xD51000U;
    constexpr std::uint64_t indirect_reader_entry = 0xD52000U;
    constexpr std::uint64_t object_address = 0xD53000U;
    constexpr std::uint64_t table_address = 0xD53100U;
    const std::string caller_name{"lowering_sequence"};

    auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    // Preserve the caller's incoming object for the inline body; pass the explicitly mapped fixture object to each
    // outlined reader so the indirect path can resolve its actual vptr and method slot from machine image facts.
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", object_address, 8U)})),
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry + 2U},
            {operation(PcodeOpcode::call, std::nullopt, {storage("const", direct_reader_entry, 8U)})},
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, direct_reader_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x200U, 8U),
                      {storage("const", 1U, 8U), storage("const", object_address, 8U)}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::int_add, storage("unique", caller_entry + 0x208U, 8U),
                      {storage("unique", caller_entry + 0x200U, 8U), storage("const", 0U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x210U, 8U),
                      {storage("const", 1U, 8U), storage("unique", caller_entry + 0x208U, 8U)}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", object_address, 8U)})),
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry + 7U},
            {operation(PcodeOpcode::call_ind, std::nullopt,
                       {storage("unique", caller_entry + 0x210U, 8U)})},
            FlowInfo{FlowKind::indirect_call, std::nullopt,
                     storage("unique", caller_entry + 0x210U, 8U), true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::int_add, storage("unique", caller_entry + 0x118U, 8U),
                      {storage("unique", caller_entry + 0x100U, 8U), storage("const", 0x10U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::load, storage("unique", caller_entry + 0x120U, 8U),
                      {storage("const", 1U, 8U), storage("unique", caller_entry + 0x118U, 8U)}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::copy, storage("register", 0x00U, 8U),
                      {storage("unique", caller_entry + 0x120U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 11U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = profile;

    // The two callees intentionally contain equivalent +0x10 field accesses, but distinct operation identities.
    std::vector<GlobalDfgFunctionInput> inputs{
        std::move(caller),
        make_payload_update("lowering_direct_body", direct_reader_entry, 0x10U, 8U, profile),
        make_payload_update("lowering_indirect_body", indirect_reader_entry, 0x10U, 8U, profile),
    };
    EXPECT_TRUE(std::ranges::all_of(inputs, [](const GlobalDfgFunctionInput& input) {
        return input.function.name.find("fx_") == std::string::npos;
    })) << "The source-only oracle must not leak type names into machine function identities.";

    std::vector<std::uint8_t> object_bytes(0x20U, 0U);
    std::vector<std::uint8_t> table_bytes(8U, 0U);
    ASSERT_TRUE(write_little_endian(object_bytes, 0x10U, 8U, 0x1122334455667788ULL));
    ASSERT_TRUE(write_little_endian(object_bytes, 0x18U, 8U, 0xDEADBEEFCAFEBABEULL));
    const auto report_object_bytes = object_bytes;
    const auto report_table_bytes = table_bytes;
    std::vector<GlobalDfgMachineDataRegion> regions{
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_address},
                                   std::move(object_bytes), true, false, false},
        GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, table_address},
                                   std::move(table_bytes), true, false, false},
    };
    const std::vector<GlobalDfgMachineDataRelocation> relocations{
        GlobalDfgMachineDataRelocation{Address{AddressSpaceId{"ram"}, object_address}, 8U,
                                       Address{AddressSpaceId{"ram"}, table_address}, 0,
                                       GlobalDfgRelocationKind::absolute},
        GlobalDfgMachineDataRelocation{Address{AddressSpaceId{"ram"}, table_address}, 8U,
                                       Address{AddressSpaceId{"ram"}, indirect_reader_entry}, 0,
                                       GlobalDfgRelocationKind::absolute},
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
    machine_manifest.case_id = "S2.11_direct_indirect_inline_field_equivalence";
    machine_manifest.abi_profile_id = profile.id;
    machine_manifest.pointer_width_bits = 64U;
    machine_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 3U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 5U}, 0U},
            8U, false, std::nullopt, std::nullopt, false, PcodeOpcode::load, AddressSpaceId{"ram"}, false},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 9U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, true},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, direct_reader_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, true},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, indirect_reader_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}, true},
    };
    machine_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, direct_reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 7U}, 0U},
            GlobalDfgCallKind::indirect, std::nullopt},
    };
    machine_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[0].function.key, Address{AddressSpaceId{"ram"}, caller_entry + 9U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[1].function.key,
                                   Address{AddressSpaceId{"ram"}, direct_reader_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{inputs[2].function.key,
                                   Address{AddressSpaceId{"ram"}, indirect_reader_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    const std::vector<FixtureOracleFunctionGraph> oracle_graphs{
        {inputs[0].function.key, graphs[0]},
        {inputs[1].function.key, graphs[1]},
        {inputs[2].function.key, graphs[2]},
    };
    ASSERT_TRUE(verify_fixture_machine_manifest(machine_manifest, oracle_graphs));

    const auto image_revision = global_dfg->replace_machine_data(std::move(regions), relocations);
    ASSERT_TRUE(image_revision) << image_revision.error().message;
    const auto model_result = semantic_service->build(*global_dfg, machine_manifest.case_id);
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    verify_fixture_semantic_manifest(machine_manifest, model, oracle_graphs);
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    // The object's vptr and selected slot prove one real virtual CALLIND; no boundary belongs to the inline LOAD.
    ASSERT_EQ(graphs[0]->call_boundaries.size(), 2U);
    ASSERT_EQ(model.indirect_call_targets.size(), 1U);
    const auto indirect_target = find_target_for_function(model, inputs[0].function.key);
    ASSERT_NE(indirect_target, nullptr);
    EXPECT_EQ(indirect_target->candidate_entries,
              (std::vector<Address>{Address{AddressSpaceId{"ram"}, indirect_reader_entry}}));
    EXPECT_TRUE(indirect_target->residual_unknown)
        << "An exact image candidate does not make the runtime virtual-call target set exhaustive.";
    const auto actual_call_count = std::ranges::count_if(graphs[0]->operations, [](const auto& operation_record) {
        return operation_record.low_pcode.opcode == PcodeOpcode::call ||
               operation_record.low_pcode.opcode == PcodeOpcode::call_ind;
    });
    EXPECT_EQ(actual_call_count, 2U)
        << "The inline LOAD remains in the caller's operation stream without a synthetic CALL or CALLIND.";
    const auto live_field_count = std::ranges::count_if(model.fields, [](const auto& field) {
        return !field.projection_source_field && field.byte_offset == 0x10 &&
               field.access_width_bytes == 8U && !field.is_write;
    });
    EXPECT_EQ(live_field_count, 3U)
        << "Each lowering contributes one distinct +0x10 read observation with the same physical layout.";
    EXPECT_FALSE(std::ranges::any_of(model.fields, [](const auto& field) {
        return field.byte_offset == 0x18;
    })) << "The report-only declared dead field is not a machine observation and must not be demanded.";

    const auto* inline_field_value = find_value(
        *graphs[0], GlobalDfgValueKind::operation_output, storage("unique", caller_entry + 0x120U, 8U));
    const auto* direct_field_value = find_value(
        *graphs[1], GlobalDfgValueKind::operation_output, storage("unique", direct_reader_entry + 0x108U, 8U));
    const auto* indirect_field_value = find_value(
        *graphs[2], GlobalDfgValueKind::operation_output, storage("unique", indirect_reader_entry + 0x108U, 8U));
    ASSERT_NE(inline_field_value, nullptr);
    ASSERT_NE(direct_field_value, nullptr);
    ASSERT_NE(indirect_field_value, nullptr);
    const std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{
            inputs[0], graphs[0],
            "struct fx_Record {\n"
            "    void **dispatch;                       // +0x00\n"
            "    unsigned long long reserved_08;        // +0x08\n"
            "    unsigned long long live_value;          // +0x10\n"
            "    unsigned long long dead_value;          // +0x18, declared but never read\n"
            "};\n"
            "typedef unsigned long long (*fx_Read)(fx_Record *);\n"
            "extern fx_Record fx_fixture;\n"
            "unsigned long long fx_exercise(fx_Record *p) {\n"
            "    fx_read_direct(&fx_fixture);               // actual direct CALL; return value unused\n"
            "    fx_Read read_live = (fx_Read)fx_fixture.dispatch[0];\n"
            "    read_live(&fx_fixture);                     // actual vptr-backed CALLIND; result unused\n"
            "    return p->live_value;                       // inlined body lowers to INT_ADD + LOAD\n"
            "}\n",
            {GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, object_address},
                                       report_object_bytes, true, false, false},
             GlobalDfgMachineDataRegion{Address{AddressSpaceId{"ram"}, table_address},
                                       report_table_bytes, true, false, false}},
            relocations},
        SemanticReportFunction{
            inputs[1], graphs[1],
            "unsigned long long fx_read_direct(fx_Record *p) {\n"
            "    return p->live_value; // receiver-relative 8-byte LOAD at +0x10\n"
            "}"},
        SemanticReportFunction{
            inputs[2], graphs[2],
            "unsigned long long fx_read_virtual(fx_Record *p) {\n"
            "    return p->live_value; // same field shape reached by the indirect call\n"
            "}"},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {graphs[0]->function, inline_field_value->id, false, graphs[0]->graph_version},
        {graphs[1]->function, direct_field_value->id, false, graphs[1]->graph_version},
        {graphs[2]->function, indirect_field_value->id, false, graphs[2]->graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "S2_11DirectIndirectInlineFieldEquivalence",
        "One Low P-code caller observes the same field layout through a direct helper, a vptr-backed indirect call, "
        "and an inline-expanded address calculation plus LOAD. The reads retain separate provenance while reporting "
        "the same +0x10/8-byte field shape; a declared but unused +0x18 member "
        "is intentionally absent from the recovered evidence.",
        report_functions, model,
        {"The direct callee, indirect callee, and inline caller each contain an exact 8-byte LOAD at object +0x10.",
         "The actual caller graph contains one direct CALL and one image-backed virtual CALLIND, and its target "
         "fact identifies the selected body while preserving residual unknown.",
         "Field observations remain independently anchored to their three source LOADs instead of being collapsed "
         "into a synthetic source-level operation."},
        {"The vtable relocation supports one indirect candidate but does not prove an exhaustive runtime target "
         "set."},
        {"The inline LOAD creates a synthetic call or an extra virtual-target edge.",
         "The unobserved declared field at +0x18 is included as a recovered field.",
         "Equal offset and width alone prove that distinct field owners are one runtime object or one nominal type."},
        {}, traversal_origins,
        {"The source sketches are report-only; the analyzer receives only three generic Low-P-code functions, one "
         "read-only object image, one read-only vtable image, and exact absolute relocations.",
         "The inline lowering appears as an address calculation and memory LOAD in the caller's own graph; there is "
         "no extra function body or call boundary for the inlined method.",
         "The +0x18 bytes exist in the supplied object image and oracle declaration but are not read by any machine "
         "operation, so they do not become field evidence. The inline parameter remains an independent object view."});
}

/// Verifies that virtual-table metadata keeps nested call/read evidence in flat segments across replacement.
/// The regression ensures conflicting probe merges replace one stable fact row, and final compaction discards the
/// superseded payload while preserving every digest-only provenance field.
TEST(ClassRecoveryVirtualFamilyIntegration, VirtualTableMetadataFactTableCompactsMergedProvenance) {
    SemanticVirtualTableMetadataFactTable table;
    SemanticVirtualTableMetadataFact original;
    original.call_occurrences = {4U, 9U};
    original.table_address_point = Address{AddressSpaceId{"ram"}, 0x6100U};
    original.metadata_slot = Address{AddressSpaceId{"ram"}, 0x60F8U};
    original.metadata_record = Address{AddressSpaceId{"ram"}, 0x7000U};
    original.schema = SemanticVirtualTableMetadataSchema::itanium_type_info;
    original.resolution = SemanticVirtualTableMetadataResolution::schema_validated;
    original.object_offset = -0x20;
    original.encoded_type_name = "7Vehicle";
    original.reads.push_back(SemanticVirtualTableMetadataRead{
        Address{AddressSpaceId{"ram"}, 0x60F8U}, 8U, 8U, true, false,
        GlobalDfgRelocationKind::absolute, SemanticMachineDataReadResolution::absolute_relocation,
        std::string{"digest:metadata-slot"}});
    const auto row = table.push_back(original);

    auto merged = table.get(row);
    merged.call_occurrences.push_back(12U);
    merged.reads.push_back(SemanticVirtualTableMetadataRead{
        Address{AddressSpaceId{"ram"}, 0x7000U}, 4U, 4U, true, false, std::nullopt,
        SemanticMachineDataReadResolution::read_only_bytes, std::string{"digest:type-name"}});
    std::ranges::sort(merged.call_occurrences);
    table.replace(row, merged);
    const auto retained_with_superseded_payload = table.payload_bytes();
    ASSERT_EQ(table.size(), 1U);
    EXPECT_EQ(table.get(row), merged);
    EXPECT_FALSE(table.is_backed());
    EXPECT_EQ(table.fact_rows_segment().size(), 1U);
    EXPECT_EQ(table.call_occurrences_segment().size(), 5U);
    EXPECT_EQ(table.reads_segment().size(), 3U);

    table.compact();
    EXPECT_LT(table.payload_bytes(), retained_with_superseded_payload);
    EXPECT_EQ(table.get(row), merged);
    EXPECT_EQ(table.call_occurrences_segment().size(), 3U);
    EXPECT_EQ(table.reads_segment().size(), 2U);
    EXPECT_EQ(std::ranges::count_if(table, [](const SemanticVirtualTableMetadataFact& fact) {
                  return fact.table_address_point.offset == 0x6100U && fact.reads.size() == 2U;
              }), 1);
}

} // namespace recode::services::class_recovery::virtual_family_integration_tests
