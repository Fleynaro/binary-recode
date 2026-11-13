// Module purpose: This standalone composed fixture exercises the Program Semantic Model as a whole-program client
// of isolated Global DFG graphs. It combines two independently discriminated object families, nested pointers,
// affine arrays, a fifth Win64 stack argument, packed XMM value flow, and bounded recursive calls, then emits
// semantic and raw-DFG reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.mega_tests;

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
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::mega_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Creates the Win64 stack and return facts used by the composed five-argument boundary.
/// @return Established effect profile with entry RSP and the hardware return-address width.
[[nodiscard]] GlobalDfgMachineEffectProfile mega_win64_effects() {
    GlobalDfgMachineEffectProfile profile;
    profile.id = "psm-mega-fixture-win64-v1";
    profile.stack_pointer = storage("register", 0x20U, 8U);
    profile.return_address_size = 8U;
    profile.convention_is_established = true;
    return profile;
}

/// Creates a shared object reader whose one static body is reached under distinct discriminator guards.
/// @param entry Function code address used for Low-P-code identities and unique temporaries.
/// @return A machine-only reader of direct, inline-subobject, nested-pointer, and indexed-array fields.
[[nodiscard]] GlobalDfgFunctionInput mega_shared_object_reader(std::uint64_t entry) {
    const std::string name{"psm_shared_object_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto nested_pointer_address = storage("unique", entry + 0x100U, 8U);
    const auto nested_pointer = storage("unique", entry + 0x108U, 8U);
    const auto nested_value_address = storage("unique", entry + 0x110U, 8U);
    const auto nested_value = storage("unique", entry + 0x118U, 4U);
    const auto array_base = storage("unique", entry + 0x120U, 8U);
    const auto scaled_index = storage("unique", entry + 0x128U, 8U);
    const auto element_address = storage("unique", entry + 0x130U, 8U);
    const auto element_value = storage("unique", entry + 0x138U, 4U);
    const auto direct_address = storage("unique", entry + 0x140U, 8U);
    const auto direct_value = storage("unique", entry + 0x148U, 8U);
    const auto embedded_base = storage("unique", entry + 0x150U, 8U);
    const auto embedded_value_address = storage("unique", entry + 0x158U, 8U);
    const auto embedded_value = storage("unique", entry + 0x160U, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, direct_address, {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::load, direct_value,
                      {storage("const", 1U, 8U), direct_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, nested_pointer_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, nested_pointer,
                      {storage("const", 1U, 8U), nested_pointer_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, nested_value_address,
                      {nested_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, nested_value,
                      {storage("const", 1U, 8U), nested_value_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, array_base,
                      {receiver, storage("const", 0x40U, 8U)}),
            operation(PcodeOpcode::int_mult, scaled_index,
                      {storage("register", 0x10U, 4U), storage("const", 4U, 8U)}),
            operation(PcodeOpcode::int_add, element_address, {array_base, scaled_index}),
            operation(PcodeOpcode::load, element_value,
                      {storage("const", 1U, 8U), element_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, embedded_base,
                      {receiver, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::int_add, embedded_value_address,
                      {embedded_base, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, embedded_value,
                      {storage("const", 1U, 8U), embedded_value_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {direct_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates an unchanged-argument relay between guarded callers and the shared field reader.
/// @param entry Function code address used for Low-P-code identities.
/// @param reader_entry Direct target address of the shared object reader.
/// @return Machine-only function that forwards its receiver through one exact ABI call boundary.
[[nodiscard]] GlobalDfgFunctionInput mega_shared_object_relay(std::uint64_t entry,
                                                               std::uint64_t reader_entry) {
    const std::string name{"psm_shared_object_relay"};
    const auto observed_receiver = storage("unique", entry + 0x100U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            // Keep RCX as an explicit body input; the following CALL forwards the ABI register unchanged.
            operation(PcodeOpcode::copy, observed_receiver, {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a relay that deliberately adjusts its receiver before forwarding it to the shared reader.
/// @param entry Function code address used for Low-P-code identities and unique temporaries.
/// @param reader_entry Direct target address of the shared object reader.
/// @return Machine-only function whose +0x10 pointer adjustment must stop outer-object guard projection.
[[nodiscard]] GlobalDfgFunctionInput mega_adjusted_object_relay(std::uint64_t entry,
                                                                 std::uint64_t reader_entry) {
    const std::string name{"psm_adjusted_object_relay"};
    const auto adjusted_receiver = storage("unique", entry + 0x100U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, adjusted_receiver,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {adjusted_receiver}),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates one guarded caller that invokes the shared reader only on a specific 32-bit discriminator value.
/// @param name Stable function identity used by the semantic report and context indexes.
/// @param entry Unique caller code address.
/// @param reader_entry Direct call target for the shared reader.
/// @param discriminator Exact unsigned fixture value compared with the object's field at +0x08; values one through
///        four select the Vehicle, Ped, Weapon, and Tool field layout respectively.
/// @return Three-block Low-P-code body: tag test, non-matching return, and guarded call plus subtype field access.
[[nodiscard]] GlobalDfgFunctionInput mega_guarded_reader_caller(
    std::string name, std::uint64_t entry, std::uint64_t reader_entry, std::uint32_t discriminator) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x110U, 1U);
    const auto field_address = storage("unique", entry + 0x118U, 8U);
    // The discriminator selects one exact family member layout; the fixture never feeds these names to analysis.
    const auto field_width = discriminator == 1U || discriminator == 3U ? 8U : 4U;
    const auto field_offset = discriminator == 1U ? 0x50U : discriminator == 2U ? 0x58U :
                              discriminator == 3U ? 0x20U : 0x24U;
    const auto field_value = storage("unique", entry + 0x120U, field_width);
    const auto transformed_value = storage("unique", entry + 0x128U, field_width);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, condition,
                      {tag, storage("const", discriminator, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), condition}),
        }, recode::services::global_dfg::tests::conditional_flow("ram", entry + 2U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)}),
            operation(PcodeOpcode::int_add, field_address, {receiver, storage("const", field_offset, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            // The Tool member is consumed as IEEE arithmetic; other subclass members retain integer semantics.
            discriminator == 4U
                ? operation(PcodeOpcode::float_add, transformed_value,
                            {field_value, storage("const", 0x3f800000U, 4U)})
                : operation(PcodeOpcode::int_add, transformed_value,
                            {field_value, storage("const", 1U, field_width)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates the common reader for a second type-discriminated family, separate from MegaEntity's pointer graph.
/// @param entry Function code address used for Low-P-code identities and unique temporaries.
/// @return Machine-only reader of the nested pointer path and common eight-byte device field.
[[nodiscard]] GlobalDfgFunctionInput mega_shared_device_reader(std::uint64_t entry) {
    const std::string name{"psm_shared_device_reader"};
    const auto nested_pointer_address = storage("unique", entry + 0x100U, 8U);
    const auto nested_pointer = storage("unique", entry + 0x108U, 8U);
    const auto nested_value_address = storage("unique", entry + 0x110U, 8U);
    const auto nested_value = storage("unique", entry + 0x118U, 4U);
    const auto field_address = storage("unique", entry + 0x120U, 8U);
    const auto field_value = storage("unique", entry + 0x128U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, nested_pointer_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, nested_pointer,
                      {storage("const", 1U, 8U), nested_pointer_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, nested_value_address,
                      {nested_pointer, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, nested_value,
                      {storage("const", 1U, 8U), nested_value_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, field_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates an unrelated, untagged object method with both a scalar read and a scalar write.
/// @param entry Function code address used for Low-P-code identities and unique temporaries.
/// @return Machine-only method reading the four-byte enabled field and storing the second argument at +0x08.
[[nodiscard]] GlobalDfgFunctionInput mega_standalone_configuration(std::uint64_t entry) {
    const std::string name{"psm_standalone_configuration"};
    const auto enabled_address = storage("unique", entry + 0x100U, 8U);
    const auto enabled = storage("unique", entry + 0x108U, 4U);
    const auto mask_address = storage("unique", entry + 0x110U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, enabled_address,
                      {storage("register", 0x08U, 8U), storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, enabled,
                      {storage("const", 1U, 8U), enabled_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, mask_address,
                      {storage("register", 0x08U, 8U), storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), mask_address, storage("register", 0x10U, 8U)},
                      memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates an unguarded caller so the shared callee retains an explicit unconstrained context alternative.
/// @param entry Unique function code address.
/// @param reader_entry Direct target address of the shared memory reader.
/// @return Low-P-code caller with no local discriminator predicate.
[[nodiscard]] GlobalDfgFunctionInput mega_unconditional_reader_caller(
    std::uint64_t entry, std::uint64_t reader_entry) {
    const std::string name{"psm_unknown_guard_caller"};
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U)}),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a fifth-argument callee that reads a pointer from the Win64 entry stack and dereferences its field.
/// @param entry Callee entry address.
/// @return Low-P-code function whose only object root is the fifth pointer argument at RSP+0x28.
[[nodiscard]] GlobalDfgFunctionInput mega_stack_pointer_callee(std::uint64_t entry) {
    const std::string name{"psm_stack_pointer_callee"};
    const auto rsp = storage("register", 0x20U, 8U);
    const auto argument_address = storage("unique", entry + 0x100U, 8U);
    const auto object = storage("unique", entry + 0x108U, 8U);
    const auto field_address = storage("unique", entry + 0x110U, 8U);
    const auto field = storage("unique", entry + 0x118U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, argument_address,
                      {rsp, storage("const", 0x28U, 8U)}),
            operation(PcodeOpcode::load, object,
                      {storage("const", 1U, 8U), argument_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, field_address,
                      {object, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, field,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {field}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, mega_win64_effects());
    return input;
}

/// Creates a caller that places a fifth pointer argument in the Win64 outgoing argument area before CALL.
/// @param entry Caller code address.
/// @param callee_entry Entry address of the fifth-argument consumer.
/// @param object_address Stable fixture address of the object pointer passed at argument index four.
/// @return Caller Low P-code body with the caller RSP+0x20 STORE that maps to callee RSP+0x28.
[[nodiscard]] GlobalDfgFunctionInput mega_stack_pointer_caller(
    std::uint64_t entry, std::uint64_t callee_entry, std::uint64_t object_address) {
    const std::string name{"psm_stack_pointer_caller"};
    const auto rsp = storage("register", 0x20U, 8U);
    const auto outgoing_address = storage("unique", entry + 0x100U, 8U);
    const auto fifth_pointer = storage("unique", entry + 0x108U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, fifth_pointer, {storage("const", object_address, 8U)}),
            operation(PcodeOpcode::int_add, outgoing_address,
                      {rsp, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), outgoing_address, fifth_pointer}, memory_space("ram")),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    }, mega_win64_effects());
    return input;
}

/// Creates a recursive member which observes its object and transfers control to the next SCC member.
/// @param name Stable member name in the A-to-B-to-C cycle.
/// @param entry Function code address.
/// @param target_entry Direct next-function target address.
/// @param field_offset Object-relative byte offset read before the call.
/// @return One-function Low-P-code graph with a field access and direct recursive-component edge.
[[nodiscard]] GlobalDfgFunctionInput mega_recursive_relay(
    std::string name, std::uint64_t entry, std::uint64_t target_entry, std::uint64_t field_offset) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field = storage("unique", entry + 0x108U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", field_offset, 8U)}),
            operation(PcodeOpcode::load, field,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", target_entry, 8U)}),
            operation(PcodeOpcode::copy, storage("unique", entry + 0x110U, 8U),
                      {storage("register", 0U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    return input;
}

/// Creates the guarded entry of the recursive component, with a zero-valued stop branch and one call into B.
/// @param entry Function A code address.
/// @param next_entry Function B code address.
/// @return Function A with an observed counter and explicit terminating CFG alternative.
[[nodiscard]] GlobalDfgFunctionInput mega_recursive_entry(std::uint64_t entry, std::uint64_t next_entry) {
    const std::string name{"psm_recursive_A"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto counter_address = storage("unique", entry + 0x100U, 8U);
    const auto counter = storage("unique", entry + 0x108U, 4U);
    const auto zero_condition = storage("unique", entry + 0x110U, 1U);
    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, counter_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, counter,
                      {storage("const", 1U, 8U), counter_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, zero_condition,
                      {counter, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), zero_condition}),
        }, recode::services::global_dfg::tests::conditional_flow("ram", entry + 2U)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", next_entry, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {storage("const", 0U, 8U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Creates a packed-vector round trip that changes a computed float lane and stores the full 16-byte value.
/// @param entry Function code address used to derive distinct SSA temporaries.
/// @return Low P-code input with a 128-bit LOAD, SUBPIECE, FLOAT_MULT, INSERT, and 128-bit STORE.
[[nodiscard]] GlobalDfgFunctionInput mega_packed_lane_transform(std::uint64_t entry) {
    const std::string name{"psm_packed_lane_transform"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded = storage("register", 0x100U, 16U);
    const auto selected_lane = storage("unique", entry + 0x110U, 4U);
    const auto computed_lane = storage("unique", entry + 0x114U, 4U);
    const auto composed = storage("register", 0x108U, 16U);
    const auto destination_address = storage("unique", entry + 0x120U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x60U, 8U)}),
            operation(PcodeOpcode::load, loaded,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, selected_lane,
                      {loaded, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, computed_lane,
                      {selected_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::insert, composed,
                      {loaded, computed_lane, storage("const", 32U, 4U), storage("const", 32U, 4U)}),
            operation(PcodeOpcode::int_add, destination_address,
                      {receiver, storage("const", 0x70U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), destination_address, composed}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {computed_lane}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    // The composed Low P-code fixture models an x64 little-endian image and must state that layout explicitly.
    input.memory_big_endian = false;
    return input;
}

/// Installs the composed machine-only corpus, checks its strongest observable semantic routes, and snapshots both
/// model and canonical graph reports. Source sketches are used solely as post-analysis comparison oracles.
TEST(ProgramSemanticModelMegaIntegration, RecoversComposedObjectEvidenceAcrossWholeProgramRoutes) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    ASSERT_NE(global_dfg, nullptr);
    ASSERT_NE(service, nullptr);
    // Guard text is a compatibility rendering; count one exact atom so a repeated CFG edge cannot look like a
    // stronger conjunction than the typed per-edge facts actually prove.
    const auto count_text = [](std::string_view text, std::string_view needle) {
        std::size_t count{};
        for (std::size_t position = 0U;
             (position = text.find(needle, position)) != std::string_view::npos;
             position += needle.size())
            ++count;
        return count;
    };

    constexpr std::uint64_t reader_entry = 0x910000U;
    constexpr std::uint64_t relay_entry = 0x91a000U;
    constexpr std::uint64_t adjusted_relay_entry = 0x91b000U;
    constexpr std::uint64_t relay_guarded_caller_entry = 0x91c000U;
    constexpr std::uint64_t adjusted_guarded_caller_entry = 0x91d000U;
    constexpr std::uint64_t vehicle_caller_entry = 0x911000U;
    constexpr std::uint64_t ped_caller_entry = 0x912000U;
    constexpr std::uint64_t stack_callee_entry = 0x913000U;
    constexpr std::uint64_t stack_caller_entry = 0x914000U;
    constexpr std::uint64_t recursive_a_entry = 0x915000U;
    constexpr std::uint64_t recursive_b_entry = 0x916000U;
    constexpr std::uint64_t recursive_c_entry = 0x917000U;
    constexpr std::uint64_t packed_entry = 0x918000U;
    constexpr std::uint64_t unknown_caller_entry = 0x919000U;
    constexpr std::uint64_t fifth_object_address = 0x920000U;
    constexpr std::uint64_t device_reader_entry = 0x921000U;
    constexpr std::uint64_t weapon_caller_entry = 0x922000U;
    constexpr std::uint64_t tool_caller_entry = 0x923000U;
    constexpr std::uint64_t configuration_entry = 0x924000U;

    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.push_back(mega_shared_object_reader(reader_entry));
    inputs.push_back(mega_shared_object_relay(relay_entry, reader_entry));
    inputs.push_back(mega_adjusted_object_relay(adjusted_relay_entry, reader_entry));
    inputs.push_back(mega_guarded_reader_caller("psm_vehicle_guarded_caller", vehicle_caller_entry,
                                                reader_entry, 1U));
    inputs.push_back(mega_guarded_reader_caller("psm_ped_guarded_caller", ped_caller_entry,
                                                reader_entry, 2U));
    inputs.push_back(mega_unconditional_reader_caller(unknown_caller_entry, reader_entry));
    inputs.push_back(mega_guarded_reader_caller("psm_vehicle_relay_guarded_caller",
                                                relay_guarded_caller_entry, relay_entry, 1U));
    inputs.push_back(mega_guarded_reader_caller("psm_ped_adjusted_relay_caller",
                                                adjusted_guarded_caller_entry, adjusted_relay_entry, 2U));
    inputs.push_back(mega_shared_device_reader(device_reader_entry));
    inputs.push_back(mega_guarded_reader_caller("psm_weapon_guarded_caller", weapon_caller_entry,
                                                device_reader_entry, 3U));
    inputs.push_back(mega_guarded_reader_caller("psm_tool_guarded_caller", tool_caller_entry,
                                                device_reader_entry, 4U));
    inputs.push_back(mega_standalone_configuration(configuration_entry));
    inputs.push_back(mega_stack_pointer_callee(stack_callee_entry));
    inputs.push_back(mega_stack_pointer_caller(stack_caller_entry, stack_callee_entry,
                                               fifth_object_address));
    inputs.push_back(mega_recursive_entry(recursive_a_entry, recursive_b_entry));
    inputs.push_back(mega_recursive_relay("psm_recursive_B", recursive_b_entry,
                                          recursive_c_entry, 0x18U));
    inputs.push_back(mega_recursive_relay("psm_recursive_C", recursive_c_entry,
                                          recursive_a_entry, 0x20U));
    inputs.push_back(mega_packed_lane_transform(packed_entry));
    ASSERT_EQ(inputs.size(), 18U)
        << "The composed fixture includes two discriminator families, two standalone types, exact and adjusted argument relays, and bounded recursion.";

    const auto abi_profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(abi_profile_result) << abi_profile_result.error().message;
    ASSERT_TRUE(abi_profile_result->has_value());
    const auto& abi_profile = **abi_profile_result;
    // All caller and callee graphs share the same explicitly selected ABI so register and stack slots can be
    // instantiated at each callsite instead of being guessed from the fixture's source sketches.
    for (auto& input : inputs)
        input.calling_convention_profile = abi_profile;

    std::vector<SemanticReportFunction> report_functions;
    report_functions.reserve(inputs.size());
    for (const auto& input : inputs) {
        const auto graph = global_dfg->build_function(input);
        ASSERT_TRUE(graph) << input.function.name << ": " << graph.error().message;
        // Oracle selection affects only the post-build report and never supplies a declaration to analysis.
        std::string source_oracle;
        if (input.function.name == "psm_shared_object_reader") {
            source_oracle =
                "struct MegaNested { unsigned int value_0x20; };\n"
                "struct MegaEmbedded { unsigned int value_0x08; };\n"
                "struct MegaEntity { unsigned int kind_0x08; MegaNested *nested_0x10; "
                "MegaEmbedded embedded_0x30; "
                "unsigned long long direct_0x18; unsigned int samples_0x40[8]; };\n"
                "struct MegaVehicle : MegaEntity { unsigned long long vehicle_value_0x50; };\n"
                "struct MegaPed : MegaEntity { unsigned int ped_value_0x58; };\n"
                "unsigned long long inspect(MegaEntity *p, unsigned int i) {\n"
                "    return p->direct_0x18 + p->nested_0x10->value_0x20 + p->embedded_0x30.value_0x08 + "
                "p->samples_0x40[i];\n"
                "}";
        } else if (input.function.name == "psm_shared_object_relay") {
            source_oracle =
                "unsigned long long relay(MegaEntity *p, unsigned int i) {\n"
                "    return inspect(p, i);\n"
                "}";
        } else if (input.function.name == "psm_adjusted_object_relay") {
            source_oracle =
                "unsigned long long adjusted_relay(MegaEntity *p, unsigned int i) {\n"
                "    return inspect((unsigned char *)p + 0x10, i);\n"
                "}";
        } else if (input.function.name == "psm_vehicle_guarded_caller") {
            source_oracle =
                "void vehicle_path(MegaEntity *p, unsigned int i) {\n"
                "    if (p->kind_0x08 == 1) { inspect(p, i); use(p->vehicle_value_0x50); }\n"
                "}";
        } else if (input.function.name == "psm_ped_guarded_caller") {
            source_oracle =
                "void pedestrian_path(MegaEntity *p, unsigned int i) {\n"
                "    if (p->kind_0x08 == 2) { inspect(p, i); use(p->ped_value_0x58); }\n"
                "}";
        } else if (input.function.name == "psm_vehicle_relay_guarded_caller") {
            source_oracle =
                "void vehicle_relay_path(MegaEntity *p, unsigned int i) {\n"
                "    if (p->kind_0x08 == 1) { relay(p, i); use(p->vehicle_value_0x50); }\n"
                "}";
        } else if (input.function.name == "psm_ped_adjusted_relay_caller") {
            source_oracle =
                "void adjusted_ped_path(MegaEntity *p, unsigned int i) {\n"
                "    if (p->kind_0x08 == 2) { adjusted_relay(p, i); use(p->ped_value_0x58); }\n"
                "}";
        } else if (input.function.name == "psm_shared_device_reader") {
            source_oracle =
                "struct MegaNested { unsigned int value_0x20; };\n"
                "struct MegaDevice { unsigned int type_0x08; unsigned int reserved_0c; "
                "MegaNested *nested_0x10; "
                "unsigned long long common_value_0x18; };\n"
                "struct MegaWeapon : MegaDevice { unsigned long long ammo_0x20; };\n"
                "struct MegaTool : MegaDevice { float charge_0x24; };\n"
                "unsigned long long inspect_device(MegaDevice *p) { return p->common_value_0x18; }";
        } else if (input.function.name == "psm_weapon_guarded_caller") {
            source_oracle =
                "void weapon_path(MegaDevice *p) {\n"
                "    if (p->type_0x08 == 3) { inspect_device(p); use(p->ammo_0x20); }\n"
                "}";
        } else if (input.function.name == "psm_tool_guarded_caller") {
            source_oracle =
                "void tool_path(MegaDevice *p) {\n"
                "    if (p->type_0x08 == 4) { inspect_device(p); use(p->charge_0x24 + 1.0f); }\n"
                "}";
        } else if (input.function.name == "psm_standalone_configuration") {
            source_oracle =
                "struct MegaConfiguration { unsigned int enabled_0x00; unsigned int reserved_04; "
                "unsigned long long mask_0x08; };\n"
                "void configure(MegaConfiguration *p, unsigned long long mask) {\n"
                "    read(p->enabled_0x00); p->mask_0x08 = mask;\n"
                "}";
        } else if (input.function.name == "psm_unknown_guard_caller") {
            source_oracle =
                "void unrefined_path(MegaEntity *p, unsigned int i) {\n"
                "    inspect(p, i); // No discriminator is established at this callsite.\n"
                "}";
        } else if (input.function.name == "psm_stack_pointer_callee") {
            source_oracle =
                "struct MegaPayload { unsigned char reserved[0x30]; unsigned long long value_0x30; };\n"
                "unsigned long long inspect_fifth(void *, void *, void *, void *, MegaPayload *p) {\n"
                "    return p->value_0x30;\n"
                "}";
        } else if (input.function.name == "psm_stack_pointer_caller") {
            source_oracle =
                "void pass_fifth(MegaPayload *p) {\n"
                "    inspect_fifth(nullptr, nullptr, nullptr, nullptr, p);\n"
                "}";
        } else if (input.function.name == "psm_packed_lane_transform") {
            source_oracle =
                "struct MegaVector { float lane_0; float lane_1; float lane_2; float lane_3; };\n"
                "void transform(MegaVector *p) {\n"
                "    MegaVector value = load_16_bytes(p + 0x60);\n"
                "    value.lane_1 *= 2.0f;\n"
                "    store_16_bytes(p + 0x70, value);\n"
                "}";
        } else {
            source_oracle =
                "unsigned long long recurse(MegaEntity *p) {\n"
                "    return recurse_next(p);\n"
                "} // The A -> B -> C -> A machine call component has an explicit stop edge in A.";
        }
        report_functions.push_back({input, *graph, std::move(source_oracle)});
    }

    /// Selects a report graph by its machine function name without consulting its explanatory source sketch.
    /// @param name Exact function label carried by the fixture's raw Low P-code input.
    /// @return Iterator to the graph record or the end iterator when the named machine input is absent.
    const auto report_function_named = [&](std::string_view name) {
        return std::ranges::find_if(report_functions, [&](const SemanticReportFunction& function) {
            return function.input.function.name == name;
        });
    };
    const auto reader_report = report_function_named("psm_shared_object_reader");
    const auto relay_report = report_function_named("psm_shared_object_relay");
    const auto adjusted_relay_report = report_function_named("psm_adjusted_object_relay");
    const auto vehicle_report = report_function_named("psm_vehicle_guarded_caller");
    const auto ped_report = report_function_named("psm_ped_guarded_caller");
    const auto unknown_report = report_function_named("psm_unknown_guard_caller");
    const auto vehicle_relay_report = report_function_named("psm_vehicle_relay_guarded_caller");
    const auto adjusted_relay_caller_report = report_function_named("psm_ped_adjusted_relay_caller");
    ASSERT_NE(reader_report, report_functions.end());
    ASSERT_NE(relay_report, report_functions.end());
    ASSERT_NE(adjusted_relay_report, report_functions.end());
    ASSERT_NE(vehicle_report, report_functions.end());
    ASSERT_NE(ped_report, report_functions.end());
    ASSERT_NE(unknown_report, report_functions.end());
    ASSERT_NE(vehicle_relay_report, report_functions.end());
    ASSERT_NE(adjusted_relay_caller_report, report_functions.end());

    FixtureOracleManifest shared_guard_manifest;
    shared_guard_manifest.case_id = "s1-5-shared-reader-distinct-discriminator-contexts";
    shared_guard_manifest.abi_profile_id = abi_profile.id;
    shared_guard_manifest.pointer_width_bits = 64U;
    shared_guard_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{reader_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, reader_entry}, 1U},
            8U, false, 0x18, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{vehicle_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_caller_entry}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{vehicle_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_caller_entry + 2U}, 2U},
            8U, false, 0x50, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{ped_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, ped_caller_entry}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{ped_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, ped_caller_entry + 2U}, 2U},
            4U, false, 0x58, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{vehicle_relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, relay_guarded_caller_entry}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{vehicle_relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, relay_guarded_caller_entry + 2U}, 2U},
            8U, false, 0x50, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{adjusted_relay_caller_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, adjusted_guarded_caller_entry}, 1U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{adjusted_relay_caller_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, adjusted_guarded_caller_entry + 2U}, 2U},
            4U, false, 0x58, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    shared_guard_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{reader_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, reader_entry}, 1U},
            0x18, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{vehicle_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_caller_entry + 2U}, 2U},
            0x50, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{ped_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, ped_caller_entry + 2U}, 2U},
            0x58, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{vehicle_relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, relay_guarded_caller_entry + 2U}, 2U},
            0x50, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{adjusted_relay_caller_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, adjusted_guarded_caller_entry + 2U}, 2U},
            0x58, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    shared_guard_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, relay_entry}, 1U},
            GlobalDfgCallKind::direct, reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{adjusted_relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, adjusted_relay_entry}, 2U},
            GlobalDfgCallKind::direct, reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{vehicle_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, vehicle_caller_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{ped_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, ped_caller_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{unknown_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, unknown_caller_entry}, 1U},
            GlobalDfgCallKind::direct, reader_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{vehicle_relay_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, relay_guarded_caller_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, relay_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{adjusted_relay_caller_report->input.function.key,
                                   Address{AddressSpaceId{"ram"}, adjusted_guarded_caller_entry + 2U}, 0U},
            GlobalDfgCallKind::direct, adjusted_relay_entry},
    };
    const auto shared_guard_graphs = oracle_function_graphs(report_functions);
    ASSERT_TRUE(verify_fixture_machine_manifest(shared_guard_manifest, shared_guard_graphs));

    // The guard and CALL must share one machine-entry receiver value; this rejects coincident numeric tags from
    // unrelated values as evidence for a common discriminator subject.
    const auto require_shared_receiver_route = [&](const SemanticReportFunction& caller) {
        const auto receiver = std::ranges::find_if(caller.graph->values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
        });
        ASSERT_NE(receiver, caller.graph->values.end());
        const auto tag_address = std::ranges::find_if(caller.graph->operations, [&](const GlobalDfgOperation& op) {
            return op.instruction_address == caller.input.function.key.entry && op.pcode_ordinal == 0U &&
                   op.low_pcode.opcode == PcodeOpcode::int_add;
        });
        ASSERT_NE(tag_address, caller.graph->operations.end());
        ASSERT_EQ(tag_address->inputs.size(), 2U);
        EXPECT_EQ(tag_address->inputs.front(), receiver->id);
        const auto call = std::ranges::find_if(caller.graph->call_boundaries, [&](const GlobalDfgCallBoundary& b) {
            return b.direct_target == reader_entry;
        });
        ASSERT_NE(call, caller.graph->call_boundaries.end());
        const auto actual_receiver = global_dfg->resolve_call_input(
            call->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
        ASSERT_TRUE(actual_receiver);
        EXPECT_FALSE(actual_receiver->has_unresolved_remainder) << actual_receiver->incomplete_reason;
        ASSERT_EQ(actual_receiver->alternatives.size(), 1U);
        const auto& resolved_receiver = actual_receiver->alternatives.front().value;
        EXPECT_EQ(resolved_receiver.function, std::optional<recode::core::FunctionKey>{caller.input.function.key});
        EXPECT_EQ(resolved_receiver.kind, GlobalDfgValueKind::local_entry);
        EXPECT_EQ(resolved_receiver.storage, receiver->storage)
            << "The resolver must retain the exact incoming RCX storage slice even if its symbolic result omits a local ID.";
        EXPECT_FALSE(resolved_receiver.constant_value);
        // Some call-input answers intentionally symbolize the unique local-entry value by owner and storage only;
        // when a concrete local ID is available, additionally require it to be the same SSA node used by the guard.
        if (resolved_receiver.value_id)
            EXPECT_EQ(resolved_receiver.value_id, std::optional<GlobalDfgId>{receiver->id});
    };
    require_shared_receiver_route(*vehicle_report);
    require_shared_receiver_route(*ped_report);

    const auto model_result = service->build(*global_dfg, "program-semantic-model-mega-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto dependency_span = std::ranges::find_if(
        spans.spans(), [](const recode::observability::telemetry::CapturedSpanRecord& candidate) {
            return candidate.name == "class_recovery.abstract_memory_facts";
        });
    ASSERT_NE(dependency_span, spans.spans().end());
    // The query-session identity is the environment label retained by each dependency queued during this build.
    EXPECT_TRUE(std::ranges::any_of(dependency_span->attributes, [](const recode::observability::telemetry::Field& field) {
        const auto value = std::get_if<bool>(&field.value);
        return field.key == "class_recovery.dependency_worklist.session_identity_present" && value && *value;
    })) << "The pointer dependency delta queue should use this build's immutable target/data query session.";
    // The composed object fixture includes interprocedural pointer transfers, so at least one delta must be scheduled.
    EXPECT_TRUE(std::ranges::any_of(dependency_span->attributes, [](const recode::observability::telemetry::Field& field) {
        const auto value = std::get_if<std::int64_t>(&field.value);
        return field.key == "class_recovery.dependency_worklist.cursor_scheduled_count" && value && *value > 0;
    })) << "The composed pointer routes should schedule contextual delta work rather than stop at their seed facts.";
    // All dependencies in this ample-budget fixture should be drained before the immutable model is published.
    EXPECT_TRUE(std::ranges::any_of(dependency_span->attributes, [](const recode::observability::telemetry::Field& field) {
        const auto value = std::get_if<std::int64_t>(&field.value);
        return field.key == "class_recovery.dependency_worklist.pending_cursor_count" && value && *value == 0;
    })) << "The composed integration graph should reach a fixed point without a pending-dependency frontier.";
    // Recheck semantic field rows against exact source-operation anchors so correct-looking report offsets cannot
    // conceal a misplaced field observation or an access attributed to a different caller graph.
    verify_fixture_semantic_manifest(shared_guard_manifest, model, shared_guard_graphs);
    EXPECT_GT(model.statistics.pointer_propagation_depth, 0U)
        << "An interprocedural pointer relay must report productive transfer propagation beyond seed facts.";
    EXPECT_LT(model.statistics.pointer_propagation_depth, 64U)
        << "Recursive call boundaries must collapse to a finite propagation depth.";
    ASSERT_EQ(model.functions.size(), inputs.size());
    ASSERT_FALSE(model.occurrences.empty());
    ASSERT_FALSE(model.fields.empty());

    // Keep fixture expectations keyed only by the owning machine graph and observed range, never by oracle names.
    const auto has_field = [&](const recode::core::FunctionKey& function,
                               std::int64_t offset, std::uint32_t width,
                               std::optional<std::int64_t> stride = std::nullopt) {
        return std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            if (field.byte_offset != offset || field.access_width_bytes != width ||
                field.array_stride_bytes != stride || field.operation_occurrence >= model.occurrences.size())
                return false;
            const auto function_index = model.occurrences[field.operation_occurrence].function_index;
            return function_index < model.functions.size() && model.functions[function_index].function == function;
        });
    };
    /// Confirms a contextual field is reached on the exact typed equality route encoded by its owning graph.
    /// @param function Function whose machine memory access supplies the candidate field.
    /// @param offset Relative byte offset from the candidate object pointer.
    /// @param width Physical memory width in bytes.
    /// @param discriminator Expected constant compared by the field's local guard.
    /// @return True only when the field context retains an equality atom whose right SSA value is that constant.
    const auto has_guarded_field = [&](const recode::core::FunctionKey& function,
                                       std::int64_t offset, std::uint32_t width,
                                       std::uint64_t discriminator) {
        for (const auto& field : model.fields) {
            if (field.byte_offset != offset || field.access_width_bytes != width ||
                field.operation_occurrence >= model.occurrences.size() ||
                field.context_id >= model.contexts.size())
                continue;
            const auto& field_occurrence = model.occurrences[field.operation_occurrence];
            if (field_occurrence.function_index >= model.functions.size() ||
                model.functions[field_occurrence.function_index].function != function)
                continue;
            const auto input = std::ranges::find_if(report_functions, [&](const auto& report_function) {
                return report_function.input.function.key == function;
            });
            if (input == report_functions.end())
                continue;
            for (const auto& predicate : model.contexts[field.context_id].typed_predicates) {
                if (predicate.predicate != GlobalDfgPredicateOperator::equal || !predicate.right_occurrence ||
                    *predicate.right_occurrence >= model.occurrences.size())
                    continue;
                const auto& right_occurrence = model.occurrences[*predicate.right_occurrence];
                if (right_occurrence.function_index != field_occurrence.function_index ||
                    right_occurrence.kind != SemanticNodeKind::value)
                    continue;
                const auto constant = std::ranges::find_if(input->graph->values, [&](const auto& value) {
                    return value.id == right_occurrence.local_id && value.constant_value == discriminator;
                });
                if (constant != input->graph->values.end())
                    return true;
            }
        }
        return false;
    };

    const auto reader_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_shared_object_reader";
    });
    ASSERT_NE(reader_input, inputs.end());
    EXPECT_TRUE(has_field(reader_input->function.key, 0x18, 8U))
        << "The direct field read must retain its machine byte offset and width.";
    EXPECT_TRUE(has_field(reader_input->function.key, 0x10, 8U))
        << "The pointer-valued field slot is distinct from its nested pointee read.";
    EXPECT_TRUE(has_field(reader_input->function.key, 0x40, 4U, 4))
        << "Affine array indexing must retain both field base and element stride.";
    EXPECT_TRUE(has_field(reader_input->function.key, 0x38, 4U))
        << "The embedded subobject's +0x08 access normalizes to the containing object's +0x38.";
    const auto device_reader_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_shared_device_reader";
    });
    const auto vehicle_caller_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_vehicle_guarded_caller";
    });
    const auto ped_caller_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_ped_guarded_caller";
    });
    const auto weapon_caller_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_weapon_guarded_caller";
    });
    const auto tool_caller_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_tool_guarded_caller";
    });
    ASSERT_NE(device_reader_input, inputs.end());
    ASSERT_NE(vehicle_caller_input, inputs.end());
    ASSERT_NE(ped_caller_input, inputs.end());
    ASSERT_NE(weapon_caller_input, inputs.end());
    ASSERT_NE(tool_caller_input, inputs.end());
    EXPECT_TRUE(has_field(device_reader_input->function.key, 0x10, 8U))
        << "The second discriminator family also exposes a pointer-valued nested field slot.";
    EXPECT_TRUE(has_field(device_reader_input->function.key, 0x20, 4U))
        << "The second family independently observes the nested pointee's +0x20 field.";
    const auto configuration_input = std::ranges::find_if(inputs, [](const auto& input) {
        return input.function.name == "psm_standalone_configuration";
    });
    ASSERT_NE(configuration_input, inputs.end());
    EXPECT_TRUE(has_field(device_reader_input->function.key, 0x18, 8U));
    EXPECT_TRUE(has_guarded_field(vehicle_caller_input->function.key, 0x50, 8U, 1U))
        << "The MegaVehicle-only field must stay behind the kind-one route.";
    EXPECT_TRUE(has_guarded_field(ped_caller_input->function.key, 0x58, 4U, 2U))
        << "The MegaPed-only field must stay behind the kind-two route.";
    EXPECT_TRUE(has_guarded_field(weapon_caller_input->function.key, 0x20, 8U, 3U))
        << "The MegaWeapon-only field must stay behind the independent type-three route.";
    EXPECT_TRUE(has_guarded_field(tool_caller_input->function.key, 0x24, 4U, 4U))
        << "The MegaTool-only field must stay behind the independent type-four route.";
    EXPECT_TRUE(has_field(configuration_input->function.key, 0x00, 4U));
    EXPECT_TRUE(has_field(configuration_input->function.key, 0x08, 8U));
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        if (!field.is_write || field.byte_offset != 0x08 || field.access_width_bytes != 8U ||
            field.operation_occurrence >= model.occurrences.size())
            return false;
        const auto function_index = model.occurrences[field.operation_occurrence].function_index;
        return function_index < model.functions.size() &&
               model.functions[function_index].function == configuration_input->function.key;
    })) << "The standalone Configuration mask must remain a machine-derived write observation.";
    const auto reader_field_at = [&](std::int64_t offset, std::uint32_t width) {
        return std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            if (field.byte_offset != offset || field.access_width_bytes != width ||
                field.operation_occurrence >= model.occurrences.size() ||
                model.occurrences[field.operation_occurrence].function_index >= model.functions.size())
                return false;
            return model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   reader_input->function.key;
        });
    };
    const auto pointer_slot_field = reader_field_at(0x10, 8U);
    const auto pointee_field = reader_field_at(0x20, 4U);
    const auto direct_field = reader_field_at(0x18, 8U);
    const auto embedded_field = reader_field_at(0x38, 4U);
    ASSERT_NE(pointer_slot_field, model.fields.end());
    ASSERT_NE(pointee_field, model.fields.end());
    ASSERT_NE(direct_field, model.fields.end());
    ASSERT_NE(embedded_field, model.fields.end());
    EXPECT_NE(pointer_slot_field->owner_group, pointee_field->owner_group)
        << "The +0x20 child read belongs to a pointee view, not the containing object's +0x10 pointer slot.";
    EXPECT_TRUE(std::ranges::find(model.object_groups[pointer_slot_field->owner_group].related_object_groups,
                                  pointee_field->owner_group) !=
                model.object_groups[pointer_slot_field->owner_group].related_object_groups.end())
        << "The separate child view should retain its pointer-path relationship to the container.";
    EXPECT_EQ(direct_field->owner_group, embedded_field->owner_group)
        << "A constant displacement through an embedded subobject remains part of the containing object view.";
    EXPECT_NE(embedded_field->owner_group, pointee_field->owner_group)
        << "The embedded member and pointer-referenced child have separate ownership paths.";

    const auto device_pointer_slot_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        if (field.byte_offset != 0x10 || field.access_width_bytes != 8U ||
            field.operation_occurrence >= model.occurrences.size())
            return false;
        const auto function_index = model.occurrences[field.operation_occurrence].function_index;
        return function_index < model.functions.size() &&
               model.functions[function_index].function == device_reader_input->function.key;
    });
    const auto device_pointee_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        if (field.byte_offset != 0x20 || field.access_width_bytes != 4U ||
            field.operation_occurrence >= model.occurrences.size())
            return false;
        const auto function_index = model.occurrences[field.operation_occurrence].function_index;
        return function_index < model.functions.size() &&
               model.functions[function_index].function == device_reader_input->function.key;
    });
    ASSERT_NE(device_pointer_slot_field, model.fields.end());
    ASSERT_NE(device_pointee_field, model.fields.end());
    EXPECT_NE(device_pointer_slot_field->owner_group, device_pointee_field->owner_group)
        << "The second hierarchy's pointee remains a child view rather than an inline field of MegaDevice.";
    EXPECT_TRUE(std::ranges::find(
                    model.object_groups[device_pointer_slot_field->owner_group].related_object_groups,
                    device_pointee_field->owner_group) !=
                model.object_groups[device_pointer_slot_field->owner_group].related_object_groups.end())
        << "The second nested type candidate keeps its machine-derived parent pointer route.";
    ASSERT_TRUE(model.object_groups[pointee_field->owner_group].observed_layout_shape);
    ASSERT_TRUE(model.object_groups[device_pointee_field->owner_group].observed_layout_shape);
    const auto entity_child_shape_id = *model.object_groups[pointee_field->owner_group].observed_layout_shape;
    const auto device_child_shape_id =
        *model.object_groups[device_pointee_field->owner_group].observed_layout_shape;
    EXPECT_EQ(entity_child_shape_id, device_child_shape_id)
        << "Identical machine-observed child layouts should share a structural candidate without merging objects.";
    EXPECT_NE(pointee_field->owner_group, device_pointee_field->owner_group)
        << "Shape interning must not collapse the independent Entity and Device pointee views.";
    ASSERT_TRUE(model.object_groups[direct_field->owner_group].observed_layout_shape);
    EXPECT_NE(entity_child_shape_id, *model.object_groups[direct_field->owner_group].observed_layout_shape)
        << "A pointer child with only +0x20/4 must not share the parent layout containing other slots.";
    ASSERT_LT(entity_child_shape_id, model.observed_layout_shapes.size());
    const auto& nested_shape = model.observed_layout_shapes[entity_child_shape_id];
    EXPECT_NE(std::ranges::find(nested_shape.object_groups, pointee_field->owner_group),
              nested_shape.object_groups.end());
    EXPECT_NE(std::ranges::find(nested_shape.object_groups, device_pointee_field->owner_group),
              nested_shape.object_groups.end());
    EXPECT_TRUE(std::ranges::any_of(nested_shape.fields, [](const SemanticObservedLayoutField& field) {
        return field.byte_offset == 0x20 && field.access_width_bytes == 4U && field.read_observed &&
               !field.write_observed;
    })) << "The shared shape records the exact +0x20 four-byte read signature.";
    EXPECT_TRUE(std::ranges::any_of(nested_shape.support_field_indexes, [&](std::uint32_t field_index) {
        return field_index == static_cast<std::uint32_t>(pointee_field - model.fields.begin());
    }));
    EXPECT_TRUE(std::ranges::any_of(nested_shape.support_field_indexes, [&](std::uint32_t field_index) {
        return field_index == static_cast<std::uint32_t>(device_pointee_field - model.fields.begin());
    }));
    const auto entity_child_view = service->get_group(model, pointee_field->owner_group);
    const auto device_child_view = service->get_group(model, device_pointee_field->owner_group);
    ASSERT_TRUE(entity_child_view);
    ASSERT_TRUE(device_child_view);
    EXPECT_EQ(entity_child_view->observed_layout_shape, nested_shape.id);
    EXPECT_EQ(device_child_view->observed_layout_shape, nested_shape.id);
    const auto nested_shape_view = service->get_observed_layout_shape(
        model, nested_shape.id, SemanticQueryPage{0U, 32U});
    ASSERT_TRUE(nested_shape_view);
    EXPECT_EQ(nested_shape_view->id, nested_shape.id);
    EXPECT_EQ(nested_shape_view->fields.total_count, nested_shape.fields.size());
    EXPECT_EQ(nested_shape_view->object_groups.total_count, nested_shape.object_groups.size());
    EXPECT_EQ(nested_shape_view->support_field_indexes.total_count, nested_shape.support_field_indexes.size());
    EXPECT_EQ(nested_shape_view->fields.rows, nested_shape.fields);
    EXPECT_EQ(nested_shape_view->object_groups.rows, nested_shape.object_groups);
    EXPECT_EQ(nested_shape_view->support_field_indexes.rows, nested_shape.support_field_indexes);
    EXPECT_FALSE(service->get_observed_layout_shape(
        model, std::numeric_limits<std::uint32_t>::max()))
        << "Shape handles must be checked within their owning immutable model generation.";
    ASSERT_FALSE(model.object_groups[pointee_field->owner_group].root_occurrences.empty());
    ASSERT_FALSE(model.object_groups[device_pointee_field->owner_group].root_occurrences.empty());
    const auto entity_child_root = model.object_groups[pointee_field->owner_group].root_occurrences.front();
    const auto device_child_root =
        model.object_groups[device_pointee_field->owner_group].root_occurrences.front();
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::same_type)
            return false;
        return (relation.source_occurrence == entity_child_root &&
                relation.destination_occurrence == device_child_root) ||
               (relation.destination_occurrence == entity_child_root &&
                relation.source_occurrence == device_child_root);
    })) << "An identical observed shape is not a SameType proof.";
    const auto encoded_model = service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model);
    EXPECT_NE(encoded_model->find("\"schema\":57"), std::string::npos);
    const auto decoded_model = service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(decoded_model);
    EXPECT_EQ((*decoded_model)->model_id, model.model_id);
    const auto guarded_call_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.context_id < model.contexts.size() &&
               !model.contexts[relation.context_id].typed_predicates.empty();
    });
    ASSERT_NE(guarded_call_binding, model.relations.end())
        << "The composed fixture must contain a typed caller guard attached to an argument substitution.";
    const auto invalid_context_bindings = service->query_context_call_bindings(
        model, static_cast<std::uint32_t>(model.contexts.size()), SemanticQueryPage{0U, 1U});
    ASSERT_FALSE(invalid_context_bindings)
        << "A context handle beyond this immutable model must not silently return an empty binding set.";
    EXPECT_EQ(invalid_context_bindings.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto invalid_page_bindings = service->query_context_call_bindings(
        model, guarded_call_binding->context_id, SemanticQueryPage{0U, 0U});
    ASSERT_FALSE(invalid_page_bindings)
        << "A zero-sized page is invalid rather than a request for an unbounded relation scan.";
    EXPECT_EQ(invalid_page_bindings.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto original_context_bindings = service->query_context_call_bindings(
        model, guarded_call_binding->context_id, SemanticQueryPage{0U, 64U});
    const auto restored_context_bindings = service->query_context_call_bindings(
        **decoded_model, guarded_call_binding->context_id, SemanticQueryPage{0U, 64U});
    ASSERT_TRUE(original_context_bindings) << original_context_bindings.error().message;
    ASSERT_TRUE(restored_context_bindings) << restored_context_bindings.error().message;
    EXPECT_EQ(restored_context_bindings->total_count, original_context_bindings->total_count)
        << "Snapshot loading must rebuild the compact context-to-substitution posting.";
    ASSERT_EQ(restored_context_bindings->rows.size(), original_context_bindings->rows.size());
    for (std::size_t index = 0U; index < original_context_bindings->rows.size(); ++index) {
        EXPECT_EQ(restored_context_bindings->rows[index].kind, original_context_bindings->rows[index].kind);
        EXPECT_EQ(restored_context_bindings->rows[index].source_occurrence,
                  original_context_bindings->rows[index].source_occurrence);
        EXPECT_EQ(restored_context_bindings->rows[index].destination_occurrence,
                  original_context_bindings->rows[index].destination_occurrence);
        EXPECT_EQ(restored_context_bindings->rows[index].boundary_occurrence,
                  original_context_bindings->rows[index].boundary_occurrence);
    }
    ASSERT_FALSE(model.query_index.call_bindings_by_context.empty());
    // Query the posting's final key so the upper-bound range is exercised at the backing vector's end.
    const auto final_binding_context = model.query_index.call_bindings_by_context.back().context_id;
    const auto final_context_bindings = service->query_context_call_bindings(
        model, final_binding_context, SemanticQueryPage{0U, 64U});
    ASSERT_TRUE(final_context_bindings) << final_context_bindings.error().message;
    const auto expected_final_context_binding_count = std::ranges::count_if(
        model.relations, [&](const SemanticRelationFact& relation) {
            return relation.context_id == final_binding_context &&
                   (relation.kind == SemanticRelationKind::call_argument ||
                    relation.kind == SemanticRelationKind::call_return);
        });
    EXPECT_EQ(final_context_bindings->total_count, expected_final_context_binding_count)
        << "The final context key must return only its own argument and return substitutions.";
    ASSERT_LT(entity_child_shape_id, (*decoded_model)->observed_layout_shapes.size());
    EXPECT_EQ((*decoded_model)->observed_layout_shapes.get(entity_child_shape_id), nested_shape)
        << "Snapshot encoding must preserve every canonical byte/bit slot and its value-kind summary.";
    EXPECT_EQ((*decoded_model)->observed_layout_shapes[entity_child_shape_id].object_groups,
              nested_shape.object_groups);
    EXPECT_EQ((*decoded_model)->observed_layout_shapes[entity_child_shape_id].support_field_indexes,
              nested_shape.support_field_indexes);
    const auto reloaded_shape_view = service->get_observed_layout_shape(
        **decoded_model, entity_child_shape_id, SemanticQueryPage{0U, 32U});
    ASSERT_TRUE(reloaded_shape_view);
    EXPECT_EQ(reloaded_shape_view->object_groups.rows, nested_shape.object_groups)
        << "A snapshot-reloaded model must rebuild the query index for shape provenance.";
    // Corrupt one durable provenance handle to ensure the loader validates shape members against actual field rows.
    auto invalid_shape_snapshot = *encoded_model;
    const auto support_marker = invalid_shape_snapshot.find("\"support_fields\":[");
    ASSERT_NE(support_marker, std::string::npos);
    const auto support_value_begin = invalid_shape_snapshot.find_first_of("0123456789", support_marker);
    ASSERT_NE(support_value_begin, std::string::npos);
    auto support_value_end = support_value_begin;
    while (support_value_end < invalid_shape_snapshot.size() &&
           invalid_shape_snapshot[support_value_end] >= '0' && invalid_shape_snapshot[support_value_end] <= '9')
        ++support_value_end;
    invalid_shape_snapshot.replace(support_value_begin, support_value_end - support_value_begin, "4294967295");
    EXPECT_FALSE(service->decode_snapshot(invalid_shape_snapshot))
        << "Snapshot validation must reject support handles that no longer resolve to a field row.";

    const auto stack_caller_graph = std::ranges::find_if(report_functions, [](const auto& function) {
        return function.input.function.name == "psm_stack_pointer_caller";
    });
    const auto stack_callee_graph = std::ranges::find_if(report_functions, [](const auto& function) {
        return function.input.function.name == "psm_stack_pointer_callee";
    });
    ASSERT_NE(stack_caller_graph, report_functions.end());
    ASSERT_NE(stack_callee_graph, report_functions.end());
    ASSERT_FALSE(stack_caller_graph->graph->call_boundaries.empty());
    const auto fifth_argument = global_dfg->resolve_call_input(
        stack_caller_graph->graph->call_boundaries.front().id,
        GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}},
        GlobalDfgQueryPolicy{});
    ASSERT_TRUE(fifth_argument) << fifth_argument.error().message;
    EXPECT_FALSE(fifth_argument->alternatives.empty())
        << "The fifth pointer must resolve to a guarded value alternative, not rely on the source sketch.";
    EXPECT_TRUE(std::ranges::any_of(fifth_argument->alternatives, [](const auto& alternative) {
        return !alternative.provenance.empty() || !alternative.value.memory_components.empty();
    })) << "The stack argument result must retain a source STORE or memory-fragment provenance route.";
    EXPECT_TRUE(has_field(stack_callee_graph->input.function.key, 0x30, 8U));
    const auto stack_slot_load = std::ranges::find_if(stack_callee_graph->graph->memory_accesses,
                                                       [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == 0x28 && access.content_value.has_value();
    });
    ASSERT_NE(stack_slot_load, stack_callee_graph->graph->memory_accesses.end());
    const auto stack_callee_manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == stack_callee_graph->input.function.key;
    });
    ASSERT_NE(stack_callee_manifest, model.functions.end());
    const auto stack_callee_index = static_cast<std::uint32_t>(stack_callee_manifest - model.functions.begin());
    const auto stack_parameter_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == stack_callee_index && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == *stack_slot_load->content_value;
    });
    ASSERT_NE(stack_parameter_occurrence, model.occurrences.end());
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == static_cast<std::uint32_t>(
                   stack_parameter_occurrence - model.occurrences.begin());
    })) << "The ABI stack slot must bind to the exact callee LOAD result that consumes argument five.";

    const auto packed_input = std::ranges::find_if(report_functions, [](const auto& function) {
        return function.input.function.name == "psm_packed_lane_transform";
    });
    ASSERT_NE(packed_input, report_functions.end());
    const auto packed_load = std::ranges::find_if(packed_input->graph->memory_accesses,
                                                  [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.size_bytes == 16U;
    });
    ASSERT_NE(packed_load, packed_input->graph->memory_accesses.end());
    ASSERT_TRUE(packed_load->content_value);
    const auto flow_origins = std::vector{
        GlobalDfgValueFlowOrigin{packed_input->input.function.key, *packed_load->content_value,
                                 packed_input->graph->graph_version, {{32U, 64U}}}};
    const auto packed_manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == packed_input->input.function.key;
    });
    ASSERT_NE(packed_manifest, model.functions.end());
    const auto packed_function_index = static_cast<std::uint32_t>(packed_manifest - model.functions.begin());
    std::set<std::uint32_t> packed_shape_ids;
    for (const auto& field : model.fields) {
        if (field.operation_occurrence >= model.occurrences.size() || field.owner_group >= model.object_groups.size())
            continue;
        if (model.occurrences[field.operation_occurrence].function_index == packed_function_index &&
            model.object_groups[field.owner_group].observed_layout_shape)
            packed_shape_ids.insert(*model.object_groups[field.owner_group].observed_layout_shape);
    }
    ASSERT_FALSE(packed_shape_ids.empty());
    bool selected_lane_read{};
    bool selected_lane_write{};
    bool neighboring_lane_preserved{};
    for (const auto shape_id : packed_shape_ids) {
        ASSERT_LT(shape_id, model.observed_layout_shapes.size());
        for (const auto& field : model.observed_layout_shapes[shape_id].fields) {
            if (field.logical_bits == SemanticBitRange{32U, 64U}) {
                selected_lane_read = selected_lane_read ||
                    (field.byte_offset == 0x60 && field.access_width_bytes == 16U && field.read_observed &&
                     std::ranges::find(field.value_kinds, SemanticTypeKind::floating_point) !=
                         field.value_kinds.end());
                selected_lane_write = selected_lane_write ||
                    (field.byte_offset == 0x70 && field.access_width_bytes == 16U && field.write_observed &&
                     std::ranges::find(field.value_kinds, SemanticTypeKind::floating_point) !=
                         field.value_kinds.end());
            }
            neighboring_lane_preserved = neighboring_lane_preserved ||
                (field.byte_offset == 0x60 && field.access_width_bytes == 16U && field.logical_bits &&
                 field.logical_bits != SemanticBitRange{32U, 64U});
        }
    }
    EXPECT_TRUE(selected_lane_read)
        << "The packed shape must preserve the selected 32-bit source lane inside the 16-byte read span.";
    EXPECT_TRUE(selected_lane_write)
        << "The computed float lane must stay connected to the selected 32-bit range inside the 16-byte store.";
    EXPECT_TRUE(neighboring_lane_preserved)
        << "Shape construction must retain adjacent lanes independently instead of promoting lane arithmetic to a copy.";

    // Resolves a function-manifest row to the fixture's display name without assuming names live in FunctionKey.
    // @param function_index Dense function-manifest index in the current semantic model.
    // @return Fixture function name or a stable fallback label when the report omitted the body.
    const auto semantic_function_name = [&](std::uint32_t function_index) {
        if (function_index >= model.functions.size())
            return std::string{"unknown function"};
        const auto report = std::ranges::find_if(report_functions, [&](const SemanticReportFunction& candidate) {
            return candidate.input.function.key == model.functions[function_index].function;
        });
        return report == report_functions.end() ? "function#" + std::to_string(function_index)
                                                : report->input.function.name;
    };
    std::set<std::uint32_t> common_reader_contexts;
    for (const auto& fact : model.relations) {
        if (fact.kind != SemanticRelationKind::call_argument || fact.context_id >= model.contexts.size())
            continue;
        const auto& context = model.contexts[fact.context_id];
        if (context.function_index >= model.functions.size())
            continue;
        const auto caller_name = semantic_function_name(context.function_index);
        if (context.predicate.starts_with("callsite(") &&
            fact.destination_occurrence < model.occurrences.size() &&
            model.occurrences[fact.destination_occurrence].function_index < model.functions.size() &&
            model.functions[model.occurrences[fact.destination_occurrence].function_index].function ==
                reader_input->function.key &&
            (caller_name == "psm_vehicle_guarded_caller" || caller_name == "psm_ped_guarded_caller" ||
             caller_name == "psm_unknown_guard_caller"))
            common_reader_contexts.insert(fact.context_id);
    }
    EXPECT_GE(common_reader_contexts.size(), 3U)
        << "One shared callee must retain Vehicle, Ped, and unrefined caller alternatives.";
    std::set<std::uint32_t> typed_guard_caller_indexes;
    std::set<std::uint32_t> verified_guard_discriminators;
    std::size_t unrefined_context_count{};
    for (const auto context_id : common_reader_contexts) {
        ASSERT_LT(context_id, model.contexts.size());
        const auto& context = model.contexts[context_id];
        ASSERT_LT(context.function_index, model.functions.size());
        const auto& caller_key = model.functions[context.function_index].function;
        const auto caller = std::ranges::find_if(report_functions, [&](const SemanticReportFunction& candidate) {
            return candidate.input.function.key == caller_key;
        });
        ASSERT_NE(caller, report_functions.end());
        const auto caller_receiver = std::ranges::find_if(caller->graph->values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
        });
        ASSERT_NE(caller_receiver, caller->graph->values.end());
        const auto reader_receiver = std::ranges::find_if(reader_report->graph->values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry &&
                   value.storage == std::optional<StorageLocation>{storage("register", 0x08U, 8U)};
        });
        ASSERT_NE(reader_receiver, reader_report->graph->values.end());
        const auto caller_receiver_occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{caller_key, SemanticNodeKind::value, caller_receiver->id});
        const auto reader_receiver_occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{reader_report->input.function.key, SemanticNodeKind::value,
                                     reader_receiver->id});
        ASSERT_TRUE(caller_receiver_occurrence);
        ASSERT_TRUE(reader_receiver_occurrence);
        EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::call_argument && relation.context_id == context_id &&
                   relation.source_occurrence == *caller_receiver_occurrence &&
                   relation.destination_occurrence == *reader_receiver_occurrence;
        })) << "The invocation context must bind the exact caller RCX entry to the reader's RCX formal.";
        const auto context_bindings = service->query_context_call_bindings(
            model, context_id, SemanticQueryPage{0U, 16U});
        ASSERT_TRUE(context_bindings) << context_bindings.error().message;
        EXPECT_GE(context_bindings->total_count, 1U);
        EXPECT_TRUE(std::ranges::any_of(context_bindings->rows, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::call_argument &&
                   relation.source_occurrence == *caller_receiver_occurrence &&
                   relation.destination_occurrence == *reader_receiver_occurrence &&
                   relation.boundary_occurrence.has_value();
        })) << "A client must obtain the guard's exact actual-to-formal substitution from the context posting.";
        EXPECT_TRUE(std::ranges::all_of(context_bindings->rows, [&](const SemanticRelationFact& relation) {
            return relation.context_id == context_id &&
                   (relation.kind == SemanticRelationKind::call_argument ||
                    relation.kind == SemanticRelationKind::call_return);
        })) << "The context query exposes only its primary boundary substitutions, not unrelated local facts.";

        if (context.typed_predicates.empty()) {
            EXPECT_EQ(caller->input.function.name, "psm_unknown_guard_caller")
                << "Only the intentionally unguarded caller may create the unconstrained view.";
            ++unrefined_context_count;
            continue;
        }
        const auto expected_discriminator = caller->input.function.name == "psm_vehicle_guarded_caller"
            ? std::optional<std::uint32_t>{1U}
            : caller->input.function.name == "psm_ped_guarded_caller" ? std::optional<std::uint32_t>{2U}
                                                                       : std::nullopt;
        ASSERT_TRUE(expected_discriminator)
            << "Only the Vehicle and Ped callsites in this reader fixture are expected to carry guards.";
        const auto predicate = std::ranges::find_if(context.typed_predicates, [](const SemanticGuardPredicate& item) {
            return item.predicate == GlobalDfgPredicateOperator::equal && item.right_occurrence.has_value() &&
                   item.left_width_bits == 32U && item.right_width_bits == 32U;
        });
        ASSERT_NE(predicate, context.typed_predicates.end());
        ASSERT_LT(*predicate->right_occurrence, model.occurrences.size());
        const auto& right = model.occurrences[*predicate->right_occurrence];
        ASSERT_EQ(right.function_index, context.function_index);
        ASSERT_EQ(right.kind, SemanticNodeKind::value);
        const auto raw_discriminator = std::ranges::find_if(caller->graph->values, [&](const GlobalDfgValue& value) {
            return value.id == right.local_id && value.constant_value.has_value();
        });
        ASSERT_NE(raw_discriminator, caller->graph->values.end());
        EXPECT_EQ(raw_discriminator->constant_value, *expected_discriminator)
            << "The contextual guard must preserve the exact fixture discriminator value.";

        const auto raw_tag_load = std::ranges::find_if(caller->graph->operations, [&](const GlobalDfgOperation& op) {
            return op.instruction_address == caller->input.function.key.entry && op.pcode_ordinal == 1U &&
                   op.low_pcode.opcode == PcodeOpcode::load;
        });
        ASSERT_NE(raw_tag_load, caller->graph->operations.end());
        ASSERT_TRUE(raw_tag_load->output);
        const auto raw_tag_occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{caller_key, SemanticNodeKind::value, *raw_tag_load->output});
        ASSERT_TRUE(raw_tag_occurrence);
        EXPECT_EQ(predicate->left_occurrence, *raw_tag_occurrence)
            << "The guard's compared subject must be the value loaded from the object's +0x08 discriminator field.";
        ASSERT_TRUE(predicate->comparison_operation_occurrence);
        ASSERT_LT(*predicate->comparison_operation_occurrence, model.occurrences.size());
        const auto& compare_occurrence = model.occurrences[*predicate->comparison_operation_occurrence];
        const auto raw_compare = std::ranges::find_if(caller->graph->operations, [&](const GlobalDfgOperation& op) {
            return op.instruction_address == caller->input.function.key.entry && op.pcode_ordinal == 2U &&
                   op.low_pcode.opcode == PcodeOpcode::int_equal;
        });
        ASSERT_NE(raw_compare, caller->graph->operations.end());
        EXPECT_EQ(compare_occurrence.function_index, context.function_index);
        EXPECT_EQ(compare_occurrence.local_id, raw_compare->id)
            << "The retained type guard must originate from this caller's exact equality operation.";
        typed_guard_caller_indexes.insert(context.function_index);
        verified_guard_discriminators.insert(*expected_discriminator);
    }
    EXPECT_EQ(verified_guard_discriminators, (std::set<std::uint32_t>{1U, 2U}))
        << "The same shared read must be reachable under two distinct, precisely recovered type guards.";
    EXPECT_EQ(typed_guard_caller_indexes.size(), 2U)
        << "The shared callee's static memory use must retain each guarded caller's typed context.";
    EXPECT_EQ(unrefined_context_count, 1U)
        << "A caller without a discriminator remains as an independent unconstrained alternative.";

    std::set<std::uint32_t> common_device_contexts;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument || relation.context_id >= model.contexts.size() ||
            relation.destination_occurrence >= model.occurrences.size())
            continue;
        const auto& destination = model.occurrences[relation.destination_occurrence];
        if (destination.function_index < model.functions.size() &&
            model.functions[destination.function_index].function == device_reader_input->function.key)
            common_device_contexts.insert(relation.context_id);
    }
    EXPECT_EQ(common_device_contexts.size(), 2U)
        << "The second shared callee must preserve separate Weapon and Tool callsite contexts.";
    std::set<std::uint32_t> device_discriminators;
    std::set<std::uint32_t> device_guarded_callers;
    for (const auto context_id : common_device_contexts) {
        ASSERT_LT(context_id, model.contexts.size());
        const auto& context = model.contexts[context_id];
        ASSERT_FALSE(context.typed_predicates.empty())
            << "Each device call context must expose a typed edge predicate.";
        const auto& predicate = context.typed_predicates.front();
        EXPECT_EQ(predicate.predicate, GlobalDfgPredicateOperator::equal);
        ASSERT_TRUE(predicate.right_occurrence);
        ASSERT_LT(*predicate.right_occurrence, model.occurrences.size());
        const auto& constant_occurrence = model.occurrences[*predicate.right_occurrence];
        ASSERT_LT(constant_occurrence.function_index, model.functions.size());
        const auto caller_key = model.functions[constant_occurrence.function_index].function;
        const auto caller = std::ranges::find_if(report_functions, [&](const auto& candidate) {
            return candidate.input.function.key == caller_key;
        });
        ASSERT_NE(caller, report_functions.end());
        const auto constant = std::ranges::find_if(caller->graph->values, [&](const auto& value) {
            return value.id == constant_occurrence.local_id && value.constant_value.has_value();
        });
        ASSERT_NE(constant, caller->graph->values.end());
        const auto discriminator = static_cast<std::uint32_t>(*constant->constant_value);
        device_discriminators.insert(discriminator);
        device_guarded_callers.insert(constant_occurrence.function_index);
        const auto guard_atom = " == const:" + std::to_string(discriminator) + ":4";
        EXPECT_EQ(count_text(context.predicate, guard_atom), 1U)
            << "Each invocation context should render its discriminator edge exactly once even when the query "
            << "reaches the same branch through the operation guard and predecessor CFG edge.";
    }
    EXPECT_EQ(device_discriminators, (std::set<std::uint32_t>{3U, 4U}));
    EXPECT_EQ(device_guarded_callers.size(), 2U);
    // Relation summaries may combine local and inherited contexts; repeated text must not obscure the route while
    // the typed guard alternatives continue to retain their distinct controlling CFG edges.
    for (const auto& relation : model.relations) {
        for (const auto discriminator : {1U, 2U, 3U, 4U}) {
            const auto guard_atom = " == const:" + std::to_string(discriminator) + ":4";
            if (relation.guard.find(guard_atom) != std::string::npos)
                EXPECT_EQ(count_text(relation.guard, guard_atom), 1U)
                    << "Readable relation guards should not repeat one discriminator proposition.";
        }
    }

    const auto tool_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        if (field.byte_offset != 0x24 || field.access_width_bytes != 4U ||
            field.operation_occurrence >= model.occurrences.size())
            return false;
        const auto function_index = model.occurrences[field.operation_occurrence].function_index;
        return function_index < model.functions.size() &&
               model.functions[function_index].function == tool_caller_input->function.key;
    });
    ASSERT_NE(tool_field, model.fields.end());
    ASSERT_TRUE(tool_field->content_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *tool_field->content_occurrence &&
               evidence.kind == SemanticTypeKind::floating_point;
    })) << "The Tool field's FLOAT_ADD use must remain floating-point evidence on the loaded contents.";

    // A static field observation remains one machine fact, while its object view must be visible through each
    // invocation context that binds a guarded caller's object to the shared callee formal.
    const auto reader_report_graph = std::ranges::find_if(report_functions, [](const auto& function) {
        return function.input.function.name == "psm_shared_object_reader";
    });
    ASSERT_NE(reader_report_graph, report_functions.end());
    const auto direct_field_access = std::ranges::find_if(reader_report_graph->graph->memory_accesses,
                                                          [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == 0x18;
    });
    ASSERT_NE(direct_field_access, reader_report_graph->graph->memory_accesses.end());
    const auto reader_manifest = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == reader_report_graph->input.function.key;
    });
    ASSERT_NE(reader_manifest, model.functions.end());
    const auto reader_function_index = static_cast<std::uint32_t>(reader_manifest - model.functions.begin());
    const auto direct_field_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == reader_function_index &&
               occurrence.kind == SemanticNodeKind::operation &&
               occurrence.local_id == direct_field_access->operation;
    });
    ASSERT_NE(direct_field_occurrence, model.occurrences.end());
    const auto direct_field_occurrence_index = static_cast<std::uint32_t>(
        direct_field_occurrence - model.occurrences.begin());
    const auto direct_field_index = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == direct_field_occurrence_index;
    });
    ASSERT_NE(direct_field_index, model.fields.end());
    const auto direct_field_index_value = static_cast<std::uint32_t>(direct_field_index - model.fields.begin());
    const auto stable_direct_field = stable_node_reference(model, direct_field_occurrence_index);
    ASSERT_TRUE(stable_direct_field);
    const auto contextual_views = service->find_node_views(model, *stable_direct_field);
    ASSERT_TRUE(contextual_views);
    const auto contextual_view_count = std::ranges::count_if(*contextual_views, [](const SemanticNodeViews& view) {
        return !view.contexts.empty() && !view.field_indexes.empty();
    });
    std::ostringstream contextual_view_diagnostic;
    for (const auto& view : *contextual_views) {
        contextual_view_diagnostic << " view(contexts=";
        for (const auto context : view.contexts)
            contextual_view_diagnostic << context << ',';
        contextual_view_diagnostic << "; fields=";
        for (const auto field : view.field_indexes)
            contextual_view_diagnostic << field << ',';
        if (view.invocation_route) {
            contextual_view_diagnostic << "; route="
                                       << (view.invocation_route->exact_complete ? "exact" :
                                           view.invocation_route->incomplete_reason) << '[';
            for (const auto relation_index : view.invocation_route->call_binding_relation_indexes) {
                if (relation_index >= model.relations.size())
                    continue;
                const auto& relation = model.relations[relation_index];
                contextual_view_diagnostic << semantic_function_name(
                    model.occurrences[relation.source_occurrence].function_index) << "->"
                    << semantic_function_name(model.occurrences[relation.destination_occurrence].function_index)
                    << "(strength=" << std::to_underlying(relation.strength)
                    << ",transform=" << std::to_underlying(relation.transformation) << ",src=";
                if (relation.source_bits)
                    contextual_view_diagnostic << relation.source_bits->begin_bit << ':'
                                               << relation.source_bits->end_bit;
                else
                    contextual_view_diagnostic << "?";
                contextual_view_diagnostic << ",dst=";
                if (relation.destination_bits)
                    contextual_view_diagnostic << relation.destination_bits->begin_bit << ':'
                                               << relation.destination_bits->end_bit;
                else
                    contextual_view_diagnostic << "?";
                contextual_view_diagnostic << "),";
            }
            contextual_view_diagnostic << ']';
        }
        contextual_view_diagnostic << ')';
    }
    EXPECT_GE(contextual_view_count, 3U)
        << "One static field operation must be queryable through all guarded and unrefined invocation views;"
        << contextual_view_diagnostic.str();
    for (const auto invocation_context : common_reader_contexts) {
        EXPECT_TRUE(std::ranges::any_of(*contextual_views, [&](const SemanticNodeViews& view) {
            return std::ranges::find(view.contexts, invocation_context) != view.contexts.end() &&
                   std::ranges::find(view.contexts, direct_field_index->context_id) != view.contexts.end() &&
                   std::ranges::find(view.field_indexes, direct_field_index_value) != view.field_indexes.end();
        })) << "Each invocation view must conjoin its caller guard with the callee-local field context.";
    }

    // Resolves a typed callsite context by its caller and callee function identities for route assertions.
    // @param caller_name Exact fixture function that supplies the actual argument.
    // @param callee_name Exact fixture function that owns the corresponding formal argument.
    // @return The unique invocation context or no value when the machine model has no such binding.
    const auto call_context_between = [&](std::string_view caller_name,
                                          std::string_view callee_name) -> std::optional<std::uint32_t> {
        for (const auto& relation : model.relations) {
            if (relation.kind != SemanticRelationKind::call_argument ||
                relation.context_id >= model.contexts.size() ||
                relation.source_occurrence >= model.occurrences.size() ||
                relation.destination_occurrence >= model.occurrences.size())
                continue;
            const auto caller_function = model.occurrences[relation.source_occurrence].function_index;
            const auto callee_function = model.occurrences[relation.destination_occurrence].function_index;
            if (caller_function < model.functions.size() && callee_function < model.functions.size() &&
                semantic_function_name(caller_function) == caller_name &&
                semantic_function_name(callee_function) == callee_name)
                return relation.context_id;
        }
        return std::nullopt;
    };
    const auto guarded_relay_context = call_context_between(
        "psm_vehicle_relay_guarded_caller", "psm_shared_object_relay");
    const auto relay_reader_context = call_context_between("psm_shared_object_relay", "psm_shared_object_reader");
    const auto adjusted_guard_context = call_context_between(
        "psm_ped_adjusted_relay_caller", "psm_adjusted_object_relay");
    const auto adjusted_reader_context = call_context_between("psm_adjusted_object_relay",
                                                               "psm_shared_object_reader");
    ASSERT_TRUE(guarded_relay_context);
    ASSERT_TRUE(relay_reader_context);
    ASSERT_TRUE(adjusted_guard_context);
    ASSERT_TRUE(adjusted_reader_context);
    ASSERT_FALSE(model.contexts[*guarded_relay_context].typed_predicates.empty());
    ASSERT_FALSE(model.contexts[*adjusted_guard_context].typed_predicates.empty());
    EXPECT_TRUE(model.contexts[*adjusted_guard_context].typed_predicates.front().predicate ==
                GlobalDfgPredicateOperator::equal);

    const auto exact_transitive_view = std::ranges::find_if(*contextual_views, [&](const SemanticNodeViews& view) {
        return view.invocation_route && view.invocation_route->exact_complete &&
               view.invocation_route->strength == SemanticEvidenceStrength::may &&
               view.invocation_route->call_binding_relation_indexes.size() == 2U &&
               view.invocation_route->context_ids ==
                   std::vector<std::uint32_t>{*guarded_relay_context, *relay_reader_context} &&
               std::ranges::find(view.field_indexes, direct_field_index_value) != view.field_indexes.end();
    });
    ASSERT_NE(exact_transitive_view, contextual_views->end())
        << "The Vehicle discriminator must project through the exact A-to-B-to-C receiver relay without upgrading may certainty."
        << contextual_view_diagnostic.str();
    EXPECT_NE(std::ranges::find(exact_transitive_view->contexts, *guarded_relay_context),
              exact_transitive_view->contexts.end());
    EXPECT_NE(std::ranges::find(exact_transitive_view->contexts, *relay_reader_context),
              exact_transitive_view->contexts.end());
    for (const auto direct_context : common_reader_contexts)
        EXPECT_EQ(std::ranges::find(exact_transitive_view->contexts, direct_context),
                  exact_transitive_view->contexts.end())
            << "An unrelated direct caller must not be conjoined into the transitive route.";
    ASSERT_EQ(exact_transitive_view->invocation_route->call_binding_relation_indexes.size(), 2U);
    const auto& outer_binding = model.relations[
        exact_transitive_view->invocation_route->call_binding_relation_indexes[0U]];
    const auto& inner_binding = model.relations[
        exact_transitive_view->invocation_route->call_binding_relation_indexes[1U]];
    ASSERT_LT(outer_binding.destination_occurrence, model.occurrences.size());
    ASSERT_LT(inner_binding.destination_occurrence, model.occurrences.size());
    EXPECT_EQ(semantic_function_name(model.occurrences[outer_binding.destination_occurrence].function_index),
              "psm_shared_object_relay");
    EXPECT_EQ(semantic_function_name(model.occurrences[inner_binding.destination_occurrence].function_index),
              "psm_shared_object_reader");

    const auto adjusted_transitive_view = std::ranges::find_if(*contextual_views, [&](const SemanticNodeViews& view) {
        return view.invocation_route && view.invocation_route->exact_complete &&
               view.invocation_route->context_ids == std::vector<std::uint32_t>{*adjusted_reader_context} &&
               std::ranges::find(view.field_indexes, direct_field_index_value) != view.field_indexes.end();
    });
    ASSERT_NE(adjusted_transitive_view, contextual_views->end())
        << "The adjusted child receiver must retain its exact local call boundary without inheriting the parent's Ped guard."
        << contextual_view_diagnostic.str();
    ASSERT_EQ(adjusted_transitive_view->invocation_route->call_binding_relation_indexes.size(), 1U);
    const auto adjusted_local_binding_index =
        adjusted_transitive_view->invocation_route->call_binding_relation_indexes.front();
    ASSERT_LT(adjusted_local_binding_index, model.relations.size());
    const auto& adjusted_local_binding = model.relations[adjusted_local_binding_index];
    ASSERT_LT(adjusted_local_binding.source_occurrence, model.occurrences.size());
    ASSERT_LT(adjusted_local_binding.destination_occurrence, model.occurrences.size());
    EXPECT_EQ(semantic_function_name(model.occurrences[adjusted_local_binding.source_occurrence].function_index),
              "psm_adjusted_object_relay");
    EXPECT_EQ(semantic_function_name(model.occurrences[adjusted_local_binding.destination_occurrence].function_index),
              "psm_shared_object_reader");
    EXPECT_EQ(std::ranges::find(adjusted_transitive_view->contexts, *adjusted_guard_context),
              adjusted_transitive_view->contexts.end())
        << "A parent discriminator cannot qualify an adjusted child pointer without an exact identity route.";

    std::string invocation_route_report{
        "\n## Transitive invocation-context routes\n\n"
        "Routes are shown outermost-caller first. Exact complete routes combine only their own typed contexts; "
        "an adjusted pointer stops at its local object root, so its exact relay-to-reader route does not inherit "
        "the parent's guard.\n\n"
        "| Queried field | Call route | Guard context chain | Route status |\n"
        "|---|---|---|---|\n"};
    const auto function_name_for_occurrence = [&](std::uint32_t occurrence_index) {
        if (occurrence_index >= model.occurrences.size())
            return std::string{"unknown"};
        const auto function_index = model.occurrences[occurrence_index].function_index;
        return function_index < model.functions.size()
            ? semantic_function_name(function_index) : std::string{"unknown"};
    };
    for (const auto& view : *contextual_views) {
        if (!view.invocation_route)
            continue;
        const auto& route = *view.invocation_route;
        std::string call_route;
        std::string guard_chain;
        for (std::size_t index = 0U; index < route.call_binding_relation_indexes.size(); ++index) {
            const auto relation_index = route.call_binding_relation_indexes[index];
            if (relation_index >= model.relations.size())
                continue;
            const auto& relation = model.relations[relation_index];
            if (index == 0U)
                call_route = function_name_for_occurrence(relation.source_occurrence);
            call_route += " -> " + function_name_for_occurrence(relation.destination_occurrence);
            const auto context_id = index < route.context_ids.size() ? route.context_ids[index]
                                                                      : std::numeric_limits<std::uint32_t>::max();
            if (context_id < model.contexts.size()) {
                if (!guard_chain.empty())
                    guard_chain += " AND ";
                guard_chain += model.contexts[context_id].predicate;
            }
        }
        if (guard_chain.empty())
            guard_chain = "no typed guard context";
        invocation_route_report += "| O" + std::to_string(direct_field_access->operation) + " / +0x18 | " +
            call_route + " | `" + guard_chain + "` | " +
            (route.exact_complete ? "exact mapping, " : "incomplete: ") +
            (route.exact_complete
                 ? std::string{route.strength == SemanticEvidenceStrength::must ? "must" : "may"}
                 : route.incomplete_reason) + " |\n";
    }
    EXPECT_LT(model.statistics.call_input_queries, 100U)
        << "The A-to-B-to-C-to-A boundary must terminate under the explicit resolver budget.";

    std::vector<std::string> must{
        "All eighteen independent machine bodies are indexed without source declarations or caller-selected roots.",
        "The shared guarded Entity reader exposes direct, embedded-subobject, nested-pointer, and affine-array "
        "accesses with their physical offsets.",
        "The Vehicle discriminator crosses an exact caller-to-relay-to-reader route, while an adjusted child "
        "receiver does not inherit its parent's Ped guard.",
        "Two independent discriminator families preserve Vehicle/Ped and Weapon/Tool field alternatives at offsets "
        "+0x50, +0x58, +0x20, and +0x24.",
        "Both hierarchies independently expose a +0x10 pointer slot and a separate pointee view with a +0x20 field.",
        "The independently owned +0x20 pointee views share one observed-layout shape candidate with exact support rows.",
        "The Entity inline-subobject read remains at +0x38 on the parent view, separate from its +0x10 pointer child.",
        "MegaPayload and MegaConfiguration remain separate untagged layouts outside either discriminator family.",
        "The standalone Configuration method retains a four-byte read and an eight-byte write at their exact offsets.",
        "The Tool's four-byte field retains floating-point use evidence from its arithmetic consumer.",
        "The fifth pointer argument is resolved through the caller's outgoing stack STORE into callee RSP+0x28.",
        "The packed transformation loads and stores a full 16-byte vector while selecting lane bits [32,64).",
        "The packed shape retains lane [32,64) as floating-point read/compute/write evidence alongside neighboring lanes.",
        "The recursive call component remains bounded and retains the explicit zero-counter stop branch."};
    std::vector<std::string> may{
        "The MegaEntity reader has separate kind-one, kind-two, and unrefined callsite alternatives.",
        "The MegaDevice reader has separate type-three and type-four callsite alternatives.",
        "The two nested pointee views have a compatible observed field shape, but machine evidence alone does not "
        "prove that they share one nominal type."};
    std::vector<std::string> must_not{
        "The source sketches do not establish nominal C++ inheritance or exact class names.",
        "A pointer field slot is not merged with the contents of its pointee, and an inline subobject is not treated "
        "as that pointee.",
        "Equal observed-layout shapes do not merge object groups or create a SameType relation.",
        "A computed SIMD lane is not widened into an exact 16-byte copy."};
    verify_semantic_reports(*global_dfg, "ProgramSemanticModelMegaInterproceduralRecovery",
                            "Composed whole-program fixture: two discriminator-based object families and two "
                            "untagged standalone types, guarded "
                            "subtype fields, nested object pointers, an affine array, a fifth Win64 stack argument, "
                            "a packed XMM round trip, exact and adjusted guarded caller relays, and a bounded "
                            "three-function recursive call component. The "
                            "source sketches are independent oracles; "
                            "the analyzer receives only Low P-code, ABI effects, and Graph service inputs.",
                            report_functions, model, std::move(must), std::move(may), std::move(must_not),
                            flow_origins, {}, {}, std::numeric_limits<std::size_t>::max(), {}, false,
                            std::move(invocation_route_report));

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" &&
               (span.outcome == "complete" || span.outcome == "partial");
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_context_call_bindings" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const recode::observability::telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.context_call_binding_match_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) > 0;
               });
    })) << "The indexed substitution query reports its bounded aggregate result through OpenTelemetry.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.find_node_views" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const recode::observability::telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.invocation_route_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) > 0;
               });
    })) << "Node-view telemetry must report the bounded number of invocation routes inspected.";
    EXPECT_FALSE(logs.logs().empty())
        << "The composed whole-program build should emit structured lifecycle diagnostics.";
}

} // namespace recode::services::class_recovery::mega_tests
