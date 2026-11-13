// Module purpose: This module keeps packed and wide-memory integration scenarios separate from broad class-recovery
// stress fixtures. It verifies that word-sized copies, byte-order projections, and read-modify-write bitfields retain
// their exact Global DFG provenance and produce reviewable paired semantic/raw reports.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.packed_integration_tests;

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

namespace recode::services::class_recovery::packed_integration_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
namespace telemetry = recode::observability::telemetry;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Finds a fixture operation without depending on private helpers in the neighboring test module.
/// @param graph Immutable local graph built from this fixture's Low P-code.
/// @param opcode Required operation kind.
/// @param output Optional output storage used to disambiguate repeated opcodes.
/// @return Matching operation or null when the fixture did not produce it.
[[nodiscard]] const GlobalDfgOperation* find_local_graph_operation(
    const GlobalDfgLocalGraph& graph, PcodeOpcode opcode,
    const std::optional<StorageLocation>& output = std::nullopt) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == opcode && (!output || candidate.low_pcode.output == output);
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds the SSA output created by an operation in the local immutable graph.
/// @param graph Immutable local graph containing operation and value identity tables.
/// @param operation_id Stable graph-local identity of the defining operation.
/// @return The output value identity, or no value when the operation has no output.
[[nodiscard]] std::optional<GlobalDfgId> find_local_operation_output(
    const GlobalDfgLocalGraph& graph, GlobalDfgId operation_id) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& candidate) {
        return candidate.defining_operation == operation_id;
    });
    if (found == graph.values.end())
        return std::nullopt;
    return found->id;
}

/// Builds a two-byte packed reader whose consumers exercise byte lanes and a masked sub-byte field.
/// @param name Stable function name used to keep the paired endian cases distinct.
/// @param entry Stable function entry used for operation and temporary-space identities.
/// @param memory_big_endian Provider byte-order metadata, or empty to model an unknown target mapping.
/// @return Machine-only Low P-code input with two SUBPIECE lanes and a masked field crossing bit logic.
/// @pre The fixture uses RCX as its object pointer under the test Microsoft x64 calling convention.
/// @post All partial consumers originate from one physical two-byte LOAD; no source-level field is supplied.
[[nodiscard]] GlobalDfgFunctionInput endian_sensitive_packed_reader_fixture(
    std::string name, std::uint64_t entry, std::optional<bool> memory_big_endian) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto word = storage("unique", entry + 0x108U, 2U);
    const auto low_byte = storage("unique", entry + 0x110U, 1U);
    const auto high_byte = storage("unique", entry + 0x118U, 1U);
    const auto shifted = storage("unique", entry + 0x120U, 2U);
    const auto masked = storage("unique", entry + 0x128U, 2U);
    const auto low_consumer = storage("unique", entry + 0x130U, 1U);
    const auto high_consumer = storage("unique", entry + 0x138U, 1U);
    const auto bit_consumer = storage("unique", entry + 0x140U, 2U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, address, {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, word,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, low_byte, {word, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, high_byte, {word, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::int_right, shifted, {word, storage("const", 1U, 2U)}),
            operation(PcodeOpcode::int_and, masked, {shifted, storage("const", 7U, 2U)}),
            operation(PcodeOpcode::int_add, low_consumer, {low_byte, storage("const", 1U, 1U)}),
            operation(PcodeOpcode::int_add, high_consumer, {high_byte, storage("const", 1U, 1U)}),
            operation(PcodeOpcode::int_add, bit_consumer, {masked, storage("const", 1U, 2U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 2U), {bit_consumer}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 2U)}),
        }, return_flow()),
    });
    input.memory_big_endian = memory_big_endian;
    const auto profile = microsoft_x64_test_profile();
    if (profile && *profile)
        input.calling_convention_profile = **profile;
    return input;
}

/// Builds a big-endian 16-bit read-modify-write path whose selected eight value bits cross a byte boundary.
/// @param entry Stable function entry used for Low P-code operation identities.
/// @return Machine-only fixture with exact shift, mask, arithmetic, INSERT, LOAD, and STORE operations.
/// @pre Microsoft x64 RCX contains the object pointer and the target memory byte order is big-endian.
/// @post The field value bits [0,8) map to two distinct physical intervals in the same two-byte access.
[[nodiscard]] GlobalDfgFunctionInput big_endian_scattered_field_fixture(std::uint64_t entry) {
    constexpr std::string_view name{"big_endian_scattered_field_update"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 2U);
    const auto shifted_lane = storage("unique", entry + 0x110U, 2U);
    const auto lane_value = storage("unique", entry + 0x118U, 2U);
    const auto updated_lane = storage("unique", entry + 0x120U, 2U);
    const auto recomposed_word = storage("unique", entry + 0x128U, 2U);
    auto input = function_input(std::string{name}, "ram", entry, {
        instruction(std::string{name}, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted_lane,
                      {loaded_word, storage("const", 4U, 2U)}),
            operation(PcodeOpcode::int_and, lane_value,
                      {shifted_lane, storage("const", 0xffU, 2U)}),
            operation(PcodeOpcode::int_add, updated_lane,
                      {lane_value, storage("const", 1U, 2U)}),
            operation(PcodeOpcode::insert, recomposed_word,
                      {loaded_word, updated_lane, storage("const", 4U, 4U), storage("const", 8U, 4U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, recomposed_word}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = true;
    const auto profile = microsoft_x64_test_profile();
    if (profile && *profile)
        input.calling_convention_profile = **profile;
    return input;
}

/// Builds a little-endian packed-wire reader with several physical spans over the same eight-byte prefix.
/// @param entry Stable function entry used for instruction and unique-space identities.
/// @return Machine-only function input reading +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B.
/// @pre RCX is the wire-buffer base and the provider establishes little-endian memory order.
/// @post The flags value is shifted and masked so its logical bits [2,5) remain observable through value flow.
[[nodiscard]] GlobalDfgFunctionInput packed_wire_span_fixture(std::uint64_t entry) {
    const std::string name{"fx_packed_read"};
    const auto wire = storage("register", 0x08U, 8U);
    const auto opcode_address = storage("unique", entry + 0x100U, 8U);
    const auto opcode = storage("unique", entry + 0x108U, 1U);
    const auto length_address = storage("unique", entry + 0x110U, 8U);
    const auto length = storage("unique", entry + 0x118U, 2U);
    const auto flags_address = storage("unique", entry + 0x120U, 8U);
    const auto flags = storage("unique", entry + 0x128U, 1U);
    const auto shifted_state = storage("unique", entry + 0x130U, 1U);
    const auto state = storage("unique", entry + 0x138U, 1U);
    const auto payload_address = storage("unique", entry + 0x140U, 8U);
    const auto payload = storage("unique", entry + 0x148U, 4U);
    const auto raw_address = storage("unique", entry + 0x150U, 8U);
    const auto raw = storage("unique", entry + 0x158U, 8U);
    const auto opcode_wide = storage("unique", entry + 0x160U, 4U);
    const auto length_wide = storage("unique", entry + 0x168U, 4U);
    const auto state_wide = storage("unique", entry + 0x170U, 4U);
    const auto opcode_and_length = storage("unique", entry + 0x178U, 4U);
    const auto header_sum = storage("unique", entry + 0x180U, 4U);
    const auto payload_sum = storage("unique", entry + 0x188U, 4U);
    const auto payload_sum_wide = storage("unique", entry + 0x190U, 8U);
    const auto observed_sum = storage("unique", entry + 0x198U, 8U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, opcode_address, {wire, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, opcode,
                      {storage("const", 1U, 8U), opcode_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, length_address, {wire, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::load, length,
                      {storage("const", 1U, 8U), length_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, flags_address, {wire, storage("const", 3U, 8U)}),
            operation(PcodeOpcode::load, flags,
                      {storage("const", 1U, 8U), flags_address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted_state, {flags, storage("const", 2U, 1U)}),
            operation(PcodeOpcode::int_and, state, {shifted_state, storage("const", 7U, 1U)}),
            operation(PcodeOpcode::int_add, payload_address, {wire, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, raw_address, {wire, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, raw,
                      {storage("const", 1U, 8U), raw_address}, memory_space("ram")),
            operation(PcodeOpcode::int_zext, opcode_wide, {opcode}),
            operation(PcodeOpcode::int_zext, length_wide, {length}),
            operation(PcodeOpcode::int_zext, state_wide, {state}),
            operation(PcodeOpcode::int_add, opcode_and_length, {opcode_wide, length_wide}),
            operation(PcodeOpcode::int_add, header_sum, {opcode_and_length, state_wide}),
            operation(PcodeOpcode::int_add, payload_sum, {header_sum, payload}),
            operation(PcodeOpcode::int_zext, payload_sum_wide, {payload_sum}),
            operation(PcodeOpcode::int_add, observed_sum, {raw, payload_sum_wide}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {observed_sum}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds conditional integer and floating-point interpretations of the same eight-byte object prefix.
/// @param entry Stable function entry used for instruction and unique-space identities.
/// @return Machine-only CFG with either one 64-bit floating load at +0 or 32-bit integer loads at +0/+4.
/// @pre RCX is the shared buffer base, RDX is a truthy view selector, and memory is little-endian.
/// @post The floating and integer reads occupy separate complete branch contexts over one receiver value.
[[nodiscard]] GlobalDfgFunctionInput conditional_overlap_view_fixture(std::uint64_t entry) {
    const std::string name{"fx_union_views"};
    const auto bytes = storage("register", 0x08U, 8U);
    const auto as_float = storage("register", 0x10U, 8U);
    const auto choose_float = storage("unique", entry + 0x100U, 1U);
    const auto integer_low_address = storage("unique", entry + 0x108U, 8U);
    const auto integer_low = storage("unique", entry + 0x110U, 4U);
    const auto integer_high_address = storage("unique", entry + 0x118U, 8U);
    const auto integer_high = storage("unique", entry + 0x120U, 4U);
    const auto integer_sum = storage("unique", entry + 0x128U, 4U);
    const auto integer_sum_wide = storage("unique", entry + 0x130U, 8U);
    const auto floating_address = storage("unique", entry + 0x138U, 8U);
    const auto floating_value = storage("unique", entry + 0x140U, 8U);
    const auto floating_observation = storage("unique", entry + 0x148U, 8U);
    const auto floating_target = entry + 0x10U;
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_not_equal, choose_float,
                      {as_float, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", floating_target, 8U), choose_float}),
        }, conditional_flow("ram", floating_target)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_add, integer_low_address, {bytes, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, integer_low,
                      {storage("const", 1U, 8U), integer_low_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, integer_high_address, {bytes, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, integer_high,
                      {storage("const", 1U, 8U), integer_high_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, integer_sum, {integer_low, integer_high}),
            operation(PcodeOpcode::int_zext, integer_sum_wide, {integer_sum}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {integer_sum_wide}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, floating_target}, {
            operation(PcodeOpcode::int_add, floating_address, {bytes, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, floating_value,
                      {storage("const", 1U, 8U), floating_address}, memory_space("ram")),
            operation(PcodeOpcode::float_add, floating_observation,
                      {floating_value, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0x100U, 8U), {floating_observation}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0x100U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds a numeric record reader whose Low P-code separates scalar uses from an actual nested dereference.
/// @param entry Stable code entry used for instruction and temporary-storage identities.
/// @return Machine-only graph reading flags, f32/f64 values, a pointer candidate, and its +4 child field.
/// @pre RCX contains the record address and the fixture provider uses little-endian memory.
/// @post The flags value reaches signed and unsigned comparisons, while the loaded payload is dereferenced only
///       after a non-null branch and the floating-point velocity is never used as an address.
[[nodiscard]] GlobalDfgFunctionInput numeric_record_type_fixture(std::uint64_t entry) {
    const std::string name{"fx_numeric_uses"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto flags_address = storage("unique", entry + 0x100U, 8U);
    const auto flags = storage("unique", entry + 0x108U, 4U);
    const auto mass_address = storage("unique", entry + 0x110U, 8U);
    const auto mass = storage("unique", entry + 0x118U, 4U);
    const auto velocity_address = storage("unique", entry + 0x120U, 8U);
    const auto velocity = storage("unique", entry + 0x128U, 8U);
    const auto payload_address = storage("unique", entry + 0x130U, 8U);
    const auto payload = storage("unique", entry + 0x138U, 8U);
    const auto scaled_mass = storage("unique", entry + 0x140U, 4U);
    const auto adjusted_velocity = storage("unique", entry + 0x148U, 8U);
    const auto velocity_bits_plus_one = storage("unique", entry + 0x150U, 8U);
    const auto signed_flags_predicate = storage("unique", entry + 0x158U, 1U);
    const auto unsigned_flags_predicate = storage("unique", entry + 0x160U, 1U);
    const auto has_payload = storage("unique", entry + 0x168U, 1U);
    const auto child_address = storage("unique", entry + 0x170U, 8U);
    const auto child_value = storage("unique", entry + 0x178U, 4U);
    const auto child_value_plus_one = storage("unique", entry + 0x180U, 4U);
    const auto child_entry = entry + 2U;
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, flags_address, {receiver, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, flags,
                      {storage("const", 1U, 8U), flags_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, mass_address, {receiver, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, mass,
                      {storage("const", 1U, 8U), mass_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, velocity_address, {receiver, storage("const", 8U, 8U)}),
            operation(PcodeOpcode::load, velocity,
                      {storage("const", 1U, 8U), velocity_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::float_mult, scaled_mass,
                      {mass, storage("const", 0x411cf5c3U, 4U)}),
            operation(PcodeOpcode::float_add,
                      adjusted_velocity, {velocity, storage("const", 0x3ff8000000000000ULL, 8U)}),
            // The same floating result is deliberately reinterpreted as integer bits at a separate use site.
            operation(PcodeOpcode::int_add, velocity_bits_plus_one,
                      {adjusted_velocity, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::int_sless, signed_flags_predicate, {flags, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::int_less, unsigned_flags_predicate, {flags, storage("const", 7U, 4U)}),
            operation(PcodeOpcode::int_not_equal, has_payload, {payload, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", child_entry, 8U), has_payload}),
        }, conditional_flow("ram", child_entry)),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}),
        }, return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, child_entry}, {
            operation(PcodeOpcode::int_add, child_address, {payload, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, child_value,
                      {storage("const", 1U, 8U), child_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, child_value_plus_one,
                      {child_value, storage("const", 1U, 4U)}),
            // The child arithmetic result is intentionally not a RETURN operand; RETURN carries the control target.
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds a caller that receives a 128-bit value in XMM0 and also observes an unrelated opaque 16-byte memory span.
/// @param entry Stable code entry used for instruction and temporary-storage identities.
/// @param vector_source_entry Direct callee address whose vector-class return slot is XMM0.
/// @param profile Established ABI profile used to resolve the callee's vector return register.
/// @return Machine-only graph that reads the returned vector, extracts two scalar lanes, and retains an opaque read.
/// @pre The callee exists in the same Global DFG service and returns exactly 16 bytes through XMM0.
/// @post The call effect is a vector return, while the unrelated memory load remains untyped by width alone.
[[nodiscard]] GlobalDfgFunctionInput simd_scalar_lane_fixture(
    std::uint64_t entry, std::uint64_t vector_source_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"fx_numeric_simd"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto packed_bytes = storage("unique", entry + 0x108U, 16U);
    const auto float_lane = storage("unique", entry + 0x118U, 4U);
    const auto integer_lane = storage("unique", entry + 0x120U, 4U);
    const auto scaled_float_lane = storage("unique", entry + 0x128U, 4U);
    const auto incremented_integer_lane = storage("unique", entry + 0x130U, 4U);
    const auto opaque_address = storage("unique", entry + 0x138U, 8U);
    const auto opaque_bytes = storage("unique", entry + 0x140U, 16U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, opaque_address, {receiver, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, opaque_bytes,
                      {storage("const", 1U, 8U), opaque_address}, memory_space("ram")),
            operation(PcodeOpcode::call, std::nullopt, {storage("const", vector_source_entry, 8U)}),
            operation(PcodeOpcode::copy, packed_bytes, {storage("register", 0x100U, 16U)}),
            operation(PcodeOpcode::subpiece, float_lane, {packed_bytes, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, integer_lane, {packed_bytes, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, scaled_float_lane,
                      {float_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, incremented_integer_lane,
                      {integer_lane, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a direct callee that returns an exact 128-bit memory payload through the Microsoft x64 vector return slot.
/// @param entry Stable address of the function body and its temporary-storage identities.
/// @param profile Established ABI profile whose vector-class return slot is the full XMM0 range.
/// @return Machine-only graph with a 16-byte load, scalar SUBPIECE uses, and an unchanged XMM0 return.
/// @pre RCX points to a little-endian byte buffer and the profile resolves a 16-byte vector return in XMM0.
/// @post Only the ABI result role supplies vector-use evidence; the memory width alone remains insufficient.
[[nodiscard]] GlobalDfgFunctionInput vector_source_fixture(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    const std::string name{"fx_vector_source"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto vector_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_vector = storage("unique", entry + 0x108U, 16U);
    const auto float_lane = storage("unique", entry + 0x118U, 4U);
    const auto integer_lane = storage("unique", entry + 0x120U, 4U);
    const auto scaled_float_lane = storage("unique", entry + 0x128U, 4U);
    const auto incremented_integer_lane = storage("unique", entry + 0x130U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, vector_address, {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::load, loaded_vector,
                      {storage("const", 1U, 8U), vector_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, float_lane, {loaded_vector, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, integer_lane, {loaded_vector, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, scaled_float_lane,
                      {float_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, incremented_integer_lane,
                      {integer_lane, storage("const", 1U, 4U)}),
            // The vector result is the XMM0 machine state written here; RETURN's input is only a control target.
            operation(PcodeOpcode::copy, storage("register", 0x100U, 16U), {loaded_vector}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    input.calling_convention_profile = profile;
    return input;
}

/// Verifies an eight-byte memory copy preserves its full payload while SUBPIECE consumers expose typed four-byte
/// lanes. A later four-byte access confirms that field observations keep byte address and logical bit range distinct.
TEST(ClassRecoveryPackedIntegration, PreservesWideWordCopyAndReportsSubpieceFieldLanes) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x821000U;
    const std::string function_name{"wide_word_copy_and_subpiece"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 8U);
    const auto low_lane = storage("unique", entry + 0x110U, 4U);
    const auto high_lane = storage("unique", entry + 0x114U, 4U);
    const auto scaled_low_lane = storage("unique", entry + 0x118U, 4U);
    const auto incremented_high_lane = storage("unique", entry + 0x11cU, 4U);
    const auto destination_address = storage("unique", entry + 0x120U, 8U);
    const auto reread_base = storage("unique", entry + 0x128U, 8U);
    const auto reread_address = storage("unique", entry + 0x12cU, 8U);
    const auto reread_high_lane = storage("unique", entry + 0x130U, 4U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, low_lane,
                      {loaded_word, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, high_lane,
                      {loaded_word, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::float_mult, scaled_low_lane,
                      {low_lane, storage("const", 0x40000000U, 4U)}),
            operation(PcodeOpcode::int_add, incremented_high_lane,
                      {high_lane, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::int_add, destination_address,
                      {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), destination_address, loaded_word}, memory_space("ram")),
            operation(PcodeOpcode::int_add, reread_base,
                      {receiver, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_sub, reread_address,
                      {reread_base, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, reread_high_lane,
                      {storage("const", 1U, 8U), reread_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {reread_high_lane}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto wide_load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 8U});
    const auto wide_store = find_local_graph_operation(*graph, PcodeOpcode::store);
    const auto low_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x110U, 4U});
    const auto high_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x114U, 4U});
    ASSERT_NE(wide_load, nullptr);
    ASSERT_NE(wide_store, nullptr);
    ASSERT_NE(low_extract, nullptr);
    ASSERT_NE(high_extract, nullptr);
    const auto loaded_value = find_local_operation_output(*graph, wide_load->id);
    const auto low_value = find_local_operation_output(*graph, low_extract->id);
    const auto high_value = find_local_operation_output(*graph, high_extract->id);
    const auto reread_operation = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x130U, 4U});
    ASSERT_NE(reread_operation, nullptr);
    const auto reread_value = find_local_operation_output(*graph, reread_operation->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(low_value);
    ASSERT_TRUE(high_value);
    ASSERT_TRUE(reread_value);
    const auto reread_access = std::ranges::find_if(graph->memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.operation == reread_operation->id;
    });
    ASSERT_NE(reread_access, graph->memory_accesses.end());
    ASSERT_TRUE(reread_access->normalized_base);
    EXPECT_EQ(reread_access->normalized_base->space.name(), "register");
    EXPECT_EQ(reread_access->normalized_base->offset, 0x08U);
    EXPECT_EQ(reread_access->normalized_base->size, 8U);
    EXPECT_EQ(reread_access->normalized_offset, std::optional<std::int64_t>{0x1c});

    const auto model_result = class_recovery->build(*global_dfg, "wide-word-copy-subpiece-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto occurrence_for = [&](GlobalDfgId value) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::value && occurrence.local_id == value &&
                   occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == input.function.key;
        });
    };
    const auto low_occurrence = occurrence_for(*low_value);
    const auto high_occurrence = occurrence_for(*high_value);
    const auto loaded_occurrence = occurrence_for(*loaded_value);
    ASSERT_NE(low_occurrence, model.occurrences.end());
    ASSERT_NE(high_occurrence, model.occurrences.end());
    ASSERT_NE(loaded_occurrence, model.occurrences.end());
    const auto low_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.cbegin(), low_occurrence));
    const auto high_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.cbegin(), high_occurrence));
    const auto loaded_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.cbegin(), loaded_occurrence));

    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "The physical source read remains one eight-byte memory operation.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 0x18 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "Copying the unchanged word remains one eight-byte write instead of two invented stores.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{0U, 32U} && field.content_occurrence == low_index;
    })) << "The low SUBPIECE lane is a four-byte logical view over the original wide read.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.access_width_bytes == 8U &&
               field.logical_bits == SemanticBitRange{32U, 64U} && field.content_occurrence == high_index;
    })) << "The high SUBPIECE lane retains its source bit offset and exact narrow value.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x1c && field.access_width_bytes == 4U;
    })) << "A later dword read remains a four-byte access at the copied word's high-half address.";

    const auto forward = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}});
    /// Matches one exact extraction edge while keeping source and destination bit coordinates explicit.
    /// @param source Source SSA value ID expected at the wide container.
    /// @param destination Destination SSA value ID produced by SUBPIECE.
    /// @param source_range Selected interval inside the original eight-byte value.
    /// @return True if the forward query exposes the exact range-preserving extraction.
    const auto has_exact_extract = [&](GlobalDfgId source, GlobalDfgId destination,
                                      GlobalDfgBitRange source_range) {
        return std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source && !transition.source->is_operation && transition.source->id == source &&
                   !transition.destination.is_operation && transition.destination.id == destination &&
                   transition.operation == PcodeOpcode::subpiece &&
                   transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                   transition.source_ranges == std::vector<GlobalDfgBitRange>{source_range} &&
                   transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}};
        });
    };
    EXPECT_TRUE(has_exact_extract(*loaded_value, *low_value, {0U, 32U}));
    EXPECT_TRUE(has_exact_extract(*loaded_value, *high_value, {32U, 64U}));
    const auto copied_lane_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *reread_value, graph->graph_version, {{0U, 32U}}});
    EXPECT_TRUE(std::ranges::any_of(copied_lane_flow.transitions, [&](const auto& transition) {
        return transition.source && !transition.source->is_operation &&
               transition.source->id == *loaded_value && !transition.destination.is_operation &&
               transition.destination.id == *reread_value && transition.operation == PcodeOpcode::load &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{32U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}};
    })) << "The narrow reread at +0x1c must trace through the +0x18 wide STORE to bits [32,64) of the original LOAD."
         << " Backward flow was incomplete=" << copied_lane_flow.incomplete
         << ", reason=" << copied_lane_flow.incomplete_reason << ", transitions="
         << copied_lane_flow.transitions.size();
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence == low_index && relation.transformation ==
                   SemanticTransformationKind::computed && relation.source_bits == SemanticBitRange{0U, 32U};
    })) << "FLOAT_MULT may depend on the low lane but cannot make its output an exact copy.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.source_occurrence == high_index && relation.transformation ==
                   SemanticTransformationKind::computed && relation.source_bits == SemanticBitRange{0U, 32U};
    })) << "The integer update remains computed influence from the extracted high lane.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == low_index && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == high_index && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == loaded_index && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.subject_bits == SemanticBitRange{0U, 32U};
    })) << "The low-lane floating-point requirement reaches only bits [0,32) of the loaded 64-bit word.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == loaded_index && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.subject_bits == SemanticBitRange{32U, 64U};
    })) << "The high-lane integer requirement reaches only bits [32,64) of the loaded 64-bit word.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == loaded_index && evidence.kind == SemanticTypeKind::floating_point &&
               !evidence.has_explicit_subject_bits();
    })) << "A lane interpretation must not be widened to the entire source word.";
    const auto ranged_snapshot = class_recovery->encode_snapshot(model);
    ASSERT_TRUE(ranged_snapshot) << ranged_snapshot.error().message;
    const auto restored_ranged_model = class_recovery->decode_snapshot(*ranged_snapshot);
    ASSERT_TRUE(restored_ranged_model) << restored_ranged_model.error().message;
    EXPECT_TRUE(std::ranges::any_of((*restored_ranged_model)->type_evidence,
                                    [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == loaded_index && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.subject_bits == SemanticBitRange{0U, 32U};
    })) << "Snapshot round trips must retain lane coordinates instead of persisting them as whole-value types.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct WideRecord { unsigned char prefix[0x10]; unsigned long long packed_word; "
        "unsigned long long copied_word; };\n"
        "void copy_and_inspect(WideRecord *p) {\n"
        "    unsigned long long word = *(unsigned long long *)((char *)p + 0x10);\n"
        "    *(unsigned long long *)((char *)p + 0x18) = word;\n"
        "    float low = bit_cast<float>((unsigned int)word) * 2.0f;\n"
        "    unsigned int high = (unsigned int)(word >> 32) + 1;\n"
        "    unsigned int reread = *(unsigned int *)((char *)p + 0x1c);\n"
        "    (void)low; (void)high; (void)reread;\n"
        "}"}};
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *high_value, graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *reread_value, graph->graph_version, {{0U, 32U}}}};
    verify_semantic_reports(*global_dfg, "WideWordCopyAndSubpieceFieldLanes",
                            "An eight-byte memory word is copied intact to a second offset. Later SUBPIECE users "
                            "interpret the source word as separate four-byte low and high lanes, while an independent "
                            "four-byte LOAD observes the copied high-half address.",
                            report_functions, model,
                            {"The physical copy is one eight-byte LOAD and one eight-byte STORE.",
                             "SUBPIECE exposes source intervals [0,32) and [32,64) as distinct four-byte values.",
                             "The later memory access remains four bytes at object offset +0x1c."},
                            {"The low lane has floating-point use evidence and the high lane has integer use evidence."},
                            {"Neither arithmetic result is an exact copy of its input lane.",
                             "The wide STORE is not split into two fictional four-byte writes."},
                            flow_origins);
}

/// Verifies a packed word can be decomposed and recomposed as a pure bit-range transfer without an artificial scalar
/// consumer. The sole downstream use is a real memory STORE, so read/write field evidence must come from PIECE and
/// SUBPIECE mappings rather than a fabricated COPY, arithmetic sink, or source-level declaration.
TEST(ClassRecoveryPackedIntegration, RecoversPureSubpiecePieceStoreWithoutArtificialSink) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x821800U;
    const std::string function_name{"pure_subpiece_piece_memory_copy"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 8U);
    const auto low_lane = storage("unique", entry + 0x110U, 4U);
    const auto high_lane = storage("unique", entry + 0x118U, 4U);
    const auto recomposed_word = storage("unique", entry + 0x120U, 8U);
    const auto destination_address = storage("unique", entry + 0x128U, 8U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x18U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(PcodeOpcode::subpiece, low_lane,
                      {loaded_word, storage("const", 0U, 4U)}),
            operation(PcodeOpcode::subpiece, high_lane,
                      {loaded_word, storage("const", 4U, 4U)}),
            operation(PcodeOpcode::piece, recomposed_word, {high_lane, low_lane}),
            operation(PcodeOpcode::int_add, destination_address,
                      {receiver, storage("const", 0x28U, 8U)}),
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), destination_address, recomposed_word}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->memory_accesses.size(), 2U)
        << "The fixture contains one eight-byte LOAD and one eight-byte STORE, without synthetic memory effects.";
    const auto load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 8U});
    const auto low_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x110U, 4U});
    const auto high_extract = find_local_graph_operation(
        *graph, PcodeOpcode::subpiece, StorageLocation{"unique", entry + 0x118U, 4U});
    const auto piece = find_local_graph_operation(
        *graph, PcodeOpcode::piece, StorageLocation{"unique", entry + 0x120U, 8U});
    const auto store = find_local_graph_operation(*graph, PcodeOpcode::store);
    ASSERT_NE(load, nullptr);
    ASSERT_NE(low_extract, nullptr);
    ASSERT_NE(high_extract, nullptr);
    ASSERT_NE(piece, nullptr);
    ASSERT_NE(store, nullptr);
    const auto loaded_value = find_local_operation_output(*graph, load->id);
    const auto low_value = find_local_operation_output(*graph, low_extract->id);
    const auto high_value = find_local_operation_output(*graph, high_extract->id);
    const auto recomposed_value = find_local_operation_output(*graph, piece->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(low_value);
    ASSERT_TRUE(high_value);
    ASSERT_TRUE(recomposed_value);
    EXPECT_TRUE(std::ranges::none_of(graph->operations, [&](const GlobalDfgOperation& candidate) {
        const bool payload_arithmetic =
            candidate.low_pcode.opcode == PcodeOpcode::int_add ||
            candidate.low_pcode.opcode == PcodeOpcode::int_sub ||
            candidate.low_pcode.opcode == PcodeOpcode::float_add ||
            candidate.low_pcode.opcode == PcodeOpcode::float_sub ||
            candidate.low_pcode.opcode == PcodeOpcode::float_mult;
        const bool consumes_payload = std::ranges::any_of(candidate.inputs, [&](GlobalDfgId value) {
            return value == *loaded_value || value == *low_value || value == *high_value ||
                   value == *recomposed_value;
        });
        return candidate.low_pcode.opcode == PcodeOpcode::copy || (payload_arithmetic && consumes_payload);
    })) << "No data COPY or arithmetic operation is inserted to make the lane transfer observable.";

    const auto model_result = class_recovery->build(*global_dfg, "pure-subpiece-piece-store-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    /// Checks a recovered source or destination word for the requested physical lane observation.
    /// @param is_write True selects STORE evidence; false selects LOAD evidence.
    /// @param bits Exact half-open physical bit interval expected in the eight-byte access.
    /// @return True when an observation retains the access width and exact contiguous memory range.
    const auto has_lane = [&](bool is_write, SemanticBitRange bits) {
        return std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
            return field.is_write == is_write && field.access_width_bytes == 8U &&
                   field.byte_offset == (is_write ? 0x28 : 0x18) && field.logical_bits == bits;
        });
    };
    EXPECT_TRUE(has_lane(false, {0U, 32U}))
        << "The low SUBPIECE maps to source memory bits [0,32) without needing a later scalar use.";
    EXPECT_TRUE(has_lane(false, {32U, 64U}))
        << "The high SUBPIECE maps to source memory bits [32,64) as a separate lane.";
    EXPECT_TRUE(has_lane(true, {0U, 32U}))
        << "The low PIECE input remains visible in the destination STORE's physical write coverage.";
    EXPECT_TRUE(has_lane(true, {32U, 64U}))
        << "The high PIECE input remains visible in the destination STORE's physical write coverage.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x18 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "The exact eight-byte LOAD remains represented alongside its two logical lane views.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 0x28 && field.access_width_bytes == 8U &&
               !field.logical_bits;
    })) << "PIECE reconstruction remains one physical eight-byte STORE, not two invented stores.";

    const auto forward = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}});
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *loaded_value &&
               !transition.destination.is_operation && transition.destination.id == *low_value &&
               transition.operation == PcodeOpcode::subpiece && transition.source_ranges ==
                   std::vector<GlobalDfgBitRange>{{0U, 32U}} && transition.destination_ranges ==
                   std::vector<GlobalDfgBitRange>{{0U, 32U}};
    })) << "The low lane route comes directly from the exact source word interval.";
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *high_value &&
               !transition.destination.is_operation && transition.destination.id == *recomposed_value &&
               transition.operation == PcodeOpcode::piece && transition.source_ranges ==
                   std::vector<GlobalDfgBitRange>{{0U, 32U}} && transition.destination_ranges ==
                   std::vector<GlobalDfgBitRange>{{32U, 64U}};
    })) << "PIECE places the high lane in destination bits [32,64) while preserving the low lane in parallel.";
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.destination.is_operation && transition.destination.id == store->id &&
               transition.operation == PcodeOpcode::store && transition.source &&
               transition.source->id == *recomposed_value;
    })) << "Both exact lane paths converge on the real memory STORE.";
    EXPECT_FALSE(forward.incomplete) << "The finite load-to-store transfer should be completely traversable.";
    EXPECT_GT(model.statistics.value_flow_queries, 0U);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build" || span.name == "class_recovery.packed_value_flow";
    })) << "The fixture still exercises the instrumented semantic-model operation.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct PackedCopy { unsigned char reserved[0x18]; unsigned long long source; "
        "unsigned char reserved_20[8]; unsigned long long destination; };\n"
        "void copy_by_lanes(PackedCopy *p) {\n"
        "    unsigned long long word = *(unsigned long long *)((char *)p + 0x18);\n"
        "    unsigned int low = (unsigned int)word;\n"
        "    unsigned int high = (unsigned int)(word >> 32);\n"
        "    unsigned long long rebuilt = ((unsigned long long)high << 32) | low;\n"
        "    *(unsigned long long *)((char *)p + 0x28) = rebuilt;\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "PureSubpiecePieceStoreNeedsNoArtificialSink",
        "A word is split into exact four-byte lanes, recomposed with PIECE, and written as one word. The fixture "
        "contains no data arithmetic or artificial scalar sink; its real STORE is the only downstream use.",
        report_functions, model,
        {"One physical eight-byte LOAD and one physical eight-byte STORE remain visible.",
         "SUBPIECE and PIECE expose both exact lane mappings in both read and write observations.",
         "The backward and forward routes reach the original LOAD and real destination STORE."},
        {"The two lane views are retained as exact subranges of their respective eight-byte accesses."},
        {"The fixture requires a synthetic COPY or arithmetic consumer to discover either lane.",
         "The two lanes are rendered as unrelated physical accesses or as a computed dependency."},
        {GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{input.function.key, *recomposed_value, graph->graph_version, {{0U, 64U}}}},
        {GlobalDfgSliceOrigin{input.function.key, *loaded_value, false, graph->graph_version}});
}

/// Verifies a runtime-selected shift remains a conservative dependency on both payload and selector instead of
/// becoming a fabricated fixed bitfield. The returned mask is a real use, but it cannot reveal a stable source lane.
TEST(ClassRecoveryPackedIntegration, PackedDynamicShiftKeepsWholeWordAndSelectorDependencyConservative) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x821a00U;
    const std::string function_name{"dynamic_shift_packed_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto selector = storage("register", 0x10U, 8U);
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_word = storage("unique", entry + 0x108U, 8U);
    const auto shifted_word = storage("unique", entry + 0x110U, 8U);
    const auto masked_value = storage("unique", entry + 0x118U, 8U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, address,
                      {receiver, storage("const", 0x30U, 8U)}),
            operation(PcodeOpcode::load, loaded_word,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::int_right, shifted_word, {loaded_word, selector}),
            operation(PcodeOpcode::int_and, masked_value,
                      {shifted_word, storage("const", 0x1fU, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {masked_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto shift = find_local_graph_operation(
        *graph, PcodeOpcode::int_right, StorageLocation{"unique", entry + 0x110U, 8U});
    const auto load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 8U});
    ASSERT_NE(shift, nullptr);
    ASSERT_NE(load, nullptr);
    ASSERT_EQ(shift->inputs.size(), 2U);
    const auto loaded_value = find_local_operation_output(*graph, load->id);
    const auto shifted_value = find_local_operation_output(*graph, shift->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(shifted_value);
    const auto selector_value = shift->inputs[1U];

    const auto model_result = class_recovery->build(*global_dfg, "dynamic-shift-packed-reader-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x30 && field.access_width_bytes == 8U &&
               !field.logical_bits && field.bit_mappings.empty();
    })) << "The physical eight-byte LOAD remains a whole-word observation.";
    EXPECT_FALSE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x30 && field.access_width_bytes == 8U &&
               (field.logical_bits || !field.bit_mappings.empty());
    })) << "A runtime shift amount cannot justify one fixed SUBPIECE-style lane or packed bitfield.";

    GlobalDfgValueFlowPolicy selector_policy;
    selector_policy.include_selector_dependencies = true;
    const auto payload_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
        selector_policy);
    EXPECT_TRUE(std::ranges::any_of(payload_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *loaded_value &&
               !transition.destination.is_operation && transition.destination.id == *shifted_value &&
               transition.operation == PcodeOpcode::int_right &&
               transition.role == GlobalDfgValueFlowRole::payload &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 64U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 64U}};
    })) << "Every data bit may affect the result at a runtime-selected shift, but the mapping is conservative.";
    const auto selector_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{input.function.key, selector_value, graph->graph_version, {{0U, 64U}}},
        selector_policy);
    EXPECT_TRUE(std::ranges::any_of(selector_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == selector_value &&
               !transition.destination.is_operation && transition.destination.id == *shifted_value &&
               transition.operation == PcodeOpcode::int_right &&
               transition.role == GlobalDfgValueFlowRole::selector &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
    })) << "The runtime shift count is exposed as a selector dependency, never as a payload field.";
    EXPECT_FALSE(payload_flow.incomplete);
    EXPECT_FALSE(selector_flow.incomplete);
    EXPECT_GT(model.statistics.value_flow_queries, 0U);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build";
    })) << "Conservative packed projection remains inside the instrumented model build.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "unsigned long long read_selected_bits(const unsigned long long *p, unsigned long long shift) {\n"
        "    unsigned long long raw = *(const unsigned long long *)((const char *)p + 0x30);\n"
        "    return (raw >> shift) & 0x1f;\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "PackedDynamicShiftKeepsWholeWordAndSelectorDependencyConservative",
        "A runtime shift selector can choose different source bits on different executions. The model retains the "
        "whole physical word and displays separate conservative payload and selector routes, without inventing a "
        "fixed packed-member boundary.",
        report_functions, model,
        {"The data operand and the runtime selector both reach the INT_RIGHT result.",
         "The dynamic-shift value flow is conservative support, not an exact range mapping.",
         "The semantic model retains one whole-word read and no fixed subrange projection."},
        {"The masked result remains an integer use of the dynamic-shift result."},
        {"The runtime selector is classified as memory payload.",
         "A dynamic shift is rendered as an exact source-to-destination bit copy."},
        {GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 64U}}},
         GlobalDfgValueFlowOrigin{input.function.key, selector_value, graph->graph_version, {{0U, 64U}}}},
        {}, {}, std::numeric_limits<std::size_t>::max(), selector_policy);
}

/// Verifies a selected sign-extended lane points back to the actual source sign bit without claiming that the
/// widened value is a bitwise copy. The report preserves the one-to-many sign relationship as separate evidence.
TEST(ClassRecoveryPackedIntegration, ProjectsUsedSignExtensionBackToItsSourceSignBit) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x821c00U;
    const std::string function_name{"packed_sign_extension_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_byte = storage("unique", entry + 0x108U, 1U);
    const auto sign_extended = storage("unique", entry + 0x110U, 4U);
    const auto upper_lane = storage("unique", entry + 0x118U, 4U);
    const auto selected_bits = storage("unique", entry + 0x120U, 4U);
    const auto incremented = storage("unique", entry + 0x128U, 4U);
    const auto widened_result = storage("unique", entry + 0x130U, 8U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, address,
                      {receiver, storage("const", 0x38U, 8U)}),
            operation(PcodeOpcode::load, loaded_byte,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(PcodeOpcode::int_sext, sign_extended, {loaded_byte}),
            operation(PcodeOpcode::int_right, upper_lane,
                      {sign_extended, storage("const", 8U, 4U)}),
            operation(PcodeOpcode::int_and, selected_bits,
                      {upper_lane, storage("const", 0xffU, 4U)}),
            operation(PcodeOpcode::int_add, incremented,
                      {selected_bits, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::int_zext, widened_result, {incremented}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {widened_result}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 1U});
    const auto sign_extension = find_local_graph_operation(
        *graph, PcodeOpcode::int_sext, StorageLocation{"unique", entry + 0x110U, 4U});
    ASSERT_NE(load, nullptr);
    ASSERT_NE(sign_extension, nullptr);
    const auto loaded_value = find_local_operation_output(*graph, load->id);
    const auto sign_extended_value = find_local_operation_output(*graph, sign_extension->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_TRUE(sign_extended_value);

    const auto model_result = class_recovery->build(*global_dfg, "packed-sign-extension-reader-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.kind == SemanticNodeKind::operation && occurrence.local_id == load->id &&
               occurrence.function_index < model.functions.size() &&
               model.functions[occurrence.function_index].function == input.function.key;
    });
    const auto value_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.kind == SemanticNodeKind::value && occurrence.local_id == *loaded_value &&
               occurrence.function_index < model.functions.size() &&
               model.functions[occurrence.function_index].function == input.function.key;
    });
    ASSERT_NE(load_occurrence, model.occurrences.end());
    ASSERT_NE(value_occurrence, model.occurrences.end());
    const auto load_occurrence_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.begin(), load_occurrence));
    const auto value_occurrence_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.occurrences.begin(), value_occurrence));
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.operation_occurrence == load_occurrence_index &&
               field.byte_offset == 0x38 && field.access_width_bytes == 1U &&
               field.logical_bits == SemanticBitRange{7U, 8U} &&
               field.content_occurrence == value_occurrence_index;
    })) << "The used high sign-extended lane projects back to the source byte's sign bit [7,8).";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x38 && field.access_width_bytes == 1U &&
               !field.logical_bits;
    })) << "The exact one-byte physical LOAD remains visible beside the selected sign-bit interpretation.";
    EXPECT_TRUE(std::ranges::none_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x38 && field.access_width_bytes == 1U &&
               field.logical_bits == SemanticBitRange{8U, 32U};
    })) << "Sign-replicated destination bits cannot be mislabeled as source-memory bits beyond the byte.";

    const auto flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *loaded_value, graph->graph_version, {{0U, 8U}}});
    EXPECT_TRUE(std::ranges::any_of(flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *loaded_value &&
               !transition.destination.is_operation && transition.destination.id == *sign_extended_value &&
               transition.operation == PcodeOpcode::int_sext &&
               transition.semantics == GlobalDfgValueFlowSemantics::sign_replication &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{7U, 8U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{8U, 32U}};
    })) << "The canonical graph keeps the one-bit-to-many-bit sign replication explicitly conservative.";
    EXPECT_FALSE(flow.incomplete);
    const auto projection_span = std::ranges::find(
        spans.spans(), std::string_view{"class_recovery.packed_value_projection"},
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(projection_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(projection_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.sign_replication_projection_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "The packed projection span counts source ranges recovered through sign replication.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "int read_signed_extension_bits(const unsigned char *p) {\n"
        "    signed char raw = *(const signed char *)((const char *)p + 0x38);\n"
        "    unsigned int extended = (unsigned int)(int)raw;\n"
        "    return (extended >> 8) & 0xff;\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "PackedSignExtensionProjectsToSourceSignBit",
        "The upper byte selected from a sign-extended one-byte LOAD depends on its original sign bit. The model "
        "projects the consumed source bit back to physical memory while retaining the one-to-many sign-extension "
        "relation as conservative support rather than bit equality.",
        report_functions, model,
        {"INT_SEXT maps source sign bit [7,8) to the selected widened bits [8,32).",
         "The semantic field points to source byte bit [7,8), not nonexistent memory bits [8,32).",
         "The canonical value-flow relation remains sign replication with conservative precision."},
        {"The remaining low and middle byte lanes remain separate from the sign-bit evidence."},
        {"The source field is widened to [8,32) bits in the one-byte memory container.",
         "Sign extension is represented as exact whole-range bit identity."},
        {GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{0U, 8U}}},
         GlobalDfgValueFlowOrigin{input.function.key, *sign_extended_value, graph->graph_version, {{8U, 32U}}}},
        {GlobalDfgSliceOrigin{input.function.key, *loaded_value, false, graph->graph_version}});
}

/// Verifies byte-order projection preserves intra-byte bit positions and refuses to guess missing endian metadata.
/// The paired Low P-code readers share the same two-byte container shape; only the provider's byte-order fact
/// differs, so any layout difference must be caused by that explicit machine metadata rather than the fixture oracle.
TEST(ClassRecoveryPackedIntegration, ProjectsBigEndianRangesAndKeepsUnknownEndianUnresolved) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t big_endian_entry = 0x822000U;
    constexpr std::uint64_t unknown_endian_entry = 0x823000U;
    auto big_endian_input = endian_sensitive_packed_reader_fixture(
        "big_endian_packed_reader", big_endian_entry, true);
    auto unknown_endian_input = endian_sensitive_packed_reader_fixture(
        "unknown_endian_packed_reader", unknown_endian_entry, std::nullopt);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto big_endian_graph_result = global_dfg->build_function(big_endian_input);
    ASSERT_TRUE(big_endian_graph_result) << big_endian_graph_result.error().message;
    const auto big_endian_graph = *big_endian_graph_result;
    const auto unknown_endian_graph_result = global_dfg->build_function(unknown_endian_input);
    ASSERT_TRUE(unknown_endian_graph_result) << unknown_endian_graph_result.error().message;
    const auto unknown_endian_graph = *unknown_endian_graph_result;
    ASSERT_EQ(big_endian_graph->memory_big_endian, std::optional<bool>{true});
    ASSERT_FALSE(unknown_endian_graph->memory_big_endian.has_value());

    const auto big_endian_load = find_local_graph_operation(
        *big_endian_graph, PcodeOpcode::load,
        StorageLocation{"unique", big_endian_entry + 0x108U, 2U});
    const auto big_endian_shift = find_local_graph_operation(
        *big_endian_graph, PcodeOpcode::int_right,
        StorageLocation{"unique", big_endian_entry + 0x120U, 2U});
    const auto big_endian_mask = find_local_graph_operation(
        *big_endian_graph, PcodeOpcode::int_and,
        StorageLocation{"unique", big_endian_entry + 0x128U, 2U});
    const auto unknown_endian_load = find_local_graph_operation(
        *unknown_endian_graph, PcodeOpcode::load,
        StorageLocation{"unique", unknown_endian_entry + 0x108U, 2U});
    ASSERT_NE(big_endian_load, nullptr);
    ASSERT_NE(big_endian_shift, nullptr);
    ASSERT_NE(big_endian_mask, nullptr);
    ASSERT_NE(unknown_endian_load, nullptr);
    const auto big_endian_value = find_local_operation_output(*big_endian_graph, big_endian_load->id);
    const auto big_endian_shifted_value = find_local_operation_output(*big_endian_graph, big_endian_shift->id);
    const auto big_endian_masked_value = find_local_operation_output(*big_endian_graph, big_endian_mask->id);
    const auto unknown_endian_value = find_local_operation_output(*unknown_endian_graph, unknown_endian_load->id);
    ASSERT_TRUE(big_endian_value);
    ASSERT_TRUE(big_endian_shifted_value);
    ASSERT_TRUE(big_endian_masked_value);
    ASSERT_TRUE(unknown_endian_value);

    const auto model_result = class_recovery->build(
        *global_dfg, "packed-endian-projection-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    // Resolve function scope first because graph-local operation/value IDs may repeat across functions.
    const auto function_index_for = [&](const auto& function_key) {
        const auto function = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& candidate) {
            return candidate.function == function_key;
        });
        EXPECT_NE(function, model.functions.end());
        return function == model.functions.end()
                   ? std::numeric_limits<std::uint32_t>::max()
                   : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    // Match semantic occurrences by both local identity and function scope to avoid cross-graph collisions.
    const auto occurrence_for = [&](std::uint32_t function_index, GlobalDfgId local_id,
                                    SemanticNodeKind kind) {
        return std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == function_index && occurrence.local_id == local_id &&
                   occurrence.kind == kind;
        });
    };
    const auto big_function_index = function_index_for(big_endian_input.function.key);
    const auto unknown_function_index = function_index_for(unknown_endian_input.function.key);
    ASSERT_NE(big_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(unknown_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto big_load_occurrence = occurrence_for(
        big_function_index, big_endian_load->id, SemanticNodeKind::operation);
    const auto unknown_load_occurrence = occurrence_for(
        unknown_function_index, unknown_endian_load->id, SemanticNodeKind::operation);
    const auto unknown_value_occurrence = occurrence_for(
        unknown_function_index, *unknown_endian_value, SemanticNodeKind::value);
    ASSERT_NE(big_load_occurrence, model.occurrences.end());
    ASSERT_NE(unknown_load_occurrence, model.occurrences.end());
    ASSERT_NE(unknown_value_occurrence, model.occurrences.end());
    const auto big_load_occurrence_index = static_cast<std::uint32_t>(
        big_load_occurrence - model.occurrences.begin());
    const auto unknown_load_occurrence_index = static_cast<std::uint32_t>(
        unknown_load_occurrence - model.occurrences.begin());
    const auto unknown_value_occurrence_index = static_cast<std::uint32_t>(
        unknown_value_occurrence - model.occurrences.begin());

    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == big_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U &&
               field.logical_bits == SemanticBitRange{8U, 16U} &&
               field.bit_mappings == std::vector<SemanticBitRangeMapping>{
                   SemanticBitRangeMapping{SemanticBitRange{0U, 8U}, SemanticBitRange{8U, 16U}}};
    })) << "The low value byte maps to the high-address byte of this big-endian word.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == big_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U &&
               field.logical_bits == SemanticBitRange{0U, 8U} && field.bit_mappings.empty();
    })) << "Identity value-to-memory coordinates keep their compact contiguous range representation.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == big_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U &&
               field.logical_bits == SemanticBitRange{9U, 12U} &&
               field.bit_mappings == std::vector<SemanticBitRangeMapping>{
                   SemanticBitRangeMapping{SemanticBitRange{0U, 3U}, SemanticBitRange{9U, 12U}}};
    })) << "The masked value's three bits map to word bits [9,12), preserving intra-byte positions.";
    const auto encoded_big_endian_model = class_recovery->encode_snapshot(model);
    ASSERT_TRUE(encoded_big_endian_model) << encoded_big_endian_model.error().message;
    const auto decoded_big_endian_model = class_recovery->decode_snapshot(*encoded_big_endian_model);
    ASSERT_TRUE(decoded_big_endian_model) << decoded_big_endian_model.error().message;
    EXPECT_TRUE(std::ranges::any_of((*decoded_big_endian_model)->fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == big_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.logical_bits == SemanticBitRange{8U, 16U} &&
               field.bit_mappings == std::vector<SemanticBitRangeMapping>{
                   SemanticBitRangeMapping{SemanticBitRange{0U, 8U}, SemanticBitRange{8U, 16U}}};
    })) << "The portable snapshot preserves both logical and physical coordinates for one contiguous mapped byte.";
    const auto schema_v31 = recode::services::class_recovery::tests::schema_v31_snapshot_from_v32(
        *encoded_big_endian_model);
    ASSERT_TRUE(schema_v31) << "The legacy schema adapter must explicitly discard new coordinate mappings.";
    const auto decoded_v31 = class_recovery->decode_snapshot(*schema_v31);
    ASSERT_TRUE(decoded_v31) << decoded_v31.error().message;
    EXPECT_TRUE(std::ranges::none_of((*decoded_v31)->fields, [](const SemanticFieldObservation& field) {
        return !field.bit_mappings.empty();
    })) << "Schema v31 keeps its physical interval but cannot retain the logical source coordinates.";
    EXPECT_TRUE(std::ranges::any_of((*decoded_v31)->fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == big_load_occurrence_index && !field.is_write &&
               field.logical_bits == SemanticBitRange{9U, 12U};
    })) << "Dropping the paired mapping does not erase a physical span schema v31 already represented.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == unknown_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U && !field.logical_bits;
    })) << "The physical two-byte word access stays visible even when partial layout coordinates are unresolved.";
    EXPECT_FALSE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == unknown_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U && field.logical_bits.has_value();
    })) << "Unknown endian metadata must never be silently interpreted as little-endian.";
    const auto unknown_physical_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == unknown_load_occurrence_index && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 2U && !field.logical_bits;
    });
    ASSERT_NE(unknown_physical_field, model.fields.end());
    ASSERT_LT(unknown_physical_field->owner_group, model.object_groups.size());
    EXPECT_TRUE(model.object_groups[unknown_physical_field->owner_group].incomplete)
        << "The affected shape must carry the unresolved endian frontier into its completeness summary.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& frontier) {
        return frontier.reason == "unknown_memory_endianness" &&
               frontier.occurrence == unknown_value_occurrence_index;
    })) << "The report must make the withheld physical bit placement actionable.";
    const auto packed_span = std::ranges::find(spans.spans(), "class_recovery.packed_value_projection",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(packed_span, spans.spans().end());
    const auto endian_frontier_attribute = std::ranges::find(
        packed_span->attributes, "class_recovery.endian_mapping_frontier_count", &telemetry::Field::key);
    ASSERT_NE(endian_frontier_attribute, packed_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(endian_frontier_attribute->value));
    EXPECT_EQ(std::get<std::int64_t>(endian_frontier_attribute->value), 1);
    const auto mapped_field_attribute = std::ranges::find(
        packed_span->attributes, "class_recovery.value_memory_mapping_field_count", &telemetry::Field::key);
    ASSERT_NE(mapped_field_attribute, packed_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(mapped_field_attribute->value));
    EXPECT_EQ(std::get<std::int64_t>(mapped_field_attribute->value), 2);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Packed value-flow projection retained unresolved frontiers" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "endian_mapping_frontier_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    })) << "The stage log reports the number of accesses whose logical bit placement was withheld.";

    const auto big_endian_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        big_endian_input.function.key, *big_endian_value, big_endian_graph->graph_version, {{0U, 16U}}});
    EXPECT_FALSE(big_endian_flow.incomplete) << big_endian_flow.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(big_endian_flow.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::int_right &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{1U, 16U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 15U}};
    })) << "Raw value-flow keeps value-bit coordinates; byte order is applied only by layout projection.";
    EXPECT_TRUE(std::ranges::any_of(big_endian_flow.transitions, [&](const auto& transition) {
        return transition.source && !transition.source->is_operation &&
               transition.source->id == *big_endian_shifted_value && !transition.destination.is_operation &&
               transition.destination.id == *big_endian_masked_value &&
               transition.operation == PcodeOpcode::int_and &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}};
    })) << "The exact mask identity range composes with INT_RIGHT to the projected physical [9,12) bits.";

    const std::vector<SemanticReportFunction> report_functions{
        {big_endian_input, big_endian_graph,
         "struct BigEndianPacked16 { unsigned short bits; };\n"
         "unsigned short read_big_endian(BigEndianPacked16 *p) {\n"
         "    unsigned short raw = *(unsigned short *)((char *)p + 0x10);\n"
         "    unsigned char low_value_byte = (unsigned char)raw;\n"
         "    unsigned short packed = (raw >> 1) & 7;\n"
         "    return (unsigned short)(low_value_byte + packed);\n"
         "}"},
        {unknown_endian_input, unknown_endian_graph,
         "struct UnknownEndianPacked16 { unsigned short bits; };\n"
         "unsigned short read_unknown_endian(UnknownEndianPacked16 *p) {\n"
         "    unsigned short raw = *(unsigned short *)((char *)p + 0x10);\n"
         "    unsigned short packed = (raw >> 1) & 7;\n"
         "    return packed;\n"
         "}"},
    };
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{big_endian_input.function.key, *big_endian_value,
                                 big_endian_graph->graph_version, {{0U, 16U}}},
        GlobalDfgValueFlowOrigin{unknown_endian_input.function.key, *unknown_endian_value,
                                 unknown_endian_graph->graph_version, {{0U, 16U}}},
    };
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{big_endian_input.function.key, *big_endian_value, false,
                             big_endian_graph->graph_version},
        GlobalDfgSliceOrigin{unknown_endian_input.function.key, *unknown_endian_value, false,
                             unknown_endian_graph->graph_version},
    };
    verify_semantic_reports(*global_dfg, "PackedBigEndianAndUnknownEndianProjection",
                            "The same two-byte packed reader is analyzed once with explicit big-endian metadata "
                            "and once with unknown byte order. Reports retain physical access width and raw value "
                            "flow while distinguishing justified field coordinates from withheld mappings.",
                            report_functions, model,
                            {"Big-endian byte lanes reverse byte position while retaining bit position within a byte.",
                             "The masked logical bits [0,3) map to physical container bits [9,12), sourced from "
                             "word bits [1,4), for the big-endian two-byte word.",
                             "Unknown byte order keeps the two-byte LOAD but emits no guessed partial field range."},
                            {"Raw Global DFG value-flow remains independent of the semantic memory-layout projection."},
                            {"A missing endianness fact defaults to little-endian.",
                             "Big-endian mapping reverses bit numbering inside each byte."},
                            flow_origins, traversal_origins, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies a logical field crossing a big-endian byte boundary stays an exact scatter/gather fact for both reads
/// and writes, survives the current snapshot format, and remains navigable through raw transparent value flow.
/// The fixture increments the extracted eight-bit field before INSERT writes it back into the original 16-bit word.
TEST(ClassRecoveryPackedIntegration, ProjectsBigEndianScatteredReadAndWriteRanges) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x824000U;
    const auto input = big_endian_scattered_field_fixture(entry);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->memory_big_endian, std::optional<bool>{true});

    const auto load = find_local_graph_operation(
        *graph, PcodeOpcode::load, StorageLocation{"unique", entry + 0x108U, 2U});
    const auto shift = find_local_graph_operation(
        *graph, PcodeOpcode::int_right, StorageLocation{"unique", entry + 0x110U, 2U});
    const auto mask = find_local_graph_operation(
        *graph, PcodeOpcode::int_and, StorageLocation{"unique", entry + 0x118U, 2U});
    const auto add = find_local_graph_operation(
        *graph, PcodeOpcode::int_add, StorageLocation{"unique", entry + 0x120U, 2U});
    const auto insert = find_local_graph_operation(
        *graph, PcodeOpcode::insert, StorageLocation{"unique", entry + 0x128U, 2U});
    const auto store = find_local_graph_operation(*graph, PcodeOpcode::store);
    ASSERT_NE(load, nullptr);
    ASSERT_NE(shift, nullptr);
    ASSERT_NE(mask, nullptr);
    ASSERT_NE(add, nullptr);
    ASSERT_NE(insert, nullptr);
    ASSERT_NE(store, nullptr);
    const auto loaded_word = find_local_operation_output(*graph, load->id);
    const auto logical_lane = find_local_operation_output(*graph, mask->id);
    const auto updated_lane = find_local_operation_output(*graph, add->id);
    ASSERT_TRUE(loaded_word);
    ASSERT_TRUE(logical_lane);
    ASSERT_TRUE(updated_lane);

    const auto model_result = class_recovery->build(
        *global_dfg, "packed-big-endian-scatter-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& candidate) {
        return candidate.function == input.function.key;
    });
    ASSERT_NE(function, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), function));
    /// Resolves one local operation to its durable model occurrence within the fixture function.
    /// @param operation_id Graph-local ID of the LOAD or STORE operation.
    /// @return Dense semantic operation occurrence, or no value if model construction omitted the operation.
    const auto operation_occurrence = [&](GlobalDfgId operation_id) -> std::optional<std::uint32_t> {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation_id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.occurrences.begin(), occurrence));
    };
    const auto load_occurrence = operation_occurrence(load->id);
    const auto store_occurrence = operation_occurrence(store->id);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(store_occurrence);
    const std::vector<SemanticBitRangeMapping> expected_mappings{
        {{0U, 4U}, {12U, 16U}},
        {{4U, 8U}, {0U, 4U}},
    };
    const auto read_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *load_occurrence && !field.is_write && field.byte_offset == 0x20 &&
               field.access_width_bytes == 2U && field.bit_mappings == expected_mappings;
    });
    const auto write_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *store_occurrence && field.is_write && field.byte_offset == 0x20 &&
               field.access_width_bytes == 2U && field.bit_mappings == expected_mappings;
    });
    ASSERT_NE(read_field, model.fields.end())
        << "The read lane must retain both physical pieces instead of becoming a false contiguous interval.";
    ASSERT_NE(write_field, model.fields.end())
        << "INSERT must map the updated field back to the same two physical byte fragments.";
    EXPECT_FALSE(read_field->logical_bits);
    EXPECT_FALSE(write_field->logical_bits);
    EXPECT_EQ(read_field->content_occurrence.has_value(), true);
    EXPECT_EQ(write_field->content_occurrence.has_value(), true);
    EXPECT_FALSE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "unsupported_memory_bit_projection" ||
               frontier.reason == "unknown_memory_endianness";
    }));

    const auto backward_flow = global_dfg->backward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *logical_lane, graph->graph_version, {{0U, 8U}}});
    const auto forward_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        input.function.key, *logical_lane, graph->graph_version, {{0U, 8U}}});
    EXPECT_TRUE(backward_flow.incomplete)
        << "A function-local LOAD has no whole-program reaching definition before its memory-content frontier.";
    EXPECT_EQ(backward_flow.incomplete_reason, "unresolved_memory_content_range");
    EXPECT_TRUE(forward_flow.incomplete)
        << "Computed arithmetic remains an influence edge while unsupported side dependencies stay explicit.";
    EXPECT_EQ(forward_flow.incomplete_reason, "unmodeled_dependency_relation");
    EXPECT_TRUE(std::ranges::any_of(backward_flow.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_right &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    })) << "Backward traversal must expose the right-shift extraction that selects the cross-byte lane.";
    EXPECT_TRUE(std::ranges::any_of(backward_flow.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::load;
    })) << "The selected lane's backward route must reach its physical LOAD origin.";
    EXPECT_TRUE(std::ranges::any_of(forward_flow.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::int_add &&
               transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
    })) << "Incrementing the packed value is a computed dependency, never an exact-copy edge.";
    EXPECT_TRUE(std::ranges::any_of(forward_flow.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::insert;
    })) << "The updated lane must continue through INSERT during forward traversal.";
    EXPECT_TRUE(std::ranges::any_of(forward_flow.transitions, [](const auto& transition) {
        return transition.operation == PcodeOpcode::store;
    })) << "The recomposed packed word must reach its STORE consumer.";

    const auto encoded = class_recovery->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto decoded = class_recovery->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_TRUE(std::ranges::any_of((*decoded)->fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *load_occurrence && !field.is_write &&
               field.bit_mappings == expected_mappings;
    })) << "Schema-v32 snapshots preserve both coordinate spaces for every scatter segment.";
    const auto schema_v31 = recode::services::class_recovery::tests::schema_v31_snapshot_from_v32(*encoded);
    ASSERT_TRUE(schema_v31) << "The compatibility fixture removes only metadata unavailable before schema v32.";
    const auto decoded_v31 = class_recovery->decode_snapshot(*schema_v31);
    ASSERT_TRUE(decoded_v31) << decoded_v31.error().message;
    EXPECT_EQ((*decoded_v31)->rule_set_version, "program-semantic-model.rules.v21");
    EXPECT_TRUE(std::ranges::none_of((*decoded_v31)->fields, [](const SemanticFieldObservation& field) {
        return !field.bit_mappings.empty();
    })) << "Schema-v31 cannot fabricate value-to-memory segments it never stored.";
    EXPECT_TRUE((*decoded_v31)->observed_layout_shapes.empty())
        << "The downgrade drops derived shape summaries because their v32 scatter slots cannot be represented.";
    const auto packed_span = std::ranges::find(spans.spans(), "class_recovery.packed_value_projection",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(packed_span, spans.spans().end());
    const auto scatter_count = std::ranges::find(packed_span->attributes,
                                                "class_recovery.scatter_mapping_field_count",
                                                &telemetry::Field::key);
    ASSERT_NE(scatter_count, packed_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(scatter_count->value));
    EXPECT_GE(std::get<std::int64_t>(scatter_count->value), 2);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               (log.message == "Packed value-flow projection completed" ||
                log.message == "Packed value-flow projection retained unresolved frontiers") &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "scatter_mapping_field_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    })) << "The packed-flow stage log reports how many fields required scatter mappings.";

    const std::vector<SemanticReportFunction> report_functions{
        {input, graph,
         "struct BigEndianPackedRecord {\n"
         "    unsigned char low_value_nibble : 4;  // physical bits 12..15 of the 16-bit word\n"
         "    unsigned char high_value_nibble : 4; // physical bits 0..3 of the 16-bit word\n"
         "};\n"
         "void update_packed_field(BigEndianPackedRecord *p) {\n"
         "    unsigned short word = read16_be((char *)p + 0x20);\n"
         "    unsigned char field = (word >> 4) & 0xff;\n"
         "    field = field + 1;\n"
         "    word = insert_bits(word, field, 4, 8);\n"
         "    write16_be((char *)p + 0x20, word);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "PackedBigEndianScatteredReadAndWriteRanges",
        "A big-endian 16-bit read-modify-write selects an eight-bit logical field across two physical byte ranges. "
        "The report shows the read extraction, arithmetic update, INSERT reconstruction, STORE projection, and both "
        "raw DFG traversal directions. Traversal summaries retain explicit completeness reasons where a local "
        "memory read lacks a whole-program predecessor or a computed operation has unresolved side dependencies.",
        report_functions, model,
        {"The LOAD read maps value bits [0,4) to memory [12,16) and value bits [4,8) to memory [0,4).",
         "The STORE update maps the same logical field back to the same two discontiguous physical bit ranges.",
         "Backward value flow reaches LOAD through INT_RIGHT and INT_AND; forward flow reaches INT_ADD, INSERT, and STORE."},
        {"The increment output depends on the selected field but is not an exact copy of its input."},
        {"The two memory pieces are flattened into one false physical interval.",
         "The computed INT_ADD transition is reported as exact bit equality."},
        {GlobalDfgValueFlowOrigin{input.function.key, *loaded_word, graph->graph_version, {{0U, 16U}}},
         GlobalDfgValueFlowOrigin{input.function.key, *logical_lane, graph->graph_version, {{0U, 8U}}},
         GlobalDfgValueFlowOrigin{input.function.key, *updated_lane, graph->graph_version, {{0U, 8U}}}},
        {GlobalDfgSliceOrigin{input.function.key, *logical_lane, false, graph->graph_version},
         GlobalDfgSliceOrigin{input.function.key, *updated_lane, false, graph->graph_version}}, {},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies unaligned byte spans, masked sub-byte uses, and guarded alternative widths remain independently visible.
/// The first function intentionally overlays a wide read on four smaller wire fields; the second reads the same
/// eight-byte prefix as either one floating value or two integer lanes, so no layout choice is justified globally.
TEST(ClassRecoveryPackedIntegration, PackedUnalignedOverlapRetainsByteSpans) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t wire_entry = 0x830000U;
    constexpr std::uint64_t view_entry = 0x831000U;
    const auto wire_input = packed_wire_span_fixture(wire_entry);
    const auto view_input = conditional_overlap_view_fixture(view_entry);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto wire_graph_result = global_dfg->build_function(wire_input);
    ASSERT_TRUE(wire_graph_result) << wire_graph_result.error().message;
    const auto wire_graph = *wire_graph_result;
    const auto view_graph_result = global_dfg->build_function(view_input);
    ASSERT_TRUE(view_graph_result) << view_graph_result.error().message;
    const auto view_graph = *view_graph_result;
    EXPECT_EQ(wire_graph->memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(view_graph->memory_big_endian, std::optional<bool>{false});

    const auto model_result = class_recovery->build(*global_dfg, "S1.12_packed_wire_and_overlap_views_v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    /// Resolves a stable function key to its generation-local model function row.
    /// @param key Function identity retained from the corresponding immutable graph input.
    /// @return Dense function index, or no value when model construction omitted that function.
    const auto function_index = [&](const auto& key) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& function) {
            return function.function == key;
        });
        if (found == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), found));
    };
    const auto wire_function = function_index(wire_input.function.key);
    const auto view_function = function_index(view_input.function.key);
    ASSERT_TRUE(wire_function);
    ASSERT_TRUE(view_function);
    EXPECT_EQ(model.functions[*wire_function].memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(model.functions[*view_function].memory_big_endian, std::optional<bool>{false});

    /// Finds the semantic observation produced by one function's exact byte span and optional packed-bit view.
    /// @param owner_function Dense function index from this immutable model generation.
    /// @param offset Signed byte offset relative to the receiver value.
    /// @param width Physical LOAD or STORE width in bytes.
    /// @param is_write True for a STORE observation and false for a LOAD observation.
    /// @param logical_bits Exact selected lane, or no value for a whole physical access.
    /// @return One matching field row, or null when the analyzer omitted that machine observation.
    std::deque<SemanticFieldObservation> retained_field_rows;
    const auto find_field = [&](std::uint32_t owner_function, std::int64_t offset, std::uint32_t width,
                                bool is_write, std::optional<SemanticBitRange> logical_bits)
        -> const SemanticFieldObservation* {
        const auto found = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == owner_function &&
                   field.byte_offset == offset && field.access_width_bytes == width &&
                   field.is_write == is_write && field.logical_bits == logical_bits;
        });
        if (found == model.fields.end())
            return nullptr;
        retained_field_rows.push_back(*found);
        return &retained_field_rows.back();
    };
    /// Checks one physical LOAD against its receiver-relative address and exact byte width in the raw graph.
    /// @param graph Immutable function graph containing the Low P-code memory access.
    /// @param offset Expected signed byte displacement from the RCX receiver.
    /// @param width Expected physical memory access width in bytes.
    /// @return True when an exact normalized LOAD row exists for that span.
    const auto expect_raw_read = [&](const GlobalDfgLocalGraph& graph, std::int64_t offset,
                                     std::uint32_t width) {
        return std::ranges::any_of(graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.size_bytes == width && access.normalized_base &&
                   access.normalized_base->space.name() == "register" &&
                   access.normalized_base->offset == 0x08U && access.normalized_base->size == 8U &&
                   access.normalized_offset && *access.normalized_offset == offset;
        });
    };

    // The machine oracle checks every physical interval independently, including the unaligned two-byte read and
    // the final eight-byte read that covers the smaller spans. This prevents a wide view from replacing them.
    const std::array<std::pair<std::int64_t, std::uint32_t>, 5> wire_spans{{
        {0, 1U}, {1, 2U}, {3, 1U}, {4, 4U}, {0, 8U}}};
    EXPECT_EQ(wire_graph->memory_accesses.size(), wire_spans.size());
    for (const auto [offset, width] : wire_spans) {
        EXPECT_TRUE(expect_raw_read(*wire_graph, offset, width))
            << "Missing raw wire LOAD at +" << offset << " with width " << width << ".";
        EXPECT_NE(find_field(*wire_function, offset, width, false, std::nullopt), nullptr)
            << "The semantic field inventory must retain the physical LOAD at +" << offset << ".";
    }
    const auto* opcode_field = find_field(*wire_function, 0, 1U, false, std::nullopt);
    const auto* length_field = find_field(*wire_function, 1, 2U, false, std::nullopt);
    const auto* flags_field = find_field(*wire_function, 3, 1U, false, std::nullopt);
    const auto* payload_field = find_field(*wire_function, 4, 4U, false, std::nullopt);
    const auto* raw_wire_field = find_field(*wire_function, 0, 8U, false, std::nullopt);
    const auto* state_field = find_field(*wire_function, 3, 1U, false, SemanticBitRange{2U, 5U});
    ASSERT_NE(opcode_field, nullptr);
    ASSERT_NE(length_field, nullptr);
    ASSERT_NE(flags_field, nullptr);
    ASSERT_NE(payload_field, nullptr);
    ASSERT_NE(raw_wire_field, nullptr);
    ASSERT_NE(state_field, nullptr);
    EXPECT_EQ(opcode_field->owner_group, length_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, flags_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, payload_field->owner_group);
    EXPECT_EQ(opcode_field->owner_group, raw_wire_field->owner_group);
    const std::optional<SemanticBitRange> expected_state_bits{SemanticBitRange{2U, 5U}};
    EXPECT_EQ(state_field->logical_bits, expected_state_bits);

    const auto* flags_load = find_local_graph_operation(
        *wire_graph, PcodeOpcode::load, StorageLocation{"unique", wire_entry + 0x128U, 1U});
    const auto* state_shift = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_right, StorageLocation{"unique", wire_entry + 0x130U, 1U});
    const auto* state_mask = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_and, StorageLocation{"unique", wire_entry + 0x138U, 1U});
    const auto* state_extension = find_local_graph_operation(
        *wire_graph, PcodeOpcode::int_zext, StorageLocation{"unique", wire_entry + 0x170U, 4U});
    ASSERT_NE(flags_load, nullptr);
    ASSERT_NE(state_shift, nullptr);
    ASSERT_NE(state_mask, nullptr);
    ASSERT_NE(state_extension, nullptr);
    const auto flags_value = find_local_operation_output(*wire_graph, flags_load->id);
    const auto shifted_state = find_local_operation_output(*wire_graph, state_shift->id);
    const auto state_value = find_local_operation_output(*wire_graph, state_mask->id);
    const auto state_wide_value = find_local_operation_output(*wire_graph, state_extension->id);
    ASSERT_TRUE(flags_value);
    ASSERT_TRUE(shifted_state);
    ASSERT_TRUE(state_value);
    ASSERT_TRUE(state_wide_value);
    const auto packed_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        wire_input.function.key, *flags_value, wire_graph->graph_version, {{0U, 8U}}});
    EXPECT_TRUE(std::ranges::any_of(packed_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *flags_value &&
               !transition.destination.is_operation && transition.destination.id == *shifted_state &&
               transition.operation == PcodeOpcode::int_right &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{2U, 8U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 6U}};
    })) << "Shifting an eight-bit flags byte by two maps its available [2,8) bits to [0,6).";
    EXPECT_TRUE(std::ranges::any_of(packed_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *shifted_state &&
               !transition.destination.is_operation && transition.destination.id == *state_value &&
               transition.operation == PcodeOpcode::int_and &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}};
    })) << "Bits selected by the constant 0x07 mask pass through unchanged; the other shifted bits are excluded.";
    const auto state_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == *wire_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == *state_wide_value;
    });
    ASSERT_NE(state_occurrence, model.occurrences.end());
    EXPECT_EQ(state_field->content_occurrence,
              std::optional<std::uint32_t>{static_cast<std::uint32_t>(
                  std::ranges::distance(model.occurrences.begin(), state_occurrence))});
    const auto extension_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        wire_input.function.key, *state_value, wire_graph->graph_version, {{0U, 3U}}});
    EXPECT_TRUE(std::ranges::any_of(extension_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
        return transition.source && !transition.source->is_operation && transition.source->id == *state_value &&
               !transition.destination.is_operation && transition.destination.id == *state_wide_value &&
               transition.operation == PcodeOpcode::int_zext &&
               transition.semantics == GlobalDfgValueFlowSemantics::exact_identity &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 3U}};
    })) << "The field row may name a widened carrier because the low three selected bits remain exact.";

    // The branch selects one full-width float interpretation or two adjacent integer interpretations. Each field
    // keeps its own route context so the evidence envelope never silently becomes a source-level union declaration.
    const auto* float_view = find_field(*view_function, 0, 8U, false, std::nullopt);
    const auto* low_integer_view = find_field(*view_function, 0, 4U, false, std::nullopt);
    const auto* high_integer_view = find_field(*view_function, 4, 4U, false, std::nullopt);
    ASSERT_NE(float_view, nullptr);
    ASSERT_NE(low_integer_view, nullptr);
    ASSERT_NE(high_integer_view, nullptr);
    EXPECT_EQ(low_integer_view->context_id, high_integer_view->context_id)
        << "Both integer lane reads execute under the same fallthrough choice.";
    EXPECT_NE(float_view->context_id, low_integer_view->context_id)
        << "The eight-byte and two-lane interpretations must remain separate branch alternatives.";
    ASSERT_LT(float_view->context_id, model.contexts.size());
    ASSERT_LT(low_integer_view->context_id, model.contexts.size());
    /// Checks one branch context for a complete alternative containing the requested typed predicate.
    /// @param context_id Dense context index attached to a selected field row.
    /// @param predicate Effective comparison operator expected from the corresponding CFG edge.
    /// @return True when the context retains a complete guard route containing that predicate.
    const auto context_has_predicate = [&](std::uint32_t context_id, GlobalDfgPredicateOperator predicate) {
        const auto& context = model.contexts[context_id];
        return !context.guard_alternatives.empty() &&
               std::ranges::all_of(context.guard_alternatives, [](const SemanticGuardAlternative& alternative) {
                   return alternative.complete;
               }) &&
               std::ranges::any_of(context.guard_alternatives, [&](const SemanticGuardAlternative& alternative) {
                   return std::ranges::any_of(alternative.predicates, [&](const SemanticGuardPredicate& atom) {
                       return atom.predicate == predicate;
                   });
               });
    };
    EXPECT_TRUE(context_has_predicate(float_view->context_id, GlobalDfgPredicateOperator::not_equal));
    EXPECT_TRUE(context_has_predicate(low_integer_view->context_id, GlobalDfgPredicateOperator::equal));

    const auto* float_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x140U, 8U});
    const auto* integer_low_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x110U, 4U});
    const auto* integer_high_load = find_local_graph_operation(
        *view_graph, PcodeOpcode::load, StorageLocation{"unique", view_entry + 0x120U, 4U});
    ASSERT_NE(float_load, nullptr);
    ASSERT_NE(integer_low_load, nullptr);
    ASSERT_NE(integer_high_load, nullptr);
    const auto float_value = find_local_operation_output(*view_graph, float_load->id);
    const auto integer_low_value = find_local_operation_output(*view_graph, integer_low_load->id);
    const auto integer_high_value = find_local_operation_output(*view_graph, integer_high_load->id);
    ASSERT_TRUE(float_value);
    ASSERT_TRUE(integer_low_value);
    ASSERT_TRUE(integer_high_value);
    /// Finds a function-scoped semantic occurrence for a local SSA value identity.
    /// @param value Local graph value produced by one of the three alternative memory reads.
    /// @return Dense occurrence index, or no value when the model omitted that SSA value.
    const auto occurrence_for_value = [&](GlobalDfgId value) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == *view_function && occurrence.kind == SemanticNodeKind::value &&
                   occurrence.local_id == value;
        });
        if (found == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.occurrences.begin(), found));
    };
    const auto float_occurrence = occurrence_for_value(*float_value);
    const auto low_occurrence = occurrence_for_value(*integer_low_value);
    const auto high_occurrence = occurrence_for_value(*integer_high_value);
    ASSERT_TRUE(float_occurrence);
    ASSERT_TRUE(low_occurrence);
    ASSERT_TRUE(high_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *float_occurrence && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 64U;
    })) << "The FLOAT_ADD use belongs to the wide view's exact LOAD value.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return (evidence.subject_occurrence == *low_occurrence || evidence.subject_occurrence == *high_occurrence) &&
               evidence.kind == SemanticTypeKind::integer && evidence.bit_width == 32U;
    })) << "The integer alternative remains a pair of four-byte scalar uses.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::same_type)
            return false;
        const auto connects = [&](std::uint32_t left, std::uint32_t right) {
            return (relation.source_occurrence == left && relation.destination_occurrence == right) ||
                   (relation.source_occurrence == right && relation.destination_occurrence == left);
        };
        return connects(*float_occurrence, *low_occurrence) || connects(*float_occurrence, *high_occurrence);
    })) << "Overlapping accesses and branch selection cannot establish one source union or identical lane type.";

    const std::vector<SemanticReportFunction> report_functions{
        {wire_input, wire_graph,
         "struct fx_PackedWire {\n"
         "    unsigned char opcode;       // +0\n"
         "    unsigned short size_le;     // +1, unaligned\n"
         "    unsigned char flags;        // +3\n"
         "    unsigned int payload_bits;  // +4\n"
         "};\n"
         "unsigned long long fx_packed_read(fx_PackedWire *p) {\n"
         "    unsigned char kind = read8((char *)p + 0);\n"
         "    unsigned short len = read16_unaligned((char *)p + 1);\n"
         "    unsigned char state = (read8((char *)p + 3) >> 2) & 7;\n"
         "    unsigned int payload = read32((char *)p + 4);\n"
         "    unsigned long long raw = read64((char *)p + 0);\n"
         "    return raw + kind + len + state + payload;\n"
         "}"},
        {view_input, view_graph,
         "struct fx_OverlappedValue { unsigned long long raw; };\n"
         "unsigned long long fx_union_views(const void *p, bool as_float) {\n"
         "    if (as_float) {\n"
         "        double value = read_f64(p);\n"
         "        return bit_cast<unsigned long long>(value + 0.0);\n"
         "    } else {\n"
         "        unsigned int low = read32(p);\n"
         "        unsigned int high = read32((const char *)p + 4);\n"
         "        return low + high;\n"
         "    }\n"
         "}"},
    };
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{wire_input.function.key, *flags_value, wire_graph->graph_version, {{0U, 8U}}},
        GlobalDfgValueFlowOrigin{wire_input.function.key, *state_value, wire_graph->graph_version, {{0U, 3U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *float_value, view_graph->graph_version, {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *integer_low_value, view_graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{view_input.function.key, *integer_high_value, view_graph->graph_version, {{0U, 32U}}},
    };
    verify_semantic_reports(
        *global_dfg, "PackedUnalignedOverlapRetainsByteSpans",
        "A little-endian packed wire view retains each unaligned byte span even when a wide read overlaps them. A "
        "masked flags use selects bits [2,5), and a second function reads one eight-byte floating view or two "
        "four-byte integer lanes under complete mutually exclusive branch contexts.",
        report_functions, model,
        {"The packed reader retains physical LOAD spans +0/1B, +1/2B, +3/1B, +4/4B, and overlapping +0/8B.",
         "The flags projection maps memory bits [2,5) to one three-bit logical value.",
         "The alternate-view reader keeps +0/8B floating and +0/4B plus +4/4B integer reads in different complete guard contexts."},
        {"The byte order is explicitly little-endian, but the model records byte spans separately from logical bit selections."},
        {"The wide read replaces the smaller observed spans.",
         "The wide read is necessarily one standalone source field or a proven tagged union.",
         "The masked state is byte-aligned despite occupying only bits [2,5)."},
        flow_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    })) << "Packed extraction and guarded alternative reports must exercise transparent forward traversal.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.backward_value_flow";
    })) << "Packed extraction and guarded alternative reports must exercise transparent backward traversal.";
}

/// Verifies scalar interpretations require machine uses, and a pointer role requires a real downstream dereference.
/// The fixture combines signed and unsigned comparisons over one field, f32/f64 arithmetic, a nested payload read,
/// and a 128-bit LOAD whose SUBPIECE lanes have different scalar uses before and after an XMM0 vector return. These
/// assertions prevent width alone from turning numeric bits into pointers or inventing a homogeneous vector type.
TEST(ClassRecoveryPackedIntegration, ScalarPointerAndVectorTypesRequireUseEvidence) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t numeric_entry = 0x832000U;
    constexpr std::uint64_t simd_entry = 0x833000U;
    constexpr std::uint64_t vector_source_entry = 0x834000U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    const auto numeric_input = numeric_record_type_fixture(numeric_entry);
    const auto vector_source_input = vector_source_fixture(vector_source_entry, profile);
    const auto simd_input = simd_scalar_lane_fixture(simd_entry, vector_source_entry, profile);

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto class_recovery = recode::services::class_recovery::make_class_recovery_service();
    const auto numeric_graph_result = global_dfg->build_function(numeric_input);
    ASSERT_TRUE(numeric_graph_result) << numeric_graph_result.error().message;
    const auto numeric_graph = *numeric_graph_result;
    const auto vector_source_graph_result = global_dfg->build_function(vector_source_input);
    ASSERT_TRUE(vector_source_graph_result) << vector_source_graph_result.error().message;
    const auto vector_source_graph = *vector_source_graph_result;
    const auto simd_graph_result = global_dfg->build_function(simd_input);
    ASSERT_TRUE(simd_graph_result) << simd_graph_result.error().message;
    const auto simd_graph = *simd_graph_result;
    EXPECT_EQ(numeric_graph->memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(simd_graph->memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(vector_source_graph->memory_big_endian, std::optional<bool>{false});

    const auto model_result = class_recovery->build(*global_dfg, "S1.13_scalar_type_uses_v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    std::ostringstream model_frontiers;
    for (const auto& frontier : model.frontiers)
        model_frontiers << frontier.reason << ": " << frontier.explanation << '\n';
    ASSERT_TRUE(model.complete) << model_frontiers.str();
    ASSERT_EQ(model.functions.size(), 3U);
    /// Maps one immutable graph function key to this model generation's dense function ordinal.
    /// @param key Durable function identity from the graph fixture being checked.
    /// @return Dense function index, or no value if model construction omitted the function.
    const auto function_index = [&](const auto& key) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& function) {
            return function.function == key;
        });
        if (found == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.functions.begin(), found));
    };
    const auto numeric_function = function_index(numeric_input.function.key);
    const auto simd_function = function_index(simd_input.function.key);
    const auto vector_source_function = function_index(vector_source_input.function.key);
    ASSERT_TRUE(numeric_function);
    ASSERT_TRUE(simd_function);
    ASSERT_TRUE(vector_source_function);

    /// Finds the graph-local value occurrence in the function selected by its durable identity.
    /// @param key Durable function identity that disambiguates graph-local numeric IDs.
    /// @param value Graph-local SSA value identity to resolve into the model.
    /// @return Dense model occurrence index, or no value when the value was not indexed.
    const auto value_occurrence = [&](const auto& key, GlobalDfgId value) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::value && occurrence.local_id == value &&
                   occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == key;
        });
        if (found == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.occurrences.begin(), found));
    };
    /// Resolves an operation ID to its operation occurrence while keeping equal local IDs in separate functions apart.
    /// @param key Durable function identity that owns the operation.
    /// @param operation Graph-local Low P-code operation identity.
    /// @return Dense model operation occurrence index, or no value when it was omitted.
    const auto operation_occurrence = [&](const auto& key, GlobalDfgId operation) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.kind == SemanticNodeKind::operation && occurrence.local_id == operation &&
                   occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == key;
        });
        if (found == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(std::ranges::distance(model.occurrences.begin(), found));
    };
    /// Checks one evidence row at its value, kind, bit width, and establishing machine operation.
    /// @param subject Model value occurrence receiving the interpretation constraint.
    /// @param kind Machine-use category supported by the operation.
    /// @param bit_width Width consumed or produced at that use site.
    /// @param provenance Operation occurrence that must establish this evidence.
    /// @return True if a matching must/may type-use row exists for this exact machine use.
    const auto has_type_use = [&](std::uint32_t subject, SemanticTypeKind kind, std::uint32_t bit_width,
                                  std::uint32_t provenance) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == subject && evidence.kind == kind &&
                   evidence.bit_width == bit_width && evidence.provenance_occurrence == provenance &&
                   evidence.strength != SemanticEvidenceStrength::unknown;
        });
    };
    /// Checks that a value has no evidence for a forbidden interpretation in the whole-program model.
    /// @param subject Model value occurrence whose use sites are being inspected.
    /// @param kind Machine-use category that must not be inferred from this value.
    /// @return True when the type evidence table contains no row of that kind for the value.
    const auto lacks_type_use = [&](std::uint32_t subject, SemanticTypeKind kind) {
        return std::ranges::none_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == subject && evidence.kind == kind;
        });
    };
    /// Checks a scalar interpretation attached to an exact subrange of a wider value occurrence.
    /// @param subject Wide carrier occurrence receiving the mapped type use.
    /// @param kind Scalar interpretation established by a lane consumer.
    /// @param bits Exact half-open bit range represented by this interpretation.
    /// @return True when at least one non-unknown evidence row retains that exact range.
    const auto has_ranged_type_use = [&](std::uint32_t subject, SemanticTypeKind kind,
                                         SemanticBitRange bits) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == subject && evidence.kind == kind &&
                   evidence.bit_width == bits.end_bit - bits.begin_bit && evidence.has_explicit_subject_bits() &&
                   evidence.subject_bits == bits && evidence.strength != SemanticEvidenceStrength::unknown;
        });
    };

    const auto flags_load = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::load, StorageLocation{"unique", numeric_entry + 0x108U, 4U});
    const auto mass_load = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::load, StorageLocation{"unique", numeric_entry + 0x118U, 4U});
    const auto velocity_load = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::load, StorageLocation{"unique", numeric_entry + 0x128U, 8U});
    const auto payload_load = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::load, StorageLocation{"unique", numeric_entry + 0x138U, 8U});
    const auto child_load = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::load, StorageLocation{"unique", numeric_entry + 0x178U, 4U});
    const auto float_multiply = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::float_mult, StorageLocation{"unique", numeric_entry + 0x140U, 4U});
    const auto float_add = find_local_graph_operation(
        *numeric_graph, PcodeOpcode::float_add, StorageLocation{"unique", numeric_entry + 0x148U, 8U});
    const auto signed_compare = find_local_graph_operation(*numeric_graph, PcodeOpcode::int_sless);
    const auto unsigned_compare = find_local_graph_operation(*numeric_graph, PcodeOpcode::int_less);
    const auto simd_load = find_local_graph_operation(
        *vector_source_graph, PcodeOpcode::load, StorageLocation{"unique", vector_source_entry + 0x108U, 16U});
    const auto opaque_load = find_local_graph_operation(
        *simd_graph, PcodeOpcode::load, StorageLocation{"unique", simd_entry + 0x140U, 16U});
    const auto float_extract = find_local_graph_operation(
        *simd_graph, PcodeOpcode::subpiece, StorageLocation{"unique", simd_entry + 0x118U, 4U});
    const auto integer_extract = find_local_graph_operation(
        *simd_graph, PcodeOpcode::subpiece, StorageLocation{"unique", simd_entry + 0x120U, 4U});
    const auto simd_float_use = find_local_graph_operation(
        *simd_graph, PcodeOpcode::float_mult, StorageLocation{"unique", simd_entry + 0x128U, 4U});
    const auto simd_integer_use = find_local_graph_operation(
        *simd_graph, PcodeOpcode::int_add, StorageLocation{"unique", simd_entry + 0x130U, 4U});
    const auto vector_register_copy = find_local_graph_operation(
        *vector_source_graph, PcodeOpcode::copy, StorageLocation{"register", 0x100U, 16U});
    const auto vector_call_copy = find_local_graph_operation(
        *simd_graph, PcodeOpcode::copy, StorageLocation{"unique", simd_entry + 0x108U, 16U});
    const auto vector_call = find_local_graph_operation(*simd_graph, PcodeOpcode::call);
    ASSERT_NE(flags_load, nullptr);
    ASSERT_NE(mass_load, nullptr);
    ASSERT_NE(velocity_load, nullptr);
    ASSERT_NE(payload_load, nullptr);
    ASSERT_NE(child_load, nullptr);
    ASSERT_NE(float_multiply, nullptr);
    ASSERT_NE(float_add, nullptr);
    ASSERT_NE(signed_compare, nullptr);
    ASSERT_NE(unsigned_compare, nullptr);
    ASSERT_NE(simd_load, nullptr);
    ASSERT_NE(opaque_load, nullptr);
    ASSERT_NE(float_extract, nullptr);
    ASSERT_NE(integer_extract, nullptr);
    ASSERT_NE(simd_float_use, nullptr);
    ASSERT_NE(simd_integer_use, nullptr);
    ASSERT_NE(vector_register_copy, nullptr);
    ASSERT_NE(vector_call_copy, nullptr);
    ASSERT_NE(vector_call, nullptr);
    const auto flags_value = find_local_operation_output(*numeric_graph, flags_load->id);
    const auto mass_value = find_local_operation_output(*numeric_graph, mass_load->id);
    const auto velocity_value = find_local_operation_output(*numeric_graph, velocity_load->id);
    const auto payload_value = find_local_operation_output(*numeric_graph, payload_load->id);
    const auto child_value = find_local_operation_output(*numeric_graph, child_load->id);
    const auto simd_value = find_local_operation_output(*vector_source_graph, simd_load->id);
    const auto opaque_value = find_local_operation_output(*simd_graph, opaque_load->id);
    const auto float_lane_value = find_local_operation_output(*simd_graph, float_extract->id);
    const auto integer_lane_value = find_local_operation_output(*simd_graph, integer_extract->id);
    const auto vector_register_value = find_local_operation_output(*vector_source_graph, vector_register_copy->id);
    const auto vector_call_copy_value = find_local_operation_output(*simd_graph, vector_call_copy->id);
    ASSERT_TRUE(flags_value);
    ASSERT_TRUE(mass_value);
    ASSERT_TRUE(velocity_value);
    ASSERT_TRUE(payload_value);
    ASSERT_TRUE(child_value);
    ASSERT_TRUE(simd_value);
    ASSERT_TRUE(opaque_value);
    ASSERT_TRUE(float_lane_value);
    ASSERT_TRUE(integer_lane_value);
    ASSERT_TRUE(vector_register_value);
    ASSERT_TRUE(vector_call_copy_value);
    const auto flags_occurrence = value_occurrence(numeric_input.function.key, *flags_value);
    const auto mass_occurrence = value_occurrence(numeric_input.function.key, *mass_value);
    const auto velocity_occurrence = value_occurrence(numeric_input.function.key, *velocity_value);
    const auto payload_occurrence = value_occurrence(numeric_input.function.key, *payload_value);
    const auto child_occurrence = value_occurrence(numeric_input.function.key, *child_value);
    const auto simd_occurrence = value_occurrence(vector_source_input.function.key, *simd_value);
    const auto opaque_occurrence = value_occurrence(simd_input.function.key, *opaque_value);
    const auto float_lane_occurrence = value_occurrence(simd_input.function.key, *float_lane_value);
    const auto integer_lane_occurrence = value_occurrence(simd_input.function.key, *integer_lane_value);
    const auto vector_register_occurrence = value_occurrence(vector_source_input.function.key, *vector_register_value);
    const auto vector_call_copy_occurrence = value_occurrence(simd_input.function.key, *vector_call_copy_value);
    const auto vector_return_effect = std::ranges::find_if(simd_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect &&
               value.storage == StorageLocation{"register", 0x100U, 16U};
    });
    ASSERT_NE(vector_return_effect, simd_graph->values.end());
    const auto vector_return_effect_occurrence = value_occurrence(simd_input.function.key, vector_return_effect->id);
    const auto signed_compare_occurrence = operation_occurrence(numeric_input.function.key, signed_compare->id);
    const auto unsigned_compare_occurrence = operation_occurrence(numeric_input.function.key, unsigned_compare->id);
    const auto float_multiply_occurrence = operation_occurrence(numeric_input.function.key, float_multiply->id);
    const auto float_add_occurrence = operation_occurrence(numeric_input.function.key, float_add->id);
    const auto child_load_occurrence = operation_occurrence(numeric_input.function.key, child_load->id);
    const auto simd_float_use_occurrence = operation_occurrence(simd_input.function.key, simd_float_use->id);
    const auto simd_integer_use_occurrence = operation_occurrence(simd_input.function.key, simd_integer_use->id);
    const auto vector_call_occurrence = operation_occurrence(simd_input.function.key, vector_call->id);
    ASSERT_TRUE(flags_occurrence);
    ASSERT_TRUE(mass_occurrence);
    ASSERT_TRUE(velocity_occurrence);
    ASSERT_TRUE(payload_occurrence);
    ASSERT_TRUE(child_occurrence);
    ASSERT_TRUE(simd_occurrence);
    ASSERT_TRUE(opaque_occurrence);
    ASSERT_TRUE(float_lane_occurrence);
    ASSERT_TRUE(integer_lane_occurrence);
    ASSERT_TRUE(vector_register_occurrence);
    ASSERT_TRUE(vector_call_copy_occurrence);
    ASSERT_TRUE(vector_return_effect_occurrence);
    ASSERT_TRUE(signed_compare_occurrence);
    ASSERT_TRUE(unsigned_compare_occurrence);
    ASSERT_TRUE(float_multiply_occurrence);
    ASSERT_TRUE(float_add_occurrence);
    ASSERT_TRUE(child_load_occurrence);
    ASSERT_TRUE(simd_float_use_occurrence);
    ASSERT_TRUE(simd_integer_use_occurrence);
    ASSERT_TRUE(vector_call_occurrence);

    /// Confirms a graph LOAD has an exact machine byte width, independently from any wider semantic lane view.
    /// @param graph Immutable local graph containing the physical read.
    /// @param load Low P-code LOAD whose output storage identifies this fixture access.
    /// @param width Expected physical LOAD size in bytes.
    /// @return True when the Global DFG preserves that exact operation/access width.
    const auto has_physical_load = [&](const GlobalDfgLocalGraph& graph, const GlobalDfgOperation* load,
                                       std::uint32_t width) {
        return load && std::ranges::any_of(graph.memory_accesses, [&](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.operation == load->id && access.size_bytes == width;
        });
    };
    EXPECT_TRUE(has_physical_load(*numeric_graph, flags_load, 4U));
    EXPECT_TRUE(has_physical_load(*numeric_graph, mass_load, 4U));
    EXPECT_TRUE(has_physical_load(*numeric_graph, velocity_load, 8U));
    EXPECT_TRUE(has_physical_load(*numeric_graph, payload_load, 8U));
    EXPECT_TRUE(has_physical_load(*numeric_graph, child_load, 4U));
    EXPECT_TRUE(has_physical_load(*vector_source_graph, simd_load, 16U));
    EXPECT_TRUE(has_physical_load(*simd_graph, opaque_load, 16U));
    EXPECT_EQ(model.functions[*numeric_function].memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(model.functions[*simd_function].memory_big_endian, std::optional<bool>{false});
    EXPECT_EQ(model.functions[*vector_source_function].memory_big_endian, std::optional<bool>{false});

    // Both comparison encodings constrain flags as integer bits, without creating a source signedness declaration.
    EXPECT_TRUE(has_type_use(*flags_occurrence, SemanticTypeKind::integer, 32U, *signed_compare_occurrence));
    EXPECT_TRUE(has_type_use(*flags_occurrence, SemanticTypeKind::integer, 32U, *unsigned_compare_occurrence));
    EXPECT_TRUE(lacks_type_use(*flags_occurrence, SemanticTypeKind::data_pointer));
    EXPECT_TRUE(lacks_type_use(*flags_occurrence, SemanticTypeKind::floating_point));
    EXPECT_TRUE(has_type_use(*mass_occurrence, SemanticTypeKind::floating_point, 32U,
                             *float_multiply_occurrence));
    EXPECT_TRUE(has_type_use(*velocity_occurrence, SemanticTypeKind::floating_point, 64U, *float_add_occurrence));
    EXPECT_TRUE(lacks_type_use(*velocity_occurrence, SemanticTypeKind::data_pointer))
        << "The f64 field is not a pointer merely because its physical LOAD is eight bytes wide.";

    /// Matches exact field observations by local function and access site, avoiding offset-only ambiguity.
    /// @param function Dense function index in this immutable semantic model.
    /// @param operation Dense occurrence of the observed memory-access operation.
    /// @param offset Expected byte displacement from that field's object owner.
    /// @param width Physical machine access width in bytes.
    /// @param logical_bits Optional lane projected from the physical access.
    /// @return Pointer to the exact field row, or null when the expected evidence is missing.
    std::deque<SemanticFieldObservation> retained_access_field_rows;
    const auto field_for_access = [&](std::uint32_t function, std::uint32_t operation,
                                      std::int64_t offset, std::uint32_t width,
                                      std::optional<SemanticBitRange> logical_bits)
        -> const SemanticFieldObservation* {
        const auto found = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.operation_occurrence == operation && field.owner_group < model.object_groups.size() &&
                   field.byte_offset == offset && field.access_width_bytes == width &&
                   field.logical_bits == logical_bits && field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == function;
        });
        if (found == model.fields.end())
            return nullptr;
        retained_access_field_rows.push_back(*found);
        return &retained_access_field_rows.back();
    };
    const auto flags_load_occurrence = operation_occurrence(numeric_input.function.key, flags_load->id);
    const auto mass_load_occurrence = operation_occurrence(numeric_input.function.key, mass_load->id);
    const auto velocity_load_occurrence = operation_occurrence(numeric_input.function.key, velocity_load->id);
    const auto payload_load_occurrence = operation_occurrence(numeric_input.function.key, payload_load->id);
    const auto simd_load_occurrence = operation_occurrence(vector_source_input.function.key, simd_load->id);
    const auto float_extract_occurrence = operation_occurrence(simd_input.function.key, float_extract->id);
    const auto integer_extract_occurrence = operation_occurrence(simd_input.function.key, integer_extract->id);
    ASSERT_TRUE(flags_load_occurrence);
    ASSERT_TRUE(mass_load_occurrence);
    ASSERT_TRUE(velocity_load_occurrence);
    ASSERT_TRUE(payload_load_occurrence);
    ASSERT_TRUE(simd_load_occurrence);
    ASSERT_TRUE(float_extract_occurrence);
    ASSERT_TRUE(integer_extract_occurrence);
    const auto flags_field = field_for_access(*numeric_function, *flags_load_occurrence, 0, 4U, std::nullopt);
    const auto mass_field = field_for_access(*numeric_function, *mass_load_occurrence, 4, 4U, std::nullopt);
    const auto velocity_field = field_for_access(*numeric_function, *velocity_load_occurrence, 8, 8U, std::nullopt);
    const auto payload_field = field_for_access(*numeric_function, *payload_load_occurrence, 0x10, 8U, std::nullopt);
    ASSERT_NE(flags_field, nullptr);
    ASSERT_NE(mass_field, nullptr);
    ASSERT_NE(velocity_field, nullptr);
    ASSERT_NE(payload_field, nullptr);
    EXPECT_EQ(flags_field->owner_group, mass_field->owner_group);
    EXPECT_EQ(flags_field->owner_group, velocity_field->owner_group);
    EXPECT_EQ(flags_field->owner_group, payload_field->owner_group);

    const auto child_access_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *child_load_occurrence && field.byte_offset == 4 &&
               field.access_width_bytes == 4U && !field.logical_bits &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == *numeric_function;
    });
    ASSERT_NE(child_access_field, model.fields.end());
    EXPECT_NE(child_access_field->owner_group, payload_field->owner_group)
        << "The payload's +4 dereference is a child view, not another field of the outer numeric record.";
    EXPECT_NE(child_access_field->guard, "true")
        << "The nested field access is reached only after the payload non-null comparison.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *payload_occurrence && evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.bit_width == 64U && evidence.provenance_occurrence == *child_load_occurrence &&
               evidence.context_id == child_access_field->context_id &&
               evidence.strength == SemanticEvidenceStrength::must;
    })) << "The loaded 64-bit payload becomes a pointer candidate only at its guarded downstream dereference.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *child_occurrence && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U;
    })) << "The child field's arithmetic use supplies its independent integer type candidate.";

    const auto simd_physical_field = field_for_access(
        *vector_source_function, *simd_load_occurrence, 0x20, 16U, std::nullopt);
    const auto float_lane_field = field_for_access(
        *vector_source_function, *simd_load_occurrence, 0x20, 16U, SemanticBitRange{0U, 32U});
    const auto integer_lane_field = field_for_access(
        *vector_source_function, *simd_load_occurrence, 0x20, 16U, SemanticBitRange{32U, 64U});
    ASSERT_NE(simd_physical_field, nullptr);
    ASSERT_NE(float_lane_field, nullptr);
    ASSERT_NE(integer_lane_field, nullptr);
    EXPECT_EQ(float_lane_field->content_occurrence, *float_lane_occurrence);
    EXPECT_EQ(integer_lane_field->content_occurrence, *integer_lane_occurrence);
    EXPECT_EQ(simd_physical_field->owner_group, float_lane_field->owner_group);
    EXPECT_EQ(simd_physical_field->owner_group, integer_lane_field->owner_group);
    EXPECT_TRUE(has_type_use(*float_lane_occurrence, SemanticTypeKind::floating_point, 32U,
                             *simd_float_use_occurrence));
    EXPECT_TRUE(has_type_use(*integer_lane_occurrence, SemanticTypeKind::integer, 32U,
                             *simd_integer_use_occurrence));
    EXPECT_TRUE(lacks_type_use(*simd_occurrence, SemanticTypeKind::data_pointer));
    EXPECT_TRUE(has_ranged_type_use(*simd_occurrence, SemanticTypeKind::floating_point,
                                    SemanticBitRange{0U, 32U}))
        << "The 32-bit floating lane reaches the wide LOAD only as source bits [0,32).";
    EXPECT_TRUE(has_ranged_type_use(*simd_occurrence, SemanticTypeKind::integer,
                                    SemanticBitRange{32U, 64U}))
        << "The 32-bit integer lane reaches the wide LOAD only as source bits [32,64).";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *simd_occurrence &&
               evidence.kind == SemanticTypeKind::vector_value && evidence.bit_width == 128U;
    })) << "The 16-byte load reaches the explicitly typed XMM0 return through a complete 128-bit copy.";
    EXPECT_TRUE(lacks_type_use(*opaque_occurrence, SemanticTypeKind::vector_value))
        << "A standalone 16-byte read with no typed consumer remains an opaque bit container.";
    EXPECT_TRUE(lacks_type_use(*opaque_occurrence, SemanticTypeKind::data_pointer));
    const auto vector_slot = std::ranges::find_if(
        profile.return_register_slots, [](const recode::core::AbiRegisterSlot& slot) {
            return slot.ordinal == 0U && slot.value_class == recode::core::AbiValueClass::vector &&
                   slot.storage == StorageLocation{"register", 0x100U, 16U};
        });
    ASSERT_NE(vector_slot, profile.return_register_slots.end());
    EXPECT_EQ(vector_register_copy->output.has_value(), true);
    ASSERT_TRUE(vector_register_copy->low_pcode.output);
    EXPECT_EQ(*vector_register_copy->low_pcode.output, vector_slot->storage);
    const auto vector_actual_use = std::ranges::find_if(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::vector_value && evidence.bit_width == 128U &&
               evidence.provenance_occurrence == *vector_call_occurrence &&
               evidence.subject_occurrence < model.occurrences.size() &&
               model.occurrences[evidence.subject_occurrence].function_index == *simd_function;
    });
    ASSERT_NE(vector_actual_use, model.type_evidence.end())
        << "An exact vector-class ABI return must mark the caller's call-effect value.";
    EXPECT_EQ(vector_actual_use->subject_occurrence, *vector_return_effect_occurrence);
    EXPECT_TRUE(has_type_use(*vector_register_occurrence, SemanticTypeKind::vector_value, 128U,
                             *vector_call_occurrence));
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_return &&
               relation.source_occurrence == *vector_register_occurrence &&
               relation.destination_occurrence == *vector_return_effect_occurrence && relation.source_bits &&
               relation.destination_bits && relation.source_bits->end_bit == 128U &&
               relation.destination_bits->end_bit == 128U;
    })) << "The vector evidence must follow the exact callee-return to caller-effect binding.";
    EXPECT_TRUE(vector_actual_use->strength == SemanticEvidenceStrength::must ||
                vector_actual_use->strength == SemanticEvidenceStrength::may);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *vector_register_occurrence &&
               relation.destination_occurrence == *vector_return_effect_occurrence &&
               relation.source_bits == SemanticBitRange{0U, 128U} &&
               relation.destination_bits == SemanticBitRange{0U, 128U};
    })) << "The caller must preserve the exact 128-bit vector return in its post-call XMM0 effect.";

    const auto lane_flow = global_dfg->forward_value_flow(GlobalDfgValueFlowOrigin{
        simd_input.function.key, *vector_call_copy_value, simd_graph->graph_version, {{0U, 128U}}});
    EXPECT_FALSE(lane_flow.incomplete) << lane_flow.incomplete_reason;
    /// Checks one SUBPIECE edge against canonical source and destination bit coordinates.
    /// @param source Source value at the exact 128-bit caller-side value copy.
    /// @param destination Four-byte scalar lane produced by SUBPIECE.
    /// @param source_range Lane bit interval within the original memory-read value.
    /// @return True when the DFG traversal retains the exact extraction mapping.
    const auto has_exact_lane_mapping = [&](GlobalDfgId source, GlobalDfgId destination,
                                           GlobalDfgBitRange source_range) {
        return std::ranges::any_of(lane_flow.transitions, [&](const GlobalDfgValueFlowTransition& transition) {
            return transition.source && !transition.source->is_operation && transition.source->id == source &&
                   !transition.destination.is_operation && transition.destination.id == destination &&
                   transition.operation == PcodeOpcode::subpiece &&
                   transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition &&
                   transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                   transition.source_ranges == std::vector<GlobalDfgBitRange>{source_range} &&
                   transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 32U}};
        });
    };
    EXPECT_TRUE(has_exact_lane_mapping(*vector_call_copy_value, *float_lane_value, {0U, 32U}));
    EXPECT_TRUE(has_exact_lane_mapping(*vector_call_copy_value, *integer_lane_value, {32U, 64U}));

    const std::vector<SemanticReportFunction> report_functions{
        {numeric_input, numeric_graph,
         "struct NumericRecord { unsigned int raw_flags; float mass; double velocity; unsigned long long payload; };\n"
         "void fx_numeric_uses(NumericRecord *p) {\n"
         "    unsigned int flags = p->raw_flags;\n"
         "    float mass = p->mass * 9.81f;\n"
         "    double adjusted = p->velocity + 1.5;\n"
         "    unsigned long long bits_plus_one = bit_cast<unsigned long long>(adjusted) + 1;\n"
         "    (void)((int)flags < 0); (void)(flags < 7);\n"
          "    if (p->payload != 0) { unsigned int child = *(unsigned int *)(p->payload + 4) + 1; (void)child; }\n"
         "}"},
        {simd_input, simd_graph,
         "void fx_numeric_simd(unsigned char *p) {\n"
         "    unsigned __int128 opaque = load128(p + 0x30); (void)opaque;\n"
         "    unsigned __int128 returned = fx_vector_source(p);\n"
         "    float lane0 = bit_cast<float>((unsigned int)returned) * 2.0f;\n"
         "    unsigned int lane1 = (unsigned int)(returned >> 32) + 1;\n"
         "    observe(lane0, lane1);\n"
         "}"},
        {vector_source_input, vector_source_graph,
         "vector_bits_128 fx_vector_source(unsigned char *p) {\n"
         "    vector_bits_128 raw = load128(p + 0x20);\n"
         "    float lane0 = bit_cast<float>((unsigned int)raw) * 2.0f;\n"
         "    unsigned int lane1 = (unsigned int)(raw >> 32) + 1;\n"
         "    observe(lane0, lane1);\n"
         "    return raw;\n"
         "}"},
    };
    const std::vector<std::string> must{
        "The numeric record keeps exact reads at +0/4B, +4/4B, +8/8B, and +0x10/8B.",
        "FLOAT_MULT constrains the +4 lane as a 32-bit floating use, and FLOAT_ADD constrains the +8 lane as 64-bit floating use.",
        "Both signed and unsigned comparisons constrain raw_flags as integer bits without selecting a source signedness.",
        "The +0x10 payload receives a 64-bit pointer candidate at its guarded +4 pointee dereference, whose owner is distinct from the record.",
        "A 16-byte memory access remains one physical span while its selected SUBPIECE lanes [0,32) and [32,64) have float and integer uses.",
        "The full XMM0 vector ABI return adds vector-value evidence to the callee result and caller call-effect without choosing lane element types."};
    const std::vector<std::string> may{
        "The 128-bit memory region may contain multiple source fields; only the two consumed lane ranges have scalar element-type evidence."};
    const std::vector<std::string> must_not{
        "A single INT_SLESS use fixes the source declaration as signed, or INT_LESS fixes it as unsigned.",
        "Every eight-byte LOAD is a data pointer, including the f64 velocity field.",
        "A standalone 16-byte LOAD alone proves vector use, or an ABI vector use proves a homogeneous vec4 layout for its unused lanes.",
        "The nested payload's +4 child access is flattened into the outer record's +0x14 field."};
    const std::vector<GlobalDfgValueFlowOrigin> flow_origins{
        GlobalDfgValueFlowOrigin{numeric_input.function.key, *flags_value, numeric_graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{numeric_input.function.key, *mass_value, numeric_graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{numeric_input.function.key, *velocity_value, numeric_graph->graph_version,
                                {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{numeric_input.function.key, *payload_value, numeric_graph->graph_version,
                                {{0U, 64U}}},
        GlobalDfgValueFlowOrigin{numeric_input.function.key, *child_value, numeric_graph->graph_version,
                                {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{vector_source_input.function.key, *simd_value, vector_source_graph->graph_version,
                                {{0U, 128U}}},
        GlobalDfgValueFlowOrigin{simd_input.function.key, *opaque_value, simd_graph->graph_version, {{0U, 128U}}},
        GlobalDfgValueFlowOrigin{vector_source_input.function.key, *vector_register_value,
                                vector_source_graph->graph_version,
                                {{0U, 128U}}},
        GlobalDfgValueFlowOrigin{simd_input.function.key, *vector_call_copy_value, simd_graph->graph_version,
                                {{0U, 128U}}},
        GlobalDfgValueFlowOrigin{simd_input.function.key, *float_lane_value, simd_graph->graph_version,
                                {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{simd_input.function.key, *integer_lane_value, simd_graph->graph_version,
                                {{0U, 32U}}},
    };
    verify_semantic_reports(
        *global_dfg, "S1_13NumericTypeUsesRequirePcodeEvidence",
        "Scalar type candidates come from typed Low P-code uses. Signed and unsigned comparisons keep one integer-bit "
        "candidate, a loaded payload becomes a pointer only where a guarded downstream access dereferences it, and "
        "a 128-bit memory container exposes only the scalar lanes actually consumed. A separate exact XMM0 vector "
        "return supplies vector-value evidence without implying a homogeneous vec4 layout.",
        report_functions, model, must, may, must_not, flow_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.type_constraints";
    })) << "The model build must instrument the aggregate type-constraint stage.";
    const auto build_span = std::ranges::find(spans.spans(), std::string_view{"class_recovery.build"},
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto vector_return_count = std::ranges::find(build_span->attributes,
                                                       std::string_view{"class_recovery.vector_return_binding_count"},
                                                       &telemetry::Field::key);
    ASSERT_NE(vector_return_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(vector_return_count->value));
    EXPECT_EQ(std::get<std::int64_t>(vector_return_count->value), 1);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    })) << "The lane and nested-pointee report routes must exercise transparent forward traversal.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.backward_value_flow";
    })) << "The scalar-use report routes must exercise transparent backward traversal.";
}

} // namespace recode::services::class_recovery::packed_integration_tests
