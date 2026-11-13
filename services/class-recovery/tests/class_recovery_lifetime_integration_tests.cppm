// Module purpose: This module closes the stack-origin acceptance gap with machine-only fixtures for frame-slot
// lifetime changes, stack-address escape through shared memory, and receiver spills. It exercises the public
// Program Semantic Model over the real Global DFG and emits paired reports so clients can inspect both object
// ownership conclusions and the interprocedural value routes that support them.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.lifetime_integration_tests;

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
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::lifetime_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;
namespace telemetry = recode::observability::telemetry;

/// Finds one exact materialized SSA value so traversal roots cannot accidentally select a same-width neighbor.
/// @param graph Immutable local Global DFG containing the fixture value.
/// @param kind Required SSA role, such as a local entry or operation output.
/// @param exact_storage Complete address-space-qualified byte range identifying the requested value.
/// @return Matching value row or null when the Low P-code did not materialize that precise value.
[[nodiscard]] const GlobalDfgValue* value_at(
    const GlobalDfgLocalGraph& graph, GlobalDfgValueKind kind, const StorageLocation& exact_storage) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == exact_storage;
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Builds established Microsoft x64 machine facts for tests that address a local frame through RSP.
/// @param profile Calling convention whose preserved-register set must agree with this frame profile.
/// @return Effect contract identifying RSP, the return-address width, and the established ABI.
[[nodiscard]] GlobalDfgMachineEffectProfile stack_effects(
    const recode::core::AbiCallingConventionProfile& profile) {
    GlobalDfgMachineEffectProfile effects;
    effects.id = "class-recovery-s1-15-stack-frame-effects-v1";
    effects.return_address_size = 8U;
    effects.stack_pointer = storage("register", 0x20U, 8U);
    effects.preserved_storage = profile.callee_preserved_registers;
    effects.convention_is_established = true;
    return effects;
}

/// Builds repeated RSP-relative reads with an optional known call that can re-enter the same stack-frame summary.
/// @param entry Function code entry that scopes the frame's Low P-code values and operation addresses.
/// @param function_name Stable function label used by the machine-only report and durable function identity.
/// @param direct_callee Entry address of a statically known recursive callee, or no value for an acyclic control.
/// @param profile Established ABI used to identify the entry stack pointer and call-preserved state.
/// @param effects Machine contract describing the stack pointer and entry-frame coordinate system.
/// @return Function with two reads of one local slot and a third read from the adjacent slot.
[[nodiscard]] GlobalDfgFunctionInput recursive_stack_alias_fixture(
    std::uint64_t entry, std::string function_name, std::optional<std::uint64_t> direct_callee,
    const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const auto frame_slot = storage("unique", entry + 0x100U, 8U);
    const auto adjacent_slot = storage("unique", entry + 0x108U, 8U);
    const auto first_value = storage("unique", entry + 0x110U, 8U);
    const auto second_value = storage("unique", entry + 0x118U, 8U);
    const auto adjacent_value = storage("unique", entry + 0x120U, 8U);
    std::vector<recode::core::Instruction> instructions{
        one_operation_instruction(function_name, "ram", entry,
            operation(PcodeOpcode::int_sub, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, frame_slot,
                      {storage("register", 0x20U, 8U), storage("const", 0x20U, 8U)})),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::load, first_value,
                      {storage("const", 1U, 8U), frame_slot}, memory_space("ram"))),
    };
    if (direct_callee) {
        instructions.push_back(one_operation_instruction(function_name, "ram", entry + 3U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", *direct_callee, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, *direct_callee}, std::nullopt, true, false}));
    } else {
        // Keep the acyclic control's instruction addresses contiguous without introducing a memory access.
        instructions.push_back(one_operation_instruction(function_name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, storage("unique", entry + 0x128U, 8U),
                      {storage("const", 0U, 8U)})));
    }
    instructions.push_back(one_operation_instruction(function_name, "ram", entry + 4U,
        operation(PcodeOpcode::load, second_value,
                  {storage("const", 1U, 8U), frame_slot}, memory_space("ram"))));
    instructions.push_back(one_operation_instruction(function_name, "ram", entry + 5U,
        operation(PcodeOpcode::int_add, adjacent_slot, {frame_slot, storage("const", 0x08U, 8U)})));
    instructions.push_back(one_operation_instruction(function_name, "ram", entry + 6U,
        operation(PcodeOpcode::load, adjacent_value,
                  {storage("const", 1U, 8U), adjacent_slot}, memory_space("ram"))));
    instructions.push_back(one_operation_instruction(function_name, "ram", entry + 7U,
        operation(PcodeOpcode::int_add, storage("register", 0x20U, 8U),
                  {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})));
    instructions.push_back(one_operation_instruction(function_name, "ram", entry + 8U,
        operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()));
    auto input = function_input(function_name, "ram", entry, std::move(instructions), effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a recursive function whose local frame slot is observed across a recursive call.
/// @param entry Function code entry that scopes the stack-frame SSA values and operation anchors.
/// @param profile Established Microsoft x64 convention used for the depth argument and call binding.
/// @param effects Machine contract describing the entry stack pointer and return-address width.
/// @return Function that stores the current depth in its local slot, recurses for nonzero depths, and has a base store.
[[nodiscard]] GlobalDfgFunctionInput recursive_stack_memory_activation_fixture(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"recursive_stack_memory_activation"};
    const auto stack_pointer = storage("register", 0x20U, 8U);
    const auto depth = storage("register", 0x10U, 8U);
    const auto frame_slot = storage("unique", entry + 0x100U, 8U);
    const auto is_base_case = storage("unique", entry + 0x108U, 1U);
    const auto decremented_depth = storage("unique", entry + 0x110U, 8U);
    constexpr std::uint64_t base_case_offset = 0x20U;
    const auto base_case_entry = entry + base_case_offset;
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_sub, stack_pointer,
                      {stack_pointer, storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, frame_slot,
                      {stack_pointer, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), frame_slot, depth}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_equal, is_base_case, {depth, storage("const", 0U, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", base_case_entry, 8U), is_base_case}),
            recode::services::global_dfg::tests::conditional_flow("ram", base_case_entry)),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_sub, decremented_depth, {depth, storage("const", 1U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::copy, depth, {decremented_depth})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::call, std::nullopt,
                      {storage("const", entry, 8U), depth}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, entry}, std::nullopt, true, false}),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::load, storage("unique", entry + 0x118U, 8U),
                      {storage("const", 1U, 8U), frame_slot}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::int_add, stack_pointer,
                      {stack_pointer, storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", base_case_entry,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), frame_slot, storage("const", 0x22U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", base_case_entry + 1U,
            operation(PcodeOpcode::int_add, stack_pointer,
                      {stack_pointer, storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", base_case_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Reuses one RSP-relative slot on both sides of a direct call with no installed body or effect summary.
/// @param entry Function code entry that scopes the Low P-code temporaries and operation addresses.
/// @param profile Established calling convention attached to the graph for stable ABI interpretation.
/// @param effects Machine contract describing the entry stack-pointer coordinate system.
/// @return Function whose first and second writes address entry-RSP-0x20 around a possible lifetime boundary.
[[nodiscard]] GlobalDfgFunctionInput stack_slot_reuse_fixture(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"stack_slot_reuse_after_unknown_effect"};
    const auto frame_slot = storage("unique", entry + 0x100U, 8U);
    const auto observed = storage("unique", entry + 0x108U, 8U);
    constexpr std::uint64_t unknown_target = 0xDEAD7000U;
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_sub, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, frame_slot,
                      {storage("register", 0x20U, 8U), storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), frame_slot, storage("const", 1U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", unknown_target, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, unknown_target}, std::nullopt, true, false}),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), frame_slot, storage("const", 2U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::load, observed,
                      {storage("const", 1U, 8U), frame_slot}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::int_add, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Publishes the address of an RSP-relative local object into a process-global pointer slot.
/// @param entry Function code entry that scopes the local stack allocation and its operations.
/// @param global_pointer_slot Absolute RAM address used to make the local address escape its defining function.
/// @param profile Established calling convention attached for consistent graph metadata.
/// @param effects Machine contract describing RSP and the entry-frame coordinate system.
/// @return Machine-only writer that initializes local +8, stores its base globally, and restores RSP before return.
[[nodiscard]] GlobalDfgFunctionInput stack_address_escape_publisher(
    std::uint64_t entry, std::uint64_t global_pointer_slot,
    const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"stack_address_escape_publisher"};
    const auto local_base = storage("unique", entry + 0x100U, 8U);
    const auto local_field = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_sub, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, local_base,
                      {storage("register", 0x20U, 8U), storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_add, local_field,
                      {local_base, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), local_field, storage("const", 0x1234U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", global_pointer_slot, 8U), local_base},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_add, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x40U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Loads an escaped local pointer from the global slot and reads the local object's +8 field.
/// @param entry Function code entry that scopes the consumer's Low P-code values.
/// @param global_pointer_slot Absolute RAM slot previously written by stack_address_escape_publisher.
/// @param profile Established ABI profile used by the consumer graph.
/// @return Function whose pointer value is obtained only from shared memory, not a nominated local root.
[[nodiscard]] GlobalDfgFunctionInput stack_address_escape_reader(
    std::uint64_t entry, std::uint64_t global_pointer_slot,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"stack_address_escape_reader"};
    const auto loaded_pointer = storage("unique", entry + 0x100U, 8U);
    const auto field_address = storage("unique", entry + 0x108U, 8U);
    const auto field_value = storage("unique", entry + 0x110U, 8U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::load, loaded_pointer,
                      {storage("const", 1U, 8U), storage("const", global_pointer_slot, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, field_address,
                      {loaded_pointer, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Spills the incoming RCX receiver to a local slot, reloads it, and reads a separate receiver-relative field.
/// @param entry Function code entry that scopes the frame slot and temporary identities.
/// @param profile Established ABI profile identifying RCX as the first pointer argument.
/// @param effects Machine contract describing the local RSP frame and preserved-register set.
/// @return Frame-pointer-omitted Low P-code with a stack spill at entry-RSP-0x18 and object field at +0x20.
[[nodiscard]] GlobalDfgFunctionInput receiver_spill_fixture(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile,
    const GlobalDfgMachineEffectProfile& effects) {
    const std::string name{"receiver_spill_and_object_field"};
    const auto spill_address = storage("unique", entry + 0x100U, 8U);
    const auto reloaded_receiver = storage("unique", entry + 0x108U, 8U);
    const auto object_field_address = storage("unique", entry + 0x110U, 8U);
    const auto object_field_value = storage("unique", entry + 0x118U, 4U);
    auto input = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_sub, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x38U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, spill_address,
                      {storage("register", 0x20U, 8U), storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), spill_address, storage("register", 0x08U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::load, reloaded_receiver,
                      {storage("const", 1U, 8U), spill_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::int_add, object_field_address,
                      {reloaded_receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::load, object_field_value,
                      {storage("const", 1U, 8U), object_field_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::int_add, storage("register", 0x20U, 8U),
                      {storage("register", 0x20U, 8U), storage("const", 0x38U, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    input.calling_convention_profile = profile;
    return input;
}

/// Checks stack lifetime separation, an interprocedurally escaped stack address, and a receiver spill negative case.
/// The assertions pin each conclusion to exact Low P-code values and access operations: equal frame coordinates
/// across a possible lifetime boundary split, a pointer stored globally reaches a second function, and no RBP or
/// receiver-field merge is inferred from the local RCX spill.
TEST(ClassRecoveryLifetimeIntegration, StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t reuse_entry = 0xA21000U;
    constexpr std::uint64_t publisher_entry = 0xA21100U;
    constexpr std::uint64_t reader_entry = 0xA21200U;
    constexpr std::uint64_t spill_entry = 0xA21300U;
    constexpr std::uint64_t shared_pointer_slot = 0xB02000U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto effects = stack_effects(profile);
    std::vector<GlobalDfgFunctionInput> inputs{
        stack_slot_reuse_fixture(reuse_entry, profile, effects),
        stack_address_escape_publisher(publisher_entry, shared_pointer_slot, profile, effects),
        stack_address_escape_reader(reader_entry, shared_pointer_slot, profile),
        receiver_spill_fixture(spill_entry, profile, effects),
    };

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    // Force query-index spill so escape facts exercise the default bounded fact-page policy.
    SemanticQueryIndexSpillOptions spill_options;
    spill_options.maximum_resident_bytes = 0U;
    spill_options.page_size_bytes = 16U;
    spill_options.maximum_page_cache_bytes = 16U;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(inputs.size());
    for (std::size_t index = 0U; index < inputs.size(); ++index) {
        ASSERT_TRUE((*graph_batch)[index]);
        report_functions.push_back(SemanticReportFunction{inputs[index], (*graph_batch)[index], {}});
    }
    const auto& reuse_graph = *(*graph_batch)[0];
    const auto& publisher_graph = *(*graph_batch)[1];
    const auto& reader_graph = *(*graph_batch)[2];
    const auto& spill_graph = *(*graph_batch)[3];

    ASSERT_EQ(reuse_graph.memory_accesses.size(), 3U);
    ASSERT_EQ(reuse_graph.call_boundaries.size(), 1U);
    EXPECT_TRUE(reuse_graph.call_boundaries.front().residual_unknown_target)
        << "The call has no installed target summary, so its effect remains open at the reuse boundary.";
    ASSERT_EQ(publisher_graph.memory_accesses.size(), 2U);
    ASSERT_EQ(reader_graph.memory_accesses.size(), 2U);
    ASSERT_EQ(spill_graph.memory_accesses.size(), 3U);
    EXPECT_TRUE(std::ranges::none_of(spill_graph.operations, [](const GlobalDfgOperation& operation_value) {
        // RBP's ABI preservation entry does not imply that this frame actually uses RBP as a base register.
        const auto is_rbp = [](const StorageLocation& location) {
            return location.space.name() == "register" && location.offset == 0x28U;
        };
        return (operation_value.low_pcode.output && is_rbp(*operation_value.low_pcode.output)) ||
               std::ranges::any_of(operation_value.low_pcode.inputs, is_rbp);
    })) << "This frame uses RSP throughout and must not acquire a fabricated RBP-based object root.";

    const auto stack_base = value_at(publisher_graph, GlobalDfgValueKind::operation_output,
                                     storage("unique", publisher_entry + 0x100U, 8U));
    const auto reader_pointer = value_at(reader_graph, GlobalDfgValueKind::operation_output,
                                         storage("unique", reader_entry + 0x100U, 8U));
    const auto reused_slot = value_at(reuse_graph, GlobalDfgValueKind::operation_output,
                                      storage("unique", reuse_entry + 0x100U, 8U));
    const auto reloaded_receiver = value_at(spill_graph, GlobalDfgValueKind::operation_output,
                                            storage("unique", spill_entry + 0x108U, 8U));
    ASSERT_NE(stack_base, nullptr);
    ASSERT_NE(reader_pointer, nullptr);
    ASSERT_NE(reused_slot, nullptr);
    ASSERT_NE(reloaded_receiver, nullptr);

    /// Finds one function operation by its machine instruction address and canonical opcode.
    /// @param graph Immutable graph owning the candidate operation.
    /// @param address Exact code address from the fixture's Low P-code instruction sequence.
    /// @param opcode Required canonical p-code operation.
    /// @return Matching operation row or null when graph construction changed the expected machine precondition.
    const auto operation_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t address, PcodeOpcode opcode)
        -> const GlobalDfgOperation* {
        const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
            return candidate.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   candidate.low_pcode.opcode == opcode;
        });
        return found == graph.operations.end() ? nullptr : &*found;
    };
    const auto* first_slot_store = operation_at(reuse_graph, reuse_entry + 2U, PcodeOpcode::store);
    const auto* later_slot_store = operation_at(reuse_graph, reuse_entry + 4U, PcodeOpcode::store);
    const auto* pointer_publication = operation_at(publisher_graph, publisher_entry + 4U, PcodeOpcode::store);
    const auto* reader_field_load = operation_at(reader_graph, reader_entry + 2U, PcodeOpcode::load);
    const auto* spill_store = operation_at(spill_graph, spill_entry + 2U, PcodeOpcode::store);
    const auto* spill_reload = operation_at(spill_graph, spill_entry + 3U, PcodeOpcode::load);
    const auto* receiver_field_load = operation_at(spill_graph, spill_entry + 5U, PcodeOpcode::load);
    ASSERT_NE(first_slot_store, nullptr);
    ASSERT_NE(later_slot_store, nullptr);
    ASSERT_NE(pointer_publication, nullptr);
    ASSERT_NE(reader_field_load, nullptr);
    ASSERT_NE(spill_store, nullptr);
    ASSERT_NE(spill_reload, nullptr);
    ASSERT_NE(receiver_field_load, nullptr);
    ASSERT_EQ(pointer_publication->inputs.size(), 3U);
    EXPECT_EQ(pointer_publication->inputs[2], stack_base->id)
        << "The absolute global STORE must carry the computed local stack base as its stored value.";

    const auto model_result = semantic_service->build(
        *global_dfg, "s1-15-stack-origin-lifetimes-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.escape_facts.is_paged_backed());

    /// Resolves a fixture function to the stable function ordinal used by model occurrence rows.
    /// @param key Function identity captured from the installed Low P-code graph.
    /// @return Function ordinal, or no value if the model omitted the fixture function.
    const auto function_index_for = [&](const recode::core::FunctionKey& key) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        if (found == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(found - model.functions.begin());
    };
    /// Resolves a field observation by its exact owning function and memory operation.
    /// @param function_key Function whose local operation owns the field observation.
    /// @param operation_id Local Global DFG operation identity of the LOAD or STORE.
    /// @return Matching field row, or no value if semantic construction did not retain that access.
    std::deque<SemanticFieldObservation> retained_field_rows;
    const auto field_for_operation = [&](const recode::core::FunctionKey& function_key,
                                         GlobalDfgId operation_id) -> const SemanticFieldObservation* {
        const auto function_index = function_index_for(function_key);
        if (!function_index)
            return nullptr;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
            return item.kind == SemanticNodeKind::operation && item.function_index == *function_index &&
                   item.local_id == operation_id;
        });
        if (occurrence == model.occurrences.end())
            return nullptr;
        const auto occurrence_index = static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
        const auto field = std::ranges::find(model.fields, occurrence_index,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return nullptr;
        retained_field_rows.push_back(*field);
        return &retained_field_rows.back();
    };
    const auto* first_slot_field = field_for_operation(inputs[0].function.key, first_slot_store->id);
    const auto* later_slot_field = field_for_operation(inputs[0].function.key, later_slot_store->id);
    const auto* pointer_slot_write_field = field_for_operation(inputs[1].function.key, pointer_publication->id);
    const auto* reader_data_field = field_for_operation(inputs[2].function.key, reader_field_load->id);
    const auto* spill_field = field_for_operation(inputs[3].function.key, spill_store->id);
    const auto* object_field = field_for_operation(inputs[3].function.key, receiver_field_load->id);
    ASSERT_NE(first_slot_field, nullptr);
    ASSERT_NE(later_slot_field, nullptr);
    ASSERT_NE(pointer_slot_write_field, nullptr);
    ASSERT_NE(reader_data_field, nullptr);
    ASSERT_NE(spill_field, nullptr);
    ASSERT_NE(object_field, nullptr);
    EXPECT_EQ(first_slot_field->byte_offset, -0x20);
    EXPECT_EQ(later_slot_field->byte_offset, -0x20);
    EXPECT_NE(first_slot_field->owner_group, later_slot_field->owner_group)
        << "An unresolved call may end a stack object's lifetime, so a later allocation at the same slot is a new view.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "object_lifetime_may_have_changed" &&
               frontier.object_group == later_slot_field->owner_group;
    })) << "The second slot view must disclose that the opaque call left object lifetime uncertain.";

    ASSERT_LT(pointer_slot_write_field->owner_group, model.object_groups.size());
    ASSERT_TRUE(model.object_groups[pointer_slot_write_field->owner_group].origin);
    EXPECT_EQ(model.object_groups[pointer_slot_write_field->owner_group].origin->kind,
              SemanticObjectOriginKind::absolute_storage)
        << "The pointer container is a process-global slot, separate from the local object it stores.";
    EXPECT_EQ(pointer_slot_write_field->byte_offset, 0);
    EXPECT_EQ(reader_data_field->byte_offset, 8)
        << "The consumer's LOAD must remain relative to the escaped stack pointer, not the global slot.";
    EXPECT_NE(pointer_slot_write_field->owner_group, reader_data_field->owner_group)
        << "The global pointer container is not the object reached through the pointer it stores.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "global_memory_order_unknown";
    })) << "The semantic model must disclose that independent global accesses do not prove which pointer value the "
           "reader observes.";
    const auto& reader_origin = model.object_groups[reader_data_field->owner_group].origin;
    EXPECT_FALSE(reader_origin && reader_origin->kind == SemanticObjectOriginKind::absolute_storage)
        << "The global address identifies the pointer slot, not the stack object reached by dereferencing its contents.";
    // If stack provenance survives the open global-memory route, preserve its true defining activation.
    if (reader_origin && reader_origin->kind == SemanticObjectOriginKind::stack_frame) {
        EXPECT_EQ(reader_origin->function_scope,
                  function_index_for(inputs[1].function.key))
            << "If the escaped pointer retains a stack origin, that origin belongs to the publisher activation.";
    }

    /// Resolves the publisher's exact stack-base value to its durable semantic occurrence.
    /// @return Value occurrence used by both the global pointer STORE and its PointsTo/Escape rows.
    const auto publisher_index = function_index_for(inputs[1].function.key);
    ASSERT_TRUE(publisher_index);
    const auto stack_base_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.kind == SemanticNodeKind::value && item.function_index == *publisher_index &&
               item.local_id == stack_base->id;
    });
    ASSERT_NE(stack_base_occurrence, model.occurrences.end());
    const auto stack_base_index = static_cast<std::uint32_t>(stack_base_occurrence - model.occurrences.begin());
    ASSERT_EQ(pointer_slot_write_field->content_occurrence, stack_base_index)
        << "The escape fact must retain the exact pointer bits written into the process-global slot.";

    const auto pointer_targets = semantic_service->query_points_to_facts(model, stack_base_index);
    ASSERT_TRUE(pointer_targets) << pointer_targets.error().message;
    const auto publisher_frame_target = std::ranges::find_if(pointer_targets->rows, [&](const auto& fact) {
        return fact.region_id < model.abstract_regions.size() &&
               model.abstract_regions[fact.region_id].kind == SemanticAbstractRegionKind::stack_frame &&
               model.abstract_regions[fact.region_id].function_scope == publisher_index &&
               fact.target_object_group.has_value();
    });
    ASSERT_NE(publisher_frame_target, pointer_targets->rows.end())
        << "A stack pointer value must point to the publisher's activation region, not the global slot region.";
    EXPECT_EQ(publisher_frame_target->byte_displacement, -0x20)
        << "The abstract frame region uses entry RSP as zero, so RSP-0x40+0x20 resolves to -0x20.";
    EXPECT_FALSE(model.abstract_regions[publisher_frame_target->region_id].open_world)
        << "The activation identity and lifetime epoch are exact even though field contents remain separate facts.";

    const auto escaped_regions = semantic_service->query_escape_facts(model, std::nullopt, stack_base_index);
    ASSERT_TRUE(escaped_regions) << escaped_regions.error().message;
    ASSERT_FALSE(escaped_regions->rows.empty());
    const auto escaped_region_scan = semantic_service->query_escape_facts(model, publisher_frame_target->region_id,
                                                                           std::nullopt);
    ASSERT_TRUE(escaped_region_scan) << escaped_region_scan.error().message;
    EXPECT_TRUE(std::ranges::any_of(escaped_region_scan->rows, [&](const auto& fact) {
        return fact.sink == SemanticEscapeSink::global_storage &&
               fact.region_id == publisher_frame_target->region_id &&
               fact.boundary_occurrence == pointer_slot_write_field->operation_occurrence &&
               fact.strength == SemanticEvidenceStrength::must &&
               fact.byte_displacement == std::optional<std::int64_t>{-0x20};
    })) << "A full-table page-backed read must retain the same concrete global escape evidence.";
    EXPECT_TRUE(std::ranges::any_of(escaped_regions->rows, [&](const auto& fact) {
        return fact.sink == SemanticEscapeSink::global_storage &&
               fact.region_id == publisher_frame_target->region_id &&
               fact.boundary_occurrence == pointer_slot_write_field->operation_occurrence &&
               fact.strength == SemanticEvidenceStrength::must &&
               fact.byte_displacement == std::optional<std::int64_t>{-0x20};
    })) << "Publishing a concrete stack address in RAM escapes that activation's region, while later dereference "
           "certainty remains a separate question.";
    const auto global_slot_region = model.object_groups[pointer_slot_write_field->owner_group].abstract_region;
    ASSERT_TRUE(global_slot_region);
    EXPECT_NE(*global_slot_region, publisher_frame_target->region_id)
        << "The pointer container and its pointee must remain separate abstract regions.";
    EXPECT_EQ(model.abstract_regions[*global_slot_region].kind, SemanticAbstractRegionKind::absolute_storage);

    // Durable snapshots must retain the region-relative coordinate so clients can distinguish a frame base from
    // another address within the same activation after the source Global DFG has been released.
    ASSERT_GT(model.cfg_edge_identities.size(), 0U);
    EXPECT_TRUE(model.cfg_edge_identities.view(0U).text_page_copy)
        << "Snapshot validation must compare CFG-edge anchors whose row views own evictable page-backed text.";
    const auto encoded_model = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model) << encoded_model.error().message;
    EXPECT_NE(encoded_model->find("\"region_displacement\":-32"), std::string::npos);
    const auto decoded_model = semantic_service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(decoded_model) << decoded_model.error().message;
    const auto& decoded_semantic_model = **decoded_model;
    ASSERT_TRUE(decoded_semantic_model.escape_facts.is_paged_backed());
    ASSERT_EQ(decoded_semantic_model.abstract_regions.size(), model.abstract_regions.size())
        << "Snapshot reload must preserve the authoritative abstract-region inventory, not only the points-to rows "
           "that reference it.";
    EXPECT_EQ(decoded_semantic_model.abstract_regions.get(publisher_frame_target->region_id),
              model.abstract_regions.get(publisher_frame_target->region_id))
        << "The stack-frame region's stable identity, function scope, lifetime, and uncertainty must round-trip.";
    EXPECT_EQ(decoded_semantic_model.abstract_regions.get(*global_slot_region),
              model.abstract_regions.get(*global_slot_region))
        << "The absolute global-storage address and its interned address-space identity must round-trip.";
    const auto decoded_targets = semantic_service->query_points_to_facts(**decoded_model, stack_base_index);
    ASSERT_TRUE(decoded_targets) << decoded_targets.error().message;
    EXPECT_TRUE(std::ranges::any_of(decoded_targets->rows, [&](const auto& fact) {
        return fact.region_id == publisher_frame_target->region_id && fact.byte_displacement == -0x20;
    })) << "The durable query index must reconstruct the same field-sensitive pointer target.";
    const auto decoded_escapes = semantic_service->query_escape_facts(**decoded_model, std::nullopt,
                                                                       stack_base_index);
    ASSERT_TRUE(decoded_escapes) << decoded_escapes.error().message;
    EXPECT_EQ(decoded_escapes->rows, escaped_regions->rows)
        << "Snapshot reload must preserve escape rows under bounded page storage.";
    const auto schema_v28 = recode::services::class_recovery::tests::schema_v28_snapshot_from_v29(*encoded_model);
    ASSERT_TRUE(schema_v28);
    const auto decoded_v28 = semantic_service->decode_snapshot(*schema_v28);
    ASSERT_TRUE(decoded_v28) << decoded_v28.error().message;
    const auto legacy_targets = semantic_service->query_points_to_facts(**decoded_v28, stack_base_index);
    ASSERT_TRUE(legacy_targets) << legacy_targets.error().message;
    EXPECT_TRUE(std::ranges::any_of(legacy_targets->rows, [&](const auto& fact) {
        return fact.region_id == publisher_frame_target->region_id && !fact.byte_displacement;
    })) << "Schema v28 did not store region coordinates; migration must leave the offset explicitly unknown.";

    const auto global_slot_view = semantic_service->get_group(model, pointer_slot_write_field->owner_group);
    ASSERT_TRUE(global_slot_view) << global_slot_view.error().message;
    EXPECT_EQ(global_slot_view->abstract_region, global_slot_region);
    EXPECT_GT(global_slot_view->points_to_facts.total_count, 0U)
        << "Object-group queries expose region-level pointer-flow evidence beside the slot's own fields.";

    EXPECT_EQ(spill_field->byte_offset, -0x18);
    EXPECT_EQ(object_field->byte_offset, 0x20);
    EXPECT_NE(spill_field->owner_group, object_field->owner_group)
        << "A receiver pointer saved to a local stack slot does not make that slot a field of the receiver.";
    ASSERT_LT(spill_field->owner_group, model.object_groups.size());
    ASSERT_LT(object_field->owner_group, model.object_groups.size());
    ASSERT_TRUE(model.object_groups[spill_field->owner_group].origin);
    EXPECT_EQ(model.object_groups[spill_field->owner_group].origin->kind, SemanticObjectOriginKind::stack_frame);
    EXPECT_FALSE(model.object_groups[object_field->owner_group].origin &&
                 model.object_groups[object_field->owner_group].origin->kind == SemanticObjectOriginKind::stack_frame)
        << "The receiver's pointee remains a separate object view with unknown allocation origin.";

    const auto escaped_route = global_dfg->forward_slice(
        {inputs[1].function.key, stack_base->id, false, publisher_graph.graph_version});
    EXPECT_TRUE(escaped_route.incomplete)
        << "Independent global-memory accesses have no proven execution order, even though their may-flow route is "
           "retained.";
    EXPECT_EQ(escaped_route.incomplete_reason, "global_memory_order_unknown");
    EXPECT_TRUE(std::ranges::any_of(escaped_route.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == inputs[2].function.key && node.id == reader_pointer->id && !node.is_operation;
    })) << "The published stack address must flow through the shared global-memory vertex into the second function.";
    EXPECT_TRUE(std::ranges::any_of(escaped_route.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function == inputs[2].function.key && node.id == reader_field_load->id && node.is_operation;
    })) << "The escaped address route must continue into the consumer's actual +8 LOAD.";
    EXPECT_TRUE(std::ranges::any_of(escaped_route.edges, [](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::global_memory_content &&
               edge.certainty != GlobalDfgProofState::must;
    })) << "The route must expose a non-must cross-function global-memory content transition explicitly.";

    const auto* first_slot_address = value_at(reuse_graph, GlobalDfgValueKind::operation_output,
                                              storage("unique", reuse_entry + 0x100U, 8U));
    ASSERT_NE(first_slot_address, nullptr);
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {inputs[0].function.key, first_slot_address->id, false, reuse_graph.graph_version},
        {inputs[1].function.key, stack_base->id, false, publisher_graph.graph_version},
        {inputs[3].function.key, reloaded_receiver->id, false, spill_graph.graph_version},
    };
    report_functions[0].source_oracle =
        "void reuse_stack_slot(void) {\n"
        "    unsigned long long first = 1;\n"
        "    opaque_call();\n"
        "    unsigned long long second = 2;\n"
        "    (void)second;\n"
        "}";
    report_functions[1].source_oracle =
        "struct LocalRecord { unsigned long long escaped_field; };\n"
        "LocalRecord *shared_local;\n"
        "void publish_stack_address(void) {\n"
        "    LocalRecord local; local.escaped_field = 0x1234;\n"
        "    shared_local = &local;\n"
        "}";
    report_functions[2].source_oracle =
        "// The later machine-level observation may use a dangling pointer; it is not a lifetime-validity claim.\n"
        "unsigned long long consume_escaped_local(void) {\n"
        "    return shared_local->escaped_field;\n"
        "}";
    report_functions[3].source_oracle =
        "struct Receiver { unsigned int field_0x20; };\n"
        "unsigned int receiver_method(Receiver *self) {\n"
        "    Receiver *saved = self;\n"
        "    return saved->field_0x20;\n"
        "}";
    verify_semantic_reports(
        *global_dfg, "S1_15StackEscapePointerSlotReuse",
        "An RSP-relative slot is reused after an unknown-effect call, a local object's address is published through "
        "global memory and later observed by a second function, and a spilled receiver remains separate from its +0x20 "
        "object field. The stack-address route demonstrates provenance only; it does not claim the local remains alive "
        "after its publisher returns. The graphs omit RBP and retain exact frame and cross-function routes.",
        report_functions, model,
        {"The first and later accesses use the same exact entry-RSP-relative slot at -0x20.",
         "The unresolved direct call creates a possible lifetime boundary, and the later access is kept in a separate "
         "stack-object view with an explicit lifetime frontier.",
         "The publisher stores the exact local stack base in an absolute global pointer slot; forward traversal reaches "
         "the reader's loaded pointer and +0x08 field access.",
         "The receiver spill at -0x18 has a stack-frame origin while the receiver's +0x20 field is a separate object "
         "view.",
         "Frame-pointer omission is visible in the raw P-code: no operation reads or writes RBP."},
        {"The reader may retain the publisher activation as the escaped pointer's stack origin when the value-flow "
         "evidence supports that interpretation; returning or storing a stack address does not make it a heap object.",
         "The reader's machine-level LOAD demonstrates where the escaped value flows, not that the local object remains "
         "alive after the publisher returns."},
        {"Equal RSP-relative coordinates before and after an unknown-effect boundary are one uninterrupted object "
         "lifetime.",
         "The global pointer slot itself is the stack object or has the stack object's +0x08 field.",
         "The receiver spill at -0x18 is a field of the object reached through RCX.",
         "An RSP-only fixture contains an RBP-based address or stack-field coordinate."},
        {}, traversal_origins,
        {"Backward and forward slices from the reused slot, escaped local base, and reloaded receiver show stack "
         "address formation, the lifetime boundary, the global-memory pointer transfer, and the receiver spill-to-field "
         "route without merging the stack slot into the pointee."});

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.possible_lifetime_boundary_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "The aggregate span must report that a possible lifetime boundary was analyzed.";
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.abstract_region_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "The build span records how many distinct conservative memory regions were interned.";
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.points_to_coordinate_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "Aggregate telemetry distinguishes byte-addressed pointer facts from region-only targets.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return (span.name == "class_recovery.query_points_to_facts" ||
                span.name == "class_recovery.query_escape_facts") && span.outcome == "ok";
    })) << "Both public PointsTo and Escape queries are observable service boundaries.";
}

/// Verifies recursive stack-frame summaries never turn relative coordinates into a must-alias proof.
/// Direct self recursion and a mutual-recursion SCC must be detected, while an acyclic frame retains exact alias
/// and disjointness results. The paired report shows all four machine graphs and the query-time alias outcomes.
TEST(ClassRecoveryLifetimeIntegration, RecursiveStackFramesKeepAliasCertaintyOpen) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t self_entry = 0xA21400U;
    constexpr std::uint64_t mutual_a_entry = 0xA21500U;
    constexpr std::uint64_t mutual_b_entry = 0xA21600U;
    constexpr std::uint64_t acyclic_entry = 0xA21700U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto effects = stack_effects(profile);
    std::vector<GlobalDfgFunctionInput> inputs{
        recursive_stack_alias_fixture(self_entry, "self_recursive_stack", self_entry, profile, effects),
        recursive_stack_alias_fixture(mutual_a_entry, "mutual_stack_A", mutual_b_entry, profile, effects),
        recursive_stack_alias_fixture(mutual_b_entry, "mutual_stack_B", mutual_a_entry, profile, effects),
        recursive_stack_alias_fixture(acyclic_entry, "acyclic_stack", std::nullopt, profile, effects),
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    for (std::size_t index = 0U; index < graph_batch->size(); ++index) {
        ASSERT_TRUE((*graph_batch)[index]);
        EXPECT_EQ((*graph_batch)[index]->memory_accesses.size(), 3U)
            << "Every fixture must expose two reads from one slot and one read from its adjacent slot.";
    }
    ASSERT_EQ((*graph_batch)[0]->call_boundaries.size(), 1U);
    EXPECT_EQ((*graph_batch)[0]->call_boundaries.front().direct_target,
              std::optional<std::uint64_t>{self_entry});
    ASSERT_EQ((*graph_batch)[1]->call_boundaries.size(), 1U);
    EXPECT_EQ((*graph_batch)[1]->call_boundaries.front().direct_target,
              std::optional<std::uint64_t>{mutual_b_entry});
    ASSERT_EQ((*graph_batch)[2]->call_boundaries.size(), 1U);
    EXPECT_EQ((*graph_batch)[2]->call_boundaries.front().direct_target,
              std::optional<std::uint64_t>{mutual_a_entry});
    EXPECT_TRUE((*graph_batch)[3]->call_boundaries.empty());

    const auto model_result = semantic_service->build(*global_dfg, "recursive-stack-alias-certainty-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Resolves one exact machine LOAD address to the field-row handle used by the public alias query.
    /// @param fixture_index Index of the function in the ordered fixture and graph batches.
    /// @param instruction_offset Exact instruction address containing the one-operation LOAD.
    /// @return Field-row index, or no value if graph or semantic construction omitted that access.
    const auto field_index_for = [&](std::size_t fixture_index,
                                     std::uint64_t instruction_offset) -> std::optional<std::uint32_t> {
        const auto& graph = *(*graph_batch)[fixture_index];
        const auto operation_record = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& item) {
            return item.instruction_address.offset == instruction_offset &&
                   item.low_pcode.opcode == PcodeOpcode::load;
        });
        if (operation_record == graph.operations.end())
            return std::nullopt;
        const auto function = std::ranges::find(model.functions, inputs[fixture_index].function.key,
                                                &SemanticFunctionManifest::function);
        if (function == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
            return item.kind == SemanticNodeKind::operation && item.function_index == function_index &&
                   item.local_id == operation_record->id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        const auto occurrence_index = static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
        const auto field = std::ranges::find(model.fields, occurrence_index,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(field - model.fields.begin());
    };
    const auto self_first = field_index_for(0U, self_entry + 2U);
    const auto self_second = field_index_for(0U, self_entry + 4U);
    const auto self_adjacent = field_index_for(0U, self_entry + 6U);
    const auto acyclic_first = field_index_for(3U, acyclic_entry + 2U);
    const auto acyclic_second = field_index_for(3U, acyclic_entry + 4U);
    const auto acyclic_adjacent = field_index_for(3U, acyclic_entry + 6U);
    ASSERT_TRUE(self_first);
    ASSERT_TRUE(self_second);
    ASSERT_TRUE(self_adjacent);
    ASSERT_TRUE(acyclic_first);
    ASSERT_TRUE(acyclic_second);
    ASSERT_TRUE(acyclic_adjacent);
    ASSERT_EQ(model.fields[*self_first].owner_group, model.fields[*self_second].owner_group);
    ASSERT_EQ(model.fields[*self_first].owner_group, model.fields[*self_adjacent].owner_group);
    ASSERT_EQ(model.fields[*acyclic_first].owner_group, model.fields[*acyclic_second].owner_group);
    ASSERT_EQ(model.fields[*acyclic_first].owner_group, model.fields[*acyclic_adjacent].owner_group);

    const auto recursive_same_slot = semantic_service->query_memory_alias(model, *self_first, *self_second);
    ASSERT_TRUE(recursive_same_slot) << recursive_same_slot.error().message;
    EXPECT_EQ(recursive_same_slot->kind, SemanticMemoryAliasKind::may_alias);
    EXPECT_FALSE(recursive_same_slot->complete);
    EXPECT_FALSE(recursive_same_slot->overlap_bits);
    EXPECT_EQ(recursive_same_slot->reason, "recursive_stack_activation_identity_unknown");
    const auto recursive_different_slots = semantic_service->query_memory_alias(model, *self_first, *self_adjacent);
    ASSERT_TRUE(recursive_different_slots) << recursive_different_slots.error().message;
    EXPECT_EQ(recursive_different_slots->kind, SemanticMemoryAliasKind::may_alias)
        << "Different offsets in separate recursive activations can overlap when frame bases differ.";
    EXPECT_FALSE(recursive_different_slots->complete);

    const auto acyclic_same_slot = semantic_service->query_memory_alias(model, *acyclic_first, *acyclic_second);
    ASSERT_TRUE(acyclic_same_slot) << acyclic_same_slot.error().message;
    EXPECT_EQ(acyclic_same_slot->kind, SemanticMemoryAliasKind::must_alias);
    EXPECT_TRUE(acyclic_same_slot->complete);
    const auto acyclic_different_slots = semantic_service->query_memory_alias(model, *acyclic_first, *acyclic_adjacent);
    ASSERT_TRUE(acyclic_different_slots) << acyclic_different_slots.error().message;
    EXPECT_EQ(acyclic_different_slots->kind, SemanticMemoryAliasKind::no_alias);
    EXPECT_TRUE(acyclic_different_slots->complete);

    /// Finds the stack view scoped to one machine function and validates that the recursive SCC marker is durable.
    /// @param fixture_index Index of the corresponding input in the model manifest.
    /// @return Candidate stack-frame group, or no value when no stack origin was recovered.
    const auto stack_view_for = [&](std::size_t fixture_index) -> std::optional<SemanticObjectGroup> {
        const auto function = std::ranges::find(model.functions, inputs[fixture_index].function.key,
                                                &SemanticFunctionManifest::function);
        if (function == model.functions.end())
            return std::nullopt;
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        for (std::size_t group_index = 0U; group_index < model.object_groups.size(); ++group_index) {
            const auto group = model.object_groups.get(group_index);
            if (group.origin && group.origin->kind == SemanticObjectOriginKind::stack_frame &&
                group.origin->function_scope == function_index)
                return group;
        }
        return std::nullopt;
    };
    for (std::size_t recursive_index = 0U; recursive_index < 3U; ++recursive_index) {
        const auto view = stack_view_for(recursive_index);
        ASSERT_TRUE(view) << inputs[recursive_index].function.name;
        EXPECT_TRUE(view->stack_activation_ambiguous) << inputs[recursive_index].function.name;
        EXPECT_TRUE(view->incomplete) << inputs[recursive_index].function.name;
    }
    const auto acyclic_view = stack_view_for(3U);
    ASSERT_TRUE(acyclic_view);
    EXPECT_FALSE(acyclic_view->stack_activation_ambiguous);
    const auto stack_overlay = semantic_service->create_memory_region_overlay(
        model, *global_dfg, "recursive-stack-overlay-activation-check-v1");
    ASSERT_TRUE(stack_overlay) << (stack_overlay ? "" : stack_overlay.error().message);
    EXPECT_EQ((*stack_overlay)->stack_frame_binding_count, 12U)
        << "All four fixtures have three exact accesses whose coordinates remain scoped to their own root frame.";
    EXPECT_EQ((*stack_overlay)->stack_frame_binding_omitted_count, 0U);
    for (std::size_t fixture_index = 0U; fixture_index < inputs.size(); ++fixture_index) {
        const auto matching_rows = std::ranges::count_if(
            (*stack_overlay)->ranges_by_access, [&](const auto& row) {
                return row.first.function == inputs[fixture_index].function.key;
            });
        EXPECT_EQ(matching_rows, 3U) << inputs[fixture_index].function.name;
        EXPECT_TRUE(std::ranges::all_of(
            (*stack_overlay)->ranges_by_access, [&](const auto& row) {
                return row.first.function != inputs[fixture_index].function.key ||
                       row.second.activation_owner == inputs[fixture_index].function.key;
            })) << "Every stack row is tied to its exact owner, including recursive functions.";
    }
    const auto recursive_group_view = semantic_service->get_group(
        model, model.fields[*self_first].owner_group);
    ASSERT_TRUE(recursive_group_view) << recursive_group_view.error().message;
    EXPECT_TRUE(recursive_group_view->stack_activation_ambiguous)
        << "Public object-group queries must expose the same activation caveat as the durable model row.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "recursive_stack_activation_identity_unknown" &&
               frontier.object_group == model.fields[*self_first].owner_group;
    }));

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto decoded = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_LT(model.fields[*self_first].owner_group, (*decoded)->object_groups.size());
    EXPECT_TRUE((*decoded)->object_groups[model.fields[*self_first].owner_group].stack_activation_ambiguous);
    const auto decoded_alias = semantic_service->query_memory_alias(
        **decoded, *self_first, *self_second);
    ASSERT_TRUE(decoded_alias) << decoded_alias.error().message;
    EXPECT_EQ(decoded_alias->kind, SemanticMemoryAliasKind::may_alias);
    EXPECT_EQ(decoded_alias->reason, "recursive_stack_activation_identity_unknown");

    const auto captured_lifetime_spans = spans.spans();
    const auto recursive_span = std::ranges::find(
        captured_lifetime_spans, "class_recovery.classify_recursive_stack_activations",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(recursive_span, captured_lifetime_spans.end());
    EXPECT_TRUE(std::ranges::any_of(recursive_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.recursive_call_component_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    })) << "The iterative SCC pass must distinguish self recursion from one two-function component.";
    EXPECT_TRUE(std::ranges::any_of(captured_lifetime_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_memory_alias" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_alias_recursive_stack_activation" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    })) << "The public alias-query span must report when recursion prevented an exact answer.";
    EXPECT_TRUE(std::ranges::any_of(captured_lifetime_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.create_memory_region_overlay" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_overlay.stack_binding_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 12;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_overlay.stack_candidate_field_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 12;
               });
    })) << "Overlay telemetry reports exact owner-bound rows for recursive and acyclic frame layouts.";

    // The SCC rows and call adjacency must end at separate last-consumer boundaries before local CFG epoch work.
    const auto recursive_staging_release = std::ranges::find(
        captured_lifetime_spans, "class_recovery.release_consumed_recursive_component_staging",
        &telemetry::CapturedSpanRecord::name);
    const auto adjacency_release = std::ranges::find(
        captured_lifetime_spans, "class_recovery.release_consumed_lifetime_call_adjacency",
        &telemetry::CapturedSpanRecord::name);
    const auto address_root_release = std::ranges::find(
        captured_lifetime_spans, "class_recovery.release_consumed_interprocedural_address_roots",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(recursive_staging_release, captured_lifetime_spans.end());
    ASSERT_NE(adjacency_release, captured_lifetime_spans.end());
    ASSERT_NE(address_root_release, captured_lifetime_spans.end());
    EXPECT_LT(std::ranges::distance(captured_lifetime_spans.begin(), recursive_staging_release),
              std::ranges::distance(captured_lifetime_spans.begin(), adjacency_release));
    EXPECT_LT(std::ranges::distance(captured_lifetime_spans.begin(), adjacency_release),
              std::ranges::distance(captured_lifetime_spans.begin(), address_root_release));
    /// Reads one signed integer attribute from a captured span to verify the release contract.
    /// @param record Immutable captured span whose lifecycle metric is inspected.
    /// @param key Exact bounded attribute name emitted by the corresponding staging-release span.
    /// @return The integer value, or no value when the attribute is absent or has a different telemetry type.
    const auto integer_span_attribute = [](const telemetry::CapturedSpanRecord& record,
                                           std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(record.attributes, key, &telemetry::Field::key);
        if (attribute == record.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    ASSERT_EQ(integer_span_attribute(*recursive_staging_release,
                                     "class_recovery.recursive_component_staging_release.visited_function_count"),
              4);
    ASSERT_EQ(integer_span_attribute(*recursive_staging_release,
                                     "class_recovery.recursive_component_staging_release.finish_order_function_count"),
              4);
    ASSERT_GT(integer_span_attribute(*recursive_staging_release,
                                     "class_recovery.recursive_component_staging_release.estimated_capacity_bytes"),
              0);
    EXPECT_EQ(integer_span_attribute(*recursive_staging_release,
                                     "class_recovery.recursive_component_staging_release.remaining_row_count"),
              0);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.function_slot_count"),
              4);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.forward_edge_count"),
              3);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.reverse_edge_count"),
              3);
    ASSERT_GT(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.estimated_capacity_bytes"),
              0);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.drained_worklist_entry_count"),
              0);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.remaining_function_slot_count"),
              0);
    EXPECT_EQ(integer_span_attribute(*adjacency_release,
                                     "class_recovery.lifetime_call_adjacency_release.remaining_worklist_entry_count"),
              0);
    const auto captured_lifetime_logs = logs.logs();
    EXPECT_TRUE(std::ranges::any_of(captured_lifetime_logs, [](const telemetry::CapturedDiagnosticLog& record) {
        return record.component == "class_recovery" &&
               record.message == "Released recursive component traversal staging" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "remaining_row_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 0;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(captured_lifetime_logs, [](const telemetry::CapturedDiagnosticLog& record) {
        return record.component == "class_recovery" &&
               record.message == "Released lifetime call-effect adjacency" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "forward_edge_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 3;
               }) &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "remaining_function_slot_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 0;
               });
    }));

    const auto graph = std::ranges::find_if(captured_lifetime_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    });
    ASSERT_NE(graph, captured_lifetime_spans.end());
    EXPECT_TRUE(std::ranges::any_of(graph->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.recursive_stack_view_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) >= 3;
    }));

    const auto alias_kind_name = [](SemanticMemoryAliasKind kind) -> std::string_view {
        switch (kind) {
            case SemanticMemoryAliasKind::no_alias: return "no_alias";
            case SemanticMemoryAliasKind::must_alias: return "must_alias";
            case SemanticMemoryAliasKind::must_overlap: return "must_overlap";
            case SemanticMemoryAliasKind::may_alias: return "may_alias";
            case SemanticMemoryAliasKind::unknown: return "unknown";
        }
        return "unknown";
    };
    const std::string alias_report = std::format(
        "\n## Stack alias query outcomes\n\n"
        "These results come from the public alias query over field rows in this persisted model. Recursive frame "
        "coordinates remain useful layout evidence, but are not dynamic activation identities.\n\n"
        "| Comparison | Result | Complete | Reason |\n|---|---|---|---|\n"
        "| self-recursive: same slot before/after recursive call | {} | {} | `{}` |\n"
        "| self-recursive: slot versus adjacent slot | {} | {} | `{}` |\n"
        "| acyclic: same slot across reads | {} | {} | `{}` |\n"
        "| acyclic: slot versus adjacent slot | {} | {} | `{}` |\n"
        "\n## Local stack overlay boundary\n\n"
        "The Global DFG memory overlay contains **{}** exact stack-frame access rows and omits **{}** eligible rows "
        "at its 65,536-row cap. Each row retains its owning function, including the self-recursive and mutually "
        "recursive fixtures. A root query may use its owner's coordinate; that static frame offset does not identify "
        "a deeper runtime activation, and the alias queries remain conservative.\n",
        alias_kind_name(recursive_same_slot->kind), recursive_same_slot->complete ? "yes" : "no",
        recursive_same_slot->reason, alias_kind_name(recursive_different_slots->kind),
        recursive_different_slots->complete ? "yes" : "no", recursive_different_slots->reason,
        alias_kind_name(acyclic_same_slot->kind), acyclic_same_slot->complete ? "yes" : "no",
        acyclic_same_slot->reason, alias_kind_name(acyclic_different_slots->kind),
        acyclic_different_slots->complete ? "yes" : "no", acyclic_different_slots->reason,
        (*stack_overlay)->stack_frame_binding_count, (*stack_overlay)->stack_frame_binding_omitted_count);
    std::vector<SemanticReportFunction> report_functions;
    const std::array<std::string, 4> sketches{
        "struct Frame { unsigned long long slot; unsigned long long adjacent; };\n"
        "void self_recursive_stack(void) { Frame local; observe(local.slot); self_recursive_stack(); "
        "observe(local.slot); observe(local.adjacent); }",
        "struct FrameA { unsigned long long slot; unsigned long long adjacent; };\n"
        "void mutual_stack_A(void); void mutual_stack_B(void);\n"
        "void mutual_stack_A(void) { FrameA local; observe(local.slot); mutual_stack_B(); "
        "observe(local.slot); observe(local.adjacent); }",
        "struct FrameB { unsigned long long slot; unsigned long long adjacent; };\n"
        "void mutual_stack_A(void); void mutual_stack_B(void);\n"
        "void mutual_stack_B(void) { FrameB local; observe(local.slot); mutual_stack_A(); "
        "observe(local.slot); observe(local.adjacent); }",
        "struct Frame { unsigned long long slot; unsigned long long adjacent; };\n"
        "void acyclic_stack(void) { Frame local; observe(local.slot); observe(local.slot); "
        "observe(local.adjacent); }",
    };
    for (std::size_t index = 0U; index < inputs.size(); ++index)
        report_functions.push_back(SemanticReportFunction{inputs[index], (*graph_batch)[index], sketches[index]});
    verify_semantic_reports(
        *global_dfg, "RecursiveStackFramesKeepAliasCertaintyOpen",
        "A self-recursive function and a mutually recursive pair each access function-relative stack slots. The same "
        "static offset and distinct offsets across recursive activations cannot prove must-alias or no-alias because "
        "the dynamic stack-frame bases are not identified. An acyclic control retains exact results.",
        report_functions, model,
        {"The call-graph SCC analysis marks self and mutual recursion without host-stack recursion.",
         "Recursive stack views retain their field evidence and an explicit activation-identity frontier.",
         "The acyclic frame still proves equal-slot alias and adjacent-slot disjointness."},
        {"Recursive field-relative offsets remain queryable and can support layout analysis."},
        {"Recursive activation-relative coordinates prove must_alias across invocations.",
         "Different relative offsets in distinct recursive activations prove no_alias.",
         "The ambiguity marker is applied to acyclic stack frames."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, false, alias_report);
}

/// Prevents a recursive callee's same-offset local STORE from becoming the root activation's current stack value.
/// Global DFG translates the root-owned physical address through the exact recursive call stack transform, while
/// keeping the recursive memory-history frontier explicit instead of treating a child-relative coordinate as proof.
TEST(ClassRecoveryStackMemoryIntegration, RecursiveStackStoreDoesNotCrossActivationBoundary) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0xA21800U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto input = recursive_stack_memory_activation_fixture(entry, profile, stack_effects(profile));

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = **graph_result;
    ASSERT_EQ(graph.call_boundaries.size(), 1U);
    EXPECT_EQ(graph.call_boundaries.front().direct_target, std::optional<std::uint64_t>{entry});
    ASSERT_EQ(graph.memory_accesses.size(), 3U)
        << "The function has one entry-depth STORE, one recursive LOAD, and one base-case STORE.";

    const auto model_result = semantic_service->build(*global_dfg, "recursive-stack-activation-memory-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto exported_overlay = semantic_service->create_memory_region_overlay(
        model, *global_dfg, "recursive-stack-activation-memory-export-v1");
    ASSERT_TRUE(exported_overlay) << exported_overlay.error().message;
    const auto recursive_load = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 8U &&
               operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(recursive_load, graph.operations.end());
    const auto recursive_load_access = std::ranges::find_if(
        graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.operation == recursive_load->id;
        });
    ASSERT_NE(recursive_load_access, graph.memory_accesses.end());
    const GlobalDfgMemoryAccessRef recursive_load_ref{
        input.function.key, graph.graph_version, recursive_load_access->id};
    const auto exported_range = (*exported_overlay)->ranges_by_access.find(recursive_load_ref);
    ASSERT_NE(exported_range, (*exported_overlay)->ranges_by_access.end())
        << "Class Recovery should export a root-activation frame coordinate with its owner attached.";
    ASSERT_EQ(exported_range->second.activation_owner,
              std::optional<recode::core::FunctionKey>{input.function.key});
    ASSERT_TRUE(exported_range->second.complete_single_target);
    EXPECT_EQ(exported_range->second.certainty, GlobalDfgProofState::must);

    const auto frame_slot = storage("unique", entry + 0x100U, 8U);

    GlobalDfgLocation query{storage("unique", entry + 0x300U, 8U), true, AddressSpaceId{"ram"}, frame_slot, 0};
    query.semantic_memory_range = exported_range->second;
    GlobalDfgQueryPolicy query_policy;
    query_policy.expected_graph_version = graph.graph_version;
    query_policy.expected_target_snapshot_version = model.target_snapshot_version;
    query_policy.memory_region_overlay = *exported_overlay;
    query_policy.maximum_call_depth = 4U;
    const auto memory_result = global_dfg->resolve_value_at(
        graph.function, GlobalDfgProgramPoint{recursive_load->id, GlobalDfgPointPosition::before,
                                             graph.graph_version},
        query, query_policy);
    ASSERT_TRUE(memory_result) << memory_result.error().message;
    const auto recursive_call = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 7U &&
               operation.low_pcode.opcode == PcodeOpcode::call;
    });
    ASSERT_NE(recursive_call, graph.operations.end());
    const auto root_store = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
        return operation.instruction_address.offset == entry + 2U &&
               operation.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_NE(root_store, graph.operations.end());
    const auto root_pre_call_result = global_dfg->resolve_value_at(
        graph.function, GlobalDfgProgramPoint{recursive_call->id, GlobalDfgPointPosition::before,
                                             graph.graph_version},
        query, query_policy);
    ASSERT_TRUE(root_pre_call_result) << root_pre_call_result.error().message;
    const auto root_store_candidate = std::ranges::find_if(
        root_pre_call_result->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& source) {
                return source.function == input.function.key && source.is_operation && source.id == root_store->id;
            });
        });
    ASSERT_NE(root_store_candidate, root_pre_call_result->alternatives.end())
        << "The exported stack coordinate must resolve the root activation's earlier STORE before recursion.";
    EXPECT_FALSE(root_pre_call_result->has_unresolved_remainder)
        << "A root-local query before the recursive CALL must not inherit the nested activation frontier.";
    EXPECT_TRUE(memory_result->has_unresolved_remainder)
        << "An exact physical stack translation does not prove the complete recursive memory history.";
    EXPECT_FALSE(std::ranges::any_of(memory_result->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x22U &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "The recursive base-case STORE must not become a MUST value for the caller's frame slot.";

    const auto captured_spans = spans.spans();
    const auto has_int_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key, std::int64_t expected) {
        return std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == key && std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == expected;
        });
    };
    const auto has_string_attribute = [](const telemetry::CapturedSpanRecord& span,
                                         std::string_view key, std::string_view expected) {
        return std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == key && std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == expected;
        });
    };
    std::string activation_span_diagnostics;
    for (const auto& span : captured_spans) {
        if (span.name.find("stack_activation") == std::string::npos)
            continue;
        activation_span_diagnostics += std::format("{} outcome={}; ", span.name, span.outcome);
        for (const auto& attribute : span.attributes)
            activation_span_diagnostics += std::format("{}={}, ", attribute.key, std::visit([](const auto& value) {
                return std::format("{}", value);
            }, attribute.value));
    }
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.stack_activation_binding" &&
               has_string_attribute(span, "recode.result", "exact") &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.caller_address_offset", -0x20) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.caller_stack_delta", -0x40) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.target_address_offset", 0x28) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.path_depth", 1);
    })) << "The exact binding must translate root entry-SP-0x20 to child entry-SP+0x28 "
          "after the caller's 0x40-byte frame allocation and the 8-byte return address. Observed spans: "
       << activation_span_diagnostics;

    const std::string source_oracle =
        "struct Frame { unsigned long long slot; };\n"
        "unsigned long long recursive_frame(unsigned long long depth) {\n"
        "    Frame local; local.slot = depth;\n"
        "    if (depth == 0) { local.slot = 0x22; return 0; }\n"
        "    recursive_frame(depth - 1);\n"
        "    (void)local.slot;\n"
        "    return 0;\n"
        "}";
    const std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{input, graph_result.value(), source_oracle}};
    const auto observed_value = std::ranges::find_if(memory_result->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x22U;
    });
    const auto root_after_call_candidate = std::ranges::find_if(
        memory_result->alternatives, [&](const GlobalDfgResolutionAlternative& alternative) {
            return std::ranges::any_of(alternative.provenance, [&](const GlobalDfgNodeRef& source) {
                return source.function == input.function.key && source.is_operation && source.id == root_store->id;
            });
        });
    const auto proof_name = [](GlobalDfgProofState certainty) {
        switch (certainty) {
        case GlobalDfgProofState::must: return "must";
        case GlobalDfgProofState::may: return "may";
        case GlobalDfgProofState::unknown: return "unknown";
        }
        return "unknown";
    };
    const auto base_case_constant = std::ranges::find_if(graph.values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::constant && value.storage == storage("const", 0x22U, 8U);
    });
    ASSERT_NE(base_case_constant, graph.values.end());
    const std::vector<GlobalDfgSliceOrigin> report_traversal_origins{
        GlobalDfgSliceOrigin{graph.function, base_case_constant->id, false, graph.graph_version}};
    const std::string query_report = std::format(
        "\n## Recursive stack activation query\n\n"
        "The production overlay exports **{}** recursive-frame rows with the function owner attached. A query before "
        "the recursive CALL remains in the root activation and resolves the earlier STORE with certainty **{}**. "
        "Across the recursive edge, Global DFG translates that same physical address from `entry RSP - 0x20` "
        "to `callee entry RSP + 0x28`: the caller's live RSP is `entry RSP - 0x40`, and CALL pushes an 8-byte "
        "return address. The post-call LOAD remains **{}** with reason `{}` because the bounded recursive memory "
        "history is still incomplete. The caller's earlier STORE is retained after the call: **{}** (certainty: "
        "**{}**). The base-case constant `0x22` is present as a candidate: **{}** (certainty: **{}**); it is "
        "never promoted to MUST for the root object.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "    root[\"Root activation<br/>object at entry RSP - 0x20\"] --> root_store[\"Root STORE<br/>incoming depth\"]\n"
        "    root_store --> root_candidate[\"Root pre-call candidate<br/>certainty: {}\"]\n"
        "    root --> caller_sp[\"At recursive CALL<br/>live RSP = entry - 0x40\"]\n"
        "    caller_sp --> recursive_call[\"CALL pushes 8-byte return address\"]\n"
        "    recursive_call --> child[\"Child entry RSP = root entry - 0x48\"]\n"
        "    child -->|\"same physical address: +0x28\"| child_query[\"Bound query address<br/>child entry RSP + 0x28\"]\n"
        "    child --> child_local[\"Child local slot<br/>child entry RSP - 0x20\"]\n"
        "    child_local -. \"different physical address\" .-> unknown[\"Recursive history remains partial<br/>must not merge frames\"]\n"
        "    child_query --> unknown\n"
        "    child_local --> base_store[\"Base-case STORE<br/>writes 0x22\"]\n"
        "    base_store -. \"not the root object\" .-> unknown\n"
        "```\n",
        std::ranges::count_if((*exported_overlay)->ranges_by_access, [&](const auto& row) {
            return row.first.function == input.function.key;
        }),
        root_store_candidate->certainty == GlobalDfgProofState::must ? "must"
            : root_store_candidate->certainty == GlobalDfgProofState::may ? "may" : "unknown",
        memory_result->has_unresolved_remainder ? "partial" : "complete",
        memory_result->incomplete_reason.empty() ? "none" : memory_result->incomplete_reason,
        root_after_call_candidate != memory_result->alternatives.end() ? "yes" : "no",
        root_after_call_candidate != memory_result->alternatives.end()
            ? proof_name(root_after_call_candidate->certainty) : "not available",
        observed_value != memory_result->alternatives.end() ? "yes" : "no",
        observed_value != memory_result->alternatives.end()
            ? proof_name(observed_value->certainty) : "not available",
        root_store_candidate->certainty == GlobalDfgProofState::must ? "must"
            : root_store_candidate->certainty == GlobalDfgProofState::may ? "may" : "unknown");
    verify_semantic_reports(
        *global_dfg, "RecursiveStackStoreDoesNotCrossActivationBoundary",
        "A recursive function stores its depth in an RSP-relative local, recurses with a decremented depth, and has "
        "a distinct base-case STORE. Class Recovery exports an exact root-frame coordinate with its owning function "
        "attached; Global DFG must translate the physical address into the child frame and retain Unknown for any "
        "recursive memory history that is not proven.",
        report_functions, model,
        {"Class Recovery exports a root-query stack coordinate while retaining its static activation owner.",
         "The exact root-local STORE resolves before recursion, while the post-call query remains an explicit Unknown frontier.",
         "Global DFG retains an explicit incomplete route at the deeper recursive activation.",
         "The recursive base-case constant is never a MUST value for the root activation."},
        {"The exported static frame coordinate uniquely identifies every recursive activation."},
        {"A function-relative stack offset is a unique runtime object across recursive activations.",
         "The base-case STORE value is MUST at the root LOAD."},
        {}, report_traversal_origins,
        {std::format("Root pre-call stack query: {} alternatives, root-store certainty `{}`, unresolved remainder {}; "
                     "post-call stack query: {} alternatives, incomplete reason `{}`; "
                     "no recursive base-case constant was promoted to MUST.",
                     root_pre_call_result->alternatives.size(),
                     root_store_candidate->certainty == GlobalDfgProofState::must ? "must"
                         : root_store_candidate->certainty == GlobalDfgProofState::may ? "may" : "unknown",
                     root_pre_call_result->has_unresolved_remainder ? "yes" : "no",
                     memory_result->alternatives.size(),
                     memory_result->incomplete_reason.empty() ? "none" : memory_result->incomplete_reason)},
        std::numeric_limits<std::size_t>::max(), {}, false, query_report, query_policy);
}

/// Verifies exact stack-address rebasing composes across multiple installed callees.
/// The root owns an object at entry-RSP-0x20, Relay calls Leaf from a second frame, and Leaf writes that exact
/// physical address through its translated entry-SP+0x60 coordinate. The query must retain the two-hop provenance.
TEST(ClassRecoveryStackMemoryIntegration, StackActivationBindingComposesAcrossTwoCalls) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t root_entry = 0xA21900U;
    constexpr std::uint64_t relay_entry = 0xA21A00U;
    constexpr std::uint64_t leaf_entry = 0xA21B00U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    const auto effects = stack_effects(profile);
    const auto stack_pointer = storage("register", 0x20U, 8U);
    const auto root_slot = storage("unique", root_entry + 0x100U, 8U);
    const auto root_observed = storage("unique", root_entry + 0x108U, 8U);
    const auto leaf_slot = storage("unique", leaf_entry + 0x100U, 8U);

    auto root = function_input("stack_activation_root", "ram", root_entry, {
        one_operation_instruction("stack_activation_root", "ram", root_entry,
            operation(PcodeOpcode::int_sub, stack_pointer,
                      {stack_pointer, storage("const", 0x40U, 8U)})),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 1U,
            operation(PcodeOpcode::int_add, root_slot,
                      {stack_pointer, storage("const", 0x20U, 8U)})),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), root_slot, storage("const", 0x11U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 3U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, relay_entry}, std::nullopt, true, false}),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 4U,
            operation(PcodeOpcode::load, root_observed,
                      {storage("const", 1U, 8U), root_slot}, memory_space("ram"))),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 5U,
            operation(PcodeOpcode::int_add, stack_pointer,
                      {stack_pointer, storage("const", 0x40U, 8U)})),
        one_operation_instruction("stack_activation_root", "ram", root_entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    root.calling_convention_profile = profile;

    auto relay = function_input("stack_activation_relay", "ram", relay_entry, {
        one_operation_instruction("stack_activation_relay", "ram", relay_entry,
            operation(PcodeOpcode::int_sub, stack_pointer,
                      {stack_pointer, storage("const", 0x30U, 8U)})),
        one_operation_instruction("stack_activation_relay", "ram", relay_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", leaf_entry, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, leaf_entry}, std::nullopt, true, false}),
        one_operation_instruction("stack_activation_relay", "ram", relay_entry + 2U,
            operation(PcodeOpcode::int_add, stack_pointer,
                      {stack_pointer, storage("const", 0x30U, 8U)})),
        one_operation_instruction("stack_activation_relay", "ram", relay_entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    relay.calling_convention_profile = profile;

    auto leaf = function_input("stack_activation_leaf", "ram", leaf_entry, {
        one_operation_instruction("stack_activation_leaf", "ram", leaf_entry,
            operation(PcodeOpcode::int_add, leaf_slot,
                      {stack_pointer, storage("const", 0x60U, 8U)})),
        one_operation_instruction("stack_activation_leaf", "ram", leaf_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), leaf_slot, storage("const", 0x33U, 8U)},
                      memory_space("ram"))),
        one_operation_instruction("stack_activation_leaf", "ram", leaf_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    }, effects);
    leaf.calling_convention_profile = profile;

    std::vector<GlobalDfgFunctionInput> inputs{root, relay, leaf};
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_batch = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), inputs.size());
    for (std::size_t index = 0U; index < graph_batch->size(); ++index)
        ASSERT_TRUE((*graph_batch)[index]) << inputs[index].function.name;
    ASSERT_EQ((*graph_batch)[0]->call_boundaries.size(), 1U);
    ASSERT_EQ((*graph_batch)[1]->call_boundaries.size(), 1U);
    EXPECT_TRUE((*graph_batch)[2]->call_boundaries.empty());

    const auto model_result = semantic_service->build(*global_dfg, "stack-activation-two-hop-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto overlay_result = semantic_service->create_memory_region_overlay(
        model, *global_dfg, "stack-activation-two-hop-overlay-v1");
    ASSERT_TRUE(overlay_result) << overlay_result.error().message;
    const auto& root_graph = *(*graph_batch)[0];
    const auto load = std::ranges::find_if(root_graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.instruction_address.offset == root_entry + 4U &&
               candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, root_graph.operations.end());
    const auto load_access = std::ranges::find_if(root_graph.memory_accesses, [&](const auto& access) {
        return !access.is_write && access.operation == load->id;
    });
    ASSERT_NE(load_access, root_graph.memory_accesses.end());
    const GlobalDfgMemoryAccessRef load_ref{root_graph.function, root_graph.graph_version, load_access->id};
    const auto root_range = (*overlay_result)->ranges_by_access.find(load_ref);
    ASSERT_NE(root_range, (*overlay_result)->ranges_by_access.end());
    ASSERT_EQ(root_range->second.activation_owner, std::optional<recode::core::FunctionKey>{root_graph.function});

    GlobalDfgLocation query{storage("unique", root_entry + 0x300U, 8U), true,
                            AddressSpaceId{"ram"}, root_slot, 0};
    query.semantic_memory_range = root_range->second;
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = root_graph.graph_version;
    policy.expected_target_snapshot_version = model.target_snapshot_version;
    policy.memory_region_overlay = *overlay_result;
    policy.maximum_call_depth = 6U;
    const auto resolved = global_dfg->resolve_value_at(
        root_graph.function,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, root_graph.graph_version}, query, policy);
    ASSERT_TRUE(resolved) << resolved.error().message;

    const auto has_int_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key, std::int64_t expected) {
        return std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == key && std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == expected;
        });
    };
    const auto has_bool_attribute = [](const telemetry::CapturedSpanRecord& span,
                                       std::string_view key, bool expected) {
        return std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == key && std::holds_alternative<bool>(attribute.value) &&
                   std::get<bool>(attribute.value) == expected;
        });
    };
    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.stack_activation_binding" &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.caller_address_offset", 0x28) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.caller_stack_delta", -0x30) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.target_address_offset", 0x60) &&
               has_int_attribute(span, "recode.global_dfg.stack_activation.path_depth", 2);
    })) << "The second binding must compose Relay entry+0x28 through Relay's -0x30 SP delta and the "
          "8-byte return address into Leaf entry+0x60.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.call_memory_base_binding" &&
               has_int_attribute(span, "recode.global_dfg.memory_base.call_depth", 3) &&
               has_bool_attribute(span,
                   "recode.global_dfg.memory_base.stack_activation_entry_coordinate_valid", true) &&
               has_bool_attribute(span, "recode.global_dfg.memory_base.entry_pointer_identity_preserved", true);
    })) << "The relay's stack prologue changes live RSP but must not invalidate the bound entry-SP coordinate.";
    std::string memory_binding_diagnostics;
    for (const auto& span : captured_spans) {
        if (span.name != "global_dfg.stack_activation_binding" &&
            span.name != "global_dfg.call_memory_base_binding")
            continue;
        memory_binding_diagnostics += std::format("{}: ", span.name);
        for (const auto& attribute : span.attributes)
            if (attribute.key.starts_with("recode.global_dfg.stack_activation.") ||
                attribute.key.starts_with("recode.global_dfg.memory_base."))
                memory_binding_diagnostics += std::format("{}={}, ", attribute.key, std::visit(
                    [](const auto& value) { return std::format("{}", value); }, attribute.value));
        memory_binding_diagnostics += "\n";
    }
    const auto leaf_value = std::ranges::find_if(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.constant_value == 0x33U;
    });
    EXPECT_NE(leaf_value, resolved->alternatives.end())
        << "The leaf STORE to the translated physical address should be represented as a candidate value. "
        << "Observed bindings:\n" << memory_binding_diagnostics;
    EXPECT_FALSE(resolved->has_unresolved_remainder)
        << "The closed root -> relay -> leaf route should have no unknown memory writer: "
        << resolved->incomplete_reason << "\nObserved bindings:\n" << memory_binding_diagnostics;
    if (leaf_value != resolved->alternatives.end())
        EXPECT_EQ(leaf_value->certainty, GlobalDfgProofState::must);

    const std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{inputs[0], (*graph_batch)[0],
            "void stack_activation_root(void) { unsigned long long local = 0x11; "
            "stack_activation_relay(); (void)local; }"},
        SemanticReportFunction{inputs[1], (*graph_batch)[1],
            "void stack_activation_relay(void) { stack_activation_leaf(); }"},
        SemanticReportFunction{inputs[2], (*graph_batch)[2],
            "void stack_activation_leaf(void) { *(unsigned long long *)(entry_rsp + 0x60) = 0x33; }"},
    };
    const std::string path_report = std::format(
        "\n## Two-hop stack activation translation\n\n"
        "The generated model's unresolved-frontier list above describes its conservative build-time memory evidence. "
        "This explicit point query supplies the exact root-owned coordinate and follows the pinned direct-call "
        "targets; it closes to a MUST value when the full two-hop memory route is proven.\n\n"
        "The root object is at `root entry RSP - 0x20`. Root's live RSP is `entry - 0x40`; its CALL pushes "
        "8 bytes, so Relay sees the same address at `entry RSP + 0x28`. Relay then moves its RSP down by `0x30`; "
        "its CALL pushes another 8 bytes, so Leaf sees the address at `entry RSP + 0x60`. The query returned "
        "constant `0x33` with certainty **{}**; unresolved remainder: **{}** (`{}`).\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "    root[\"Root object<br/>root entry RSP - 0x20\"] --> root_call[\"Root CALL<br/>live RSP -0x40; push 8\"]\n"
        "    root_call --> relay[\"Relay entry RSP +0x28\"]\n"
        "    relay --> relay_call[\"Relay CALL<br/>live RSP -0x30; push 8\"]\n"
        "    relay_call --> leaf[\"Leaf entry RSP +0x60\"]\n"
        "    leaf --> leaf_store[\"Leaf STORE<br/>constant 0x33\"]\n"
        "    leaf_store --> root_load[\"Root LOAD after Relay returns\"]\n"
        "```\n",
        leaf_value == resolved->alternatives.end() ? "not observed" :
            leaf_value->certainty == GlobalDfgProofState::must ? "must" :
            leaf_value->certainty == GlobalDfgProofState::may ? "may" : "unknown",
        resolved->has_unresolved_remainder ? "yes" : "no",
        resolved->incomplete_reason.empty() ? "none" : resolved->incomplete_reason);
    verify_semantic_reports(
        *global_dfg, "StackActivationBindingComposesAcrossTwoCalls",
        "A stack-owned object crosses two exact installed call frames. The root-to-relay and relay-to-leaf SP "
        "transforms must compose without merging either callee's local frame with the root object.",
        report_functions, model,
        {"The exact point query returns Leaf's constant `0x33` with MUST certainty and no unresolved remainder.",
         "The first call translates it to Relay entry `RSP + 0x28`.",
         "The second call translates it to Leaf entry `RSP + 0x60`.",
         "The root coordinate is not confused with a same-relative-offset local in either callee."},
        {},
        {"Equal numeric stack offsets in different dynamic activations identify one object."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, false, path_report, policy);
}

} // namespace recode::services::class_recovery::lifetime_integration_tests
