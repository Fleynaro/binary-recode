// Module purpose: This module verifies the P-Code service from arithmetic through calls, memory layouts, snapshot
// hooks, process/thread isolation, observations, and debugger stepping. Each case exercises the public decoder adapter
// and VM contract so the test suite protects the same boundary used by runtime callers.
module;

#include <gtest/gtest.h>

export module pcode_emulator_tests;

import recode.core;
import recode.service.pcode_emulator.machine;
import recode.observability.telemetry;
import std;

namespace recode::services::pcode_emulator::tests {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Encodes one unsigned little-endian value into the width used by a P-Code varnode.
/// @param value Unsigned scalar used by the test instruction.
/// @param width Number of bytes represented by the P-Code value.
/// @return Byte vector with the least-significant byte first.
[[nodiscard]] std::vector<std::uint8_t> bytes(std::uint64_t value, std::size_t width = 8U) {
    std::vector<std::uint8_t> result(width);
    for (std::size_t index = 0; index < width; ++index)
        result[index] = static_cast<std::uint8_t>(value >> (index * 8U));
    return result;
}

/// Builds one register-bank location consumed or produced by decoded P-Code.
/// @param offset Byte offset in the architecture register bank.
/// @param width Exact varnode size in bytes.
/// @return Canonical decoder storage location.
[[nodiscard]] core::StorageLocation reg_loc(std::uint64_t offset, std::uint32_t width = 8U) {
    return core::StorageLocation{"register", offset, width};
}

/// Builds one immutable P-Code constant from its encoded offset.
/// @param value Numeric constant stored in the constant-space offset.
/// @param width Exact constant width in bytes.
/// @return Canonical decoder storage location.
[[nodiscard]] core::StorageLocation constant(std::uint64_t value, std::uint32_t width = 8U) {
    return core::StorageLocation{"const", value, width};
}

/// Creates one decoded P-Code operation with stable sequence metadata.
/// @param opcode Operation semantics supplied by the canonical decoder vocabulary.
/// @param output Optional destination register or temporary.
/// @param inputs Ordered source values consumed by the operation.
/// @param memory_space Address space selected by a LOAD or STORE operation.
/// @param sequence Position inside the containing original instruction.
/// @return Canonical operation snapshot.
[[nodiscard]] core::PcodeOp op(core::PcodeOpcode opcode, std::optional<core::StorageLocation> output,
                               std::vector<core::StorageLocation> inputs = {},
                               std::optional<core::AddressSpaceId> memory_space = std::nullopt,
                               std::size_t sequence = 0U) {
    return core::PcodeOp{opcode, std::move(output), std::move(inputs), std::move(memory_space), sequence};
}

/// Groups test operations under separate original machine instruction addresses.
/// @param groups Ordered operation lists, one for each original instruction.
/// @param first_address Address assigned to the first group.
/// @return Decoder records ready for the public VM-program adapter.
[[nodiscard]] std::vector<core::DecodedInstruction>
instructions(std::vector<std::vector<core::PcodeOp>> groups, std::uint64_t first_address = 0x1000U) {
    std::vector<core::DecodedInstruction> result;
    result.reserve(groups.size());
    for (std::size_t index = 0; index < groups.size(); ++index) {
        core::DecodedInstruction instruction{first_address + index * 0x10U, 1U, "test", "test instruction",
                                             std::move(groups[index])};
        instruction.bytes = {0x90U};
        result.push_back(std::move(instruction));
    }
    return result;
}

/// Creates the register bank used by the arithmetic and memory tests.
/// @param initial Initial values indexed by the register name.
/// @return One thread with fixed register-bank offsets and a private stack mapping.
[[nodiscard]] contracts::VmInitialState initial_state(
    std::map<std::string, std::uint64_t, std::less<>> initial = {},
    std::vector<contracts::VmMemoryMapping> memory = {}) {
    const auto make_register = [&](std::string name, std::uint64_t offset) {
        contracts::VmRegisterValue value;
        value.name = std::move(name);
        value.storage_space = "register";
        value.storage_offset = offset;
        value.bytes = bytes(initial[value.name]);
        return value;
    };
    contracts::VmThreadState thread;
    thread.id = "thread-1";
    thread.name = "main";
    thread.registers = {make_register("RAX", 0U), make_register("RBX", 8U), make_register("RCX", 16U),
                        make_register("RDX", 24U), make_register("RSP", 32U), make_register("RBP", 40U)};
    thread.stack_base = 0x7000U;
    thread.stack_size = 0x1000U;
    thread.stack_pointer = 0x7800U;
    contracts::VmProcessState process;
    process.id = "process-1";
    process.image = "fixture";
    process.memory = std::move(memory);
    process.threads.push_back(std::move(thread));
    return contracts::VmInitialState{{std::move(process)}};
}

/// Creates a machine session through the same decoder adapter used by runtime execution.
/// @param groups Original instruction groups and their ordered P-Code operations.
/// @param state Complete test process/thread/memory state copied into the session.
/// @param limits Optional execution limits that make loops deterministic.
/// @param observer Optional event sink used to verify execution observation.
/// @param sources Optional source mapping aligned one-to-one with instruction groups.
/// @return Owning VM session, throwing a test failure when program/state validation fails.
[[nodiscard]] std::shared_ptr<contracts::IVirtualMachineSession> make_session(
    std::vector<std::vector<core::PcodeOp>> groups, contracts::VmInitialState state,
    contracts::VmExecutionLimits limits = {}, contracts::VmExecutionObserver observer = {},
    std::vector<std::optional<contracts::VmSourceLocation>> sources = {}) {
    auto decoded = instructions(std::move(groups));
    auto program = vm_program_from_decoded(decoded, "pcode-test", sources);
    if (!program)
        throw std::runtime_error(program.error().message);
    auto machine = create_pcode_machine();
    auto session = machine->create_session(std::move(*program), std::move(state), limits, std::move(observer));
    if (!session)
        throw std::runtime_error(session.error().message);
    return std::move(*session);
}

/// Reads one named register as an unsigned little-endian scalar after a session operation.
/// @param session Machine session whose current thread owns the register.
/// @param name Stable register name selected by the test.
/// @return Numeric value or a test exception when inspection fails.
[[nodiscard]] std::uint64_t register_value(const contracts::IVirtualMachineSession& session, std::string_view name) {
    auto value = session.read_register(name);
    if (!value)
        throw std::runtime_error(value.error().message);
    std::uint64_t result{};
    for (std::size_t index = 0; index < value->size(); ++index)
        result |= static_cast<std::uint64_t>((*value)[index]) << (index * 8U);
    return result;
}

/// Runs one operation on a prepared session and asserts its deterministic stop category.
/// @param session Machine session whose program should complete.
/// @return Stop reason produced by the emulator.
[[nodiscard]] contracts::VmStopReason run_to_stop(contracts::IVirtualMachineSession& session) {
    auto result = session.continue_execution({});
    if (!result)
        throw std::runtime_error(result.error().message);
    return *result;
}

/// Verifies that COPY and bounded integer addition update the selected register bank.
/// The register offset and byte width are checked together because the generic VM keeps raw values architecture-neutral.
TEST(PcodeEmulator, MovesAndAddsBoundedIntegerValues) {
    const auto session = make_session(
        {{op(core::PcodeOpcode::copy, reg_loc(0U), {constant(5U)}),
          op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(3U)})}},
        initial_state());

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 8U);
    EXPECT_EQ(stop.operations_executed, 2U);
}

/// Verifies signed comparison and conditional branching across original instruction groups.
/// The branch must use the condition varnode and preserve the correct sequential fall-through when false.
TEST(PcodeEmulator, ComparesSignedValuesAndTakesConditionalBranch) {
    const auto session = make_session(
        {{op(core::PcodeOpcode::int_sless, reg_loc(8U), {reg_loc(0U), constant(0U)})},
         {op(core::PcodeOpcode::cbranch, std::nullopt, {constant(0x1030U), reg_loc(8U)})},
         {op(core::PcodeOpcode::copy, reg_loc(16U), {constant(1U)})},
         {op(core::PcodeOpcode::copy, reg_loc(16U), {constant(2U)})}},
        initial_state({{"RAX", static_cast<std::uint64_t>(-1)}}));

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RCX"), 2U);
}

/// Verifies direct CALL and BRANCH operands encoded in the code address space are treated as destinations.
/// Sleigh stores these targets as `ram` varnodes, so reading their offsets as guest memory would jump to zero.
TEST(PcodeEmulator, UsesCodeSpaceLocationsAsDirectControlFlowTargets) {
    const auto session = make_session(
        {{op(core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"ram", 0x1020U, 8U}})},
         {op(core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", 0x1050U, 8U}})},
         {op(core::PcodeOpcode::copy, reg_loc(0U), {constant(7U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)},
         {op(core::PcodeOpcode::copy, reg_loc(8U), {constant(9U)})},
         {op(core::PcodeOpcode::copy, reg_loc(8U), {constant(11U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)}},
        initial_state());

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 7U);
    EXPECT_EQ(register_value(*session, "RBX"), 11U);
}

/// Verifies LOAD/STORE behavior and zero-filled reads from uninitialized process bytes.
/// The observer receives a warning while the loaded output remains a valid zero scalar.
TEST(PcodeEmulator, LoadsAndStoresMemoryAndWarnsOnUndefinedReads) {
    std::vector<contracts::VmExecutionEventKind> events;
    auto memory = contracts::VmMemoryMapping{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                             std::vector<std::uint8_t>(8U, 0U), std::vector<bool>(8U, false),
                                             true, true, false, "object"};
    auto session = make_session(
        {{op(core::PcodeOpcode::load, reg_loc(0U), {constant(1U), constant(0x2000U)},
             core::AddressSpaceId{"ram"}),
          op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(9U)}),
          op(core::PcodeOpcode::store, std::nullopt,
             {constant(1U), constant(0x2000U), reg_loc(0U)}, core::AddressSpaceId{"ram"})}},
        initial_state({}, {std::move(memory)}), {}, [&](const auto& event) { events.push_back(event.kind); });

    const auto stop = run_to_stop(*session);
    auto stored = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 8U);

    ASSERT_TRUE(stored);
    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 9U);
    EXPECT_EQ(stored->bytes, bytes(9U));
    EXPECT_TRUE(std::ranges::find(events, contracts::VmExecutionEventKind::warning) != events.end());
}

/// Verifies a backward branch cannot exceed the configured operation budget.
/// A self-loop is expected to stop with a budget result instead of consuming unbounded host time.
TEST(PcodeEmulator, StopsBackwardLoopsAtTheOperationBudget) {
    contracts::VmExecutionLimits limits;
    limits.maximum_operations = 7U;
    const auto session = make_session(
        {{op(core::PcodeOpcode::branch, std::nullopt, {constant(0x1000U)})}}, initial_state(), limits);

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::budget_exhausted);
    EXPECT_EQ(stop.operations_executed, 7U);
}

/// Verifies a direct guest call pushes a frame, executes its body, and returns to the caller continuation.
/// The result register written by the callee remains visible after the original call frame resumes.
TEST(PcodeEmulator, CallsGuestFunctionsAndReturnsToTheCaller) {
    const auto session = make_session(
        {{op(core::PcodeOpcode::call, std::nullopt, {constant(0x1020U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)},
         {op(core::PcodeOpcode::copy, reg_loc(0U), {constant(42U)}),
          op(core::PcodeOpcode::return_op, std::nullopt)}},
        initial_state());

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 42U);
}

/// Verifies recursive guest calls can consume and unwind independent call frames.
/// Each recursive activation decrements its argument register until the base case returns.
TEST(PcodeEmulator, SupportsRecursiveGuestCallsAndFrameUnwinding) {
    const auto session = make_session(
        {{op(core::PcodeOpcode::int_equal, reg_loc(8U), {reg_loc(0U), constant(0U)}),
          op(core::PcodeOpcode::cbranch, std::nullopt, {constant(0x1030U), reg_loc(8U)})},
         {op(core::PcodeOpcode::int_sub, reg_loc(0U), {reg_loc(0U), constant(1U)})},
         {op(core::PcodeOpcode::call, std::nullopt, {constant(0x1000U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)}},
        initial_state({{"RAX", 4U}}));

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 0U);
}

/// Verifies structure fields use byte offsets and round-trip through a writable object mapping.
/// A field update must leave bytes outside its selected field unchanged.
TEST(PcodeEmulator, ReadsAndWritesStructureFieldsByByteOffset) {
    auto memory = contracts::VmMemoryMapping{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                             bytes(0x11223344aabbccddU), {}, true, true, false, "structure"};
    const auto session = make_session(
        {{op(core::PcodeOpcode::load, reg_loc(0U, 4U), {constant(1U), constant(0x2004U)},
             core::AddressSpaceId{"ram"}),
          op(core::PcodeOpcode::int_add, reg_loc(0U, 4U), {reg_loc(0U, 4U), constant(1U, 4U)}),
          op(core::PcodeOpcode::store, std::nullopt,
             {constant(1U), constant(0x2004U), reg_loc(0U, 4U)}, core::AddressSpaceId{"ram"})}},
        initial_state({}, {std::move(memory)}));

    const auto stop = run_to_stop(*session);
    auto stored = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 8U);

    ASSERT_TRUE(stored);
    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(stored->bytes, bytes(0x11223345aabbccddU));
}

/// Verifies pointer scaling, indexed element loads, accumulation, and a backward loop over an array.
/// The three array elements are read using their four-byte stride and summed exactly once.
TEST(PcodeEmulator, TraversesAnIndexedArrayAndAccumulatesElements) {
    auto memory = contracts::VmMemoryMapping{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                             {2U, 0U, 0U, 0U, 3U, 0U, 0U, 0U, 5U, 0U, 0U, 0U},
                                             {}, true, true, false, "array"};
    contracts::VmExecutionLimits limits;
    limits.maximum_operations = 64U;
    const auto session = make_session(
        {{op(core::PcodeOpcode::int_less_equal, reg_loc(24U), {constant(3U), reg_loc(8U)})},
         {op(core::PcodeOpcode::cbranch, std::nullopt, {constant(0x1060U), reg_loc(24U)})},
         {op(core::PcodeOpcode::ptradd, reg_loc(32U), {constant(0x2000U), reg_loc(8U), constant(4U)})},
         {op(core::PcodeOpcode::load, reg_loc(40U, 4U), {constant(1U), reg_loc(32U)},
             core::AddressSpaceId{"ram"})},
         {op(core::PcodeOpcode::int_add, reg_loc(16U, 4U), {reg_loc(16U, 4U), reg_loc(40U, 4U)}),
          op(core::PcodeOpcode::int_add, reg_loc(8U), {reg_loc(8U), constant(1U)})},
         {op(core::PcodeOpcode::branch, std::nullopt, {constant(0x1000U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)}},
        initial_state({}, {std::move(memory)}), limits);

    const auto stop = run_to_stop(*session);

    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RCX"), 10U);
    EXPECT_EQ(register_value(*session, "RBX"), 3U);
}

/// Verifies a snapshot-style child call hook applies returned registers and memory effects without entering the callee.
/// The hook's continuation must resume at the caller instruction and the event stream must record the assumption.
TEST(PcodeEmulator, HooksSnapshotCallsAndAppliesRecordedEffects) {
    auto memory = contracts::VmMemoryMapping{core::Address{core::AddressSpaceId{"ram"}, 0x2000U},
                                             std::vector<std::uint8_t>(4U, 0U), {}, true, true, false, "out"};
    const auto session = make_session(
        {{op(core::PcodeOpcode::call, std::nullopt, {constant(0x9000U)})},
         {op(core::PcodeOpcode::return_op, std::nullopt)}},
        initial_state({}, {std::move(memory)}));
    contracts::VmCallHook hook;
    hook.call_site = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    hook.name = "recorded child call";
    hook.invoke = [](const contracts::VmExecutionPosition&) -> core::Result<contracts::VmHookResult> {
        contracts::VmHookResult result;
        result.register_writes.push_back(contracts::VmRegisterWrite{"RAX", bytes(7U)});
        result.memory_writes.push_back(
            contracts::VmMemoryWrite{core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, bytes(0x5aU, 4U)});
        return result;
    };
    ASSERT_TRUE(session->add_call_hook(std::move(hook)));

    const auto stop = run_to_stop(*session);
    auto memory_after = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 4U);

    ASSERT_TRUE(memory_after);
    EXPECT_EQ(stop.kind, contracts::VmStopKind::completed);
    EXPECT_EQ(register_value(*session, "RAX"), 7U);
    EXPECT_EQ(memory_after->bytes, bytes(0x5aU, 4U));
}

/// Verifies process isolation, process-shared memory, thread-local registers, and deterministic observer order.
/// Identical addresses contain different values in two processes while threads in one process see shared RAM.
TEST(PcodeEmulator, IsolatesProcessesAndThreadsAndOrdersObserverEvents) {
    std::vector<contracts::VmExecutionEventKind> observed;
    auto state = initial_state(
        {{"RAX", 1U}},
        {contracts::VmMemoryMapping{core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, bytes(11U, 4U), {},
                                    true, true, false, "global"}});
    auto second_thread = state.processes.front().threads.front();
    second_thread.id = "thread-2";
    second_thread.name = "worker";
    for (auto& reg : second_thread.registers)
        std::ranges::fill(reg.bytes, 0U);
    state.processes.front().threads.push_back(std::move(second_thread));
    contracts::VmProcessState second_process;
    second_process.id = "process-2";
    second_process.image = "second";
    second_process.memory.push_back(contracts::VmMemoryMapping{
        core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, bytes(22U, 4U), {}, true, true, false, "global"});
    auto second_process_thread = state.processes.front().threads.front();
    second_process_thread.id = "thread-3";
    second_process_thread.registers.front().bytes = bytes(99U);
    second_process.threads.push_back(std::move(second_process_thread));
    state.processes.push_back(std::move(second_process));
    const auto session = make_session(
        {{op(core::PcodeOpcode::copy, reg_loc(0U), {constant(5U)})}}, std::move(state), {},
        [&](const auto& event) { observed.push_back(event.kind); });

    auto first_process = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 4U);
    ASSERT_TRUE(first_process);
    ASSERT_TRUE(session->select_thread("thread-2"));
    EXPECT_EQ(register_value(*session, "RAX"), 0U);
    auto shared = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 4U);
    ASSERT_TRUE(shared);
    ASSERT_TRUE(session->select_process("process-2"));
    ASSERT_TRUE(session->select_thread("thread-3"));
    auto second = session->read_memory(core::Address{core::AddressSpaceId{"ram"}, 0x2000U}, 4U);
    ASSERT_TRUE(second);
    EXPECT_EQ(first_process->bytes, bytes(11U, 4U));
    EXPECT_EQ(shared->bytes, bytes(11U, 4U));
    EXPECT_EQ(second->bytes, bytes(22U, 4U));
    EXPECT_EQ(register_value(*session, "RAX"), 99U);

    ASSERT_TRUE(session->select_process("process-1"));
    ASSERT_TRUE(session->select_thread("thread-1"));
    observed.clear();
    auto stepped = session->step(contracts::VmStepGranularity::operation, contracts::VmStepAction::into, {});
    ASSERT_TRUE(stepped);
    ASSERT_GE(observed.size(), 2U);
    EXPECT_EQ(observed[0], contracts::VmExecutionEventKind::operation_started);
    EXPECT_EQ(observed[1], contracts::VmExecutionEventKind::operation_completed);
}

/// Verifies operation, original-instruction, and source-line stepping stop at distinct boundaries.
/// A two-operation instruction exposes its second operation only in operation-level mode.
TEST(PcodeEmulator, StepsAtOperationInstructionAndSourceLineGranularity) {
    auto decoded = instructions(
        {{op(core::PcodeOpcode::copy, reg_loc(0U), {constant(1U)}),
          op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(1U)})},
         {op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(1U)})},
         {op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(1U)})},
         {op(core::PcodeOpcode::int_add, reg_loc(0U), {reg_loc(0U), constant(1U)})}});
    std::vector<std::optional<contracts::VmSourceLocation>> source{
        contracts::VmSourceLocation{"fixture.c", 10U, 1U},
        contracts::VmSourceLocation{"fixture.c", 10U, 1U},
        contracts::VmSourceLocation{"fixture.c", 10U, 1U},
        contracts::VmSourceLocation{"fixture.c", 11U, 1U}};
    auto program = vm_program_from_decoded(decoded, "stepping", source);
    ASSERT_TRUE(program);
    auto machine = create_pcode_machine();
    auto session = machine->create_session(std::move(*program), initial_state());
    ASSERT_TRUE(session);

    auto operation_step =
        (*session)->step(contracts::VmStepGranularity::operation, contracts::VmStepAction::into, {});
    ASSERT_TRUE(operation_step);
    EXPECT_EQ(operation_step->position.operation_index, 1U);
    auto instruction_step =
        (*session)->step(contracts::VmStepGranularity::instruction, contracts::VmStepAction::into, {});
    ASSERT_TRUE(instruction_step);
    EXPECT_EQ(instruction_step->position.instruction.offset, 0x1010U);
    auto source_step =
        (*session)->step(contracts::VmStepGranularity::source_line, contracts::VmStepAction::into, {});
    ASSERT_TRUE(source_step);
    EXPECT_EQ(source_step->position.instruction.offset, 0x1030U);
    EXPECT_EQ(register_value(**session, "RAX"), 4U);
}
} // namespace recode::services::pcode_emulator::tests
