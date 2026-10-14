// Module purpose: This module verifies real TTD call/return pairing, Windows x64 scalar capture, bulk filtering, and
// explicit unsupported results against the same recorded fixture used by the trace-analysis integration tests.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#if defined(_WIN32)
#include <windows.h>
#endif

export module recode.service.debugger.win_ttd.analysis.tests.snapshot_extraction;

import std;
import recode.core;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_abi;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_extractor;
import recode.service.debugger.win_ttd.analysis.trace_test_snapshot_interpreter;

namespace recode::services::debugger::win_ttd::analysis::tests {
namespace {

/// Adds one exact-address low-p-code record for a compiled fixture instruction omitted from a synthetic contract.
/// @param target Snapshot target whose instruction index is consumed by concrete replay callbacks.
/// @param offset Fixture-relative start address of the modeled instruction.
/// @param operations P-code effects for this instruction, including register/frame updates needed by later boundaries.
/// @param flow Control-flow classification required when the instruction is a return or branch boundary.
/// @param terminal True when this instruction ends the current basic block without fallthrough.
/// @return No value; the supplied instruction is appended unless that exact address is already modeled.
/// @pre `offset` lies within the compiled fixture function and does not overlap another instruction.
void add_fixture_instruction_coverage(
    recode::core::contracts::TraceTestSnapshotTarget& target, std::uint64_t offset,
    std::vector<recode::core::PcodeOp> operations, recode::core::FlowKind flow = recode::core::FlowKind::none,
    bool terminal = false) {
    namespace core = recode::core;
    const core::Address address{target.function.key.entry.space, target.function.key.entry.offset + offset};
    const auto already_modeled = std::ranges::any_of(target.instructions, [&](const core::Instruction& candidate) {
        return candidate.key.address == address;
    });
    if (already_modeled)
        return;

    core::Instruction instruction;
    instruction.key = {core::EntityId{std::format("fixture-coverage-{:X}", offset)}, address};
    instruction.length = 1U;
    instruction.architecture = target.architecture;
    instruction.provenance = "compiled-ttd-fixture-coverage-low-pcode";
    instruction.pcode.instruction = address;
    instruction.pcode.operations = std::move(operations);
    instruction.flow.kind = flow;
    instruction.flow.terminal = terminal;
    instruction.flow.has_fallthrough = !terminal;
    target.instructions.push_back(std::move(instruction));
}

/// Builds the Low-P-code state transition used for a fixture prologue or epilogue stack allocation.
/// @param subtract True when the instruction decreases RSP; false when it releases stack storage.
/// @param byte_count Exact immediate stack delta in bytes.
/// @return An integer add/subtract operation that updates the canonical Windows x64 RSP storage.
[[nodiscard]] recode::core::PcodeOp make_fixture_stack_adjustment(bool subtract, std::uint64_t byte_count) {
    using namespace recode::core;
    const StorageLocation stack_pointer{"register", 0x20U, 8U};
    return PcodeOp{subtract ? PcodeOpcode::int_sub : PcodeOpcode::int_add, stack_pointer,
                   {stack_pointer, StorageLocation{"const", byte_count, 8U}}};
}

/// Verifies one-byte and MSVC-alignment NOPs remain harmless when a decoder omits their p-code body.
TEST(TraceTestSnapshotCoverage, RecognizesArchitecturalNopByEncoding) {
    const std::array<std::uint8_t, 1U> nop{0x90U};
    const std::array<std::uint8_t, 1U> other{0x91U};
    const std::array<std::uint8_t, 2U> multi_byte{0x90U, 0x90U};
    const std::array<std::uint8_t, 3U> memory_shaped_multi_byte_nop{0x0FU, 0x1FU, 0x00U};
    EXPECT_TRUE(snapshot_interpreter_detail::is_architectural_nop(nop));
    EXPECT_FALSE(snapshot_interpreter_detail::is_architectural_nop(other));
    EXPECT_FALSE(snapshot_interpreter_detail::is_architectural_nop(multi_byte));
    EXPECT_TRUE(snapshot_interpreter_detail::is_architectural_nop(memory_shaped_multi_byte_nop));
}

/// Verifies count-minus-one times element-size offsets resolve exactly and reject 64-bit overflow before capture.
TEST(TraceTestSnapshotCoverage, ResolvesCheckedCountTimesElementSizeOffset) {
    using namespace recode::services::debugger::win_ttd::analysis::snapshot_detail;
    // Encode ABI scalar arguments as little-endian portable snapshot values, matching the model resolver's input.
    const auto scalar = [](std::uint64_t value) {
        return recode::core::SnapshotValue{
            .kind = recode::core::SnapshotValueKind::scalar,
            .type_fingerprint = "type.uint8",
            .bytes = integer_bytes(value, static_cast<std::uint32_t>(sizeof(value))),
        };
    };
    const std::array arguments{scalar(5U), scalar(4U)};
    const SnapshotMemoryRangePlan range{
        .dynamic_offset = SnapshotDynamicOffsetPlan{
            .parameter_index = 0U,
            .scale = 1U,
            .displacement = -1,
            .parameter_size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
            .signed_parameter = false,
            .scale_parameter_index = 1U,
            .scale_parameter_size = static_cast<std::uint32_t>(sizeof(std::uint64_t)),
        },
    };
    EXPECT_EQ(resolve_snapshot_range_offset(range, arguments), 16U);

    const std::array overflowing_arguments{scalar((std::numeric_limits<std::uint64_t>::max)()), scalar(4U)};
    EXPECT_FALSE(resolve_snapshot_range_offset(range, overflowing_arguments));
}

/// Verifies an untyped target is treated as indirect only when the caller provides CALLIND return evidence.
TEST(TraceTestSnapshotCoverage, DefersUntypedIndirectReturnClassToTheCallerBoundary) {
    core::contracts::TraceTestSnapshotTarget target;
    target.function.key.entry =
        core::Address{core::AddressSpaceId{"ram"}, 0x140001000U};
    target.identity = core::SnapshotFunctionIdentity{"fixture.exe", 0x1000U};
    core::Instruction indirect_call;
    indirect_call.key.address = core::Address{target.function.key.entry.space, 0x140001010U};
    indirect_call.flow.kind = core::FlowKind::indirect_call;
    target.instructions.push_back(indirect_call);
    const core::contracts::TraceTestSnapshotCallTarget candidate{
        .identity = core::SnapshotFunctionIdentity{"fixture.exe", 0x1fa0U},
    };
    EXPECT_TRUE(indirect_candidate_uses_caller_return_contract(target, candidate));
    auto external_candidate = candidate;
    external_candidate.identity.module = "other.dll";
    EXPECT_FALSE(indirect_candidate_uses_caller_return_contract(target, external_candidate));

    target.instructions.front().flow.kind = core::FlowKind::call;
    target.instructions.front().flow.target = core::Address{target.function.key.entry.space, 0x140001fa0U};
    EXPECT_FALSE(indirect_candidate_uses_caller_return_contract(target, candidate));
}

/// Verifies missing selected-image code is rejected while decoded code and opaque nested callee instructions remain
/// outside this target-instruction coverage failure.
TEST(TraceTestSnapshotCoverage, RejectsUnmappedTargetPathInstructions) {
    EXPECT_TRUE(snapshot_interpreter_detail::unmapped_target_instruction_requires_rejection(true, false, 0U));
    EXPECT_FALSE(snapshot_interpreter_detail::unmapped_target_instruction_requires_rejection(true, true, 0U));
    EXPECT_FALSE(snapshot_interpreter_detail::unmapped_target_instruction_requires_rejection(false, false, 0U));
    EXPECT_FALSE(snapshot_interpreter_detail::unmapped_target_instruction_requires_rejection(true, false, 1U));
}

/// Verifies dynamic proof copies recover omitted RCX/RDX storage from the already validated positional ABI plan.
TEST(TraceTestSnapshotAbi, RestoresValidatedWindowsX64ParameterStorageForObservedPaths) {
    core::contracts::TraceTestSnapshotTarget target;
    target.function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "values", .type = core::DataTypeId{"undefined8"},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "count", .type = core::DataTypeId{"u32"}, .ordinal = 1U}},
    };
    const std::vector<std::uint32_t> parameter_sizes{8U, 4U};
    const std::vector<bool> parameter_floating_point{false, false};
    restore_windows_x64_parameter_storage(*target.function.signature, parameter_sizes, parameter_floating_point);

    const auto& parameters = target.function.signature->parameters;
    ASSERT_EQ(parameters.size(), 2U);
    const core::StorageLocation expected_values_storage{"register", 8U, 8U};
    const core::StorageLocation expected_count_storage{"register", 16U, 4U};
    ASSERT_EQ(parameters[0].storage.size(), 1U);
    EXPECT_EQ(parameters[0].storage[0], expected_values_storage);
    ASSERT_EQ(parameters[1].storage.size(), 1U);
    EXPECT_EQ(parameters[1].storage[0], expected_count_storage);
}

/// Verifies omitted positional parameters are inferred only from pre-call reads of RCX, RDX, and R8.
TEST(TraceTestSnapshotAbi, InfersEntryParametersFromReadBeforeWritePcode) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x2000U};
    core::Instruction instruction;
    instruction.key.address = entry;
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0x38U, 8U},
                      {core::StorageLocation{"register", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0x18U, 4U},
                      {core::StorageLocation{"register", 16U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0x30U, 4U},
                      {core::StorageLocation{"register", 128U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                      {core::StorageLocation{"const", 0x3000U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x500U, 4U},
                      {core::StorageLocation{"register", 136U, 4U}}},
    };

    const auto inferred = infer_windows_x64_entry_register_parameters({instruction});

    ASSERT_TRUE(inferred[0]);
    EXPECT_FALSE(inferred[0]->floating_point);
    EXPECT_EQ(inferred[0]->value_size, 8U);
    ASSERT_TRUE(inferred[1]);
    EXPECT_FALSE(inferred[1]->floating_point);
    EXPECT_EQ(inferred[1]->value_size, 4U);
    ASSERT_TRUE(inferred[2]);
    EXPECT_FALSE(inferred[2]->floating_point);
    EXPECT_EQ(inferred[2]->value_size, 4U);
    EXPECT_FALSE(inferred[3]) << "R9 is first read after CALL and cannot represent the target's entry argument";
}

/// Verifies a statically linked callee can expose all four positional slots before nested calls invalidate caller
/// register contents, so prototype recovery does not mistake later call setup for entry arguments.
TEST(TraceTestSnapshotAbi, InfersFourConsumedRegisterArgumentsBeforeNestedCalls) {
    const core::Address entry{core::AddressSpaceId{"ram"}, 0x2100U};
    core::Instruction instruction;
    instruction.key.address = entry;
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x100U, 8U},
                      {core::StorageLocation{"register", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x108U, 8U},
                      {core::StorageLocation{"register", 16U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x110U, 8U},
                      {core::StorageLocation{"register", 128U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x118U, 8U},
                      {core::StorageLocation{"register", 136U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                      {core::StorageLocation{"const", 0x3100U, 8U}}},
    };

    const auto inferred = infer_windows_x64_entry_register_parameters({instruction});

    for (const auto& parameter : inferred) {
        ASSERT_TRUE(parameter);
        EXPECT_FALSE(parameter->floating_point);
        EXPECT_EQ(parameter->value_size, 8U);
    }
}

/// Verifies only an existing proven root can receive a bounded scaled offset, with overflow and underflow rejected.
TEST(TraceTestSnapshotPcodeInterpreter, ChecksRootRelativePointerOffsetArithmetic) {
    const auto array_element = checked_snapshot_pointer_offset(8U, 2U, 4U, false, 64U);
    ASSERT_TRUE(array_element) << array_element.error();
    EXPECT_EQ(*array_element, 16U);

    const auto overflow = checked_snapshot_pointer_offset((std::numeric_limits<std::uint64_t>::max)() - 1U, 1U, 4U,
                                                          false, (std::numeric_limits<std::uint64_t>::max)());
    EXPECT_FALSE(overflow);
    const auto underflow = checked_snapshot_pointer_offset(4U, 2U, 4U, true, 64U);
    EXPECT_FALSE(underflow);
    const auto out_of_object = checked_snapshot_pointer_offset(60U, 2U, 4U, false, 64U);
    EXPECT_FALSE(out_of_object);
}

/// Verifies that callback register values drive the exact load/store addresses for one Low-P-code instruction.
TEST(TraceTestSnapshotPcodeInterpreter, EvaluatesConcreteScaledArrayAddressAndStoreValue) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1000U};
    Instruction instruction;
    instruction.key = {EntityId{"dynamic-array-step"}, entry};
    instruction.pcode.instruction = entry;
    const StorageLocation base{"register", 8U, 8U};
    const StorageLocation index{"register", 16U, 4U};
    const StorageLocation scale{"const", 4U, 8U};
    const StorageLocation displacement{"unique", 0x100U, 8U};
    const StorageLocation address{"unique", 0x108U, 8U};
    const StorageLocation original{"unique", 0x110U, 4U};
    const StorageLocation updated{"unique", 0x118U, 4U};
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::int_mult, displacement, {index, scale}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::int_add, address, {base, displacement}, std::nullopt, 1U},
        PcodeOp{PcodeOpcode::load, original, {address}, AddressSpaceId{"ram"}, 2U},
        PcodeOp{PcodeOpcode::int_add, updated, {original, StorageLocation{"const", 2U, 4U}}, std::nullopt, 3U},
        PcodeOp{PcodeOpcode::store, std::nullopt, {address, updated}, AddressSpaceId{"ram"}, 4U},
    };
    const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
        const auto value = storage.offset == base.offset    ? std::uint64_t{0x5000U}
                           : storage.offset == index.offset ? std::uint64_t{2U}
                                                            : std::uint64_t{};
        std::vector<std::uint8_t> bytes(storage.size);
        for (std::size_t byte = 0U; byte < bytes.size(); ++byte)
            bytes[byte] = static_cast<std::uint8_t>(value >> (byte * 8U));
        return bytes;
    };
    const auto read_memory = [](std::uint64_t address_value,
                                std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
        if (address_value != 0x5008U || size != 4U)
            return std::nullopt;
        return std::vector<std::uint8_t>{40U, 0U, 0U, 0U};
    };

    const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_TRUE(accesses) << accesses.error().reason;
    ASSERT_EQ(accesses->size(), 2U);
    EXPECT_EQ(accesses->at(0).kind, SnapshotPcodeAccessKind::read);
    EXPECT_EQ(accesses->at(0).address, 0x5008U);
    EXPECT_EQ(accesses->at(0).bytes, (std::vector<std::uint8_t>{40U, 0U, 0U, 0U}));
    EXPECT_EQ(accesses->at(1).kind, SnapshotPcodeAccessKind::write);
    EXPECT_EQ(accesses->at(1).address, 0x5008U);
    EXPECT_EQ(accesses->at(1).bytes, (std::vector<std::uint8_t>{42U, 0U, 0U, 0U}));
}

/// Verifies PIECE combines high and low P-code operands into the correct little-endian byte representation.
TEST(TraceTestSnapshotPcodeInterpreter, CombinesPieceOperandsInLittleEndianOrder) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1008U};
    Instruction instruction;
    instruction.key = {EntityId{"piece-byte-order"}, entry};
    instruction.pcode.instruction = entry;
    const StorageLocation high{"register", 8U, 4U};
    const StorageLocation low{"register", 16U, 4U};
    const StorageLocation combined{"unique", 0x100U, 8U};
    const StorageLocation loaded{"unique", 0x108U, 1U};
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::piece, combined, {high, low}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::load, loaded, {combined}, AddressSpaceId{"ram"}, 1U},
    };
    const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
        const std::uint32_t value = storage.offset == high.offset ? 0x11223344U : 0x55667788U;
        std::vector<std::uint8_t> bytes(storage.size);
        for (std::size_t byte = 0U; byte < bytes.size(); ++byte)
            bytes[byte] = static_cast<std::uint8_t>(value >> (byte * 8U));
        return bytes;
    };
    const auto read_memory = [](std::uint64_t address, std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
        if (address != 0x1122334455667788ULL || size != 1U)
            return std::nullopt;
        return std::vector<std::uint8_t>{0x5AU};
    };

    const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_TRUE(accesses) << accesses.error().reason;
    ASSERT_EQ(accesses->size(), 1U);
    EXPECT_EQ(accesses->front().address, 0x1122334455667788ULL);
    EXPECT_EQ(accesses->front().bytes, (std::vector<std::uint8_t>{0x5AU}));
}

/// Verifies x64 unsigned DIV's widened EDX:EAX OR expression, remainder, and scaled array load stay concrete.
TEST(TraceTestSnapshotPcodeInterpreter, EvaluatesUnsignedDivisionOrRemainderBeforeScaledArrayLoad) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x100CU};
    Instruction instruction;
    instruction.key = {EntityId{"unsigned-div-array-index"}, entry};
    instruction.pcode.instruction = entry;
    const StorageLocation base{"register", 8U, 8U};
    const StorageLocation high_dividend{"register", 16U, 4U};
    const StorageLocation low_dividend{"register", 0U, 4U};
    const StorageLocation divisor{"register", 24U, 4U};
    const StorageLocation wide_divisor{"unique", 0x1100U, 8U};
    const StorageLocation wide_high{"unique", 0x1108U, 8U};
    const StorageLocation shifted_high{"unique", 0x1110U, 8U};
    const StorageLocation wide_low{"unique", 0x1118U, 8U};
    const StorageLocation dividend{"unique", 0x1120U, 8U};
    const StorageLocation remainder{"unique", 0x1128U, 8U};
    const StorageLocation remainder_low{"unique", 0x1130U, 4U};
    const StorageLocation index{"unique", 0x1134U, 8U};
    const StorageLocation element_address{"unique", 0x1140U, 8U};
    const StorageLocation loaded_value{"unique", 0x1148U, 4U};
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::int_zext, wide_divisor, {divisor}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::int_zext, wide_high, {high_dividend}, std::nullopt, 1U},
        PcodeOp{PcodeOpcode::int_left, shifted_high, {wide_high, StorageLocation{"const", 32U, 4U}},
                std::nullopt, 2U},
        PcodeOp{PcodeOpcode::int_zext, wide_low, {low_dividend}, std::nullopt, 3U},
        PcodeOp{PcodeOpcode::int_or, dividend, {shifted_high, wide_low}, std::nullopt, 4U},
        PcodeOp{PcodeOpcode::int_rem, remainder, {dividend, wide_divisor}, std::nullopt, 5U},
        PcodeOp{PcodeOpcode::subpiece, remainder_low, {remainder, StorageLocation{"const", 0U, 4U}}, std::nullopt,
                6U},
        PcodeOp{PcodeOpcode::int_zext, index, {remainder_low}, std::nullopt, 7U},
        PcodeOp{PcodeOpcode::ptradd, element_address, {base, index, StorageLocation{"const", 4U, 8U}}, std::nullopt,
                8U},
        PcodeOp{PcodeOpcode::load, loaded_value, {element_address}, AddressSpaceId{"ram"}, 9U},
    };
    const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
        const std::uint64_t value = storage.offset == base.offset   ? 0x5000U
                                    : storage.offset == high_dividend.offset ? 0U
                                    : storage.offset == low_dividend.offset  ? 7U
                                    : storage.offset == divisor.offset       ? 5U
                                                                            : 0U;
        std::vector<std::uint8_t> bytes(storage.size);
        for (std::size_t byte = 0U; byte < bytes.size(); ++byte)
            bytes[byte] = static_cast<std::uint8_t>(value >> (byte * 8U));
        return bytes;
    };
    const auto read_memory = [](std::uint64_t address, std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
        if (address != 0x5008U || size != sizeof(std::uint32_t))
            return std::nullopt;
        return std::vector<std::uint8_t>{0x2AU, 0U, 0U, 0U};
    };

    const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_TRUE(accesses) << accesses.error().reason;
    ASSERT_EQ(accesses->size(), 1U);
    EXPECT_EQ(accesses->front().address, 0x5008U);
    EXPECT_EQ(accesses->front().bytes, (std::vector<std::uint8_t>{0x2AU, 0U, 0U, 0U}));
}

/// Verifies repeated observed loop iterations use each callback's concrete index instead of one static affine guess.
TEST(TraceTestSnapshotPcodeInterpreter, RecomputesConcreteArrayAddressForEachObservedIteration) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1010U};
    Instruction instruction;
    instruction.key = {EntityId{"dynamic-array-loop"}, entry};
    instruction.pcode.instruction = entry;
    const StorageLocation base{"register", 8U, 8U};
    const StorageLocation index{"register", 16U, 4U};
    const StorageLocation scaled{"unique", 0x200U, 8U};
    const StorageLocation address{"unique", 0x208U, 8U};
    const StorageLocation value{"unique", 0x210U, 4U};
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::int_mult, scaled, {index, StorageLocation{"const", 4U, 8U}}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::int_add, address, {base, scaled}, std::nullopt, 1U},
        PcodeOp{PcodeOpcode::load, value, {address}, AddressSpaceId{"ram"}, 2U},
    };
    std::vector<std::uint64_t> observed_addresses;
    for (std::uint64_t iteration = 0U; iteration < 3U; ++iteration) {
        const auto read_storage = [iteration,
                                   &base](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
            const auto scalar = storage.offset == base.offset ? std::uint64_t{0x6000U} : iteration;
            std::vector<std::uint8_t> bytes(storage.size);
            for (std::size_t byte = 0U; byte < bytes.size(); ++byte)
                bytes[byte] = static_cast<std::uint8_t>(scalar >> (byte * 8U));
            return bytes;
        };
        const auto read_memory = [](std::uint64_t, std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
            return std::vector<std::uint8_t>(size, 7U);
        };
        const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
        ASSERT_TRUE(accesses) << accesses.error().reason;
        ASSERT_EQ(accesses->size(), 1U);
        observed_addresses.push_back(accesses->front().address);
    }
    EXPECT_EQ(observed_addresses, (std::vector<std::uint64_t>{0x6000U, 0x6004U, 0x6008U}));
}

/// Verifies a memory access with an unavailable effective-address value is rejected with its exact operation context.
TEST(TraceTestSnapshotPcodeInterpreter, RejectsUnresolvedMemoryAddressWithInstructionAndOpcode) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1020U};
    Instruction instruction;
    instruction.key = {EntityId{"unresolved-dynamic-load"}, entry};
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {PcodeOp{PcodeOpcode::load,
                                            StorageLocation{"unique", 0x300U, 4U},
                                            {StorageLocation{"unique", 0x308U, 8U}},
                                            AddressSpaceId{"ram"},
                                            7U}};
    const auto read_storage = [](const StorageLocation&) -> std::optional<std::vector<std::uint8_t>> {
        return std::nullopt;
    };
    const auto read_memory = [](std::uint64_t, std::uint32_t) -> std::optional<std::vector<std::uint8_t>> {
        return std::nullopt;
    };

    const auto result = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().instruction_address, 0x1020U);
    EXPECT_EQ(result.error().operation_index, 7U);
    EXPECT_EQ(result.error().opcode, PcodeOpcode::load);
    EXPECT_NE(result.error().reason.find("effective address"), std::string::npos);
}

/// Verifies an instruction-local conditional branch selects only its executed arm before memory effects are observed.
TEST(TraceTestSnapshotPcodeInterpreter, FollowsInternalConditionalBranchesWithoutEvaluatingTheOtherArm) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1030U};
    const StorageLocation condition{"register", 8U, 1U};
    const StorageLocation address{"register", 16U, 8U};
    const StorageLocation stored_value{"const", 0x7fU, 1U};
    const StorageLocation loaded_value{"unique", 0x400U, 1U};
    Instruction instruction;
    instruction.key = {EntityId{"internal-conditional-memory"}, entry};
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::cbranch, std::nullopt,
                {StorageLocation{"const", 3U, 4U}, condition}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::store, std::nullopt, {address, stored_value}, AddressSpaceId{"ram"}, 1U},
        PcodeOp{PcodeOpcode::branch, std::nullopt, {StorageLocation{"const", 4U, 4U}}, std::nullopt, 2U},
        PcodeOp{PcodeOpcode::load, loaded_value, {address}, AddressSpaceId{"ram"}, 3U},
        PcodeOp{PcodeOpcode::return_op, std::nullopt, {}, std::nullopt, 4U},
    };
    /// Runs one condition value so the two executions exercise opposite internal p-code paths.
    const auto run_path = [&](std::uint8_t condition_value) {
        /// Supplies the condition and concrete RAM base from the same callback state the interpreter sees in TTD.
        const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
            const auto value = storage.offset == condition.offset ? std::uint64_t{condition_value}
                              : storage.offset == address.offset   ? std::uint64_t{0x7000U}
                                                                   : std::uint64_t{};
            std::vector<std::uint8_t> bytes(storage.size);
            for (std::size_t index = 0U; index < bytes.size(); ++index)
                bytes[index] = static_cast<std::uint8_t>(value >> (index * 8U));
            return bytes;
        };
        /// Supplies the stable pre-instruction byte used only on the arm that reaches LOAD.
        const auto read_memory = [](std::uint64_t location, std::uint32_t size)
            -> std::optional<std::vector<std::uint8_t>> {
            if (location != 0x7000U || size != 1U)
                return std::nullopt;
            return std::vector<std::uint8_t>{0x11U};
        };
        return interpret_snapshot_instruction(instruction, read_storage, read_memory);
    };

    const auto taken = run_path(1U);
    ASSERT_TRUE(taken) << taken.error().reason;
    ASSERT_EQ(taken->size(), 1U);
    EXPECT_EQ(taken->front().kind, SnapshotPcodeAccessKind::read);
    EXPECT_EQ(taken->front().bytes, (std::vector<std::uint8_t>{0x11U}));

    const auto fallthrough = run_path(0U);
    ASSERT_TRUE(fallthrough) << fallthrough.error().reason;
    ASSERT_EQ(fallthrough->size(), 1U);
    EXPECT_EQ(fallthrough->front().kind, SnapshotPcodeAccessKind::write);
    EXPECT_EQ(fallthrough->front().bytes, (std::vector<std::uint8_t>{0x7fU}));
}

/// Verifies ordered p-code STORE and LOAD operations share a byte overlay instead of rereading stale trace memory.
TEST(TraceTestSnapshotPcodeInterpreter, ForwardsStoreBytesToLaterLoadInTheSameInstruction) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1040U};
    const StorageLocation address{"register", 8U, 8U};
    const StorageLocation store_value{"const", 0x11223344U, 4U};
    const StorageLocation loaded_value{"unique", 0x500U, 4U};
    Instruction instruction;
    instruction.key = {EntityId{"store-load-overlay"}, entry};
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::store, std::nullopt, {address, store_value}, AddressSpaceId{"ram"}, 0U},
        PcodeOp{PcodeOpcode::load, loaded_value, {address}, AddressSpaceId{"ram"}, 1U},
    };
    /// Supplies a concrete address while leaving LOAD's underlying byte different from the preceding STORE.
    const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
        const auto value = storage.offset == address.offset ? std::uint64_t{0x7100U} : std::uint64_t{};
        std::vector<std::uint8_t> bytes(storage.size);
        for (std::size_t index = 0U; index < bytes.size(); ++index)
            bytes[index] = static_cast<std::uint8_t>(value >> (index * 8U));
        return bytes;
    };
    /// Returns stale pre-instruction bytes so the assertion proves forwarding came from the local STORE overlay.
    const auto read_memory = [](std::uint64_t, std::uint32_t size) -> std::optional<std::vector<std::uint8_t>> {
        return std::vector<std::uint8_t>(size, 0xaaU);
    };

    const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_TRUE(accesses) << accesses.error().reason;
    ASSERT_EQ(accesses->size(), 2U);
    EXPECT_EQ(accesses->at(0).kind, SnapshotPcodeAccessKind::write);
    EXPECT_EQ(accesses->at(1).kind, SnapshotPcodeAccessKind::read);
    EXPECT_EQ(accesses->at(1).bytes, (std::vector<std::uint8_t>{0x44U, 0x33U, 0x22U, 0x11U}));
}

/// Verifies partial p-code register writes overlay callback state without erasing untouched high-order bytes.
TEST(TraceTestSnapshotPcodeInterpreter, MergesOverlappingRegisterSlicesForEffectiveAddresses) {
    using namespace recode::core;
    const Address entry{AddressSpaceId{"ram"}, 0x1050U};
    const StorageLocation eax{"register", 0U, 4U};
    const StorageLocation rax{"register", 0U, 8U};
    const StorageLocation loaded_value{"unique", 0x600U, 1U};
    Instruction instruction;
    instruction.key = {EntityId{"overlapping-register-slices"}, entry};
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::copy, eax, {StorageLocation{"const", 0xaabbccddU, 4U}}, std::nullopt, 0U},
        PcodeOp{PcodeOpcode::load, loaded_value, {rax}, AddressSpaceId{"ram"}, 1U},
    };
    /// Supplies the original full-width callback register value whose high half must survive the EAX write.
    const auto read_storage = [&](const StorageLocation& storage) -> std::optional<std::vector<std::uint8_t>> {
        const std::uint64_t value = storage.space.name() == "register" ? 0x1122334455667788ULL : 0U;
        std::vector<std::uint8_t> bytes(storage.size);
        for (std::size_t index = 0U; index < bytes.size(); ++index)
            bytes[index] = static_cast<std::uint8_t>(value >> (index * 8U));
        return bytes;
    };
    /// Accepts only the effective address formed by combining the new low register slice and old high bytes.
    const auto read_memory = [](std::uint64_t location, std::uint32_t size)
        -> std::optional<std::vector<std::uint8_t>> {
        if (location != 0x11223344aabbccddULL || size != 1U)
            return std::nullopt;
        return std::vector<std::uint8_t>{0x5aU};
    };

    const auto accesses = interpret_snapshot_instruction(instruction, read_storage, read_memory);
    ASSERT_TRUE(accesses) << accesses.error().reason;
    ASSERT_EQ(accesses->size(), 1U);
    EXPECT_EQ(accesses->front().address, 0x11223344aabbccddULL);
}

/// Verifies the shared positional layout keeps the first four argument classes tied to their ordinal register slot.
TEST(TraceTestSnapshotAbi, ResolvesPositionalIntegerAndFloatingRegisters) {
    const auto integer = locate_windows_x64_argument(2U, false, 4U, WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(integer) << integer.error();
    EXPECT_EQ(integer->kind, WindowsX64ArgumentLocationKind::integer_register);
    EXPECT_EQ(integer->register_space_offset, 128U);
    EXPECT_EQ(integer->value_size, 4U);

    const auto floating = locate_windows_x64_argument(1U, true, 8U, WindowsX64ArgumentBoundary::callee_entry);
    ASSERT_TRUE(floating) << floating.error();
    EXPECT_EQ(floating->kind, WindowsX64ArgumentLocationKind::floating_point_register);
    EXPECT_EQ(floating->register_space_offset, 0x1210U);
    EXPECT_EQ(floating->value_size, 8U);
}

/// Verifies CALLIND return-address pushes are normalized while ordinary stack stores remain observable effects.
TEST(TraceTestSnapshotAbi, RecognizesOnlyTheWindowsX64CallFallthroughPush) {
    core::Instruction instruction;
    instruction.key.address = core::Address{core::AddressSpaceId{"ram"}, 0x1636U};
    instruction.length = 3U;
    instruction.flow.kind = core::FlowKind::indirect_call;
    const core::PcodeOp return_address_store{
        core::PcodeOpcode::store, std::nullopt,
        {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"const", 0x1639U, 8U}},
        core::AddressSpaceId{"ram"},
    };

    EXPECT_TRUE(is_windows_x64_call_return_address_store(instruction, return_address_store, 64U));

    instruction.flow.kind = core::FlowKind::call;
    EXPECT_TRUE(is_windows_x64_call_return_address_store(instruction, return_address_store, 64U));
    instruction.flow.kind = core::FlowKind::conditional_call;
    EXPECT_TRUE(is_windows_x64_call_return_address_store(instruction, return_address_store, 64U));
    instruction.flow.kind = core::FlowKind::conditional_branch;
    EXPECT_FALSE(is_windows_x64_call_return_address_store(instruction, return_address_store, 64U));
    instruction.flow.kind = core::FlowKind::indirect_call;
    EXPECT_FALSE(is_windows_x64_call_return_address_store(instruction, return_address_store, 32U));

    auto wrong_fallthrough = return_address_store;
    wrong_fallthrough.inputs.back().offset += 1U;
    EXPECT_FALSE(is_windows_x64_call_return_address_store(instruction, wrong_fallthrough, 64U));
    auto ordinary_stack_store = return_address_store;
    ordinary_stack_store.inputs.front().offset += 8U;
    EXPECT_FALSE(is_windows_x64_call_return_address_store(instruction, ordinary_stack_store, 64U));
}

/// Verifies both callback stack shapes skip shadow space and preserve eight-byte positional slots for mixed types.
TEST(TraceTestSnapshotAbi, ResolvesStackSlotsFromTheNamedCallbackBoundary) {
    const auto pre_call_fifth = locate_windows_x64_argument(4U, false, 4U, WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(pre_call_fifth) << pre_call_fifth.error();
    EXPECT_EQ(pre_call_fifth->kind, WindowsX64ArgumentLocationKind::stack_slot);
    EXPECT_EQ(pre_call_fifth->stack_pointer_displacement, 0x20U);

    const auto entry_fifth = locate_windows_x64_argument(4U, true, 8U, WindowsX64ArgumentBoundary::callee_entry);
    ASSERT_TRUE(entry_fifth) << entry_fifth.error();
    EXPECT_EQ(entry_fifth->kind, WindowsX64ArgumentLocationKind::stack_slot);
    EXPECT_EQ(entry_fifth->stack_pointer_displacement, 0x28U);

    const auto entry_sixth = locate_windows_x64_argument(5U, false, 4U, WindowsX64ArgumentBoundary::callee_entry);
    ASSERT_TRUE(entry_sixth) << entry_sixth.error();
    EXPECT_EQ(entry_sixth->stack_pointer_displacement, 0x30U);

    const auto ninth = locate_windows_x64_argument(8U, false, 8U, WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(ninth) << ninth.error();
    EXPECT_EQ(ninth->stack_pointer_displacement, 0x40U);
}

/// Verifies a recovered member prototype without an explicit receiver is expanded to an RCX positional ABI entry.
TEST(TraceTestSnapshotAbi, NormalizesAnImplicitMemberReceiverBeforeExplicitArguments) {
    using namespace recode::core;
    FunctionSignature signature{
        .parameters = {FunctionParameter{.name = "value", .type = DataTypeId{"u32"}, .ordinal = 0U}},
        .calling_convention = CallingConvention{"__thiscall", {}},
        .this_call = true,
    };
    std::vector<contracts::TraceTestSnapshotAbiType> parameter_types{
        contracts::TraceTestSnapshotAbiType{.kind = DataTypeKind::unsigned_integer, .size = 4U},
    };

    normalize_windows_x64_implicit_this(signature, parameter_types);

    ASSERT_EQ(signature.parameters.size(), 2U);
    ASSERT_EQ(parameter_types.size(), 2U);
    EXPECT_FALSE(signature.this_call);
    EXPECT_EQ(signature.calling_convention.name, "windows-x64");
    EXPECT_EQ(signature.parameters[0].name, "this");
    EXPECT_EQ(signature.parameters[0].ordinal, 0U);
    ASSERT_EQ(signature.parameters[0].storage.size(), 1U);
    EXPECT_EQ(signature.parameters[0].storage[0].offset, 8U);
    EXPECT_EQ(parameter_types[0].kind, DataTypeKind::pointer);
    EXPECT_EQ(signature.parameters[1].name, "value");
    EXPECT_EQ(signature.parameters[1].ordinal, 1U);
    const auto explicit_argument = locate_windows_x64_argument(1U, false, 4U, WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(explicit_argument) << explicit_argument.error();
    EXPECT_EQ(explicit_argument->register_space_offset, 16U);
}

/// Verifies a receiver already present in RCX is not duplicated when normalizing a member signature.
TEST(TraceTestSnapshotAbi, KeepsAnExplicitReceiverAtItsExistingPositionalSlot) {
    using namespace recode::core;
    FunctionSignature signature{
        .parameters = {FunctionParameter{.name = "this",
                                         .type = DataTypeId{"Widget*"},
                                         .storage = {StorageLocation{"register", 8U, 8U}},
                                         .ordinal = 0U},
                       FunctionParameter{.name = "value",
                                         .type = DataTypeId{"u32"},
                                         .storage = {StorageLocation{"register", 16U, 4U}},
                                         .ordinal = 1U}},
        .calling_convention = CallingConvention{"__thiscall", {}},
        .this_call = true,
    };
    std::vector<contracts::TraceTestSnapshotAbiType> parameter_types{
        contracts::TraceTestSnapshotAbiType{.kind = DataTypeKind::pointer,
                                            .size = 8U,
                                            .pointee_kind = DataTypeKind::structure,
                                            .pointee_size = 8U,
                                            .pointee_alignment = 8U,
                                            .pointee_fingerprint = "Widget"},
        contracts::TraceTestSnapshotAbiType{.kind = DataTypeKind::unsigned_integer, .size = 4U},
    };

    normalize_windows_x64_implicit_this(signature, parameter_types);

    EXPECT_EQ(signature.parameters.size(), 2U);
    EXPECT_EQ(parameter_types.size(), 2U);
    EXPECT_FALSE(signature.this_call);
    EXPECT_EQ(signature.parameters[0].name, "this");
    EXPECT_EQ(signature.parameters[0].storage[0].offset, 8U);
    EXPECT_EQ(signature.parameters[1].name, "value");
    EXPECT_EQ(signature.parameters[1].storage[0].offset, 16U);
}

/// Verifies a PDB-sized explicit receiver keeps its resolved object extent when snapshot normalization makes it positional.
TEST(TraceTestSnapshotAbi, PreservesPdbObjectExtentForExplicitMemberReceiver) {
    using namespace recode::core;
    FunctionSignature signature{
        .parameters = {FunctionParameter{.name = "this", .type = DataTypeId{"undefined8"}, .ordinal = 0U},
                       FunctionParameter{.name = "value", .type = DataTypeId{"type.int4"}, .ordinal = 1U}},
        .calling_convention = CallingConvention{"windows-x64", {}},
        .this_call = true,
    };
    std::vector<contracts::TraceTestSnapshotAbiType> parameter_types{
        contracts::TraceTestSnapshotAbiType{.kind = DataTypeKind::pointer,
                                            .size = 8U,
                                            .pointee_kind = DataTypeKind::structure,
                                            .pointee_size = 24U,
                                            .pointee_alignment = 8U,
                                            .pointee_fingerprint = "pdb.engine::Entity"},
        contracts::TraceTestSnapshotAbiType{.kind = DataTypeKind::signed_integer,
                                            .size = 4U,
                                            .signed_value = true},
    };

    normalize_windows_x64_implicit_this(signature, parameter_types);

    ASSERT_EQ(signature.parameters.size(), 2U);
    ASSERT_EQ(parameter_types.size(), 2U);
    EXPECT_FALSE(signature.this_call);
    EXPECT_EQ(signature.calling_convention.name, "windows-x64");
    EXPECT_EQ(signature.parameters[0].name, "this");
    EXPECT_EQ(signature.parameters[0].ordinal, 0U);
    EXPECT_EQ(parameter_types[0].kind, DataTypeKind::pointer);
    EXPECT_EQ(parameter_types[0].pointee_size, 24U);
    EXPECT_EQ(parameter_types[0].pointee_fingerprint, "pdb.engine::Entity");
    EXPECT_EQ(signature.parameters[1].name, "value");
    EXPECT_EQ(signature.parameters[1].ordinal, 1U);
}

/// Verifies the RPC ABI label accepts x64 receiver/default spellings but preserves conventions outside that contract.
TEST(TraceTestSnapshotAbi, NormalizesOnlySupportedWindowsX64CallingConventions) {
    EXPECT_EQ(normalize_windows_x64_calling_convention(64U, "__thiscall", false), "windows-x64");
    EXPECT_EQ(normalize_windows_x64_calling_convention(64U, "unknown", true), "windows-x64");
    EXPECT_EQ(normalize_windows_x64_calling_convention(64U, "__stdcall", false), "__stdcall");
    EXPECT_EQ(normalize_windows_x64_calling_convention(32U, "__thiscall", true), "__thiscall");
}

/// Verifies that CodeView's explicit MSVC aliases share the Windows x64 register ABI used by snapshot replay.
TEST(TraceTestSnapshotAbi, RecognizesMicrosoftX64CallingConventionAliases) {
    EXPECT_TRUE(is_windows_x64_register_calling_convention("__cdecl"));
    EXPECT_TRUE(is_windows_x64_register_calling_convention("__stdcall"));
    EXPECT_TRUE(is_windows_x64_register_calling_convention("__fastcall"));
    EXPECT_TRUE(is_windows_x64_register_calling_convention("__thiscall"));
    EXPECT_TRUE(is_windows_x64_register_calling_convention("windows-x64"));
    EXPECT_FALSE(is_windows_x64_register_calling_convention("__vectorcall"));
}

/// Verifies unsupported widths and invalid boundary values are rejected instead of yielding guessed storage.
TEST(TraceTestSnapshotAbi, RejectsInvalidArgumentWidthsAndBoundaryValues) {
    EXPECT_FALSE(locate_windows_x64_argument(0U, false, 0U, WindowsX64ArgumentBoundary::pre_call));
    EXPECT_FALSE(locate_windows_x64_argument(4U, false, 16U, WindowsX64ArgumentBoundary::callee_entry));
    EXPECT_FALSE(locate_windows_x64_argument(4U, false, 8U, static_cast<WindowsX64ArgumentBoundary>(0U)));
    EXPECT_FALSE(locate_windows_x64_argument((std::numeric_limits<std::size_t>::max)(), false, 8U,
                                             WindowsX64ArgumentBoundary::pre_call));
}

/// Resolves an exported fixture symbol and converts its loaded address to the stable module RVA.
/// @param executable Fixture PE image containing the exported function or data symbol.
/// @param symbol_name Exact case-sensitive export name to resolve from the image.
/// @return Stable image-relative address, or zero when the export cannot be resolved.
[[nodiscard]] std::uint64_t snapshot_fixture_rva(const std::filesystem::path& executable,
                                                 std::string_view symbol_name) {
#if defined(_WIN32)
    const auto module = LoadLibraryExW(executable.wstring().c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (module == nullptr)
        return 0U;
    const auto symbol = reinterpret_cast<std::uintptr_t>(GetProcAddress(module, std::string{symbol_name}.c_str()));
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    FreeLibrary(module);
    return symbol == 0U || symbol < base ? 0U : static_cast<std::uint64_t>(symbol - base);
#else
    static_cast<void>(executable);
    static_cast<void>(symbol_name);
    return 0U;
#endif
}

/// Builds the decompiler-recovered `add` shape with an opaque first argument and no explicit ABI storage metadata.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported scalar target.
/// @param global_relative_address Image-relative address written with the computed sum before the function returns.
/// @return A three-argument Windows x64 target whose positional registers are inferred from the default convention.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_scalar_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                   std::uint64_t relative_entry, std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-add"}, entry};
    function.name = "snapshot_add";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "opaque", .type = core::DataTypeId{"undefined8"}, .ordinal = 0U},
                core::FunctionParameter{.name = "left", .type = core::DataTypeId{"u32"}, .ordinal = 1U},
                core::FunctionParameter{.name = "right", .type = core::DataTypeId{"u32"}, .ordinal = 2U},
            },
        .return_type = core::DataTypeId{"u32"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation sum_value{"unique", 0x2000U, 4U};
    const core::StorageLocation global_value{"ram", global_relative_address, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-add-return"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      sum_value,
                      {core::StorageLocation{"register", 16U, 4U}, core::StorageLocation{"register", 128U, 4U}}},
        // Sleigh encodes the target's direct module-global assignment as a RAM COPY output before normalization.
        core::PcodeOp{core::PcodeOpcode::copy, global_value, {sum_value}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_add(undefined8,u32,u32)->u32-v1",
        .parameter_types =
            {
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unknown, 8U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
            },
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
    return target;
}

/// Builds the `int8` plus `int4` signature whose first argument becomes an object root only through fixed-offset
/// p-code.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported integer-address target.
/// @return A returning Windows x64 void target that reads and writes one 32-bit field at root offset 24.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_opaque_integer_address_target(const std::filesystem::path& executable,
                                   const std::filesystem::path& output_directory, std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-offset-subtract"}, entry};
    function.name = "snapshot_offset_subtract";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "address_bits", .type = core::DataTypeId{"int8"}, .ordinal = 0U},
                core::FunctionParameter{.name = "decrement", .type = core::DataTypeId{"uint4"}, .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation address_bits{"register", 8U, 8U};
    const core::StorageLocation displacement{"const", 0x18U, 8U};
    const core::StorageLocation field_address{"unique", 0x2000U, 8U};
    const core::StorageLocation old_value{"unique", 0x2008U, 4U};
    const core::StorageLocation new_value{"unique", 0x200cU, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-offset-subtract-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add, field_address, {address_bits, displacement}},
        core::PcodeOp{core::PcodeOpcode::load, old_value, {field_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_sub, new_value, {old_value, core::StorageLocation{"register", 16U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::store, std::nullopt, {field_address, new_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_offset_subtract(int8,uint4)->void-v1",
        .parameter_types =
            {
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::signed_integer, 8U, false},
                core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
            },
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
    return target;
}

/// Builds a real TTD target whose valid process address is reconstructed by unrooted XOR arithmetic.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for the expected unsupported result.
/// @param relative_entry Image-relative RVA of the XOR-decoding target.
/// @return A scalar-argument target whose p-code address cannot be tied to an analyzed object root.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_unrooted_address_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                             std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    const core::StorageLocation encoded{"register", 8U, 8U};
    const core::StorageLocation mask{"register", 16U, 8U};
    const core::StorageLocation address{"unique", 0x2200U, 8U};
    const core::StorageLocation value{"unique", 0x2208U, 4U};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-unrooted-address"}, entry};
    function.name = "snapshot_unrooted_address";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{
                           .name = "encoded", .type = core::DataTypeId{"u64"}, .storage = {encoded}, .ordinal = 0U},
                       core::FunctionParameter{
                           .name = "mask", .type = core::DataTypeId{"u64"}, .storage = {mask}, .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction body;
    body.key = {core::EntityId{"snapshot-unrooted-address-body"}, entry};
    body.length = 1U;
    body.architecture = "x86:LE:64:default";
    body.provenance = "compiled-unrooted-xor-fixture-low-pcode-contract";
    body.pcode.instruction = entry;
    body.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_xor, address, {encoded, mask}},
        core::PcodeOp{core::PcodeOpcode::load, value, {address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0U, 4U}, {value}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    body.flow.kind = core::FlowKind::return_op;
    body.flow.terminal = true;
    body.flow.has_fallthrough = false;

    const auto scalar_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 8U, false};
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_unrooted_address(u64,u64)->u32-v1",
        .parameter_types = {scalar_type, scalar_type},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(body)},
        .snapshot_directory = output_directory,
    };
}

/// Builds the pure scalar mask callback with omitted positional storage and a normal RAX return.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Isolated destination for this target's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported callback body.
/// @return A one-argument Windows x64 scalar target reached by the debuggee through a function pointer.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_callback_mask_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                          std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-callback-mask"}, entry};
    function.name = "snapshot_callback_mask";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value", .type = core::DataTypeId{"uint4"}, .ordinal = 0U}},
        .return_type = core::DataTypeId{"uint4"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const core::StorageLocation input{"register", 8U, 4U};
    const core::StorageLocation mixed{"unique", 0x2000U, 4U};
    const core::StorageLocation masked{"unique", 0x2004U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-callback-mask-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_xor, mixed, {input, core::StorageLocation{"const", 0xffa5a5a5U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::int_and, masked, {mixed, core::StorageLocation{"const", 0xffffffU, 4U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"register", 0U, 4U}, {masked}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_callback_mask(uint4)->uint4-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an analyzed binary64 target whose positional arguments and return value use Windows x64 XMM storage.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported floating-point symbol RVA resolved from the fixture image.
/// @return A returning Windows x64 double target with XMM0/XMM1 arguments and an XMM0 result.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_float_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                  std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-add-float"}, entry};
    function.name = "snapshot_add_float";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "left",
                                        .type = core::DataTypeId{"f64"},
                                        .storage = {core::StorageLocation{"register", 0x1200U, 8U}},
                                        .ordinal = 0U},
                core::FunctionParameter{.name = "right",
                                        .type = core::DataTypeId{"f64"},
                                        .storage = {core::StorageLocation{"register", 0x1210U, 8U}},
                                        .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"f64"},
        .return_storage = {core::StorageLocation{"register", 0x1200U, 8U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-add-float-return"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::float_mult, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::float_add, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    const auto double_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::floating_point, 8U, false};
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_add_float(f64,f64)->f64-v1",
        .parameter_types = {double_type, double_type},
        .return_type = double_type,
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose array element address is derived from a captured unsigned index parameter.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported indexed-target RVA resolved from the fixture image.
/// @return A Windows x64 pointer target with affine index-times-four p-code and one scalar output element.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_indexed_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                    std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-indexed-increment"}, entry};
    function.name = "snapshot_indexed_increment";
    function.signature = core::FunctionSignature{
        .parameters =
            {
                core::FunctionParameter{.name = "values",
                                        .type = core::DataTypeId{"u32*"},
                                        .storage = {core::StorageLocation{"register", 8U, 8U}},
                                        .ordinal = 0U},
                core::FunctionParameter{.name = "index",
                                        .type = core::DataTypeId{"u32"},
                                        .storage = {core::StorageLocation{"register", 16U, 4U}},
                                        .ordinal = 1U},
            },
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation values_register{"register", 8U, 8U};
    const core::StorageLocation index_register{"register", 16U, 4U};
    const core::StorageLocation scaled_index{"unique", 0x2000U, 8U};
    const core::StorageLocation element_address{"unique", 0x2008U, 8U};
    const core::StorageLocation old_value{"unique", 0x2010U, 4U};
    const core::StorageLocation new_value{"unique", 0x2014U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-indexed-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::int_mult, scaled_index, {index_register, core::StorageLocation{"const", 4U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::int_add, element_address, {values_register, scaled_index}},
        core::PcodeOp{core::PcodeOpcode::load, old_value, {element_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add, new_value, {old_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {element_address, new_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_indexed_increment(u32*,u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_fingerprint = "u32",
                            },
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a scalar target whose direct self-call must remain target logic instead of a recorded mock.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported recursive symbol RVA resolved from the fixture image.
/// @return A returning Windows x64 scalar target with one analyzed self-recursive callsite.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_recursive_scalar_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                             std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-recursive-sum"}, entry};
    function.name = "snapshot_recursive_sum";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 8U, 4U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction recursive_call;
    recursive_call.key = {core::EntityId{"snapshot-recursive-sum-call"}, entry};
    recursive_call.length = 5U;
    recursive_call.architecture = "x86:LE:64:default";
    recursive_call.provenance = "sleigh-fixture-contract";
    recursive_call.pcode.instruction = entry;
    recursive_call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", relative_entry, 8U}}},
    };
    recursive_call.flow.kind = core::FlowKind::call;
    recursive_call.flow.target = entry;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-recursive-sum-return"},
                              core::Address{core::AddressSpaceId{"ram"}, relative_entry + 5U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "sleigh-fixture-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    const auto parameter_type =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    const auto return_type = parameter_type;
    return core::contracts::TraceTestSnapshotTarget{
        .function = function,
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_recursive_sum(u32)->u32-v1",
        .parameter_types = {parameter_type},
        .return_type = return_type,
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), relative_entry},
            .signature = *function.signature,
            .parameter_types = {parameter_type},
            .return_type = return_type,
        }},
        .instructions = {std::move(recursive_call), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an array target whose two observed branches touch distinct four-byte elements and return their new value.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported branch-target RVA resolved from the fixture image.
/// @return A Windows x64 target with explicit path-specific Low p-code loads, stores, and return boundaries.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_branch_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                   std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-branch-update"}, entry};
    function.name = "snapshot_branch_update";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "values",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "selector",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 16U, 4U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation values_register{"register", 8U, 8U};
    const core::StorageLocation selector_register{"register", 16U, 4U};
    const core::StorageLocation eax_register{"register", 0U, 4U};
    const core::StorageLocation test_value{"unique", 0x3000U, 4U};
    const core::StorageLocation is_zero{"unique", 0x3004U, 1U};
    const core::StorageLocation is_nonzero{"unique", 0x3005U, 1U};
    const core::StorageLocation second_element_address{"unique", 0x3008U, 8U};
    std::vector<core::Instruction> instructions;
    instructions.reserve(10U);
    const auto add_instruction = [&](std::string name, std::uint64_t displacement, std::uint32_t length,
                                     std::vector<core::PcodeOp> operations, core::FlowKind flow_kind, bool terminal,
                                     bool has_fallthrough, std::optional<core::Address> target_address = std::nullopt) {
        const core::Address address{entry.space, entry.offset + displacement};
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(name)}, address};
        instruction.length = length;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "compiled-branch-fixture-low-pcode-contract";
        instruction.pcode.instruction = address;
        instruction.pcode.operations = std::move(operations);
        instruction.flow.kind = flow_kind;
        instruction.flow.target = std::move(target_address);
        instruction.flow.terminal = terminal;
        instruction.flow.has_fallthrough = has_fallthrough;
        instructions.push_back(std::move(instruction));
    };

    // The first instruction derives the zero flag from TEST; the next instruction branches on its inverse.
    add_instruction(
        "snapshot-branch-test", 0U, 2U,
        {core::PcodeOp{core::PcodeOpcode::int_and, test_value, {selector_register, selector_register}},
         core::PcodeOp{core::PcodeOpcode::int_equal, is_zero, {test_value, core::StorageLocation{"const", 0U, 4U}}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-jne", 2U, 2U,
                    {core::PcodeOp{core::PcodeOpcode::bool_negate, is_nonzero, {is_zero}},
                     core::PcodeOp{core::PcodeOpcode::cbranch,
                                   std::nullopt,
                                   {core::StorageLocation{"const", entry.offset + 0x0cU, 8U}, is_nonzero}}},
                    core::FlowKind::conditional_branch, false, true, core::Address{entry.space, entry.offset + 0x0cU});
    add_instruction(
        "snapshot-branch-zero-load", 4U, 2U,
        {core::PcodeOp{core::PcodeOpcode::load, eax_register, {values_register}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-zero-add", 6U, 3U,
                    {core::PcodeOp{core::PcodeOpcode::int_add,
                                   eax_register,
                                   {eax_register, core::StorageLocation{"const", 2U, 4U}}}},
                    core::FlowKind::none, false, true);
    add_instruction(
        "snapshot-branch-zero-store", 9U, 2U,
        {core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {values_register, eax_register}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-zero-return", 0x0bU, 1U,
                    {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}}, core::FlowKind::return_op, true,
                    false);
    add_instruction(
        "snapshot-branch-one-load", 0x0cU, 3U,
        {core::PcodeOp{core::PcodeOpcode::int_add,
                       second_element_address,
                       {values_register, core::StorageLocation{"const", 4U, 8U}}},
         core::PcodeOp{core::PcodeOpcode::load, eax_register, {second_element_address}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-one-add", 0x0fU, 3U,
                    {core::PcodeOp{core::PcodeOpcode::int_add,
                                   eax_register,
                                   {eax_register, core::StorageLocation{"const", 3U, 4U}}}},
                    core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-one-store", 0x12U, 3U,
                    {core::PcodeOp{core::PcodeOpcode::int_add,
                                   second_element_address,
                                   {values_register, core::StorageLocation{"const", 4U, 8U}}},
                     core::PcodeOp{core::PcodeOpcode::store,
                                   std::nullopt,
                                   {second_element_address, eax_register},
                                   core::AddressSpaceId{"ram"}}},
                    core::FlowKind::none, false, true);
    add_instruction("snapshot-branch-one-return", 0x15U, 1U,
                    {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}}, core::FlowKind::return_op, true,
                    false);

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_branch_update(u32*,u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_fingerprint = "u32",
                            },
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = std::move(instructions),
        .snapshot_directory = output_directory,
    };
}

/// Builds a direct six-argument caller so TTD must capture stack positions for both target and mock ABIs.
/// @param executable Fixture image that exports the caller and its separately compiled helper.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param caller_entry Exported caller RVA resolved from the fixture image.
/// @param callee_entry Exported six-argument helper RVA resolved from the fixture image.
/// @return An analyzed direct-call target with four register arguments, two stack arguments, and one ordered mock.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_six_argument_call_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t caller_entry, std::uint64_t callee_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const core::Address callee_address{entry.space, callee_entry};
    const auto make_parameters = [] {
        static constexpr std::array<std::uint32_t, 6U> widths{4U, 8U, 4U, 4U, 4U, 8U};
        static constexpr std::array<bool, 6U> floating{false, true, false, true, false, true};
        static constexpr std::array<std::uint64_t, 4U> integer_registers{8U, 16U, 128U, 136U};
        static constexpr std::array<std::uint64_t, 4U> floating_registers{0x1200U, 0x1210U, 0x1220U, 0x1230U};
        std::vector<core::FunctionParameter> parameters;
        parameters.reserve(6U);
        for (std::size_t ordinal = 0U; ordinal < 6U; ++ordinal) {
            const bool stack_slot = ordinal >= integer_registers.size();
            const auto type_name = widths[ordinal] == 8U && floating[ordinal] ? "f64"
                                   : floating[ordinal]                        ? "f32"
                                                                              : "u32";
            const auto location = stack_slot
                                      ? core::StorageLocation{"stack", 0x20U + (ordinal - 4U) * 8U, widths[ordinal]}
                                      : core::StorageLocation{"register",
                                                              floating[ordinal] ? floating_registers[ordinal]
                                                                                : integer_registers[ordinal],
                                                              widths[ordinal]};
            parameters.push_back(core::FunctionParameter{.name = std::format("arg{}", ordinal),
                                                         .type = core::DataTypeId{type_name},
                                                         .storage = {location},
                                                         .ordinal = static_cast<std::uint32_t>(ordinal)});
        }
        return parameters;
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-calls-six-external"}, entry};
    function.name = "snapshot_calls_six_external";
    function.signature = core::FunctionSignature{
        .parameters = make_parameters(),
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::FunctionSignature callee_signature{
        .parameters = make_parameters(),
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const std::vector<core::contracts::TraceTestSnapshotAbiType> mixed_types{
        {core::DataTypeKind::unsigned_integer, 4U, false}, {core::DataTypeKind::floating_point, 8U, false},
        {core::DataTypeKind::unsigned_integer, 4U, false}, {core::DataTypeKind::floating_point, 4U, false},
        {core::DataTypeKind::unsigned_integer, 4U, false}, {core::DataTypeKind::floating_point, 8U, false},
    };
    const auto integer_type =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    core::Instruction call;
    call.key = {core::EntityId{"snapshot-calls-six-external-call"}, core::Address{entry.space, entry.offset + 0x18U}};
    call.length = 5U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "compiled-mixed-six-argument-fixture-low-pcode-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", callee_entry, 8U}}},
    };
    call.flow.kind = core::FlowKind::call;
    call.flow.target = callee_address;
    call.flow.has_fallthrough = true;

    core::Instruction increment;
    increment.key = {core::EntityId{"snapshot-calls-six-external-increment"},
                     core::Address{entry.space, entry.offset + 0x1dU}};
    increment.length = 2U;
    increment.architecture = "x86:LE:64:default";
    increment.provenance = "compiled-mixed-six-argument-fixture-low-pcode-contract";
    increment.pcode.instruction = increment.key.address;
    increment.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0U, 4U},
                      {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 1U, 4U}}},
    };
    increment.flow.has_fallthrough = true;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-calls-six-external-return"},
                              core::Address{entry.space, entry.offset + 0x23U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "compiled-mixed-six-argument-fixture-low-pcode-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_calls_six_external(u32,f64,u32,f32,u32,f64)->u32-v1",
        .parameter_types = mixed_types,
        .return_type = integer_type,
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_entry},
            .signature = std::move(callee_signature),
            .parameter_types = mixed_types,
            .return_type = integer_type,
        }},
        .instructions = {std::move(call), std::move(increment), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
    return target;
}

/// Describes one compiled eight-scalar call so TTD verifies four register and four stack positions on both sides.
/// @param executable Fixture image used for the caller and mock identities.
/// @param output_directory Destination for the generated invocation snapshot.
/// @param caller_entry Exported caller RVA whose compiled body forwards all eight arguments.
/// @param callee_entry Exported callee RVA observed at its direct mock return boundary.
/// @return A target and one mock call with positional u32 arguments and a caller result one greater than the mock.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_eight_argument_call_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                                std::uint64_t caller_entry, std::uint64_t callee_entry) {
    namespace core = recode::core;
    using SnapshotAbiType = core::contracts::TraceTestSnapshotAbiType;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const core::Address callee_address{entry.space, callee_entry};
    const auto integer_type = SnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    const auto make_parameters = [] {
        static constexpr std::array<std::uint64_t, 4U> integer_registers{8U, 16U, 128U, 136U};
        std::vector<core::FunctionParameter> parameters;
        parameters.reserve(8U);
        for (std::size_t ordinal = 0U; ordinal < 8U; ++ordinal) {
            const bool stack_slot = ordinal >= integer_registers.size();
            const auto location = stack_slot ? core::StorageLocation{"stack", 0x20U + (ordinal - 4U) * 8U, 4U}
                                             : core::StorageLocation{"register", integer_registers[ordinal], 4U};
            parameters.push_back(core::FunctionParameter{.name = std::format("arg{}", ordinal),
                                                         .type = core::DataTypeId{"u32"},
                                                         .storage = {location},
                                                         .ordinal = static_cast<std::uint32_t>(ordinal)});
        }
        return parameters;
    };
    core::FunctionSignature signature{
        .parameters = make_parameters(),
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    core::Instruction call;
    call.key = {core::EntityId{"snapshot-calls-eight-external-call"}, core::Address{entry.space, entry.offset + 0x2aU}};
    call.length = 5U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "compiled-eight-position-scalar-fixture-low-pcode-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", callee_entry, 8U}}},
    };
    call.flow.kind = core::FlowKind::call;
    call.flow.target = callee_address;
    call.flow.has_fallthrough = true;

    core::Instruction increment;
    increment.key = {core::EntityId{"snapshot-calls-eight-external-increment"},
                     core::Address{entry.space, entry.offset + 0x2fU}};
    increment.length = 2U;
    increment.architecture = "x86:LE:64:default";
    increment.provenance = "compiled-eight-position-scalar-fixture-low-pcode-contract";
    increment.pcode.instruction = increment.key.address;
    increment.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0U, 4U},
                      {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 1U, 4U}}},
    };
    increment.flow.has_fallthrough = true;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-calls-eight-external-return"},
                              core::Address{entry.space, entry.offset + 0x35U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "compiled-eight-position-scalar-fixture-low-pcode-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function =
            core::FunctionSnapshot{
                .key = {core::EntityId{"snapshot-calls-eight-external"}, entry},
                .name = "snapshot_calls_eight_external",
                .signature = std::move(signature),
            },
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_calls_eight_external(u32,u32,u32,u32,u32,u32,u32,u32)->u32-v1",
        .parameter_types = std::vector<SnapshotAbiType>(8U, integer_type),
        .return_type = integer_type,
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_entry},
            .signature =
                core::FunctionSignature{
                    .parameters = make_parameters(),
                    .return_type = core::DataTypeId{"u32"},
                    .return_storage = {core::StorageLocation{"register", 0U, 4U}},
                    .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
                },
            .parameter_types = std::vector<SnapshotAbiType>(8U, integer_type),
            .return_type = integer_type,
        }},
        .instructions = {std::move(call), std::move(increment), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Describes one concrete indirect CALL whose destination varies between recorded invocations.
/// @param executable Fixture image used to form normalized caller and callback identities.
/// @param output_directory Destination for the two invocation-specific snapshot files.
/// @param caller_entry Exported indirect-dispatch function entry observed by TTD.
/// @param mask_entry RVA of the first scalar callback selected by the caller.
/// @param bias_entry RVA of the second scalar callback selected by the caller.
/// @return A two-argument scalar target with one CALLIND site and two same-image ABI candidates.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_indirect_dispatch_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t caller_entry, std::uint64_t mask_entry, std::uint64_t bias_entry) {
    namespace core = recode::core;
    using SnapshotAbiType = core::contracts::TraceTestSnapshotAbiType;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const auto integer_type = SnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    const auto make_callee = [&](std::uint64_t callee_entry) {
        core::FunctionSignature signature{
            .parameters = {core::FunctionParameter{.name = "value",
                                                   .type = core::DataTypeId{"u32"},
                                                   .storage = {core::StorageLocation{"register", 8U, 4U}},
                                                   .ordinal = 0U}},
            .return_type = core::DataTypeId{"u32"},
            .return_storage = {core::StorageLocation{"register", 0U, 4U}},
            .calling_convention = core::CallingConvention{"windows-x64", {}},
        };
        return core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_entry},
            .signature = std::move(signature),
            .parameter_types = {integer_type},
            .return_type = integer_type,
        };
    };

    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-indirect-dispatch"}, entry};
    function.name = "snapshot_indirect_dispatch";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 8U, 4U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "selector",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 16U, 4U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };

    const core::StorageLocation callback_register{"register", 0U, 8U};
    core::Instruction call;
    call.key = {core::EntityId{"snapshot-indirect-dispatch-call"}, core::Address{entry.space, entry.offset + 0x22U}};
    call.length = 2U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "compiled-indirect-dispatch-low-pcode-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {callback_register}}};
    call.flow.kind = core::FlowKind::indirect_call;
    call.flow.indirect_target = callback_register;
    call.flow.has_fallthrough = true;

    core::Instruction increment;
    increment.key = {core::EntityId{"snapshot-indirect-dispatch-increment"},
                     core::Address{entry.space, entry.offset + 0x24U}};
    increment.length = 2U;
    increment.architecture = "x86:LE:64:default";
    increment.provenance = "compiled-indirect-dispatch-low-pcode-contract";
    increment.pcode.instruction = increment.key.address;
    increment.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0U, 4U},
                      {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 1U, 4U}}}};
    increment.flow.has_fallthrough = true;

    core::Instruction restore_stack;
    restore_stack.key = {core::EntityId{"snapshot-indirect-dispatch-restore-stack"},
                         core::Address{entry.space, entry.offset + 0x26U}};
    restore_stack.length = 4U;
    restore_stack.architecture = "x86:LE:64:default";
    restore_stack.provenance = "compiled-indirect-dispatch-low-pcode-contract";
    restore_stack.pcode.instruction = restore_stack.key.address;
    restore_stack.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0x20U, 8U},
                      {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"const", 0x28U, 8U}}}};
    restore_stack.flow.has_fallthrough = true;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-indirect-dispatch-return"},
                              core::Address{entry.space, entry.offset + 0x2aU}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "compiled-indirect-dispatch-low-pcode-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_indirect_dispatch(u32,u32)->u32-v1",
        .parameter_types = {integer_type, integer_type},
        .return_type = integer_type,
        .call_targets = {make_callee(mask_entry), make_callee(bias_entry)},
        .instructions = {std::move(call), std::move(increment), std::move(restore_stack),
                         std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a concrete virtual-dispatch target whose vtable load is metadata and whose post-call field read is
/// observable.
/// @param executable Fixture image used to derive the module basename for target and override identities.
/// @param output_directory Isolated directory for one snapshot per concrete dynamic override.
/// @param caller_entry Exported wrapper entry that uses the virtual result and then reads receiver state.
/// @param player_entry Exported MSVC symbol RVA for the Player override.
/// @param npc_entry Exported MSVC symbol RVA for the NPC override.
/// @return A pointer-and-scalar target with one CALLIND site and two concrete, ABI-compatible method candidates.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_virtual_dispatch_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                             std::uint64_t caller_entry, std::uint64_t player_entry, std::uint64_t npc_entry) {
    namespace core = recode::core;
    using AbiType = core::contracts::TraceTestSnapshotAbiType;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const auto pointer_type = AbiType{.kind = core::DataTypeKind::pointer,
                                      .size = 8U,
                                      .pointee_kind = core::DataTypeKind::structure,
                                      .pointee_size = 12U,
                                      .pointee_alignment = 8U,
                                      .pointee_fingerprint = "snapshot.virtual.entity"};
    const auto integer_type = AbiType{core::DataTypeKind::unsigned_integer, 4U, false};
    // Both overrides expose `this` as positional argument zero so their ABI can share this virtual CALLIND site.
    const auto make_override = [&](std::uint64_t relative_entry) {
        core::FunctionSignature signature{
            .parameters = {core::FunctionParameter{.name = "this",
                                                   .type = core::DataTypeId{"snapshot.virtual.entity*"},
                                                   .storage = {core::StorageLocation{"register", 8U, 8U}},
                                                   .ordinal = 0U},
                           core::FunctionParameter{.name = "value",
                                                   .type = core::DataTypeId{"u32"},
                                                   .storage = {core::StorageLocation{"register", 16U, 4U}},
                                                   .ordinal = 1U}},
            .return_type = core::DataTypeId{"u32"},
            .return_storage = {core::StorageLocation{"register", 0U, 4U}},
            .calling_convention = core::CallingConvention{"windows-x64", {}},
        };
        return core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), relative_entry},
            .signature = std::move(signature),
            .parameter_types = {pointer_type, integer_type},
            .return_type = integer_type,
        };
    };

    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-virtual-dispatch"}, entry};
    function.name = "snapshot_virtual_dispatch";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "entity",
                                               .type = core::DataTypeId{"snapshot.virtual.entity*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 16U, 4U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };

    const core::StorageLocation receiver{"register", 8U, 8U};
    const core::StorageLocation accumulator{"register", 0U, 8U};
    const core::StorageLocation saved_receiver{"register", 0x18U, 8U};
    const core::StorageLocation dispatch_target{"unique", 0x3000U, 8U};
    const core::StorageLocation field_address{"unique", 0x3010U, 8U};
    const core::StorageLocation field_value{"unique", 0x3020U, 4U};

    core::Instruction load_vtable;
    load_vtable.key = {core::EntityId{"snapshot-virtual-load-vtable"}, core::Address{entry.space, entry.offset + 6U}};
    load_vtable.length = 3U;
    load_vtable.architecture = "x86:LE:64:default";
    load_vtable.provenance = "compiled-msvc-virtual-dispatch-low-pcode-contract";
    load_vtable.pcode.instruction = load_vtable.key.address;
    load_vtable.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, accumulator, {receiver}, core::AddressSpaceId{"ram"}}};
    load_vtable.flow.has_fallthrough = true;

    core::Instruction save_receiver;
    save_receiver.key = {core::EntityId{"snapshot-virtual-save-receiver"},
                         core::Address{entry.space, entry.offset + 9U}};
    save_receiver.length = 3U;
    save_receiver.architecture = "x86:LE:64:default";
    save_receiver.provenance = "compiled-msvc-virtual-dispatch-low-pcode-contract";
    save_receiver.pcode.instruction = save_receiver.key.address;
    save_receiver.pcode.operations = {core::PcodeOp{core::PcodeOpcode::copy, saved_receiver, {receiver}}};
    save_receiver.flow.has_fallthrough = true;

    core::Instruction virtual_call;
    virtual_call.key = {core::EntityId{"snapshot-virtual-call"}, core::Address{entry.space, entry.offset + 0xCU}};
    virtual_call.length = 2U;
    virtual_call.architecture = "x86:LE:64:default";
    virtual_call.provenance = "compiled-msvc-virtual-dispatch-low-pcode-contract";
    virtual_call.pcode.instruction = virtual_call.key.address;
    virtual_call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, dispatch_target, {accumulator}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {dispatch_target}},
    };
    virtual_call.flow.kind = core::FlowKind::indirect_call;
    virtual_call.flow.indirect_target = dispatch_target;
    virtual_call.flow.has_fallthrough = true;

    core::Instruction use_method_and_state;
    use_method_and_state.key = {core::EntityId{"snapshot-virtual-use-result-and-state"},
                                core::Address{entry.space, entry.offset + 0xEU}};
    use_method_and_state.length = 3U;
    use_method_and_state.architecture = "x86:LE:64:default";
    use_method_and_state.provenance = "compiled-msvc-virtual-dispatch-low-pcode-contract";
    use_method_and_state.pcode.instruction = use_method_and_state.key.address;
    use_method_and_state.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::int_add, field_address, {saved_receiver, core::StorageLocation{"const", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::load, field_value, {field_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0U, 4U},
                      {core::StorageLocation{"register", 0U, 4U}, field_value}},
    };
    use_method_and_state.flow.has_fallthrough = true;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-virtual-return"},
                              core::Address{entry.space, entry.offset + 0x16U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "compiled-msvc-virtual-dispatch-low-pcode-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_virtual_dispatch(entity*,u32)->u32-v1",
        .parameter_types = {pointer_type, integer_type},
        .return_type = integer_type,
        .call_targets = {make_override(player_entry), make_override(npc_entry)},
        .instructions = {std::move(load_vtable), std::move(save_receiver), std::move(virtual_call),
                         std::move(use_method_and_state), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a p-code contract for a compiled target whose sole pointer root arrives in stack argument slot five.
/// @param executable Fixture image used to derive the stable module basename.
/// @param output_directory Generated snapshot destination owned by the extraction test.
/// @param relative_entry Exported function RVA used to delimit its actual TTD invocation.
/// @return A five-argument pointer target whose p-code loads its pointer from entry RSP+0x28 before mutation.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_fifth_pointer_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                          std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSignature signature;
    for (std::size_t ordinal = 0U; ordinal < 4U; ++ordinal) {
        signature.parameters.push_back(
            core::FunctionParameter{.name = std::format("scalar{}", ordinal),
                                    .type = core::DataTypeId{"u32"},
                                    .storage = {core::StorageLocation{
                                        "register", std::array<std::uint64_t, 4U>{8U, 16U, 128U, 136U}[ordinal], 4U}},
                                    .ordinal = static_cast<std::uint32_t>(ordinal)});
    }
    signature.parameters.push_back(core::FunctionParameter{.name = "value",
                                                           .type = core::DataTypeId{"u32*"},
                                                           .storage = {core::StorageLocation{"stack", 0x28U, 8U}},
                                                           .ordinal = 4U});
    signature.return_type = core::DataTypeId{"u32"};
    signature.return_storage = {core::StorageLocation{"register", 0U, 4U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", {}};

    const core::StorageLocation stack_argument_address{"unique", 0x3000U, 8U};
    const core::StorageLocation pointer_value{"register", 0U, 8U};
    const core::StorageLocation field_value{"register", 8U, 4U};
    core::Instruction body;
    body.key = {core::EntityId{"snapshot-increment-fifth-pointer-body"}, entry};
    body.length = 5U;
    body.architecture = "x86:LE:64:default";
    body.provenance = "compiled-fifth-pointer-target-low-pcode-contract";
    body.pcode.instruction = entry;
    body.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      stack_argument_address,
                      {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"const", 0x28U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::load, pointer_value, {stack_argument_address}, core::AddressSpaceId{"ram"}},
    };
    body.flow.has_fallthrough = true;

    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-increment-fifth-pointer-return"},
                              core::Address{entry.space, entry.offset + 0x0dU}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "compiled-fifth-pointer-target-low-pcode-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    const core::contracts::TraceTestSnapshotAbiType integer_type{core::DataTypeKind::unsigned_integer, 4U, false};
    const core::contracts::TraceTestSnapshotAbiType pointer_type{
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .pointee_kind = core::DataTypeKind::unsigned_integer,
        .pointee_size = 4U,
        .pointee_fingerprint = "u32",
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-increment-fifth-pointer"}, entry};
    function.name = "snapshot_increment_fifth_pointer";
    function.signature = std::move(signature);
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_increment_fifth_pointer(u32,u32,u32,u32,u32*)->u32-v1",
        .parameter_types = {integer_type, integer_type, integer_type, integer_type, pointer_type},
        .return_type = integer_type,
        .instructions = {std::move(body), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Describes a caller whose fifth pointer is spilled to the outgoing mock stack slot and read after return.
/// @param executable Fixture image used to normalize caller and callee identities.
/// @param output_directory Destination for this invocation's portable snapshot.
/// @param caller_entry RVA of the function that writes, mocks, and reads one pointed-to scalar.
/// @param callee_entry RVA of the external helper receiving the same pointer in stack argument five.
/// @return A memory target with one direct mock and stack-relative p-code proving the pointer alias.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_fifth_pointer_effect_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                                 std::uint64_t caller_entry, std::uint64_t callee_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const core::Address callee_address{entry.space, callee_entry};
    const std::array<std::uint64_t, 4U> register_offsets{8U, 16U, 128U, 136U};
    const auto make_parameters = [&] {
        std::vector<core::FunctionParameter> parameters;
        for (std::size_t ordinal = 0U; ordinal < register_offsets.size(); ++ordinal)
            parameters.push_back(
                core::FunctionParameter{.name = std::format("scalar{}", ordinal),
                                        .type = core::DataTypeId{"u32"},
                                        .storage = {core::StorageLocation{"register", register_offsets[ordinal], 4U}},
                                        .ordinal = static_cast<std::uint32_t>(ordinal)});
        parameters.push_back(core::FunctionParameter{.name = "value",
                                                     .type = core::DataTypeId{"u32*"},
                                                     .storage = {core::StorageLocation{"stack", 0x28U, 8U}},
                                                     .ordinal = 4U});
        return parameters;
    };
    const core::contracts::TraceTestSnapshotAbiType integer_type{core::DataTypeKind::unsigned_integer, 4U, false};
    const core::contracts::TraceTestSnapshotAbiType pointer_type{.kind = core::DataTypeKind::pointer,
                                                                 .size = 8U,
                                                                 .pointee_kind = core::DataTypeKind::unsigned_integer,
                                                                 .pointee_size = 4U,
                                                                 .pointee_fingerprint = "u32"};
    const std::vector<core::contracts::TraceTestSnapshotAbiType> parameter_types{
        integer_type, integer_type, integer_type, integer_type, pointer_type};
    const core::StorageLocation rsp{"register", 0x20U, 8U};
    const core::StorageLocation incoming_slot{"unique", 0x3100U, 8U};
    const core::StorageLocation pointer_value{"register", 0x18U, 8U};
    const core::StorageLocation outgoing_slot{"unique", 0x3108U, 8U};
    const auto make_instruction = [&](std::string id, std::uint64_t offset, std::uint32_t length,
                                      std::vector<core::PcodeOp> operations) {
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(id)}, core::Address{entry.space, entry.offset + offset}};
        instruction.length = length;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "compiled-fifth-pointer-effect-low-pcode-contract";
        instruction.pcode.instruction = instruction.key.address;
        instruction.pcode.operations = std::move(operations);
        instruction.flow.has_fallthrough = true;
        return instruction;
    };
    std::vector<core::Instruction> instructions;
    instructions.push_back(make_instruction(
        "snapshot-fifth-pointer-effect-push-rbx", 0U, 2U,
        {core::PcodeOp{core::PcodeOpcode::int_sub, rsp, {rsp, core::StorageLocation{"const", 8U, 8U}}}}));
    instructions.push_back(make_instruction(
        "snapshot-fifth-pointer-effect-entry-arg", 6U, 5U,
        {core::PcodeOp{core::PcodeOpcode::int_add, incoming_slot, {rsp, core::StorageLocation{"const", 0x60U, 8U}}},
         core::PcodeOp{core::PcodeOpcode::load, pointer_value, {incoming_slot}, core::AddressSpaceId{"ram"}}}));
    instructions.push_back(make_instruction(
        "snapshot-fifth-pointer-effect-outgoing-arg", 0x10U, 5U,
        {core::PcodeOp{core::PcodeOpcode::int_add, outgoing_slot, {rsp, core::StorageLocation{"const", 0x20U, 8U}}},
         core::PcodeOp{
             core::PcodeOpcode::store, std::nullopt, {outgoing_slot, pointer_value}, core::AddressSpaceId{"ram"}}}));
    instructions.push_back(make_instruction("snapshot-fifth-pointer-effect-caller-write", 0x19U, 6U,
                                            {core::PcodeOp{core::PcodeOpcode::store,
                                                           std::nullopt,
                                                           {pointer_value, core::StorageLocation{"const", 50U, 4U}},
                                                           core::AddressSpaceId{"ram"}}}));

    auto call = make_instruction(
        "snapshot-fifth-pointer-effect-call", 0x26U, 5U,
        {core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", callee_entry, 8U}}}});
    call.flow.kind = core::FlowKind::call;
    call.flow.target = callee_address;
    instructions.push_back(std::move(call));
    instructions.push_back(make_instruction("snapshot-fifth-pointer-effect-observe", 0x2bU, 2U,
                                            {core::PcodeOp{core::PcodeOpcode::load,
                                                           core::StorageLocation{"register", 0U, 4U},
                                                           {pointer_value},
                                                           core::AddressSpaceId{"ram"}}}));
    instructions.push_back(make_instruction(
        "snapshot-fifth-pointer-effect-restore-rsp", 0x2dU, 5U,
        {core::PcodeOp{core::PcodeOpcode::int_add, rsp, {rsp, core::StorageLocation{"const", 0x30U, 8U}}}}));
    instructions.push_back(make_instruction(
        "snapshot-fifth-pointer-effect-restore-rbx", 0x31U, 1U,
        {core::PcodeOp{core::PcodeOpcode::int_add, rsp, {rsp, core::StorageLocation{"const", 8U, 8U}}}}));
    auto return_instruction = make_instruction("snapshot-fifth-pointer-effect-return", 0x32U, 1U,
                                               {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}});
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;
    instructions.push_back(std::move(return_instruction));

    core::FunctionSignature target_signature{.parameters = make_parameters(),
                                             .return_type = core::DataTypeId{"u32"},
                                             .return_storage = {core::StorageLocation{"register", 0U, 4U}},
                                             .calling_convention = core::CallingConvention{"windows-x64", {}}};
    core::FunctionSignature callee_signature{.parameters = make_parameters(),
                                             .return_type = core::DataTypeId{"void"},
                                             .calling_convention = core::CallingConvention{"windows-x64", {}}};
    const core::contracts::TraceTestSnapshotCallTarget callee{
        .identity = {executable.filename().string(), callee_entry},
        .signature = std::move(callee_signature),
        .parameter_types = parameter_types,
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false}};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-observe-fifth-pointer-effect"}, entry};
    function.name = "snapshot_observe_fifth_pointer_effect";
    function.signature = std::move(target_signature);
    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_observe_fifth_pointer_effect(u32,u32,u32,u32,u32*)->u32-v1",
        .parameter_types = parameter_types,
        .return_type = integer_type,
        .call_targets = {callee},
        .instructions = std::move(instructions),
        .snapshot_directory = output_directory};
    add_fixture_instruction_coverage(target, 0x02U, {make_fixture_stack_adjustment(true, 0x30U)});
    return target;
}

/// Builds a branch-sensitive mock target whose selected path reads memory after a helper changes it.
/// @param executable Fixture image used for normalized caller and mock identities.
/// @param output_directory Destination for the two branch-specific snapshot files.
/// @param caller_entry Exported caller RVA containing the conditional mock path.
/// @param callee_entry Exported one-pointer helper RVA resolved by the TTD call callback.
/// @return A pointer target whose zero selector must reconstruct the helper's caller-visible scalar effect.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_branch_mock_effect_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                               std::uint64_t caller_entry, std::uint64_t callee_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, caller_entry};
    const core::Address callee_address{entry.space, callee_entry};
    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation selector_register{"register", 16U, 4U};
    const core::StorageLocation saved_pointer_register{"register", 24U, 8U};
    const core::StorageLocation branch_condition{"unique", 0x3700U, 1U};
    std::vector<core::Instruction> instructions;
    const auto append = [&](std::string name, std::uint64_t displacement, std::uint32_t length,
                            std::vector<core::PcodeOp> operations, core::FlowKind flow = core::FlowKind::none,
                            std::optional<core::Address> target = std::nullopt, bool terminal = false) {
        const core::Address address{entry.space, entry.offset + displacement};
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(name)}, address};
        instruction.length = length;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "compiled-branch-mock-effect-fixture-low-pcode-contract";
        instruction.pcode.instruction = address;
        instruction.pcode.operations = std::move(operations);
        instruction.flow.kind = flow;
        instruction.flow.target = std::move(target);
        instruction.flow.terminal = terminal;
        instruction.flow.has_fallthrough = !terminal;
        instructions.push_back(std::move(instruction));
    };

    // The fixture prologue saves RCX in RBX; the post-call load uses that stable copy after CALL clobbers RCX.
    append("branch-mock-save-pointer", 0x06U, 3U,
           {core::PcodeOp{core::PcodeOpcode::copy, saved_pointer_register, {pointer_register}}});
    append("branch-mock-test-selector", 0x09U, 2U,
           {core::PcodeOp{core::PcodeOpcode::int_not_equal,
                          branch_condition,
                          {selector_register, core::StorageLocation{"const", 0U, 4U}}}});
    append("branch-mock-skip-call", 0x0bU, 2U,
           {core::PcodeOp{core::PcodeOpcode::cbranch,
                          std::nullopt,
                          {core::StorageLocation{"const", entry.offset + 0x20U, 8U}, branch_condition}}},
           core::FlowKind::conditional_branch, core::Address{entry.space, entry.offset + 0x20U});
    append("branch-mock-target-store", 0x0dU, 6U,
           {core::PcodeOp{core::PcodeOpcode::store,
                          std::nullopt,
                          {pointer_register, core::StorageLocation{"const", 50U, 4U}},
                          core::AddressSpaceId{"ram"}}});
    auto call = core::Instruction{};
    call.key = {core::EntityId{"branch-mock-call"}, core::Address{entry.space, entry.offset + 0x13U}};
    call.length = 5U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "compiled-branch-mock-effect-fixture-low-pcode-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", callee_entry, 8U}}},
    };
    call.flow.kind = core::FlowKind::call;
    call.flow.target = callee_address;
    call.flow.has_fallthrough = true;
    instructions.push_back(std::move(call));
    append("branch-mock-observe-effect", 0x18U, 2U,
           {core::PcodeOp{core::PcodeOpcode::load,
                          core::StorageLocation{"register", 0U, 4U},
                          {saved_pointer_register},
                          core::AddressSpaceId{"ram"}}});
    append("branch-mock-taken-return", 0x1fU, 1U, {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}},
           core::FlowKind::return_op, std::nullopt, true);
    append("branch-mock-skipped-observe", 0x20U, 2U,
           {core::PcodeOp{core::PcodeOpcode::load,
                          core::StorageLocation{"register", 0U, 4U},
                          {pointer_register},
                          core::AddressSpaceId{"ram"}}});
    append("branch-mock-skipped-return", 0x27U, 1U, {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}},
           core::FlowKind::return_op, std::nullopt, true);

    const core::contracts::TraceTestSnapshotAbiType integer_type{core::DataTypeKind::unsigned_integer, 4U, false};
    const core::contracts::TraceTestSnapshotAbiType pointer_type{.kind = core::DataTypeKind::pointer,
                                                                 .size = 8U,
                                                                 .pointee_kind = core::DataTypeKind::unsigned_integer,
                                                                 .pointee_size = 4U,
                                                                 .pointee_fingerprint = "u32"};
    const auto target_signature = core::FunctionSignature{
        .parameters =
            {core::FunctionParameter{
                 .name = "value", .type = core::DataTypeId{"u32*"}, .storage = {pointer_register}, .ordinal = 0U},
             core::FunctionParameter{
                 .name = "selector", .type = core::DataTypeId{"u32"}, .storage = {selector_register}, .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    const auto callee_signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{
            .name = "value", .type = core::DataTypeId{"u32*"}, .storage = {pointer_register}, .ordinal = 0U}},
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-branch-mock-effect"}, entry};
    function.name = "snapshot_branch_mock_effect";
    function.signature = target_signature;
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), caller_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_branch_mock_effect(u32*,u32)->u32-v1",
        .parameter_types = {pointer_type, integer_type},
        .return_type = integer_type,
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_entry},
            .signature = callee_signature,
            .parameter_types = {pointer_type},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = std::move(instructions),
        .snapshot_directory = output_directory,
    };
}

/// Builds a volatile counter-loop target whose trace distinguishes no iterations from one or many memory updates.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported loop-target RVA resolved from the fixture image.
/// @return A Windows x64 pointer target with a conditional exit, repeated back edge, and final return-value load.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_loop_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                 std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-loop-increment"}, entry};
    function.name = "snapshot_loop_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "count",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 16U, 4U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation value_register{"register", 8U, 8U};
    const core::StorageLocation count_register{"register", 16U, 4U};
    const core::StorageLocation count_full_register{"register", 16U, 8U};
    const core::StorageLocation eax_register{"register", 0U, 4U};
    const core::StorageLocation test_value{"unique", 0x3100U, 4U};
    const core::StorageLocation count_is_zero{"unique", 0x3104U, 1U};
    const core::StorageLocation count_is_nonzero{"unique", 0x3105U, 1U};
    const core::StorageLocation alignment_nop_value{"unique", 0x3108U, 1U};
    std::vector<core::Instruction> instructions;
    instructions.reserve(10U);
    const auto add_instruction = [&](std::string name, std::uint64_t displacement, std::uint32_t length,
                                     std::vector<core::PcodeOp> operations, core::FlowKind flow_kind, bool terminal,
                                     bool has_fallthrough, std::optional<core::Address> target_address = std::nullopt) {
        const core::Address address{entry.space, entry.offset + displacement};
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(name)}, address};
        instruction.length = length;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "compiled-loop-fixture-low-pcode-contract";
        instruction.pcode.instruction = address;
        instruction.pcode.operations = std::move(operations);
        instruction.flow.kind = flow_kind;
        instruction.flow.target = std::move(target_address);
        instruction.flow.terminal = terminal;
        instruction.flow.has_fallthrough = has_fallthrough;
        instructions.push_back(std::move(instruction));
    };
    const auto alignment_noop = [&] {
        // MSVC aligns this hot loop with multi-byte NOPs; a private temporary copy keeps this hand-built test contract
        // nonempty without adding any pointer, memory, or return-state effect to the analyzed path.
        return core::PcodeOp{core::PcodeOpcode::copy, alignment_nop_value, {core::StorageLocation{"const", 0U, 1U}}};
    };

    add_instruction("snapshot-loop-test-entry", 0U, 2U,
                    {core::PcodeOp{core::PcodeOpcode::int_and, test_value, {count_register, count_register}},
                     core::PcodeOp{core::PcodeOpcode::int_equal,
                                   count_is_zero,
                                   {test_value, core::StorageLocation{"const", 0U, 4U}}}},
                    core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-zero-exit", 2U, 2U,
                    {core::PcodeOp{core::PcodeOpcode::cbranch,
                                   std::nullopt,
                                   {core::StorageLocation{"const", entry.offset + 0x1cU, 8U}, count_is_zero}}},
                    core::FlowKind::conditional_branch, false, true, core::Address{entry.space, entry.offset + 0x1cU});
    add_instruction("snapshot-loop-normalize-count", 4U, 2U,
                    {core::PcodeOp{core::PcodeOpcode::copy, count_full_register, {count_register}}},
                    core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-alignment-nop", 6U, 10U, {alignment_noop()}, core::FlowKind::none, false, true);
    add_instruction(
        "snapshot-loop-increment-load", 0x10U, 2U,
        {core::PcodeOp{core::PcodeOpcode::load, eax_register, {value_register}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-increment-value", 0x12U, 2U,
                    {core::PcodeOp{core::PcodeOpcode::int_add,
                                   eax_register,
                                   {eax_register, core::StorageLocation{"const", 1U, 4U}}}},
                    core::FlowKind::none, false, true);
    add_instruction(
        "snapshot-loop-increment-store", 0x14U, 2U,
        {core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {value_register, eax_register}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-decrement-count", 0x16U, 4U,
                    {core::PcodeOp{core::PcodeOpcode::int_sub,
                                   count_full_register,
                                   {count_full_register, core::StorageLocation{"const", 1U, 8U}}}},
                    core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-back-edge", 0x1aU, 2U,
                    {core::PcodeOp{core::PcodeOpcode::int_not_equal,
                                   count_is_nonzero,
                                   {count_full_register, core::StorageLocation{"const", 0U, 8U}}},
                     core::PcodeOp{core::PcodeOpcode::cbranch,
                                   std::nullopt,
                                   {core::StorageLocation{"const", entry.offset + 0x10U, 8U}, count_is_nonzero}}},
                    core::FlowKind::conditional_branch, false, true, core::Address{entry.space, entry.offset + 0x10U});
    add_instruction(
        "snapshot-loop-return-load", 0x1cU, 2U,
        {core::PcodeOp{core::PcodeOpcode::load, eax_register, {value_register}, core::AddressSpaceId{"ram"}}},
        core::FlowKind::none, false, true);
    add_instruction("snapshot-loop-return", 0x1eU, 1U, {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}},
                    core::FlowKind::return_op, true, false);

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_loop_increment(u32*,u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_fingerprint = "u32",
                            },
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = std::move(instructions),
        .snapshot_directory = output_directory,
    };
    return target;
}

/// Builds the fixed two-by-three nested-loop TTD case with a pointer loaded from a known root's fixed-offset field.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported nested-loop-target RVA resolved from the fixture image.
/// @return A Windows x64 nested-object target whose ordered p-code contract repeats the carried leaf access six times.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_nested_loop_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-nested-loop-increment"}, entry};
    function.name = "snapshot_nested_loop_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "state",
                                               .type = core::DataTypeId{"SnapshotPointerChaseState*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "outer_count",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 16U, 4U}},
                                               .ordinal = 1U},
                       core::FunctionParameter{.name = "inner_count",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 128U, 4U}},
                                               .ordinal = 2U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation original_pointer{"register", 8U, 8U};
    const core::StorageLocation node_pointer_address{"unique", 0x3230U, 8U};
    const core::StorageLocation node_pointer{"unique", 0x3238U, 8U};
    const core::StorageLocation copied_pointer{"unique", 0x3240U, 8U};
    const core::StorageLocation eax_register{"register", 0U, 4U};
    std::vector<core::PcodeOp> operations{
        core::PcodeOp{core::PcodeOpcode::ptrsub,
                      node_pointer_address,
                      {original_pointer, core::StorageLocation{"const", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::load, node_pointer, {node_pointer_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::copy, copied_pointer, {node_pointer}},
    };
    operations.reserve(3U + 3U * 6U + 2U);
    // This fixture always invokes the real target with two outer and three inner passes; mirror those six ordered
    // accesses so the proof carries the loaded pointer fact through repeated loop-body operations.
    for (std::uint64_t iteration = 0U; iteration < 6U; ++iteration) {
        const auto storage = 0x3250U + iteration * 8U;
        const core::StorageLocation input_value{"unique", storage, 4U};
        const core::StorageLocation incremented_value{"unique", storage + 4U, 4U};
        operations.push_back(
            core::PcodeOp{core::PcodeOpcode::load, input_value, {copied_pointer}, core::AddressSpaceId{"ram"}});
        operations.push_back(core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {input_value, core::StorageLocation{"const", 1U, 4U}}});
        operations.push_back(core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {copied_pointer, incremented_value}, core::AddressSpaceId{"ram"}});
    }
    operations.push_back(
        core::PcodeOp{core::PcodeOpcode::load, eax_register, {copied_pointer}, core::AddressSpaceId{"ram"}});
    operations.push_back(core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}});
    core::Instruction body;
    body.key = {core::EntityId{"snapshot-nested-loop-provenance-body"}, entry};
    body.length = 1U;
    body.architecture = "x86:LE:64:default";
    body.provenance = "real-ttd-pointer-chase-six-iteration-pcode-contract";
    body.pcode.instruction = entry;
    body.pcode.operations = std::move(operations);
    body.flow.kind = core::FlowKind::return_op;
    body.flow.terminal = true;
    body.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_nested_loop_increment(SnapshotPointerChaseState*,u32,u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::structure,
                                .pointee_size = 16U,
                                .pointee_alignment = 8U,
                                .pointee_fingerprint = "SnapshotPointerChaseState",
                            },
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
                            core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(body)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose linear Sleigh/p-code body reads, writes, and rereads one scalar pointer argument.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return An analyzed Windows x64 pointer-to-unsigned-scalar target with explicit LOAD/STORE p-code.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_pointer_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                    std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-increment"}, entry};
    function.name = "snapshot_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation loaded_value{"unique", 0x1000U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1004U, 4U};
    const core::StorageLocation final_value{"unique", 0x1008U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {loaded_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, incremented_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, final_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_increment(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an analyzed target whose scalar access follows one pointer field in an argument object.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return A Windows x64 target with one pointer-edge LOAD followed by a nested scalar read and write.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_nested_pointer_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                           std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-nested-increment"}, entry};
    function.name = "snapshot_nested_increment";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "state",
                                               .type = core::DataTypeId{"SnapshotNestedState*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U},
                       core::FunctionParameter{.name = "alias",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 16U, 8U}},
                                               .ordinal = 1U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation root_pointer{"register", 8U, 8U};
    const core::StorageLocation alias_pointer{"register", 16U, 8U};
    const core::StorageLocation nested_pointer{"unique", 0x1400U, 8U};
    const core::StorageLocation input_value{"unique", 0x1410U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1414U, 4U};
    const core::StorageLocation output_value{"unique", 0x1418U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-nested-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, nested_pointer, {root_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, input_value, {nested_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {input_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {nested_pointer, incremented_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, output_value, {alias_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_nested_increment(SnapshotNestedState*,u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::structure,
                                .pointee_size = 8U,
                                .pointee_alignment = 8U,
                                .pointee_fingerprint = "SnapshotNestedState",
                            },
                            core::contracts::TraceTestSnapshotAbiType{
                                .kind = core::DataTypeKind::pointer,
                                .size = 8U,
                                .pointee_kind = core::DataTypeKind::unsigned_integer,
                                .pointee_size = 4U,
                                .pointee_alignment = 4U,
                                .pointee_fingerprint = "u32",
                            }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds an eight-parameter memory target with null and aliased pointer roots in the real Windows x64 stack slots.
/// @param executable Fixture image used to form a stable module/RVA identity.
/// @param output_directory Destination for the extracted invocation JSON.
/// @param relative_entry Exported compiled fixture entry whose parameter five through eight are stack-passed.
/// @return A target whose sixth stack parameter aliases a register root and owns the nested path to two stack aliases.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_stack_pointer_graph_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                                std::uint64_t relative_entry) {
    namespace core = recode::core;
    using SnapshotAbiType = core::contracts::TraceTestSnapshotAbiType;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    const SnapshotAbiType integer_type{core::DataTypeKind::unsigned_integer, 4U, false};
    const SnapshotAbiType value_pointer_type{.kind = core::DataTypeKind::pointer,
                                             .size = 8U,
                                             .pointee_kind = core::DataTypeKind::unsigned_integer,
                                             .pointee_size = 4U,
                                             .pointee_alignment = 4U,
                                             .pointee_fingerprint = "u32"};
    const SnapshotAbiType state_pointer_type{.kind = core::DataTypeKind::pointer,
                                             .size = 8U,
                                             .pointee_kind = core::DataTypeKind::structure,
                                             .pointee_size = 8U,
                                             .pointee_alignment = 8U,
                                             .pointee_fingerprint = "SnapshotNestedState"};
    const std::array<std::uint64_t, 4U> register_offsets{8U, 16U, 128U, 136U};
    // Keep function metadata positional; replay separately interprets TTD's observed callee-entry stack shape.
    const auto make_parameters = [&] {
        std::vector<core::FunctionParameter> parameters;
        parameters.reserve(8U);
        for (std::size_t ordinal = 0U; ordinal < 8U; ++ordinal) {
            const auto type = ordinal == 2U || ordinal == 5U ? "SnapshotNestedState*" : ordinal >= 4U ? "u32*" : "u32";
            const auto location =
                ordinal < register_offsets.size()
                    ? core::StorageLocation{"register", register_offsets[ordinal], ordinal == 2U ? 8U : 4U}
                    : core::StorageLocation{"stack", 0x28U + (ordinal - 4U) * 8U, 8U};
            parameters.push_back(core::FunctionParameter{.name = std::format("arg{}", ordinal),
                                                         .type = core::DataTypeId{type},
                                                         .storage = {location},
                                                         .ordinal = static_cast<std::uint32_t>(ordinal)});
        }
        return parameters;
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-stack-pointer-graph"}, entry};
    function.name = "snapshot_stack_pointer_graph";
    function.signature = core::FunctionSignature{
        .parameters = make_parameters(),
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"windows-x64", {}},
    };

    const core::StorageLocation stack_pointer{"register", 0x20U, 8U};
    const core::StorageLocation stack_state_address{"unique", 0x31f0U, 8U};
    const core::StorageLocation stack_state_pointer{"unique", 0x31f8U, 8U};
    const core::StorageLocation nested_pointer{"unique", 0x3200U, 8U};
    const core::StorageLocation before_value{"unique", 0x3210U, 4U};
    const core::StorageLocation after_value{"unique", 0x3214U, 4U};
    const core::StorageLocation stack_alias_address{"unique", 0x3220U, 8U};
    const core::StorageLocation stack_alias_pointer{"unique", 0x3228U, 8U};
    const core::StorageLocation alias_value{"unique", 0x3230U, 4U};
    core::Instruction body;
    body.key = {core::EntityId{"snapshot-stack-pointer-graph-body"}, entry};
    body.length = 1U;
    body.architecture = "x86:LE:64:default";
    body.provenance = "compiled-eight-position-pointer-fixture-low-pcode-contract";
    body.pcode.instruction = entry;
    body.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_add,
                      stack_state_address,
                      {stack_pointer, core::StorageLocation{"const", 0x30U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::load, stack_state_pointer, {stack_state_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, nested_pointer, {stack_state_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, before_value, {nested_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add, after_value, {before_value, core::StorageLocation{"const", 1U, 4U}}},
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {nested_pointer, after_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add,
                      stack_alias_address,
                      {stack_pointer, core::StorageLocation{"const", 0x38U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::load, stack_alias_pointer, {stack_alias_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, alias_value, {stack_alias_pointer}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::int_add,
                      core::StorageLocation{"register", 0U, 4U},
                      {alias_value, core::StorageLocation{"register", 8U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    body.flow.kind = core::FlowKind::return_op;
    body.flow.terminal = true;
    body.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_stack_pointer_graph(u32,u32,SnapshotNestedState*,u32,u32*,"
                                 "SnapshotNestedState*,u32*,u32*)->u32-v1",
        .parameter_types = {integer_type, integer_type, state_pointer_type, integer_type, value_pointer_type,
                            state_pointer_type, value_pointer_type, value_pointer_type},
        .return_type = integer_type,
        .instructions = {std::move(body)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that returns its sole argument pointer unchanged.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return A Windows x64 pointer-return target whose result must normalize to the argument's object identity.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_pointer_return_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                           std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-return-pointer"}, entry};
    function.name = "snapshot_return_argument_pointer";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32*"},
        .return_storage = {core::StorageLocation{"register", 0U, 8U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation return_register{"register", 0U, 8U};
    const core::StorageLocation argument_register{"register", 8U, 8U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-return-pointer-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, return_register, {argument_register}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_return_argument_pointer(u32*)->u32*-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_alignment = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type =
            core::contracts::TraceTestSnapshotAbiType{
                .kind = core::DataTypeKind::pointer,
                .size = 8U,
                .pointee_kind = core::DataTypeKind::unsigned_integer,
                .pointee_size = 4U,
                .pointee_alignment = 4U,
                .pointee_fingerprint = "u32",
            },
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that overwrites its scalar pointer before reading it, which must produce output-only memory.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported symbol RVA resolved from the fixture image.
/// @return An analyzed Windows x64 pointer target whose memory value is locally defined before its first load.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_write_before_read_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-store-then-read"}, entry};
    function.name = "snapshot_store_then_read";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation stored_value{"const", 73U, 4U};
    const core::StorageLocation loaded_value{"unique", 0x1100U, 4U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-store-then-read-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, stored_value}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {pointer_register}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_store_then_read(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target whose only memory dependency is a direct image-global load and store.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported function RVA resolved from the fixture image.
/// @param global_relative_address Exported data RVA that must remain independent of ASLR.
/// @return An analyzed Windows x64 global target with explicit read-before-write and final-output p-code.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_global_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                   std::uint64_t relative_entry, std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-global-increment"}, entry};
    function.name = "snapshot_global_increment";
    function.signature = core::FunctionSignature{
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation global_storage{"ram", global_relative_address, 4U};
    const core::StorageLocation initial_value{"unique", 0x1200U, 4U};
    const core::StorageLocation incremented_value{"unique", 0x1204U, 4U};
    const core::StorageLocation parity_count{"unique", 0x120cU, 1U};
    const core::StorageLocation final_value{"unique", 0x1208U, 4U};
    const core::StorageLocation stack_pointer{"register", 0x20U, 8U};
    const core::StorageLocation return_address{"register", 0x288U, 8U};
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-global-increment-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        // Real x64 Sleigh output represents an absolute global read as COPY from a RAM varnode.
        core::PcodeOp{core::PcodeOpcode::copy, initial_value, {global_storage}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, incremented_value, {initial_value, core::StorageLocation{"const", 1U, 4U}}},
        // The real x64 trace emits this pure parity-flag helper; it must not make an otherwise replayable target fail.
        core::PcodeOp{core::PcodeOpcode::popcount, parity_count, {incremented_value}},
        // A direct RAM output varnode is the corresponding absolute global write.
        core::PcodeOp{core::PcodeOpcode::copy, global_storage, {incremented_value}},
        core::PcodeOp{core::PcodeOpcode::copy, final_value, {global_storage}},
        // The raw address-space selector and stack return load model SLEIGH's RET mechanics, not target state.
        core::PcodeOp{core::PcodeOpcode::load,
                      return_address,
                      {core::StorageLocation{"const", 0U, 8U}, stack_pointer},
                      core::AddressSpaceId{"ram"}},
        core::PcodeOp{
            core::PcodeOpcode::int_add, stack_pointer, {stack_pointer, core::StorageLocation{"const", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {return_address}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_global_increment()->u32-v1",
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Builds a target that observes a module global after a direct mock whose real body synchronizes another writer.
/// @param executable Fixture image whose exported functions and global supply stable module identities.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported concurrent-observer function RVA resolved from the fixture image.
/// @param helper_relative_entry Exported opaque helper RVA captured as the target's direct mock.
/// @param global_relative_address Exported global RVA whose concurrent mutation must be rejected.
/// @return A global-reading target whose invocation is intentionally non-hermetic in the recorded trace.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_concurrent_global_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                              std::uint64_t relative_entry, std::uint64_t helper_relative_entry,
                              std::uint64_t global_relative_address) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-observe-concurrent-global"}, entry};
    function.name = "snapshot_observe_concurrent_global";
    const core::FunctionSignature helper_signature{
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    function.signature = core::FunctionSignature{
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    core::Instruction helper_call;
    helper_call.key = {core::EntityId{"snapshot-observe-concurrent-helper"},
                       core::Address{entry.space, relative_entry + 4U}};
    helper_call.length = 5U;
    helper_call.architecture = "x86:LE:64:default";
    helper_call.provenance = "sleigh-fixture-contract";
    helper_call.pcode.instruction = helper_call.key.address;
    helper_call.pcode.operations = {core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
    helper_call.flow.kind = core::FlowKind::call;
    helper_call.flow.target = core::Address{core::AddressSpaceId{"ram"}, helper_relative_entry};
    helper_call.flow.has_fallthrough = true;

    const core::StorageLocation global_address{"const", global_relative_address, 8U};
    const core::StorageLocation loaded_value{"unique", 0x2200U, 4U};
    core::Instruction observe_global;
    observe_global.key = {core::EntityId{"snapshot-observe-concurrent-global-load"},
                          core::Address{core::AddressSpaceId{"ram"}, relative_entry + 9U}};
    observe_global.length = 6U;
    observe_global.architecture = "x86:LE:64:default";
    observe_global.provenance = "sleigh-fixture-contract";
    observe_global.pcode.instruction = observe_global.key.address;
    observe_global.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {global_address}, core::AddressSpaceId{"ram"}},
        core::PcodeOp{core::PcodeOpcode::copy, std::nullopt, {loaded_value}},
    };
    observe_global.flow.has_fallthrough = true;

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_observe_concurrent_global()->u32-v1",
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), helper_relative_entry},
            .signature = helper_signature,
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = {std::move(helper_call), std::move(observe_global)},
        .snapshot_directory = output_directory,
    };
    add_fixture_instruction_coverage(
        target, 0U, {make_fixture_stack_adjustment(true, 0x28U)});
    add_fixture_instruction_coverage(
        target, 0x0fU, {make_fixture_stack_adjustment(false, 0x28U)});
    add_fixture_instruction_coverage(target, 0x13U, {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}},
                                     core::FlowKind::return_op, true);
    return target;
}

/// Builds a target that locally initializes a pointee, passes it to one direct mock, then observes the mock overwrite.
/// @param executable Fixture image whose exported symbol supplies the stable module identity.
/// @param output_directory Generated test snapshot destination used by the extraction service.
/// @param relative_entry Exported caller function RVA resolved from the fixture image.
/// @param callee_relative_entry Exported helper RVA captured as the stable mock identity.
/// @return An analyzed caller whose mock effect must supersede its earlier local definition at the later load.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_call_effect_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t relative_entry, std::uint64_t callee_relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-observe-external-effect"}, entry};
    function.name = "snapshot_observe_external_effect";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    const core::StorageLocation saved_pointer{"unique", 0x1300U, 8U};
    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation local_value{"const", 50U, 4U};
    const core::StorageLocation loaded_value{"unique", 0x1308U, 4U};
    core::Instruction save_pointer;
    save_pointer.key = {core::EntityId{"snapshot-observe-effect-save"},
                        core::Address{entry.space, relative_entry + 6U}};
    save_pointer.length = 3U;
    save_pointer.architecture = "x86:LE:64:default";
    save_pointer.provenance = "sleigh-fixture-contract";
    save_pointer.pcode.instruction = save_pointer.key.address;
    save_pointer.pcode.operations = {core::PcodeOp{core::PcodeOpcode::copy, saved_pointer, {pointer_register}}};
    save_pointer.flow.kind = core::FlowKind::none;
    save_pointer.flow.has_fallthrough = true;

    core::Instruction initialize_value;
    initialize_value.key = {core::EntityId{"snapshot-observe-effect-initialize"},
                            core::Address{entry.space, relative_entry + 9U}};
    initialize_value.length = 6U;
    initialize_value.architecture = "x86:LE:64:default";
    initialize_value.provenance = "sleigh-fixture-contract";
    initialize_value.pcode.instruction = initialize_value.key.address;
    initialize_value.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::store, std::nullopt, {pointer_register, local_value},
                      core::AddressSpaceId{"ram"}},
    };
    initialize_value.flow.has_fallthrough = true;

    core::Instruction call;
    call.key = {core::EntityId{"snapshot-observe-effect-call"},
                core::Address{core::AddressSpaceId{"ram"}, relative_entry + 0x0fU}};
    call.length = 5U;
    call.architecture = "x86:LE:64:default";
    call.provenance = "sleigh-fixture-contract";
    call.pcode.instruction = call.key.address;
    call.pcode.operations = {core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
    call.flow.kind = core::FlowKind::call;
    call.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_relative_entry};
    call.flow.has_fallthrough = true;

    core::Instruction observe;
    observe.key = {core::EntityId{"snapshot-observe-effect-return"},
                   core::Address{core::AddressSpaceId{"ram"}, relative_entry + 0x14U}};
    observe.length = 2U;
    observe.architecture = "x86:LE:64:default";
    observe.provenance = "sleigh-fixture-contract";
    observe.pcode.instruction = observe.key.address;
    observe.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::load, loaded_value, {saved_pointer}, core::AddressSpaceId{"ram"}},
    };
    observe.flow.kind = core::FlowKind::none;
    observe.flow.has_fallthrough = true;

    core::contracts::TraceTestSnapshotTarget target{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_observe_external_effect(u32*)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
            .kind = core::DataTypeKind::pointer,
            .size = 8U,
            .pointee_kind = core::DataTypeKind::unsigned_integer,
            .pointee_size = 4U,
            .pointee_fingerprint = "u32",
        }},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_relative_entry},
            .signature = callee_signature,
            .parameter_types = {core::contracts::TraceTestSnapshotAbiType{
                .kind = core::DataTypeKind::pointer,
                .size = 8U,
                .pointee_kind = core::DataTypeKind::unsigned_integer,
                .pointee_size = 4U,
                .pointee_fingerprint = "u32",
            }},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        }},
        .instructions = {std::move(save_pointer), std::move(initialize_value), std::move(call), std::move(observe)},
        .snapshot_directory = output_directory,
    };
    add_fixture_instruction_coverage(target, 0U, {make_fixture_stack_adjustment(true, 8U)});
    add_fixture_instruction_coverage(target, 0x02U, {make_fixture_stack_adjustment(true, 0x20U)});
    add_fixture_instruction_coverage(target, 0x16U, {make_fixture_stack_adjustment(false, 0x20U)});
    add_fixture_instruction_coverage(target, 0x1aU, {make_fixture_stack_adjustment(false, 8U)});
    add_fixture_instruction_coverage(target, 0x1bU,
                                     {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}},
                                     core::FlowKind::return_op, true);
    return target;
}

/// Builds a memory-writing target with one recorded and two cold terminal direct-JMP candidates.
/// The caller and callee use the same pointer register so replay can capture the executed callee input at its boundary.
/// @param executable Fixture image used to derive stable caller and callee identities.
/// @param output_directory Isolated destination for the target invocation snapshot.
/// @param function_rva Exported target function entry in the fixture image.
/// @param callee_rva Exported helper reached by the target's terminal direct JMP.
/// @return A pointer-backed target whose executed tail mock survives valid and unresolved cold tail candidates.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_terminal_tail_jump_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                               std::uint64_t function_rva, std::uint64_t callee_rva) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, function_rva};
    const auto pointer_type = core::contracts::TraceTestSnapshotAbiType{
        .kind = core::DataTypeKind::pointer,
        .size = 8U,
        .pointee_kind = core::DataTypeKind::unsigned_integer,
        .pointee_size = 4U,
        .pointee_alignment = 4U,
        .pointee_fingerprint = "u32",
    };
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32*"},
                                               .storage = {core::StorageLocation{"register", 8U, 8U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-direct-tail-jump"}, entry};
    function.name = "snapshot_direct_tail_jump";
    function.signature = core::FunctionSignature{
        .parameters = callee_signature.parameters,
        .return_type = core::DataTypeId{"void"},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };

    const core::StorageLocation pointer_register{"register", 8U, 8U};
    const core::StorageLocation initial_value{"const", 31U, 4U};
    core::Instruction initialize;
    initialize.key = {core::EntityId{"snapshot-direct-tail-jump-store"}, entry};
    initialize.length = 1U;
    initialize.architecture = "x86:LE:64:default";
    initialize.provenance = "sleigh-fixture-contract";
    initialize.pcode.instruction = entry;
    initialize.pcode.operations = {
        core::PcodeOp{
            core::PcodeOpcode::store, std::nullopt, {pointer_register, initial_value}, core::AddressSpaceId{"ram"}},
    };

    core::Instruction tail_jump;
    tail_jump.key = {core::EntityId{"snapshot-direct-tail-jump-transfer"},
                     core::Address{core::AddressSpaceId{"ram"}, function_rva + 6U}};
    tail_jump.length = 5U;
    tail_jump.architecture = "x86:LE:64:default";
    tail_jump.provenance = "sleigh-fixture-contract";
    tail_jump.pcode.instruction = tail_jump.key.address;
    tail_jump.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", callee_rva, 8U}}},
    };
    tail_jump.flow.kind = core::FlowKind::branch;
    tail_jump.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_rva};
    tail_jump.flow.has_fallthrough = false;
    tail_jump.flow.terminal = true;

    // This later-addressed transfer is deliberately absent from the fixture trace. It proves tail planning follows
    // every decoded exit instead of guessing the only boundary from the highest instruction address.
    core::Instruction cold_tail_jump;
    cold_tail_jump.key = {core::EntityId{"snapshot-direct-tail-jump-cold-transfer"},
                          core::Address{core::AddressSpaceId{"ram"}, function_rva + 11U}};
    cold_tail_jump.length = 5U;
    cold_tail_jump.architecture = "x86:LE:64:default";
    cold_tail_jump.provenance = "sleigh-fixture-contract";
    cold_tail_jump.pcode.instruction = cold_tail_jump.key.address;
    cold_tail_jump.pcode.operations = {core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", callee_rva + 1U, 8U}}}};
    cold_tail_jump.flow.kind = core::FlowKind::branch;
    cold_tail_jump.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_rva + 1U};
    cold_tail_jump.flow.has_fallthrough = false;
    cold_tail_jump.flow.terminal = true;

    // This second cold exit has no analyzed callee prototype. A trace that never takes it must remain eligible.
    core::Instruction unresolved_cold_tail_jump;
    unresolved_cold_tail_jump.key = {core::EntityId{"snapshot-direct-tail-jump-unresolved-cold-transfer"},
                                     core::Address{core::AddressSpaceId{"ram"}, function_rva + 16U}};
    unresolved_cold_tail_jump.length = 5U;
    unresolved_cold_tail_jump.architecture = "x86:LE:64:default";
    unresolved_cold_tail_jump.provenance = "sleigh-fixture-contract";
    unresolved_cold_tail_jump.pcode.instruction = unresolved_cold_tail_jump.key.address;
    const auto unresolved_cold_callee = (std::numeric_limits<std::uint64_t>::max)() - 8U;
    unresolved_cold_tail_jump.pcode.operations = {core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", unresolved_cold_callee, 8U}}}};
    unresolved_cold_tail_jump.flow.kind = core::FlowKind::branch;
    unresolved_cold_tail_jump.flow.target = core::Address{core::AddressSpaceId{"ram"}, unresolved_cold_callee};
    unresolved_cold_tail_jump.flow.has_fallthrough = false;
    unresolved_cold_tail_jump.flow.terminal = true;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), function_rva},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_direct_tail_jump(u32*)->void-v1",
        .parameter_types = {pointer_type},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
                             .identity = {executable.filename().string(), callee_rva},
                             .signature = callee_signature,
                             .parameter_types = {pointer_type},
                             .return_type =
                                 core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
                         },
                         core::contracts::TraceTestSnapshotCallTarget{
                             .identity = {executable.filename().string(), callee_rva + 1U},
                             .signature = core::FunctionSignature{
                                 .return_type = core::DataTypeId{"void"},
                                 .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
                             },
                             .return_type =
                                 core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::void_type, 0U, false},
                         }},
        .instructions = {std::move(initialize), std::move(tail_jump), std::move(cold_tail_jump),
                         std::move(unresolved_cold_tail_jump)},
        .snapshot_directory = output_directory,
    };
}
/// Describes a two-call scalar target so real TTD replay proves call ordinals and returns are captured at boundaries.
/// @param executable Fixture PE image used to derive stable caller and callee identities.
/// @param output_directory Isolated destination for the caller's invocation snapshots.
/// @param function_rva Image-relative RVA of the caller containing the two direct calls.
/// @param callee_rva Image-relative RVA of the analyzed scalar helper invoked twice by the caller.
/// @return A caller target whose repeated helper calls remain separate, ordered mock records.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_direct_call_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t function_rva, std::uint64_t callee_rva) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, function_rva};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-calls-external"}, entry};
    function.name = "snapshot_calls_external";
    // A recovered direct callee may expose its scalar prototype while omitting ABI locations and convention.
    const core::FunctionSignature callee_signature{
        .parameters = {core::FunctionParameter{
            .name = "value", .type = core::DataTypeId{"u32"}, .storage = {}, .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {},
        .calling_convention = core::CallingConvention{"unknown", {}},
    };
    function.signature = core::FunctionSignature{
        .parameters = callee_signature.parameters,
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    /// Builds each repeated scalar call with its own fall-through stack value so TTD extraction can preserve order.
    /// @param offset Image address assigned to this callsite.
    /// @param id Stable instruction identifier used by the extracted target model.
    /// @return One direct-call instruction containing its Windows x64 return-address stack push.
    const auto make_call = [&](std::uint64_t offset, std::string id) {
        core::Instruction instruction;
        instruction.key = {core::EntityId{std::move(id)}, core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.architecture = "x86:LE:64:default";
        instruction.provenance = "sleigh-fixture-contract";
        instruction.pcode.instruction = instruction.key.address;
        // The synthetic p-code retains x64 CALL's implicit stack push so the extraction test covers its removal
        // from the function's observable-memory boundary before direct call mocks are planned.
        instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::store,
                                                      std::nullopt,
                                                      {core::StorageLocation{"register", 0x20U, 8U},
                                                       core::StorageLocation{"const", offset + 1U, 8U}},
                                                      core::AddressSpaceId{"ram"}},
                                        core::PcodeOp{core::PcodeOpcode::call, std::nullopt, {}}};
        instruction.flow.kind = core::FlowKind::call;
        instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, callee_rva};
        instruction.flow.has_fallthrough = true;
        return instruction;
    };
    auto first_call = make_call(function_rva, "snapshot-call-first");
    auto second_call = make_call(function_rva + 1U, "snapshot-call-second");
    core::Instruction return_instruction;
    return_instruction.key = {core::EntityId{"snapshot-calls-external-return"},
                              core::Address{core::AddressSpaceId{"ram"}, function_rva + 2U}};
    return_instruction.length = 1U;
    return_instruction.architecture = "x86:LE:64:default";
    return_instruction.provenance = "sleigh-fixture-contract";
    return_instruction.pcode.instruction = return_instruction.key.address;
    return_instruction.pcode.operations = {core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}}};
    return_instruction.flow.kind = core::FlowKind::return_op;
    return_instruction.flow.terminal = true;
    return_instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), function_rva},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_calls_external(u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .call_targets = {core::contracts::TraceTestSnapshotCallTarget{
            .identity = {executable.filename().string(), callee_rva},
            .signature = callee_signature,
            .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U,
                                                                          false}},
            .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        }},
        .instructions = {std::move(first_call), std::move(second_call), std::move(return_instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Describes the scalar callee separately so the real replay captures both its own invocations and caller mocks.
/// @param executable Fixture PE image used to derive the helper's stable module identity.
/// @param output_directory Isolated destination for this callee's invocation snapshots.
/// @param relative_entry Image-relative RVA of the exported scalar helper.
/// @return A one-argument Windows x64 scalar target suitable for direct mock replay.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_scalar_callee_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                          std::uint64_t relative_entry) {
    namespace core = recode::core;
    const core::Address entry{core::AddressSpaceId{"ram"}, relative_entry};
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"snapshot-external-scale"}, entry};
    function.name = "snapshot_external_scale";
    function.signature = core::FunctionSignature{
        .parameters = {core::FunctionParameter{.name = "value",
                                               .type = core::DataTypeId{"u32"},
                                               .storage = {core::StorageLocation{"register", 8U, 4U}},
                                               .ordinal = 0U}},
        .return_type = core::DataTypeId{"u32"},
        .return_storage = {core::StorageLocation{"register", 0U, 4U}},
        .calling_convention = core::CallingConvention{"__fastcall", "x86-64-win"},
    };
    core::Instruction instruction;
    instruction.key = {core::EntityId{"snapshot-external-scale-body"}, entry};
    instruction.length = 1U;
    instruction.architecture = "x86:LE:64:default";
    instruction.provenance = "sleigh-fixture-contract";
    instruction.pcode.instruction = entry;
    instruction.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::int_mult, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::int_add, std::nullopt, {}},
        core::PcodeOp{core::PcodeOpcode::return_op, std::nullopt, {}},
    };
    instruction.flow.kind = core::FlowKind::return_op;
    instruction.flow.terminal = true;
    instruction.flow.has_fallthrough = false;

    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "snapshot_external_scale(u32)->u32-v1",
        .parameter_types = {core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false}},
        .return_type = core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unsigned_integer, 4U, false},
        .instructions = {std::move(instruction)},
        .snapshot_directory = output_directory,
    };
}

/// Creates a target that is observed in the same pass but deliberately rejected for missing analyzed ABI evidence.
/// @param executable Fixture PE image used to derive the stable module identity.
/// @param output_directory Destination that must remain empty because the target is unsupported.
/// @param relative_entry Image-relative RVA of the exported target with an unresolved prototype.
/// @return A target descriptor that TTD can locate but the ABI validator must reject explicitly.
[[nodiscard]] recode::core::contracts::TraceTestSnapshotTarget
make_unsupported_target(const std::filesystem::path& executable, const std::filesystem::path& output_directory,
                        std::uint64_t relative_entry) {
    namespace core = recode::core;
    core::FunctionSnapshot function;
    function.key = {core::EntityId{"unsupported-compute-value"},
                    core::Address{core::AddressSpaceId{"ram"}, relative_entry}};
    function.name = "compute_value";
    return core::contracts::TraceTestSnapshotTarget{
        .function = std::move(function),
        .identity = {executable.filename().string(), relative_entry},
        .architecture = "x86:LE:64:default",
        .pointer_width = 64U,
        .byte_order = core::SnapshotByteOrder::little_endian,
        .calling_convention = "windows-x64",
        .prototype_fingerprint = "deliberately-missing-signature-v1",
        .snapshot_directory = output_directory,
    };
}

/// Replays recovered scalar and pointer ABIs, verifies p-code-proven opaque roots, and rejects indirect unknown values
/// whose bodies never establish a bounded object identity.
TEST(WinTtdFunctionTestSnapshot, CapturesRecoveredAddAbiAndReportsUnsupportedTargetInOnePass) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::filesystem::path trace{"services/debugger/win_ttd/tests/data/debugger_debuggee.run"};
    const std::filesystem::path executable{"services/debugger/win_ttd/tests/data/debugger_debuggee.exe"};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace));
    ASSERT_TRUE(std::filesystem::is_regular_file(executable));
    const auto scalar_rva = snapshot_fixture_rva(executable, "snapshot_add");
    const auto integer_address_rva = snapshot_fixture_rva(executable, "snapshot_offset_subtract");
    const auto callback_mask_rva = snapshot_fixture_rva(executable, "snapshot_callback_mask");
    const auto callback_bias_rva = snapshot_fixture_rva(executable, "snapshot_callback_bias");
    const auto indirect_dispatch_rva = snapshot_fixture_rva(executable, "snapshot_indirect_dispatch");
    const auto virtual_dispatch_rva = snapshot_fixture_rva(executable, "snapshot_virtual_dispatch");
    const auto virtual_player_rva = snapshot_fixture_rva(executable, "?update@SnapshotVirtualPlayer@@UEAAII@Z");
    const auto virtual_npc_rva = snapshot_fixture_rva(executable, "?update@SnapshotVirtualNpc@@UEAAII@Z");
    const auto float_rva = snapshot_fixture_rva(executable, "snapshot_add_float");
    const auto indexed_rva = snapshot_fixture_rva(executable, "snapshot_indexed_increment");
    const auto branch_rva = snapshot_fixture_rva(executable, "snapshot_branch_update");
    const auto loop_rva = snapshot_fixture_rva(executable, "snapshot_loop_increment");
    const auto nested_loop_rva = snapshot_fixture_rva(executable, "snapshot_nested_loop_increment");
    const auto unrooted_address_rva = snapshot_fixture_rva(executable, "snapshot_unrooted_address");
    const auto six_caller_rva = snapshot_fixture_rva(executable, "snapshot_calls_six_external");
    const auto six_callee_rva = snapshot_fixture_rva(executable, "snapshot_external_six");
    const auto eight_caller_rva = snapshot_fixture_rva(executable, "snapshot_eight_argument_caller");
    const auto eight_callee_rva = snapshot_fixture_rva(executable, "snapshot_eight_argument_callee");
    const auto fifth_pointer_rva = snapshot_fixture_rva(executable, "snapshot_increment_fifth_pointer");
    const auto fifth_pointer_effect_rva = snapshot_fixture_rva(executable, "snapshot_observe_fifth_pointer_effect");
    const auto fifth_pointer_effect_callee_rva =
        snapshot_fixture_rva(executable, "snapshot_external_mutate_fifth_pointer");
    const auto recursive_rva = snapshot_fixture_rva(executable, "snapshot_recursive_sum");
    const auto caller_rva = snapshot_fixture_rva(executable, "snapshot_calls_external");
    const auto callee_rva = snapshot_fixture_rva(executable, "snapshot_external_scale");
    const auto unsupported_rva = snapshot_fixture_rva(executable, "compute_value");
    const auto pointer_rva = snapshot_fixture_rva(executable, "snapshot_increment");
    const auto nested_pointer_rva = snapshot_fixture_rva(executable, "snapshot_nested_increment");
    const auto stack_pointer_graph_rva = snapshot_fixture_rva(executable, "snapshot_stack_pointer_graph");
    const auto pointer_return_rva = snapshot_fixture_rva(executable, "snapshot_return_argument_pointer");
    const auto write_before_read_rva = snapshot_fixture_rva(executable, "snapshot_store_then_read");
    const auto global_rva = snapshot_fixture_rva(executable, "snapshot_global_increment");
    const auto concurrent_global_rva = snapshot_fixture_rva(executable, "snapshot_observe_concurrent_global");
    const auto global_value_rva = snapshot_fixture_rva(executable, "g_snapshot_global_value");
    const auto add_output_rva = snapshot_fixture_rva(executable, "g_snapshot_add_output");
    const auto concurrent_helper_rva = snapshot_fixture_rva(executable, "snapshot_concurrent_wait");
    const auto effect_target_rva = snapshot_fixture_rva(executable, "snapshot_observe_external_effect");
    const auto effect_callee_rva = snapshot_fixture_rva(executable, "snapshot_external_mutate");
    const auto branch_mock_target_rva = snapshot_fixture_rva(executable, "snapshot_branch_mock_effect");
    const auto direct_tail_target_rva = snapshot_fixture_rva(executable, "snapshot_direct_tail_jump");
    const auto direct_tail_callee_rva = snapshot_fixture_rva(executable, "snapshot_direct_tail_effect");
    ASSERT_NE(scalar_rva, 0U);
    ASSERT_NE(integer_address_rva, 0U);
    ASSERT_NE(callback_mask_rva, 0U);
    ASSERT_NE(callback_bias_rva, 0U);
    ASSERT_NE(indirect_dispatch_rva, 0U);
    ASSERT_NE(virtual_dispatch_rva, 0U);
    ASSERT_NE(virtual_player_rva, 0U);
    ASSERT_NE(virtual_npc_rva, 0U);
    ASSERT_NE(float_rva, 0U);
    ASSERT_NE(indexed_rva, 0U);
    ASSERT_NE(branch_rva, 0U);
    ASSERT_NE(loop_rva, 0U);
    ASSERT_NE(nested_loop_rva, 0U);
    ASSERT_NE(unrooted_address_rva, 0U);
    ASSERT_NE(six_caller_rva, 0U);
    ASSERT_NE(six_callee_rva, 0U);
    ASSERT_NE(eight_caller_rva, 0U);
    ASSERT_NE(eight_callee_rva, 0U);
    ASSERT_NE(fifth_pointer_rva, 0U);
    ASSERT_NE(fifth_pointer_effect_rva, 0U);
    ASSERT_NE(fifth_pointer_effect_callee_rva, 0U);
    ASSERT_NE(recursive_rva, 0U);
    ASSERT_NE(caller_rva, 0U);
    ASSERT_NE(callee_rva, 0U);
    ASSERT_NE(unsupported_rva, 0U);
    ASSERT_NE(pointer_rva, 0U);
    ASSERT_NE(nested_pointer_rva, 0U);
    ASSERT_NE(stack_pointer_graph_rva, 0U);
    ASSERT_NE(pointer_return_rva, 0U);
    ASSERT_NE(write_before_read_rva, 0U);
    ASSERT_NE(global_rva, 0U);
    ASSERT_NE(concurrent_global_rva, 0U);
    ASSERT_NE(global_value_rva, 0U);
    ASSERT_NE(add_output_rva, 0U);
    ASSERT_NE(concurrent_helper_rva, 0U);
    ASSERT_NE(effect_target_rva, 0U);
    ASSERT_NE(effect_callee_rva, 0U);
    ASSERT_NE(branch_mock_target_rva, 0U);
    ASSERT_NE(direct_tail_target_rva, 0U);
    ASSERT_NE(direct_tail_callee_rva, 0U);

    const auto unique_suffix = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64());
    const auto output_root = std::filesystem::temp_directory_path() / ("recode-snapshot-test-" + unique_suffix);
    std::error_code ignored;
    std::filesystem::remove_all(output_root, ignored);
    auto scalar = make_scalar_target(executable, output_root / "snapshot_add", scalar_rva, add_output_rva);
    EXPECT_TRUE(scalar.function.signature->parameters[0].storage.empty());
    EXPECT_TRUE(scalar.function.signature->return_storage.empty());
    auto floating = make_float_target(executable, output_root / "snapshot_add_float", float_rva);
    auto indexed = make_indexed_target(executable, output_root / "snapshot_indexed_increment", indexed_rva);
    auto branch = make_branch_target(executable, output_root / "snapshot_branch_update", branch_rva);
    auto loop = make_loop_target(executable, output_root / "snapshot_loop_increment", loop_rva);
    auto nested_loop =
        make_nested_loop_target(executable, output_root / "snapshot_nested_loop_increment", nested_loop_rva);
    auto unrooted_address =
        make_unrooted_address_target(executable, output_root / "snapshot_unrooted_address", unrooted_address_rva);
    auto six_argument_caller = make_six_argument_call_target(executable, output_root / "snapshot_calls_six_external",
                                                             six_caller_rva, six_callee_rva);
    auto eight_argument_caller = make_eight_argument_call_target(
        executable, output_root / "snapshot_calls_eight_external", eight_caller_rva, eight_callee_rva);
    auto fifth_pointer =
        make_fifth_pointer_target(executable, output_root / "snapshot_increment_fifth_pointer", fifth_pointer_rva);
    auto fifth_pointer_effect =
        make_fifth_pointer_effect_target(executable, output_root / "snapshot_observe_fifth_pointer_effect",
                                         fifth_pointer_effect_rva, fifth_pointer_effect_callee_rva);
    auto recursive = make_recursive_scalar_target(executable, output_root / "snapshot_recursive_sum", recursive_rva);
    auto caller = make_direct_call_target(executable, output_root / "snapshot_calls_external", caller_rva, callee_rva);
    auto callee = make_scalar_callee_target(executable, output_root / "snapshot_external_scale", callee_rva);
    auto unsupported = make_unsupported_target(executable, output_root / "compute_value", unsupported_rva);
    auto pointer = make_pointer_target(executable, output_root / "snapshot_increment", pointer_rva);
    // This exported fixture's RCX pointer models a member receiver while the recovered source signature omits `this`.
    pointer.function.signature->parameters.clear();
    pointer.function.signature->calling_convention = core::CallingConvention{"__thiscall", "x86-64-win"};
    pointer.function.signature->this_call = true;
    pointer.parameter_types.clear();
    auto nested_pointer =
        make_nested_pointer_target(executable, output_root / "snapshot_nested_increment", nested_pointer_rva);
    auto stack_pointer_graph = make_stack_pointer_graph_target(executable, output_root / "snapshot_stack_pointer_graph",
                                                               stack_pointer_graph_rva);
    auto pointer_return =
        make_pointer_return_target(executable, output_root / "snapshot_return_argument_pointer", pointer_return_rva);
    auto write_before_read =
        make_write_before_read_target(executable, output_root / "snapshot_store_then_read", write_before_read_rva);
    auto global =
        make_global_target(executable, output_root / "snapshot_global_increment", global_rva, global_value_rva);
    auto concurrent_global =
        make_concurrent_global_target(executable, output_root / "snapshot_concurrent_global", concurrent_global_rva,
                                      concurrent_helper_rva, global_value_rva);
    auto call_effect = make_call_effect_target(executable, output_root / "snapshot_observe_external_effect",
                                               effect_target_rva, effect_callee_rva);
    auto integer_address =
        make_opaque_integer_address_target(executable, output_root / "snapshot_offset_subtract", integer_address_rva);
    auto callback_mask =
        make_callback_mask_target(executable, output_root / "snapshot_callback_mask", callback_mask_rva);
    auto indirect_dispatch = make_indirect_dispatch_target(executable, output_root / "snapshot_indirect_dispatch",
                                                           indirect_dispatch_rva, callback_mask_rva, callback_bias_rva);
    auto virtual_dispatch = make_virtual_dispatch_target(executable, output_root / "snapshot_virtual_dispatch",
                                                         virtual_dispatch_rva, virtual_player_rva, virtual_npc_rva);
    auto direct_tail_jump = make_terminal_tail_jump_target(executable, output_root / "snapshot_direct_tail_jump",
                                                           direct_tail_target_rva, direct_tail_callee_rva);
    auto branch_mock_effect = make_branch_mock_effect_target(executable, output_root / "snapshot_branch_mock_effect",
                                                             branch_mock_target_rva, effect_callee_rva);
    // The checked-in executable's real ABI setup instructions need low-p-code because replay observes exact PCs.
    add_fixture_instruction_coverage(recursive, 0x04U, {make_fixture_stack_adjustment(true, 0x28U)});
    add_fixture_instruction_coverage(six_argument_caller, 0x00U, {make_fixture_stack_adjustment(true, 0x38U)});
    add_fixture_instruction_coverage(
        fifth_pointer, 0x05U,
        {core::PcodeOp{core::PcodeOpcode::load, core::StorageLocation{"register", 8U, 4U},
                       {core::StorageLocation{"register", 0U, 8U}}, core::AddressSpaceId{"ram"}}});
    add_fixture_instruction_coverage(
        fifth_pointer, 0x07U,
        {core::PcodeOp{core::PcodeOpcode::int_add, core::StorageLocation{"register", 8U, 4U},
                       {core::StorageLocation{"register", 8U, 4U}, core::StorageLocation{"const", 1U, 4U}}}});
    add_fixture_instruction_coverage(
        fifth_pointer, 0x09U,
        {core::PcodeOp{core::PcodeOpcode::store, std::nullopt,
                       {core::StorageLocation{"register", 0U, 8U}, core::StorageLocation{"register", 8U, 4U}},
                       core::AddressSpaceId{"ram"}}});
    add_fixture_instruction_coverage(
        fifth_pointer, 0x0bU,
        {core::PcodeOp{core::PcodeOpcode::load, core::StorageLocation{"register", 0U, 4U},
                       {core::StorageLocation{"register", 0U, 8U}}, core::AddressSpaceId{"ram"}}});
    add_fixture_instruction_coverage(indirect_dispatch, 0x00U, {make_fixture_stack_adjustment(true, 0x28U)});
    add_fixture_instruction_coverage(virtual_dispatch, 0x00U, {make_fixture_stack_adjustment(true, 8U)});
    add_fixture_instruction_coverage(virtual_dispatch, 0x02U, {make_fixture_stack_adjustment(true, 0x20U)});
    add_fixture_instruction_coverage(eight_argument_caller, 0x00U, {make_fixture_stack_adjustment(true, 0x48U)});
    add_fixture_instruction_coverage(branch_mock_effect, 0x00U, {make_fixture_stack_adjustment(true, 8U)});
    add_fixture_instruction_coverage(branch_mock_effect, 0x02U, {make_fixture_stack_adjustment(true, 0x20U)});
    core::contracts::TraceTestSnapshotRequest request{.trace_path = trace,
                                                      .targets = {std::move(scalar),
                                                                  std::move(recursive),
                                                                  std::move(caller),
                                                                  std::move(callee),
                                                                  std::move(unsupported),
                                                                  std::move(pointer),
                                                                  std::move(write_before_read),
                                                                  std::move(global),
                                                                  std::move(call_effect),
                                                                  std::move(nested_pointer),
                                                                  std::move(pointer_return),
                                                                  std::move(floating),
                                                                  std::move(indexed),
                                                                  std::move(concurrent_global),
                                                                  std::move(integer_address),
                                                                  std::move(callback_mask),
                                                                  std::move(direct_tail_jump),
                                                                  std::move(branch),
                                                                  std::move(loop),
                                                                  std::move(nested_loop),
                                                                  std::move(six_argument_caller),
                                                                  std::move(fifth_pointer),
                                                                  std::move(fifth_pointer_effect),
                                                                  std::move(indirect_dispatch),
                                                                  std::move(virtual_dispatch),
                                                                  std::move(eight_argument_caller),
                                                                  std::move(stack_pointer_graph),
                                                                  std::move(branch_mock_effect),
                                                                  std::move(unrooted_address)}};
    core::contracts::OperationContext context;
    context.operation_id = core::OperationId{"snapshot-extraction-test"};
    const auto service = create_win_ttd_function_test_snapshot_service();
    ASSERT_TRUE(service) << service.error().message;
    const auto result = (*service)->create_function_test_snapshots(std::move(request), std::move(context)).get();
    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->targets.size(), 29U);
    EXPECT_EQ(result->targets_processed, 29U);
    EXPECT_EQ(result->invocations_scanned, 42U);
    std::string unsupported_target_diagnostics;
    for (const auto& target_result : result->targets)
        if (target_result.status == core::contracts::TraceTestSnapshotTargetStatus::unsupported ||
            target_result.status == core::contracts::TraceTestSnapshotTargetStatus::failed)
            unsupported_target_diagnostics += std::format(
                "{}+0x{:X} (status {}): {}\n", target_result.target.module, target_result.target.relative_entry,
                static_cast<unsigned int>(target_result.status),
                target_result.diagnostics.empty() ? "no diagnostic" : target_result.diagnostics.front().message);
    EXPECT_EQ(result->snapshots_created, 36U) << unsupported_target_diagnostics;
    EXPECT_EQ(result->invocations_unsupported, 6U) << unsupported_target_diagnostics;

    // The XOR-decoded value names readable process memory, but unsupported value flow must not grant it root identity.
    const auto& unrooted_address_result = result->targets[28];
    ASSERT_EQ(unrooted_address_result.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    ASSERT_EQ(unrooted_address_result.invocations_scanned, 1U);
    EXPECT_EQ(unrooted_address_result.snapshots_created, 0U);
    EXPECT_TRUE(std::ranges::any_of(unrooted_address_result.diagnostics, [](const auto& item) {
        return item.message.find("not rooted") != std::string::npos;
    }));
    EXPECT_FALSE(std::filesystem::exists(output_root / "snapshot_unrooted_address"));

    const auto& scalar_result = result->targets[0];
    ASSERT_EQ(scalar_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (scalar_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : scalar_result.diagnostics.front().message);
    ASSERT_EQ(scalar_result.snapshots_created, 1U);
    ASSERT_EQ(scalar_result.snapshot_files.size(), 1U);
    std::ifstream snapshot_stream{output_root / "snapshot_add" / scalar_result.snapshot_files.front(),
                                  std::ios::binary};
    ASSERT_TRUE(snapshot_stream.good());
    const auto snapshot_text =
        std::string{std::istreambuf_iterator<char>{snapshot_stream}, std::istreambuf_iterator<char>{}};
    const auto snapshot = nlohmann::json::parse(snapshot_text);
    ASSERT_EQ(snapshot.at("arguments").size(), 3U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("kind"), "scalar");
    EXPECT_EQ(snapshot.at("arguments")[0].at("typeFingerprint"), "undefined8");
    ASSERT_EQ(snapshot.at("arguments")[0].at("bytes").size(), 8U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("bytes")[0], 0x08U);
    EXPECT_EQ(snapshot.at("arguments")[0].at("bytes")[7], 0xA1U);
    EXPECT_EQ(snapshot.at("arguments")[1].at("bytes")[0], 6U);
    EXPECT_EQ(snapshot.at("arguments")[2].at("bytes")[0], 9U);
    ASSERT_TRUE(snapshot.at("expectedReturn").is_object());
    EXPECT_EQ(snapshot.at("expectedReturn").at("bytes")[0], 15U);
    ASSERT_EQ(snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(snapshot.at("expectedOutputs")[0].at("bytes")[0], 15U);

    // A fixed-offset p-code address promotes the int8 value into an arena object without treating every int8 as a
    // pointer.
    const auto& integer_address_result = result->targets[14];
    ASSERT_EQ(integer_address_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (integer_address_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                       : integer_address_result.diagnostics.front().message);
    ASSERT_EQ(integer_address_result.invocations_scanned, 1U);
    ASSERT_EQ(integer_address_result.snapshots_created, 1U);
    std::ifstream integer_address_stream{
        output_root / "snapshot_offset_subtract" / integer_address_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(integer_address_stream.good());
    const auto integer_address_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{integer_address_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(integer_address_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(integer_address_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_EQ(integer_address_snapshot.at("arguments")[0].at("typeFingerprint"), "int8");
    EXPECT_EQ(integer_address_snapshot.at("arguments")[1].at("bytes")[0], 8U);
    ASSERT_EQ(integer_address_snapshot.at("objects").size(), 1U);
    ASSERT_EQ(integer_address_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("path").at("root").at("argumentIndex"), 0U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("path").at("byteOffset"), 24U);
    EXPECT_EQ(integer_address_snapshot.at("inputs")[0].at("bytes")[0], 51U);
    ASSERT_EQ(integer_address_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(integer_address_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 24U);
    EXPECT_EQ(integer_address_snapshot.at("expectedOutputs")[0].at("bytes")[0], 43U);
    EXPECT_TRUE(integer_address_snapshot.at("expectedReturn").is_null());

    // The callback is entered through a standalone function pointer, a reused indirect CALL site, and an optimized
    // indirect tail JMP. Each dynamic entry must preserve its scalar input and return boundary.
    const auto& callback_mask_result = result->targets[15];
    ASSERT_EQ(callback_mask_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (callback_mask_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                     : callback_mask_result.diagnostics.front().message);
    ASSERT_EQ(callback_mask_result.invocations_scanned, 3U);
    ASSERT_EQ(callback_mask_result.snapshots_created, 3U);
    ASSERT_EQ(callback_mask_result.snapshot_files.size(), 3U);
    const std::array<std::uint32_t, 3> callback_inputs{0x12345678U, 0x12345678U, 0x2468ACE0U};
    for (std::size_t invocation = 0U; invocation < callback_inputs.size(); ++invocation) {
        std::ifstream callback_mask_stream{
            output_root / "snapshot_callback_mask" / callback_mask_result.snapshot_files[invocation], std::ios::binary};
        ASSERT_TRUE(callback_mask_stream.good()) << invocation;
        const auto callback_mask_snapshot = nlohmann::json::parse(
            std::string{std::istreambuf_iterator<char>{callback_mask_stream}, std::istreambuf_iterator<char>{}});
        ASSERT_EQ(callback_mask_snapshot.at("arguments").size(), 1U);
        const auto& input_bytes = callback_mask_snapshot.at("arguments")[0].at("bytes");
        const auto expected_return = (callback_inputs[invocation] ^ 0xffa5a5a5U) & 0x00ffffffU;
        const auto& return_bytes = callback_mask_snapshot.at("expectedReturn").at("bytes");
        ASSERT_EQ(input_bytes.size(), sizeof(std::uint32_t));
        ASSERT_EQ(return_bytes.size(), sizeof(std::uint32_t));
        // The recording order is the standalone callback, the first indirect-dispatch destination, then tail-jump;
        // exact bytes prove each call boundary was paired with its own invocation.
        for (std::size_t byte = 0U; byte < sizeof(std::uint32_t); ++byte) {
            EXPECT_EQ(input_bytes[byte], (callback_inputs[invocation] >> (byte * 8U)) & 0xffU);
            EXPECT_EQ(return_bytes[byte], (expected_return >> (byte * 8U)) & 0xffU);
        }
    }

    // The target is entered through a real CALL, then its final JMP has no TTD call event. The synthetic mock must
    // still capture the unchanged pointer argument and final callee effect at the target's original return PC.
    const auto& direct_tail_result = result->targets[16];
    ASSERT_EQ(direct_tail_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (direct_tail_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : direct_tail_result.diagnostics.front().message);
    ASSERT_EQ(direct_tail_result.invocations_scanned, 1U);
    ASSERT_EQ(direct_tail_result.snapshots_created, 1U);
    ASSERT_EQ(direct_tail_result.snapshot_files.size(), 1U);
    std::ifstream direct_tail_stream{
        output_root / "snapshot_direct_tail_jump" / direct_tail_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(direct_tail_stream.good());
    const auto direct_tail_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{direct_tail_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(direct_tail_snapshot.at("mockCalls").size(), 1U);
    const auto& tail_mock = direct_tail_snapshot.at("mockCalls")[0];
    EXPECT_EQ(tail_mock.at("callee").at("relativeEntry"), direct_tail_callee_rva);
    EXPECT_EQ(tail_mock.at("callOrdinal"), 0U);
    ASSERT_EQ(tail_mock.at("arguments").size(), 1U);
    EXPECT_EQ(tail_mock.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_EQ(tail_mock.at("arguments")[0].at("object").at("objectId"), 1U);
    ASSERT_EQ(tail_mock.at("effects").size(), 1U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("callOrdinal"), 0U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("path").at("root").at("callArgumentIndex"), 0U);
    EXPECT_EQ(tail_mock.at("effects")[0].at("bytes")[0], 73U);
    ASSERT_EQ(direct_tail_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(direct_tail_snapshot.at("expectedOutputs")[0].at("bytes")[0], 73U);
    EXPECT_TRUE(direct_tail_snapshot.at("expectedReturn").is_null());

    // A target-owned store before CALL is not an input; only the later caller-visible callee mutation is replayed as
    // the mock effect, while a second invocation that skips the call has no mock record and reads its own input.
    const auto& branch_mock_result = result->targets[27];
    ASSERT_EQ(branch_mock_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (branch_mock_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : branch_mock_result.diagnostics.front().message);
    ASSERT_EQ(branch_mock_result.invocations_scanned, 2U);
    ASSERT_EQ(branch_mock_result.snapshots_created, 2U);
    ASSERT_EQ(branch_mock_result.snapshot_files.size(), 2U);
    bool saw_mock_branch{};
    bool saw_skipped_branch{};
    for (const auto& filename : branch_mock_result.snapshot_files) {
        std::ifstream branch_mock_stream{output_root / "snapshot_branch_mock_effect" / filename, std::ios::binary};
        ASSERT_TRUE(branch_mock_stream.good());
        const auto branch_mock_snapshot = nlohmann::json::parse(
            std::string{std::istreambuf_iterator<char>{branch_mock_stream}, std::istreambuf_iterator<char>{}});
        ASSERT_EQ(branch_mock_snapshot.at("arguments").size(), 2U);
        const auto selector = branch_mock_snapshot.at("arguments")[1].at("bytes")[0].get<std::uint8_t>();
        if (selector == 0U) {
            saw_mock_branch = true;
            EXPECT_TRUE(branch_mock_snapshot.at("inputs").empty());
            ASSERT_EQ(branch_mock_snapshot.at("mockCalls").size(), 1U);
            const auto& mock_call = branch_mock_snapshot.at("mockCalls")[0];
            EXPECT_EQ(mock_call.at("callee").at("relativeEntry"), effect_callee_rva);
            ASSERT_EQ(mock_call.at("effects").size(), 1U);
            EXPECT_EQ(mock_call.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
            EXPECT_EQ(mock_call.at("effects")[0].at("path").at("root").at("callOrdinal"), 0U);
            EXPECT_EQ(mock_call.at("effects")[0].at("path").at("root").at("callArgumentIndex"), 0U);
            EXPECT_EQ(mock_call.at("effects")[0].at("bytes"), (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
            ASSERT_EQ(branch_mock_snapshot.at("expectedOutputs").size(), 1U);
            EXPECT_EQ(branch_mock_snapshot.at("expectedOutputs")[0].at("bytes"),
                      (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
            EXPECT_EQ(branch_mock_snapshot.at("expectedReturn").at("bytes"),
                      (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
        } else {
            saw_skipped_branch = true;
            EXPECT_EQ(selector, 1U);
            EXPECT_EQ(branch_mock_snapshot.at("inputs").size(), 1U);
            EXPECT_TRUE(branch_mock_snapshot.at("mockCalls").empty());
            // H01 preservation outputs retain this unchanged input so edited code cannot silently mutate it.
            ASSERT_EQ(branch_mock_snapshot.at("expectedOutputs").size(), 1U);
            EXPECT_EQ(branch_mock_snapshot.at("expectedOutputs")[0].at("bytes"),
                      (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
            EXPECT_EQ(branch_mock_snapshot.at("inputs")[0].at("bytes"), (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
            EXPECT_EQ(branch_mock_snapshot.at("expectedReturn").at("bytes"),
                      (std::vector<std::uint8_t>{75U, 0U, 0U, 0U}));
        }
    }
    EXPECT_TRUE(saw_mock_branch);
    EXPECT_TRUE(saw_skipped_branch);

    const auto& recursive_result = result->targets[1];
    ASSERT_EQ(recursive_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (recursive_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                 : recursive_result.diagnostics.front().message);
    ASSERT_EQ(recursive_result.invocations_scanned, 1U);
    ASSERT_EQ(recursive_result.snapshots_created, 1U);
    std::ifstream recursive_stream{output_root / "snapshot_recursive_sum" / recursive_result.snapshot_files.front(),
                                   std::ios::binary};
    ASSERT_TRUE(recursive_stream.good());
    const auto recursive_text =
        std::string{std::istreambuf_iterator<char>{recursive_stream}, std::istreambuf_iterator<char>{}};
    const auto recursive_snapshot = nlohmann::json::parse(recursive_text);
    EXPECT_TRUE(recursive_snapshot.at("mockCalls").empty());
    EXPECT_EQ(recursive_snapshot.at("expectedReturn").at("bytes")[0], 6U);

    const auto& caller_result = result->targets[2];
    ASSERT_EQ(caller_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (caller_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : caller_result.diagnostics.front().message);
    ASSERT_EQ(caller_result.snapshots_created, 1U);
    ASSERT_EQ(caller_result.snapshot_files.size(), 1U);
    std::ifstream caller_stream{output_root / "snapshot_calls_external" / caller_result.snapshot_files.front(),
                                std::ios::binary};
    ASSERT_TRUE(caller_stream.good());
    const auto caller_text =
        std::string{std::istreambuf_iterator<char>{caller_stream}, std::istreambuf_iterator<char>{}};
    const auto caller_snapshot = nlohmann::json::parse(caller_text);
    ASSERT_EQ(caller_snapshot.at("mockCalls").size(), 2U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("callOrdinal"), 0U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("calleeOccurrence"), 0U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("arguments")[0].at("bytes")[0], 8U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[0].at("result").at("bytes")[0], 19U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("callOrdinal"), 1U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("calleeOccurrence"), 1U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("arguments")[0].at("bytes")[0], 13U);
    EXPECT_EQ(caller_snapshot.at("mockCalls")[1].at("result").at("bytes")[0], 29U);
    EXPECT_EQ(caller_snapshot.at("expectedReturn").at("bytes")[0], 48U);

    const auto& callee_result = result->targets[3];
    ASSERT_EQ(callee_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (callee_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : callee_result.diagnostics.front().message);
    ASSERT_EQ(callee_result.snapshots_created, 2U);
    ASSERT_EQ(callee_result.snapshot_files.size(), 2U);
    for (std::size_t index = 0U; index < callee_result.snapshot_files.size(); ++index) {
        std::ifstream callee_stream{output_root / "snapshot_external_scale" / callee_result.snapshot_files[index],
                                    std::ios::binary};
        ASSERT_TRUE(callee_stream.good());
        const auto callee_text =
            std::string{std::istreambuf_iterator<char>{callee_stream}, std::istreambuf_iterator<char>{}};
        const auto callee_snapshot = nlohmann::json::parse(callee_text);
        EXPECT_EQ(callee_snapshot.at("arguments")[0].at("bytes")[0], index == 0U ? 8U : 13U);
        EXPECT_EQ(callee_snapshot.at("expectedReturn").at("bytes")[0], index == 0U ? 19U : 29U);
    }

    const auto& unsupported_result = result->targets[4];
    EXPECT_EQ(unsupported_result.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(unsupported_result.invocations_scanned, 4U);
    EXPECT_EQ(unsupported_result.snapshots_created, 0U);
    EXPECT_FALSE(unsupported_result.diagnostics.empty());

    const auto& pointer_result = result->targets[5];
    ASSERT_EQ(pointer_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (pointer_result.diagnostics.empty() ? "No target diagnostics were provided."
                                               : pointer_result.diagnostics.front().message);
    ASSERT_EQ(pointer_result.snapshots_created, 1U);
    ASSERT_EQ(pointer_result.snapshot_files.size(), 1U);
    std::ifstream pointer_stream{output_root / "snapshot_increment" / pointer_result.snapshot_files.front(),
                                 std::ios::binary};
    ASSERT_TRUE(pointer_stream.good());
    const auto pointer_text =
        std::string{std::istreambuf_iterator<char>{pointer_stream}, std::istreambuf_iterator<char>{}};
    const auto pointer_snapshot = nlohmann::json::parse(pointer_text);
    ASSERT_EQ(pointer_snapshot.at("arguments").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_EQ(pointer_snapshot.at("arguments")[0].at("typeFingerprint"), "type.implicit_this");
    ASSERT_EQ(pointer_snapshot.at("objects").size(), 1U);
    ASSERT_EQ(pointer_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("inputs")[0].at("bytes")[0], 41U);
    ASSERT_EQ(pointer_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(pointer_snapshot.at("expectedOutputs")[0].at("bytes")[0], 42U);
    EXPECT_EQ(pointer_snapshot.at("expectedReturn").at("bytes")[0], 42U);

    const auto& write_before_read_result = result->targets[6];
    ASSERT_EQ(write_before_read_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (write_before_read_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                         : write_before_read_result.diagnostics.front().message);
    ASSERT_EQ(write_before_read_result.snapshots_created, 1U);
    std::ifstream write_before_read_stream{
        output_root / "snapshot_store_then_read" / write_before_read_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(write_before_read_stream.good());
    const auto write_before_read_text =
        std::string{std::istreambuf_iterator<char>{write_before_read_stream}, std::istreambuf_iterator<char>{}};
    const auto write_before_read_snapshot = nlohmann::json::parse(write_before_read_text);
    EXPECT_TRUE(write_before_read_snapshot.at("inputs").empty());
    ASSERT_EQ(write_before_read_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(write_before_read_snapshot.at("expectedOutputs")[0].at("bytes")[0], 73U);
    EXPECT_EQ(write_before_read_snapshot.at("expectedReturn").at("bytes")[0], 73U);

    const auto& global_result = result->targets[7];
    ASSERT_EQ(global_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (global_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : global_result.diagnostics.front().message);
    ASSERT_EQ(global_result.snapshots_created, 1U);
    std::ifstream global_stream{output_root / "snapshot_global_increment" / global_result.snapshot_files.front(),
                                std::ios::binary};
    ASSERT_TRUE(global_stream.good());
    const auto global_text =
        std::string{std::istreambuf_iterator<char>{global_stream}, std::istreambuf_iterator<char>{}};
    const auto global_snapshot = nlohmann::json::parse(global_text);
    ASSERT_EQ(global_snapshot.at("objects").size(), 1U);
    EXPECT_EQ(global_snapshot.at("objects")[0].at("aliases")[0].at("root").at("kind"), "module_global");
    EXPECT_EQ(global_snapshot.at("objects")[0].at("aliases")[0].at("root").at("relativeAddress"), global_value_rva);
    ASSERT_EQ(global_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(global_snapshot.at("inputs")[0].at("bytes")[0], 100U);
    ASSERT_EQ(global_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(global_snapshot.at("expectedOutputs")[0].at("bytes")[0], 101U);
    EXPECT_EQ(global_snapshot.at("expectedReturn").at("bytes")[0], 101U);

    const auto& call_effect_result = result->targets[8];
    ASSERT_EQ(call_effect_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (call_effect_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : call_effect_result.diagnostics.front().message);
    ASSERT_EQ(call_effect_result.snapshots_created, 1U);
    std::ifstream call_effect_stream{
        output_root / "snapshot_observe_external_effect" / call_effect_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(call_effect_stream.good());
    const auto call_effect_text =
        std::string{std::istreambuf_iterator<char>{call_effect_stream}, std::istreambuf_iterator<char>{}};
    const auto call_effect_snapshot = nlohmann::json::parse(call_effect_text);
    EXPECT_TRUE(call_effect_snapshot.at("inputs").empty());
    ASSERT_EQ(call_effect_snapshot.at("mockCalls").size(), 1U);
    const auto& effect_call = call_effect_snapshot.at("mockCalls")[0];
    EXPECT_EQ(effect_call.at("arguments")[0].at("kind"), "object_pointer");
    ASSERT_EQ(effect_call.at("effects").size(), 1U);
    EXPECT_EQ(effect_call.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
    EXPECT_EQ(effect_call.at("effects")[0].at("bytes")[0], 75U);
    ASSERT_EQ(call_effect_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(call_effect_snapshot.at("expectedOutputs")[0].at("bytes")[0], 75U);
    EXPECT_EQ(call_effect_snapshot.at("expectedReturn").at("bytes")[0], 75U);

    const auto& nested_pointer_result = result->targets[9];
    ASSERT_EQ(nested_pointer_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (nested_pointer_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                      : nested_pointer_result.diagnostics.front().message);
    ASSERT_EQ(nested_pointer_result.snapshots_created, 1U);
    std::ifstream nested_pointer_stream{
        output_root / "snapshot_nested_increment" / nested_pointer_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(nested_pointer_stream.good());
    const auto nested_pointer_text =
        std::string{std::istreambuf_iterator<char>{nested_pointer_stream}, std::istreambuf_iterator<char>{}};
    const auto nested_pointer_snapshot = nlohmann::json::parse(nested_pointer_text);
    ASSERT_EQ(nested_pointer_snapshot.at("arguments").size(), 2U);
    ASSERT_EQ(nested_pointer_snapshot.at("objects").size(), 2U);
    ASSERT_EQ(nested_pointer_snapshot.at("pointerEdges").size(), 1U);
    EXPECT_EQ(nested_pointer_snapshot.at("pointerEdges")[0].at("sourceObjectId"),
              nested_pointer_snapshot.at("arguments")[0].at("object").at("objectId"));
    EXPECT_EQ(nested_pointer_snapshot.at("pointerEdges")[0].at("target").at("objectId"),
              nested_pointer_snapshot.at("arguments")[1].at("object").at("objectId"));
    ASSERT_EQ(nested_pointer_snapshot.at("inputs").size(), 2U);
    const auto nested_input = std::ranges::find_if(nested_pointer_snapshot.at("inputs"), [](const auto& input) {
        return input.at("path").at("steps").size() == 2U;
    });
    ASSERT_NE(nested_input, nested_pointer_snapshot.at("inputs").end());
    EXPECT_EQ(nested_input->at("bytes")[0], 93U);
    // Both aliases name the same written scalar, and H01 records its final value through both captured input paths.
    ASSERT_EQ(nested_pointer_snapshot.at("expectedOutputs").size(), 2U);
    const auto nested_path_output = std::ranges::find_if(
        nested_pointer_snapshot.at("expectedOutputs"), [](const auto& output) {
            return output.at("path").at("steps").size() == 2U;
        });
    ASSERT_NE(nested_path_output, nested_pointer_snapshot.at("expectedOutputs").end());
    EXPECT_EQ(nested_path_output->at("bytes")[0], 94U);
    const auto alias_path_output = std::ranges::find_if(
        nested_pointer_snapshot.at("expectedOutputs"), [](const auto& output) {
            const auto& root = output.at("path").at("root");
            return root.contains("argumentIndex") && root.at("argumentIndex") == 1U;
        });
    ASSERT_NE(alias_path_output, nested_pointer_snapshot.at("expectedOutputs").end());
    EXPECT_EQ(alias_path_output->at("bytes")[0], 94U);
    EXPECT_EQ(nested_pointer_snapshot.at("expectedReturn").at("bytes")[0], 94U);

    const auto& pointer_return_result = result->targets[10];
    ASSERT_EQ(pointer_return_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (pointer_return_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                      : pointer_return_result.diagnostics.front().message);
    ASSERT_EQ(pointer_return_result.snapshots_created, 2U);
    ASSERT_EQ(pointer_return_result.snapshot_files.size(), 2U);
    for (std::size_t index = 0U; index < pointer_return_result.snapshot_files.size(); ++index) {
        std::ifstream pointer_return_stream{output_root / "snapshot_return_argument_pointer" /
                                                pointer_return_result.snapshot_files[index],
                                            std::ios::binary};
        ASSERT_TRUE(pointer_return_stream.good());
        const auto pointer_return_text =
            std::string{std::istreambuf_iterator<char>{pointer_return_stream}, std::istreambuf_iterator<char>{}};
        const auto pointer_return_snapshot = nlohmann::json::parse(pointer_return_text);
        if (index == 0U) {
            EXPECT_EQ(pointer_return_snapshot.at("arguments")[0].at("kind"), "object_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("kind"), "object_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("object").at("objectId"),
                      pointer_return_snapshot.at("arguments")[0].at("object").at("objectId"));
        } else {
            EXPECT_EQ(pointer_return_snapshot.at("arguments")[0].at("kind"), "null_pointer");
            EXPECT_EQ(pointer_return_snapshot.at("expectedReturn").at("kind"), "null_pointer");
        }
        EXPECT_TRUE(pointer_return_snapshot.at("expectedReturn").at("bytes").empty());
    }

    const auto& floating_result = result->targets[11];
    ASSERT_EQ(floating_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (floating_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                : floating_result.diagnostics.front().message);
    ASSERT_EQ(floating_result.snapshots_created, 1U);
    ASSERT_EQ(floating_result.snapshot_files.size(), 1U);
    std::ifstream floating_stream{output_root / "snapshot_add_float" / floating_result.snapshot_files.front(),
                                  std::ios::binary};
    ASSERT_TRUE(floating_stream.good());
    const auto floating_text =
        std::string{std::istreambuf_iterator<char>{floating_stream}, std::istreambuf_iterator<char>{}};
    const auto floating_snapshot = nlohmann::json::parse(floating_text);
    ASSERT_EQ(floating_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(floating_snapshot.at("arguments")[0].at("bytes")[7], 64U);
    EXPECT_EQ(floating_snapshot.at("arguments")[1].at("bytes")[6], 240U);
    EXPECT_EQ(floating_snapshot.at("arguments")[1].at("bytes")[7], 63U);
    ASSERT_TRUE(floating_snapshot.at("expectedReturn").is_object());
    EXPECT_EQ(floating_snapshot.at("expectedReturn").at("bytes")[6], 16U);
    EXPECT_EQ(floating_snapshot.at("expectedReturn").at("bytes")[7], 64U);

    const auto& indexed_result = result->targets[12];
    ASSERT_EQ(indexed_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (indexed_result.diagnostics.empty() ? "No target diagnostics were provided."
                                               : indexed_result.diagnostics.front().message);
    ASSERT_EQ(indexed_result.snapshots_created, 1U);
    ASSERT_EQ(indexed_result.snapshot_files.size(), 1U);
    std::ifstream indexed_stream{output_root / "snapshot_indexed_increment" / indexed_result.snapshot_files.front(),
                                 std::ios::binary};
    ASSERT_TRUE(indexed_stream.good());
    const auto indexed_text =
        std::string{std::istreambuf_iterator<char>{indexed_stream}, std::istreambuf_iterator<char>{}};
    const auto indexed_snapshot = nlohmann::json::parse(indexed_text);
    ASSERT_EQ(indexed_snapshot.at("arguments").size(), 2U);
    EXPECT_EQ(indexed_snapshot.at("arguments")[1].at("bytes")[0], 2U);
    ASSERT_EQ(indexed_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(indexed_snapshot.at("inputs")[0].at("path").at("byteOffset"), 8U);
    EXPECT_EQ(indexed_snapshot.at("inputs")[0].at("bytes")[0], 12U);
    ASSERT_EQ(indexed_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(indexed_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 8U);
    EXPECT_EQ(indexed_snapshot.at("expectedOutputs")[0].at("bytes")[0], 13U);
    EXPECT_EQ(indexed_snapshot.at("expectedReturn").at("bytes")[0], 13U);

    // Each selector must retain only the element reached by its observed branch, with the original input bytes and
    // target-computed result paired to that same dynamic invocation.
    const auto& branch_result = result->targets[17];
    ASSERT_EQ(branch_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (branch_result.diagnostics.empty() ? "No target diagnostics were provided."
                                              : branch_result.diagnostics.front().message);
    ASSERT_EQ(branch_result.invocations_scanned, 2U);
    ASSERT_EQ(branch_result.snapshots_created, 2U);
    ASSERT_EQ(branch_result.snapshot_files.size(), 2U);
    std::map<std::uint8_t, std::pair<std::uint64_t, std::uint8_t>> branch_observations;
    for (const auto& snapshot_file : branch_result.snapshot_files) {
        std::ifstream branch_stream{output_root / "snapshot_branch_update" / snapshot_file, std::ios::binary};
        ASSERT_TRUE(branch_stream.good());
        const auto branch_text =
            std::string{std::istreambuf_iterator<char>{branch_stream}, std::istreambuf_iterator<char>{}};
        const auto branch_snapshot = nlohmann::json::parse(branch_text);
        ASSERT_EQ(branch_snapshot.at("arguments").size(), 2U);
        ASSERT_EQ(branch_snapshot.at("inputs").size(), 1U);
        ASSERT_EQ(branch_snapshot.at("expectedOutputs").size(), 1U);
        const auto selector = static_cast<std::uint8_t>(branch_snapshot.at("arguments")[1].at("bytes")[0]);
        const auto offset = branch_snapshot.at("inputs")[0].at("path").at("byteOffset").get<std::uint64_t>();
        const auto input_byte = static_cast<std::uint8_t>(branch_snapshot.at("inputs")[0].at("bytes")[0]);
        const auto output_byte = static_cast<std::uint8_t>(branch_snapshot.at("expectedOutputs")[0].at("bytes")[0]);
        branch_observations.emplace(selector, std::pair{offset, input_byte});
        if (selector == 0U) {
            EXPECT_EQ(offset, 0U);
            EXPECT_EQ(input_byte, 11U);
            EXPECT_EQ(branch_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 0U);
            EXPECT_EQ(output_byte, 13U);
            EXPECT_EQ(branch_snapshot.at("expectedReturn").at("bytes")[0], 13U);
        } else {
            EXPECT_EQ(selector, 1U);
            EXPECT_EQ(offset, 4U);
            EXPECT_EQ(input_byte, 44U);
            EXPECT_EQ(branch_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 4U);
            EXPECT_EQ(output_byte, 47U);
            EXPECT_EQ(branch_snapshot.at("expectedReturn").at("bytes")[0], 47U);
        }
    }
    ASSERT_EQ(branch_observations.size(), 2U);
    EXPECT_TRUE(branch_observations.contains(0U));
    EXPECT_TRUE(branch_observations.contains(1U));

    // Zero iterations still read the return value but do not invent a write, while repeated iterations collapse to
    // one entry input and one final output range for the repeatedly updated scalar.
    const auto& loop_result = result->targets[18];
    ASSERT_EQ(loop_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (loop_result.diagnostics.empty() ? "No target diagnostics were provided."
                                            : loop_result.diagnostics.front().message);
    ASSERT_EQ(loop_result.invocations_scanned, 3U);
    ASSERT_EQ(loop_result.snapshots_created, 3U);
    ASSERT_EQ(loop_result.snapshot_files.size(), 3U);
    std::map<std::uint32_t, std::uint8_t> loop_returns;
    for (const auto& snapshot_file : loop_result.snapshot_files) {
        std::ifstream loop_stream{output_root / "snapshot_loop_increment" / snapshot_file, std::ios::binary};
        ASSERT_TRUE(loop_stream.good());
        const auto loop_text =
            std::string{std::istreambuf_iterator<char>{loop_stream}, std::istreambuf_iterator<char>{}};
        const auto loop_snapshot = nlohmann::json::parse(loop_text);
        const auto count = static_cast<std::uint32_t>(loop_snapshot.at("arguments")[1].at("bytes")[0]);
        ASSERT_EQ(loop_snapshot.at("inputs").size(), 1U);
        EXPECT_EQ(loop_snapshot.at("inputs")[0].at("path").at("byteOffset"), 0U);
        const auto entry_byte = static_cast<std::uint8_t>(loop_snapshot.at("inputs")[0].at("bytes")[0]);
        const auto return_byte = static_cast<std::uint8_t>(loop_snapshot.at("expectedReturn").at("bytes")[0]);
        loop_returns.emplace(count, return_byte);
        if (count == 0U) {
            EXPECT_EQ(entry_byte, 7U);
            ASSERT_EQ(loop_snapshot.at("expectedOutputs").size(), 1U);
            EXPECT_EQ(loop_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 0U);
            EXPECT_EQ(loop_snapshot.at("expectedOutputs")[0].at("bytes")[0], entry_byte);
        } else {
            ASSERT_EQ(loop_snapshot.at("expectedOutputs").size(), 1U);
            EXPECT_EQ(loop_snapshot.at("expectedOutputs")[0].at("path").at("byteOffset"), 0U);
            EXPECT_EQ(loop_snapshot.at("expectedOutputs")[0].at("bytes")[0], entry_byte + count);
            EXPECT_EQ(return_byte, entry_byte + count);
        }
    }
    ASSERT_EQ(loop_returns.size(), 3U);
    EXPECT_EQ(loop_returns.at(0U), 7U);
    EXPECT_EQ(loop_returns.at(1U), 11U);
    EXPECT_EQ(loop_returns.at(4U), 24U);

    // The known-root field load yields a leaf pointer that must remain rooted through both nested loop back edges.
    const auto& nested_loop_result = result->targets[19];
    ASSERT_EQ(nested_loop_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (nested_loop_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                   : nested_loop_result.diagnostics.front().message);
    ASSERT_EQ(nested_loop_result.invocations_scanned, 1U);
    ASSERT_EQ(nested_loop_result.snapshots_created, 1U);
    ASSERT_EQ(nested_loop_result.snapshot_files.size(), 1U);
    std::ifstream nested_loop_stream{
        output_root / "snapshot_nested_loop_increment" / nested_loop_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(nested_loop_stream.good());
    const auto nested_loop_text =
        std::string{std::istreambuf_iterator<char>{nested_loop_stream}, std::istreambuf_iterator<char>{}};
    const auto nested_loop_snapshot = nlohmann::json::parse(nested_loop_text);
    ASSERT_EQ(nested_loop_snapshot.at("arguments")[1].at("bytes")[0], 2U);
    ASSERT_EQ(nested_loop_snapshot.at("objects").size(), 2U) << nested_loop_snapshot.dump(2);
    ASSERT_EQ(nested_loop_snapshot.at("pointerEdges").size(), 1U);
    const auto nested_loop_input = std::ranges::find_if(
        nested_loop_snapshot.at("inputs"), [](const auto& input) { return input.at("path").at("steps").size() == 2U; });
    ASSERT_NE(nested_loop_input, nested_loop_snapshot.at("inputs").end());
    EXPECT_EQ(nested_loop_input->at("bytes")[0], 30U);
    ASSERT_EQ(nested_loop_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(nested_loop_snapshot.at("expectedOutputs")[0].at("path").at("steps").size(), 2U);
    EXPECT_EQ(nested_loop_snapshot.at("expectedOutputs")[0].at("bytes")[0], 36U);
    EXPECT_EQ(nested_loop_snapshot.at("expectedReturn").at("bytes")[0], 36U);

    // The real callee-entry callbacks must use positional XMM classes in slots two/four and stack slots five/six.
    const auto& six_argument_result = result->targets[20];
    ASSERT_EQ(six_argument_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (six_argument_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                    : six_argument_result.diagnostics.front().message);
    ASSERT_EQ(six_argument_result.invocations_scanned, 1U);
    ASSERT_EQ(six_argument_result.snapshots_created, 1U);
    ASSERT_EQ(six_argument_result.snapshot_files.size(), 1U);
    std::ifstream six_argument_stream{
        output_root / "snapshot_calls_six_external" / six_argument_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(six_argument_stream.good());
    const auto six_argument_text =
        std::string{std::istreambuf_iterator<char>{six_argument_stream}, std::istreambuf_iterator<char>{}};
    const auto six_argument_snapshot = nlohmann::json::parse(six_argument_text);
    ASSERT_EQ(six_argument_snapshot.at("arguments").size(), 6U);
    ASSERT_EQ(six_argument_snapshot.at("mockCalls").size(), 1U);
    const auto& six_argument_mock = six_argument_snapshot.at("mockCalls")[0];
    ASSERT_EQ(six_argument_mock.at("arguments").size(), 6U);
    const std::array<std::vector<std::uint8_t>, 6U> expected_argument_bytes{
        std::vector<std::uint8_t>{1U, 0U, 0U, 0U}, std::vector<std::uint8_t>{0U, 0U, 0U, 0U, 0U, 0U, 0U, 64U},
        std::vector<std::uint8_t>{3U, 0U, 0U, 0U}, std::vector<std::uint8_t>{0U, 0U, 128U, 64U},
        std::vector<std::uint8_t>{5U, 0U, 0U, 0U}, std::vector<std::uint8_t>{0U, 0U, 0U, 0U, 0U, 0U, 24U, 64U},
    };
    for (std::size_t ordinal = 0U; ordinal < expected_argument_bytes.size(); ++ordinal) {
        EXPECT_EQ(six_argument_snapshot.at("arguments")[ordinal].at("bytes"), expected_argument_bytes[ordinal]);
        EXPECT_EQ(six_argument_mock.at("arguments")[ordinal].at("bytes"), expected_argument_bytes[ordinal]);
    }
    EXPECT_EQ(six_argument_mock.at("callee").at("relativeEntry"), six_callee_rva);
    EXPECT_EQ(six_argument_mock.at("result").at("bytes")[0], 21U);
    EXPECT_EQ(six_argument_snapshot.at("expectedReturn").at("bytes")[0], 22U);

    // Four stack-passed scalar arguments must retain their ordinals on both the target and its direct mock call.
    const auto& eight_argument_result = result->targets[25];
    ASSERT_EQ(eight_argument_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (eight_argument_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                      : eight_argument_result.diagnostics.front().message);
    ASSERT_EQ(eight_argument_result.invocations_scanned, 1U);
    ASSERT_EQ(eight_argument_result.snapshots_created, 1U);
    ASSERT_EQ(eight_argument_result.snapshot_files.size(), 1U);
    std::ifstream eight_argument_stream{
        output_root / "snapshot_calls_eight_external" / eight_argument_result.snapshot_files.front(), std::ios::binary};
    ASSERT_TRUE(eight_argument_stream.good());
    const auto eight_argument_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{eight_argument_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(eight_argument_snapshot.at("arguments").size(), 8U);
    ASSERT_EQ(eight_argument_snapshot.at("mockCalls").size(), 1U);
    const auto& eight_argument_mock = eight_argument_snapshot.at("mockCalls")[0];
    ASSERT_EQ(eight_argument_mock.at("arguments").size(), 8U);
    for (std::size_t ordinal = 0U; ordinal < 8U; ++ordinal) {
        const std::vector<std::uint8_t> expected_bytes{static_cast<std::uint8_t>(ordinal + 1U), 0U, 0U, 0U};
        EXPECT_EQ(eight_argument_snapshot.at("arguments")[ordinal].at("bytes"), expected_bytes)
            << "Target positional input " << ordinal << " was captured incorrectly.";
        EXPECT_EQ(eight_argument_mock.at("arguments")[ordinal].at("bytes"), expected_bytes)
            << "Mock positional input " << ordinal << " was captured incorrectly.";
    }
    EXPECT_EQ(eight_argument_mock.at("callee").at("relativeEntry"), eight_callee_rva);
    EXPECT_EQ(eight_argument_mock.at("result").at("bytes"), (std::vector<std::uint8_t>{36U, 0U, 0U, 0U}));
    EXPECT_EQ(eight_argument_snapshot.at("expectedReturn").at("bytes"), (std::vector<std::uint8_t>{37U, 0U, 0U, 0U}));

    // Stack pointers must normalize to the register-rooted object graph, preserving nulls and shared aliases.
    const auto& stack_pointer_graph_result = result->targets[26];
    ASSERT_EQ(stack_pointer_graph_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (stack_pointer_graph_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                           : stack_pointer_graph_result.diagnostics.front().message);
    ASSERT_EQ(stack_pointer_graph_result.snapshot_files.size(), 1U);
    std::ifstream stack_pointer_graph_stream{output_root / "snapshot_stack_pointer_graph" /
                                                 stack_pointer_graph_result.snapshot_files.front(),
                                             std::ios::binary};
    ASSERT_TRUE(stack_pointer_graph_stream.good());
    const auto stack_pointer_graph_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{stack_pointer_graph_stream}, std::istreambuf_iterator<char>{}});
    const auto& stack_graph_arguments = stack_pointer_graph_snapshot.at("arguments");
    ASSERT_EQ(stack_graph_arguments.size(), 8U);
    EXPECT_EQ(stack_graph_arguments[4].at("kind"), "null_pointer");
    EXPECT_EQ(stack_graph_arguments[2].at("kind"), "object_pointer");
    EXPECT_EQ(stack_graph_arguments[5].at("kind"), "object_pointer");
    EXPECT_EQ(stack_graph_arguments[6].at("kind"), "object_pointer");
    EXPECT_EQ(stack_graph_arguments[7].at("kind"), "object_pointer");
    EXPECT_TRUE(stack_graph_arguments[2].at("bytes").empty());
    EXPECT_TRUE(stack_graph_arguments[5].at("bytes").empty());
    EXPECT_TRUE(stack_graph_arguments[6].at("bytes").empty());
    EXPECT_TRUE(stack_graph_arguments[7].at("bytes").empty());
    EXPECT_EQ(stack_graph_arguments[2].at("object"), stack_graph_arguments[5].at("object"));
    EXPECT_EQ(stack_graph_arguments[6].at("object"), stack_graph_arguments[7].at("object"));
    ASSERT_EQ(stack_pointer_graph_snapshot.at("objects").size(), 2U);
    ASSERT_EQ(stack_pointer_graph_snapshot.at("pointerEdges").size(), 1U);
    EXPECT_EQ(stack_pointer_graph_snapshot.at("pointerEdges")[0].at("sourceObjectId"),
              stack_graph_arguments[2].at("object").at("objectId"));
    EXPECT_EQ(stack_pointer_graph_snapshot.at("pointerEdges")[0].at("target"), stack_graph_arguments[6].at("object"));
    ASSERT_EQ(stack_pointer_graph_snapshot.at("inputs").size(), 2U);
    std::set<std::uint32_t> stack_graph_input_roots;
    for (const auto& input : stack_pointer_graph_snapshot.at("inputs")) {
        stack_graph_input_roots.insert(input.at("path").at("root").at("argumentIndex").get<std::uint32_t>());
        EXPECT_EQ(input.at("bytes"), (std::vector<std::uint8_t>{94U, 0U, 0U, 0U}));
    }
    EXPECT_EQ(stack_graph_input_roots, (std::set<std::uint32_t>{5U, 6U}));
    ASSERT_EQ(stack_pointer_graph_snapshot.at("expectedOutputs").size(), 2U);
    std::set<std::uint32_t> stack_graph_output_roots;
    for (const auto& output : stack_pointer_graph_snapshot.at("expectedOutputs")) {
        stack_graph_output_roots.insert(output.at("path").at("root").at("argumentIndex").get<std::uint32_t>());
        EXPECT_EQ(output.at("bytes"), (std::vector<std::uint8_t>{95U, 0U, 0U, 0U}));
    }
    EXPECT_EQ(stack_graph_output_roots, (std::set<std::uint32_t>{5U, 6U}));
    EXPECT_EQ(stack_pointer_graph_snapshot.at("expectedReturn").at("bytes"),
              (std::vector<std::uint8_t>{96U, 0U, 0U, 0U}));

    // A typed pointer loaded from the fifth stack ABI slot must become argument root four, never an RSP-based object.
    const auto& fifth_pointer_result = result->targets[21];
    ASSERT_EQ(fifth_pointer_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (fifth_pointer_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                     : fifth_pointer_result.diagnostics.front().message);
    ASSERT_EQ(fifth_pointer_result.snapshots_created, 1U);
    ASSERT_EQ(fifth_pointer_result.snapshot_files.size(), 1U);
    std::ifstream fifth_pointer_stream{output_root / "snapshot_increment_fifth_pointer" /
                                           fifth_pointer_result.snapshot_files.front(),
                                       std::ios::binary};
    ASSERT_TRUE(fifth_pointer_stream.good());
    const auto fifth_pointer_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{fifth_pointer_stream}, std::istreambuf_iterator<char>{}});
    ASSERT_EQ(fifth_pointer_snapshot.at("arguments").size(), 5U);
    EXPECT_EQ(fifth_pointer_snapshot.at("arguments")[4].at("kind"), "object_pointer");
    ASSERT_EQ(fifth_pointer_snapshot.at("inputs").size(), 1U);
    EXPECT_EQ(fifth_pointer_snapshot.at("inputs")[0].at("path").at("root").at("kind"), "function_argument");
    EXPECT_EQ(fifth_pointer_snapshot.at("inputs")[0].at("path").at("root").at("argumentIndex"), 4U);
    EXPECT_EQ(fifth_pointer_snapshot.at("inputs")[0].at("bytes")[0], 52U);
    ASSERT_EQ(fifth_pointer_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(fifth_pointer_snapshot.at("expectedOutputs")[0].at("bytes")[0], 53U);
    EXPECT_EQ(fifth_pointer_snapshot.at("expectedReturn").at("bytes")[0], 53U);

    // The same stack pointer is normalized as target argument four and mock argument four. Since the target overwrites
    // the original byte before reading it, that trace-entry byte is not input; only the later mock mutation is
    // replayed.
    const auto& fifth_pointer_effect_result = result->targets[22];
    ASSERT_EQ(fifth_pointer_effect_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (fifth_pointer_effect_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                            : fifth_pointer_effect_result.diagnostics.front().message);
    ASSERT_EQ(fifth_pointer_effect_result.snapshots_created, 1U);
    ASSERT_EQ(fifth_pointer_effect_result.snapshot_files.size(), 1U);
    std::ifstream fifth_pointer_effect_stream{output_root / "snapshot_observe_fifth_pointer_effect" /
                                                  fifth_pointer_effect_result.snapshot_files.front(),
                                              std::ios::binary};
    ASSERT_TRUE(fifth_pointer_effect_stream.good());
    const auto fifth_pointer_effect_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{fifth_pointer_effect_stream}, std::istreambuf_iterator<char>{}});
    EXPECT_TRUE(fifth_pointer_effect_snapshot.at("inputs").empty());
    ASSERT_EQ(fifth_pointer_effect_snapshot.at("mockCalls").size(), 1U);
    const auto& fifth_pointer_mock = fifth_pointer_effect_snapshot.at("mockCalls")[0];
    EXPECT_EQ(fifth_pointer_mock.at("callee").at("relativeEntry"), fifth_pointer_effect_callee_rva);
    ASSERT_EQ(fifth_pointer_mock.at("arguments").size(), 5U);
    EXPECT_EQ(fifth_pointer_mock.at("arguments")[4].at("kind"), "object_pointer");
    ASSERT_EQ(fifth_pointer_mock.at("effects").size(), 1U);
    EXPECT_EQ(fifth_pointer_mock.at("effects")[0].at("path").at("root").at("kind"), "mock_argument");
    EXPECT_EQ(fifth_pointer_mock.at("effects")[0].at("path").at("root").at("callArgumentIndex"), 4U);
    EXPECT_EQ(fifth_pointer_mock.at("effects")[0].at("bytes")[0], 75U);
    ASSERT_EQ(fifth_pointer_effect_snapshot.at("expectedOutputs").size(), 1U);
    EXPECT_EQ(fifth_pointer_effect_snapshot.at("expectedOutputs")[0].at("bytes")[0], 75U);
    EXPECT_EQ(fifth_pointer_effect_snapshot.at("expectedReturn").at("bytes")[0], 75U);

    // The same CALLIND instruction resolves to different stable same-image callees, and each result stays paired
    // with the selector and argument of its own target invocation.
    const auto& indirect_dispatch_result = result->targets[23];
    ASSERT_EQ(indirect_dispatch_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (indirect_dispatch_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                         : indirect_dispatch_result.diagnostics.front().message);
    ASSERT_EQ(indirect_dispatch_result.invocations_scanned, 2U);
    ASSERT_EQ(indirect_dispatch_result.snapshots_created, 2U);
    ASSERT_EQ(indirect_dispatch_result.snapshot_files.size(), 2U);
    bool saw_mask_target{};
    bool saw_bias_target{};
    // Snapshot scalar bytes use little-endian order; this helper reconstructs only the four bytes used by the fixture.
    const auto read_u32_bytes = [](const nlohmann::json& value) {
        const auto bytes = value.get<std::vector<std::uint8_t>>();
        std::uint32_t result_value{};
        for (std::size_t index = 0U; index < bytes.size() && index < sizeof(result_value); ++index)
            result_value |= static_cast<std::uint32_t>(bytes[index]) << (index * 8U);
        return result_value;
    };
    for (const auto& filename : indirect_dispatch_result.snapshot_files) {
        std::ifstream indirect_stream{output_root / "snapshot_indirect_dispatch" / filename, std::ios::binary};
        ASSERT_TRUE(indirect_stream.good());
        const auto indirect_snapshot = nlohmann::json::parse(
            std::string{std::istreambuf_iterator<char>{indirect_stream}, std::istreambuf_iterator<char>{}});
        ASSERT_EQ(indirect_snapshot.at("arguments").size(), 2U);
        ASSERT_EQ(indirect_snapshot.at("mockCalls").size(), 1U);
        const auto& mock_call = indirect_snapshot.at("mockCalls")[0];
        ASSERT_EQ(mock_call.at("arguments").size(), 1U);
        const auto actual_callee = mock_call.at("callee").at("relativeEntry").get<std::uint64_t>();
        const auto input = read_u32_bytes(indirect_snapshot.at("arguments")[0].at("bytes"));
        const auto selector = read_u32_bytes(indirect_snapshot.at("arguments")[1].at("bytes"));
        if (actual_callee == callback_mask_rva) {
            saw_mask_target = true;
            EXPECT_EQ(selector, 0U);
            EXPECT_EQ(input, 0x12345678U);
            const auto callback_result = (input ^ 0xffa5a5a5U) & 0x00ffffffU;
            EXPECT_EQ(read_u32_bytes(mock_call.at("result").at("bytes")), callback_result);
            EXPECT_EQ(read_u32_bytes(indirect_snapshot.at("expectedReturn").at("bytes")), callback_result + 1U);
        } else if (actual_callee == callback_bias_rva) {
            saw_bias_target = true;
            EXPECT_EQ(selector, 1U);
            EXPECT_EQ(input, 0x10203040U);
            const auto callback_result = input + 17U;
            EXPECT_EQ(read_u32_bytes(mock_call.at("result").at("bytes")), callback_result);
            EXPECT_EQ(read_u32_bytes(indirect_snapshot.at("expectedReturn").at("bytes")), callback_result + 1U);
        } else {
            ADD_FAILURE() << "TTD resolved an unexpected indirect destination RVA 0x" << std::hex << actual_callee;
        }
    }
    EXPECT_TRUE(saw_mask_target);
    EXPECT_TRUE(saw_bias_target);

    // One real C++ virtual callsite resolves to both exported overrides; the vtable stays trace-only while the
    // caller-owned state retains its entry bytes and the method's mutation remains an ordered mock effect.
    const auto& virtual_dispatch_result = result->targets[24];
    ASSERT_EQ(virtual_dispatch_result.status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (virtual_dispatch_result.diagnostics.empty() ? "No target diagnostics were provided."
                                                        : virtual_dispatch_result.diagnostics.front().message);
    ASSERT_EQ(virtual_dispatch_result.invocations_scanned, 2U);
    std::string virtual_dispatch_diagnostic_text;
    for (const auto& item : virtual_dispatch_result.diagnostics)
        virtual_dispatch_diagnostic_text += std::format("{}; ", item.message);
    ASSERT_EQ(virtual_dispatch_result.snapshots_created, 2U) << virtual_dispatch_diagnostic_text;
    ASSERT_EQ(virtual_dispatch_result.snapshot_files.size(), 2U);
    bool saw_player_override{};
    bool saw_npc_override{};
    for (const auto& filename : virtual_dispatch_result.snapshot_files) {
        std::ifstream virtual_stream{output_root / "snapshot_virtual_dispatch" / filename, std::ios::binary};
        ASSERT_TRUE(virtual_stream.good());
        const auto virtual_snapshot = nlohmann::json::parse(
            std::string{std::istreambuf_iterator<char>{virtual_stream}, std::istreambuf_iterator<char>{}});
        ASSERT_EQ(virtual_snapshot.at("inputs").size(), 1U) << virtual_snapshot.dump(2);
        const auto& state_input = virtual_snapshot.at("inputs")[0];
        EXPECT_EQ(state_input.at("path").at("root").at("kind"), "function_argument");
        EXPECT_EQ(state_input.at("path").at("root").at("argumentIndex"), 0U);
        EXPECT_EQ(state_input.at("path").at("byteOffset"), 8U);
        ASSERT_EQ(virtual_snapshot.at("arguments").size(), 2U);
        EXPECT_EQ(virtual_snapshot.at("arguments")[0].at("kind"), "object_pointer");
        ASSERT_EQ(virtual_snapshot.at("mockCalls").size(), 1U);
        const auto& mock_call = virtual_snapshot.at("mockCalls")[0];
        ASSERT_EQ(mock_call.at("arguments").size(), 2U);
        EXPECT_EQ(mock_call.at("arguments")[0].at("kind"), "object_pointer");
        EXPECT_EQ(mock_call.at("arguments")[0].at("object"), virtual_snapshot.at("arguments")[0].at("object"));
        EXPECT_EQ(read_u32_bytes(mock_call.at("arguments")[1].at("bytes")), 5U);
        ASSERT_EQ(mock_call.at("effects").size(), 1U);
        const auto& effect = mock_call.at("effects")[0];
        EXPECT_EQ(effect.at("path").at("root").at("kind"), "mock_argument");
        EXPECT_EQ(effect.at("path").at("root").at("callArgumentIndex"), 0U);
        EXPECT_EQ(effect.at("path").at("byteOffset"), 8U);
        const auto method_rva = mock_call.at("callee").at("relativeEntry").get<std::uint64_t>();
        if (method_rva == virtual_player_rva) {
            saw_player_override = true;
            EXPECT_EQ(read_u32_bytes(state_input.at("bytes")), 7U);
            EXPECT_EQ(read_u32_bytes(mock_call.at("result").at("bytes")), 25U);
            EXPECT_EQ(read_u32_bytes(effect.at("bytes")), 12U);
            EXPECT_EQ(read_u32_bytes(virtual_snapshot.at("expectedReturn").at("bytes")), 37U);
        } else if (method_rva == virtual_npc_rva) {
            saw_npc_override = true;
            EXPECT_EQ(read_u32_bytes(state_input.at("bytes")), 29U);
            EXPECT_EQ(read_u32_bytes(mock_call.at("result").at("bytes")), 35U);
            EXPECT_EQ(read_u32_bytes(effect.at("bytes")), 24U);
            EXPECT_EQ(read_u32_bytes(virtual_snapshot.at("expectedReturn").at("bytes")), 59U);
        } else {
            ADD_FAILURE() << "TTD resolved an unexpected virtual override RVA 0x" << std::hex << method_rva;
        }
    }
    EXPECT_TRUE(saw_player_override);
    EXPECT_TRUE(saw_npc_override);

    // The helper waits while a second trace thread mutates the observed global, so the interval audit must reject the
    // otherwise readable snapshot instead of recording a false-positive standalone invocation.
    const auto& concurrent_result = result->targets[13];
    EXPECT_EQ(concurrent_result.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(concurrent_result.invocations_scanned, 1U);
    EXPECT_EQ(concurrent_result.snapshots_created, 0U);
    EXPECT_TRUE(std::ranges::any_of(concurrent_result.diagnostics, [](const auto& item) {
        return item.code == core::SnapshotDiagnosticCode::non_hermetic_state &&
               item.message.find("Another trace thread wrote memory reachable") != std::string::npos;
    }));

    // The eight-byte type remains unresolved, but fixed-offset loads and stores prove that this positional value is an
    // object address; the isolated snapshot must preserve its object identity instead of serializing the trace VA.
    auto unresolved_pointer = make_pointer_target(executable, output_root / "snapshot_unknown_pointer", pointer_rva);
    unresolved_pointer.function.signature->parameters[0].type = core::DataTypeId{"undefined8"};
    unresolved_pointer.function.signature->parameters[0].indirect = true;
    unresolved_pointer.parameter_types[0] =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::unknown, 8U, false};
    unresolved_pointer.prototype_fingerprint = "snapshot_increment(undefined8-indirect)->u32-v1";
    core::contracts::TraceTestSnapshotRequest unresolved_pointer_request;
    unresolved_pointer_request.trace_path = trace;
    unresolved_pointer_request.targets.push_back(std::move(unresolved_pointer));
    core::contracts::OperationContext unresolved_pointer_context;
    unresolved_pointer_context.operation_id = core::OperationId{"snapshot-unknown-pointer-rejection"};
    const auto unresolved_pointer_result = (*service)
                                               ->create_function_test_snapshots(std::move(unresolved_pointer_request),
                                                                                std::move(unresolved_pointer_context))
                                               .get();
    ASSERT_TRUE(unresolved_pointer_result) << unresolved_pointer_result.error().message;
    ASSERT_EQ(unresolved_pointer_result->targets.size(), 1U);
    ASSERT_EQ(unresolved_pointer_result->targets[0].status, core::contracts::TraceTestSnapshotTargetStatus::created)
        << (unresolved_pointer_result->targets[0].diagnostics.empty()
                ? "No target diagnostics were provided."
                : unresolved_pointer_result->targets[0].diagnostics.front().message);
    ASSERT_EQ(unresolved_pointer_result->targets[0].snapshots_created, 1U);
    ASSERT_EQ(unresolved_pointer_result->targets[0].snapshot_files.size(), 1U);
    std::ifstream unresolved_pointer_stream{output_root / "snapshot_unknown_pointer" /
                                                unresolved_pointer_result->targets[0].snapshot_files.front(),
                                            std::ios::binary};
    ASSERT_TRUE(unresolved_pointer_stream.good());
    const auto unresolved_pointer_snapshot = nlohmann::json::parse(
        std::string{std::istreambuf_iterator<char>{unresolved_pointer_stream}, std::istreambuf_iterator<char>{}});
    EXPECT_EQ(unresolved_pointer_snapshot.at("arguments")[0].at("kind"), "object_pointer");
    EXPECT_FALSE(unresolved_pointer_snapshot.at("expectedOutputs").empty());

    // Pointer-sized unknown data with an indirect-parameter marker stays unsupported unless the body proves memory
    // use, preventing a raw address from escaping into a purportedly portable scalar snapshot.
    auto unproven_indirect_value =
        make_scalar_target(executable, output_root / "snapshot_unproven_indirect_value", scalar_rva, add_output_rva);
    unproven_indirect_value.function.signature->parameters[0].indirect = true;
    core::contracts::TraceTestSnapshotRequest unproven_indirect_request;
    unproven_indirect_request.trace_path = trace;
    unproven_indirect_request.targets.push_back(std::move(unproven_indirect_value));
    core::contracts::OperationContext unproven_indirect_context;
    unproven_indirect_context.operation_id = core::OperationId{"snapshot-unproven-indirect-rejection"};
    const auto unproven_indirect_result =
        (*service)
            ->create_function_test_snapshots(std::move(unproven_indirect_request), std::move(unproven_indirect_context))
            .get();
    ASSERT_TRUE(unproven_indirect_result) << unproven_indirect_result.error().message;
    ASSERT_EQ(unproven_indirect_result->targets.size(), 1U);
    EXPECT_EQ(unproven_indirect_result->targets[0].status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    EXPECT_EQ(unproven_indirect_result->targets[0].snapshots_created, 0U);
    EXPECT_TRUE(std::ranges::any_of(unproven_indirect_result->targets[0].diagnostics, [](const auto& item) {
        return item.code == core::SnapshotDiagnosticCode::unsupported_abi &&
               item.message.find("not proven as an object root") != std::string::npos;
    }));
    EXPECT_FALSE(std::filesystem::exists(output_root / "snapshot_unproven_indirect_value"));

    // An aggregate return remains outside the mock ABI; the diagnostic must identify the exact CALL and rejected
    // callee descriptor so the analysis failure can be distinguished from trace or replay failures.
    auto unsupported_callee_return =
        make_direct_call_target(executable, output_root / "snapshot_unsupported_callee_return", caller_rva, callee_rva);
    auto& unsupported_callee = unsupported_callee_return.call_targets.front();
    unsupported_callee.signature.parameters.clear();
    unsupported_callee.parameter_types.clear();
    unsupported_callee.signature.return_type = core::DataTypeId{"snapshot_unsupported_return"};
    unsupported_callee.return_type =
        core::contracts::TraceTestSnapshotAbiType{core::DataTypeKind::structure, 16U, false};
    core::contracts::TraceTestSnapshotRequest unsupported_callee_return_request;
    unsupported_callee_return_request.trace_path = trace;
    unsupported_callee_return_request.targets.push_back(std::move(unsupported_callee_return));
    core::contracts::OperationContext unsupported_callee_return_context;
    unsupported_callee_return_context.operation_id = core::OperationId{"snapshot-unsupported-callee-return"};
    const auto unsupported_callee_return_result =
        (*service)
            ->create_function_test_snapshots(std::move(unsupported_callee_return_request),
                                             std::move(unsupported_callee_return_context))
            .get();
    ASSERT_TRUE(unsupported_callee_return_result) << unsupported_callee_return_result.error().message;
    ASSERT_EQ(unsupported_callee_return_result->targets.size(), 1U);
    const auto& rejected_callee_target = unsupported_callee_return_result->targets.front();
    ASSERT_EQ(rejected_callee_target.status, core::contracts::TraceTestSnapshotTargetStatus::unsupported);
    ASSERT_FALSE(rejected_callee_target.diagnostics.empty());
    const auto& callee_diagnostic = rejected_callee_target.diagnostics.front().message;
    // The TTD callback identifies the executed call among repeated same-callee sites; assert the useful boundary
    // details without assuming the synthetic function-entry RVA is also the machine call RVA.
    EXPECT_NE(callee_diagnostic.find("Direct callee ABI rejected at CALL instruction 0x"), std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("p-code="), std::string::npos) << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("fallthrough=0x"), std::string::npos) << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find(std::format("callee='{}'+RVA 0x{:x}", executable.filename().string(), callee_rva)),
              std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("architecture='x86:LE:64:default', pointerWidth=64"), std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("argumentCount=0, parameterABI=[]"), std::string::npos) << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("return={kind=structure, width=16B, type='snapshot_unsupported_return', "
                                     "declaredStorage=none}"),
              std::string::npos)
        << callee_diagnostic;
    EXPECT_NE(callee_diagnostic.find("reason:"), std::string::npos) << callee_diagnostic;
    std::filesystem::remove_all(output_root, ignored);
#endif
}

} // namespace
} // namespace recode::services::debugger::win_ttd::analysis::tests
