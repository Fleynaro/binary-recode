module;

#include <gtest/gtest.h>

export module recode.services.debugger.win_ttd.tests;

import recode.core;
import recode.service.debugger.win_ttd;
import std;

namespace {
namespace api = recode::core::contracts;
namespace model = recode::core::debugger;

/// Verifies that the replay service exposes the specialized contract rather than the live contract.
TEST(WinTtdReplayContractTest, FactoryCreatesReplaySession) {
    const auto service = recode::services::debugger::win_ttd::create_win_ttd();
    ASSERT_TRUE(service) << service.error().message;
    const auto session = (*service)->create_session();
    ASSERT_TRUE(session) << session.error().message;
    EXPECT_EQ((*session)->state(), model::SessionState::created);
    static_assert(std::derived_from<api::IReplayDebugSession, api::IBaseDebugSession>);
    static_assert(!std::derived_from<api::IReplayDebugSession, api::ILiveDebugSession>);
}

/// Verifies invalid trace paths fail before native engine initialization and preserve a useful diagnostic.
TEST(WinTtdReplayContractTest, RejectsMissingTrace) {
    const auto service = recode::services::debugger::win_ttd::create_win_ttd();
    ASSERT_TRUE(service);
    const auto session = (*service)->create_session();
    ASSERT_TRUE(session);
    const auto opened = (*session)->open_trace(std::filesystem::path{"missing-test-trace.run"});
#if defined(RECODE_HAS_TTD_REPLAY)
    ASSERT_FALSE(opened);
    EXPECT_EQ(opened.error().code, recode::core::DiagnosticCode::invalid_argument);
#else
    ASSERT_FALSE(opened);
    EXPECT_EQ(opened.error().code, recode::core::DiagnosticCode::unsupported);
#endif
}

/// Verifies replay-only operations remain explicit and never mutate a closed session.
TEST(WinTtdReplayContractTest, ClosedSessionReportsLifecycleConflict) {
    const auto service = recode::services::debugger::win_ttd::create_win_ttd();
    ASSERT_TRUE(service);
    const auto session = (*service)->create_session();
    ASSERT_TRUE(session);
    const auto position = (*session)->position();
#if defined(RECODE_HAS_TTD_REPLAY)
    ASSERT_FALSE(position);
    EXPECT_EQ(position.error().code, recode::core::DiagnosticCode::conflict);
#else
    ASSERT_FALSE(position);
    EXPECT_EQ(position.error().code, recode::core::DiagnosticCode::unsupported);
#endif
}

/// Replays a caller-supplied real trace through contracts and checks the shared state queries.
TEST(WinTtdReplayIntegrationTest, OpensAndNavigatesProvidedTrace) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API package is not available";
#else
    const char* trace_name = std::getenv("TTD_TEST_TRACE");
    const bool required = std::getenv("TTD_TEST_REQUIRED") != nullptr;
    if (trace_name == nullptr || *trace_name == '\0') {
        if (required)
            FAIL() << "TTD_TEST_REQUIRED is set, but TTD_TEST_TRACE is missing. Record a real .run first.";
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a finalized .run file for native integration coverage";
    }
    if (!std::filesystem::is_regular_file(std::filesystem::path{trace_name})) {
        if (required)
            FAIL() << "TTD_TEST_REQUIRED is set, but TTD_TEST_TRACE is not a file: " << trace_name;
        GTEST_SKIP() << "TTD_TEST_TRACE does not name an existing finalized .run file: " << trace_name;
    }
    const auto service = recode::services::debugger::win_ttd::create_win_ttd();
    ASSERT_TRUE(service) << service.error().message;
    const auto session = (*service)->create_session();
    ASSERT_TRUE(session) << session.error().message;
    ASSERT_TRUE((*session)->open_trace(std::filesystem::path{trace_name}));
    const auto info = (*session)->trace_info();
    ASSERT_TRUE(info) << info.error().message;
    EXPECT_LE(info->lifetime.first, info->lifetime.last);
    EXPECT_GT(info->thread_count, 0U);
    EXPECT_GT(info->module_count, 0U);
    ASSERT_TRUE((*session)->seek(info->lifetime.first));
    const auto first_position = (*session)->position();
    ASSERT_TRUE(first_position) << first_position.error().message;
    EXPECT_EQ(*first_position, info->lifetime.first);
    const auto threads = (*session)->threads();
    ASSERT_TRUE(threads) << threads.error().message;
    ASSERT_FALSE(threads->empty());
    ASSERT_TRUE((*session)->select_thread(threads->front().id));
    const auto selected_thread = (*session)->current_thread();
    ASSERT_TRUE(selected_thread) << selected_thread.error().message;
    EXPECT_EQ(*selected_thread, threads->front().id);
    const auto registers = (*session)->registers(*selected_thread);
    ASSERT_TRUE(registers) << registers.error().message;
    ASSERT_FALSE(registers->empty());
    EXPECT_TRUE(std::ranges::any_of(*registers, [](const model::Register& value) { return value.name == "r8"; }));
    const auto register_values = (*session)->read_registers(*selected_thread);
    ASSERT_TRUE(register_values) << register_values.error().message;
    EXPECT_EQ(register_values->size(), registers->size());
    const auto instruction_pointer = (*session)->instruction_pointer(*selected_thread);
    ASSERT_TRUE(instruction_pointer) << instruction_pointer.error().message;
    const auto stack = (*session)->stack_trace(*selected_thread, 16U);
    ASSERT_TRUE(stack) << stack.error().message;
    ASSERT_FALSE(stack->empty());
    EXPECT_EQ(stack->front().instruction, *instruction_pointer);
    const std::array execution_breakpoints{*instruction_pointer};
    const auto code_breakpoint = (*session)->continue_to_breakpoint(execution_breakpoints, true);
    ASSERT_TRUE(code_breakpoint) << code_breakpoint.error().message;
    EXPECT_EQ(code_breakpoint->reason, recode::core::replay::StopReason::watchpoint);
    ASSERT_TRUE((*session)->seek(info->lifetime.first));
    const auto memory = (*session)->read_memory(*instruction_pointer, 1);
    ASSERT_TRUE(memory) << memory.error().message;
    EXPECT_EQ(memory->transferred_size, 1U);
    const auto execute_watchpoint =
        (*session)->seek_watchpoint(*instruction_pointer, 1, model::WatchpointAccess::execute, true);
    ASSERT_TRUE(execute_watchpoint) << execute_watchpoint.error().message;
    EXPECT_EQ(execute_watchpoint->reason, recode::core::replay::StopReason::watchpoint);
    const auto modules = (*session)->modules();
    ASSERT_TRUE(modules) << modules.error().message;
    ASSERT_FALSE(modules->empty());
    const auto regions = (*session)->memory_regions();
    ASSERT_TRUE(regions) << regions.error().message;
    ASSERT_FALSE(regions->empty());
    const auto forward = (*session)->step_forward();
    ASSERT_TRUE(forward) << forward.error().message;
    EXPECT_NE(forward->position, forward->previous_position);
    ASSERT_TRUE((*session)->seek(forward->position));
    const auto repeated_position = (*session)->position();
    ASSERT_TRUE(repeated_position) << repeated_position.error().message;
    EXPECT_EQ(*repeated_position, forward->position);
    ASSERT_TRUE((*session)->seek(info->lifetime.last));
    const auto backward = (*session)->step_backward();
    ASSERT_TRUE(backward) << backward.error().message;
    EXPECT_NE(backward->position, backward->previous_position);
    ASSERT_TRUE((*session)->close_trace());
#endif
}

#if defined(RECODE_HAS_TTD_REPLAY)

/// Opens the one caller-provided trace once per focused test and closes its cursor deterministically.
class ReplayTraceFixture : public ::testing::Test {
protected:
    /// Loads the real trace selected by TTD_TEST_TRACE before each focused contract assertion.
    void SetUp() override {
        const char* trace_name = std::getenv("TTD_TEST_TRACE");
        const bool required = std::getenv("TTD_TEST_REQUIRED") != nullptr;
        if (trace_name == nullptr || *trace_name == '\0') {
            if (required)
                GTEST_FAIL() << "TTD_TEST_REQUIRED is set, but TTD_TEST_TRACE is missing. Record a real .run first.";
            GTEST_SKIP() << "Set TTD_TEST_TRACE to a finalized .run file for native integration coverage";
        }
        if (!std::filesystem::is_regular_file(std::filesystem::path{trace_name})) {
            if (required)
                GTEST_FAIL() << "TTD_TEST_REQUIRED is set, but TTD_TEST_TRACE is not a file: " << trace_name;
            GTEST_SKIP() << "TTD_TEST_TRACE does not name an existing finalized .run file: " << trace_name;
        }
        trace_path_ = trace_name;
        const auto service = recode::services::debugger::win_ttd::create_win_ttd();
        ASSERT_TRUE(service) << service.error().message;
        const auto created = (*service)->create_session();
        ASSERT_TRUE(created) << created.error().message;
        session_ = *created;
        ASSERT_TRUE(session_->open_trace(std::filesystem::path{trace_name}));
        const auto metadata = session_->trace_info();
        ASSERT_TRUE(metadata) << metadata.error().message;
        metadata_ = *metadata;
    }

    /// Positions the selected recorded thread at the first entry for a function called by the fixture entry point.
    /// @param function_name Exported function whose first recorded activation is needed by the current test.
    /// @post Leaves the selected thread at that entry, or fails the owning test if the fixture did not record it.
    void seek_to_first_function_entry(std::string_view function_name) {
        const auto caller = session_->resolve_symbol("debugger_test_entry");
        ASSERT_TRUE(caller) << caller.error().message;
        const auto callee = session_->resolve_symbol(function_name);
        ASSERT_TRUE(callee) << callee.error().message;
        const std::array caller_breakpoint{*caller};
        const auto caller_hit = session_->continue_to_breakpoint(caller_breakpoint, true);
        ASSERT_TRUE(caller_hit) << caller_hit.error().message;
        ASSERT_EQ(caller_hit->reason, recode::core::replay::StopReason::watchpoint);

        const auto current_thread = session_->current_thread();
        ASSERT_TRUE(current_thread) << current_thread.error().message;
        ASSERT_TRUE(session_->select_thread(*current_thread));
        bool reached_callee = false;
        for (std::size_t attempt = 0; attempt < 4'096U; ++attempt) {
            const auto instruction = session_->instruction_pointer(*current_thread);
            ASSERT_TRUE(instruction) << instruction.error().message;
            if (*instruction == *callee) {
                reached_callee = true;
                break;
            }
            const auto moved = session_->step_forward();
            ASSERT_TRUE(moved) << moved.error().message;
            if (moved->reason == recode::core::replay::StopReason::boundary)
                break;
        }
        ASSERT_TRUE(reached_callee) << "The recorded caller did not reach " << function_name
                                    << " within 4,096 replay steps";
    }

    /// Rewinds the selected thread from compute_value entry to its caller's CALL instruction.
    /// @post Leaves the selected thread at the recorded callsite or fails the owning test if the caller boundary is
    /// missing.
    void rewind_to_compute_value_call() {
        seek_to_first_function_entry("compute_value");
        const auto thread = session_->current_thread();
        ASSERT_TRUE(thread) << thread.error().message;
        const auto callee = session_->resolve_symbol("compute_value");
        ASSERT_TRUE(callee) << callee.error().message;
        bool rewound_before_call = false;
        for (std::size_t attempt = 0; attempt < 1'024U; ++attempt) {
            const auto moved = session_->step_backward();
            ASSERT_TRUE(moved) << moved.error().message;
            const auto instruction = session_->instruction_pointer(*thread);
            ASSERT_TRUE(instruction) << instruction.error().message;
            if (*instruction != *callee) {
                rewound_before_call = true;
                break;
            }
            if (moved->reason == recode::core::replay::StopReason::boundary)
                break;
        }
        ASSERT_TRUE(rewound_before_call) << "Reverse replay did not reach the caller's CALL instruction";
    }

    /// Closes the trace so the API's cursor is destroyed before its engine.
    void TearDown() override {
        if (session_)
            ASSERT_TRUE(session_->close_trace());
    }

    std::shared_ptr<api::IReplayDebugSession> session_;
    recode::core::replay::TraceInfo metadata_;
    std::filesystem::path trace_path_;
};

/// Verifies reopening replaces a trace only after the old cursor is destroyed safely.
TEST_F(ReplayTraceFixture, ReopensTraceWithSafeLifetimeOrder) {
    ASSERT_TRUE(session_->open_trace(trace_path_));
    const auto reopened = session_->trace_info();
    ASSERT_TRUE(reopened) << reopened.error().message;
    EXPECT_EQ(reopened->process_id, metadata_.process_id);
}

/// Verifies trace metadata has meaningful process, timeline, thread, and module boundaries.
TEST_F(ReplayTraceFixture, ReportsMetadataAndProcess) {
    EXPECT_GT(metadata_.process_id, 0U);
    EXPECT_GT(metadata_.thread_count, 0U);
    EXPECT_GT(metadata_.module_count, 0U);
    EXPECT_LE(metadata_.lifetime.first, metadata_.lifetime.last);
    const auto process = session_->process();
    ASSERT_TRUE(process) << process.error().message;
    EXPECT_EQ(process->id.value, std::to_string(metadata_.process_id));
    const auto processes = session_->processes();
    ASSERT_TRUE(processes) << processes.error().message;
    ASSERT_EQ(processes->size(), 1U);
}

/// Verifies active thread selection changes the context used by register and instruction queries.
TEST_F(ReplayTraceFixture, EnumeratesAndSelectsThreads) {
    const auto threads = session_->threads();
    ASSERT_TRUE(threads) << threads.error().message;
    ASSERT_FALSE(threads->empty());
    const auto initial_current_thread = session_->current_thread();
    ASSERT_TRUE(initial_current_thread) << initial_current_thread.error().message;
    ASSERT_EQ(std::ranges::count_if(*threads, [](const model::Thread& thread) { return thread.current; }), 1U);
    const auto initially_current =
        std::ranges::find_if(*threads, [](const model::Thread& thread) { return thread.current; });
    ASSERT_NE(initially_current, threads->end());
    EXPECT_EQ(initially_current->id, *initial_current_thread);

    ASSERT_TRUE(session_->select_thread(threads->front().id));
    EXPECT_EQ(session_->current_thread().value(), threads->front().id);
    const auto selected_threads = session_->threads();
    ASSERT_TRUE(selected_threads) << selected_threads.error().message;
    ASSERT_EQ(std::ranges::count_if(*selected_threads, [](const model::Thread& thread) { return thread.current; }), 1U);
    const auto selected_current =
        std::ranges::find_if(*selected_threads, [](const model::Thread& thread) { return thread.current; });
    ASSERT_NE(selected_current, selected_threads->end());
    EXPECT_EQ(selected_current->id, threads->front().id);

    const auto instruction = session_->instruction_pointer(threads->front().id);
    ASSERT_TRUE(instruction) << instruction.error().message;
    EXPECT_NE(instruction->offset, 0U);
    for (const auto& thread : *threads) {
        const auto thread_instruction = session_->instruction_pointer(thread.id);
        ASSERT_TRUE(thread_instruction) << thread_instruction.error().message;
        const auto thread_rip = session_->read_register("rip", thread.id);
        ASSERT_TRUE(thread_rip) << thread_rip.error().message;
    }
}

/// Verifies scalar register snapshots and memory reads are available at a selected replay position.
TEST_F(ReplayTraceFixture, ReadsRegistersAndMemory) {
    const auto registers = session_->read_registers();
    ASSERT_TRUE(registers) << registers.error().message;
    ASSERT_GE(registers->size(), 10U);
    const auto instruction = session_->instruction_pointer();
    ASSERT_TRUE(instruction) << instruction.error().message;
    const auto memory = session_->read_memory(*instruction, 1);
    ASSERT_TRUE(memory) << memory.error().message;
    EXPECT_EQ(memory->transferred_size, 1U);
    const auto extended_register = session_->read_register("r8");
    ASSERT_TRUE(extended_register) << extended_register.error().message;
    EXPECT_EQ(extended_register->register_info.name, "r8");
    const auto invalid = session_->read_memory(*instruction, 0);
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies module snapshots and conservative memory-region projections are non-empty.
TEST_F(ReplayTraceFixture, EnumeratesModulesAndRegions) {
    const auto modules = session_->modules();
    ASSERT_TRUE(modules) << modules.error().message;
    ASSERT_FALSE(modules->empty());
    EXPECT_TRUE(std::ranges::any_of(
        *modules, [](const model::Module& module) { return module.base.offset != 0U && module.size != 0U; }));
    const auto regions = session_->memory_regions();
    ASSERT_TRUE(regions) << regions.error().message;
    EXPECT_FALSE(regions->empty());
}

/// Verifies position round-tripping and deterministic forward/backward navigation.
TEST_F(ReplayTraceFixture, SeeksAndReplaysBothDirections) {
    ASSERT_TRUE(session_->seek(metadata_.lifetime.first));
    const auto first = session_->position();
    ASSERT_TRUE(first) << first.error().message;
    const auto forward = session_->step_forward();
    ASSERT_TRUE(forward) << forward.error().message;
    EXPECT_NE(forward->position, forward->previous_position);
    ASSERT_TRUE(session_->seek(forward->position));
    EXPECT_EQ(session_->position().value(), forward->position);
    ASSERT_TRUE(session_->seek(metadata_.lifetime.last));
    const auto backward = session_->step_backward();
    ASSERT_TRUE(backward) << backward.error().message;
    EXPECT_NE(backward->position, backward->previous_position);
    const auto zero = session_->step_forward(0);
    ASSERT_FALSE(zero);
    EXPECT_EQ(zero.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies execute watchpoint navigation uses a temporary cursor and reports its stop reason.
TEST_F(ReplayTraceFixture, FindsExecuteWatchpointWithoutMovingUserCursorFirst) {
    ASSERT_TRUE(session_->seek(metadata_.lifetime.first));
    const auto before = session_->position();
    ASSERT_TRUE(before);
    const auto instruction = session_->instruction_pointer();
    ASSERT_TRUE(instruction);
    const auto hit = session_->seek_watchpoint(*instruction, 1, model::WatchpointAccess::execute, true);
    ASSERT_TRUE(hit) << hit.error().message;
    EXPECT_EQ(hit->reason, recode::core::replay::StopReason::watchpoint);
    EXPECT_EQ(session_->position().value(), *before);
}

/// Verifies continue advances the session cursor to an execution breakpoint in the requested direction.
TEST_F(ReplayTraceFixture, ContinuesToExecuteBreakpointAndReverses) {
    ASSERT_TRUE(session_->seek(metadata_.lifetime.first));
    const auto first_instruction = session_->instruction_pointer();
    ASSERT_TRUE(first_instruction) << first_instruction.error().message;
    const std::array breakpoint_addresses{*first_instruction};

    const auto forward = session_->continue_to_breakpoint(breakpoint_addresses, true);
    ASSERT_TRUE(forward) << forward.error().message;
    EXPECT_EQ(forward->reason, recode::core::replay::StopReason::watchpoint);
    EXPECT_EQ(session_->position().value(), forward->position);

    const auto backward = session_->continue_to_breakpoint(breakpoint_addresses, false);
    ASSERT_TRUE(backward) << backward.error().message;
    EXPECT_EQ(backward->reason, recode::core::replay::StopReason::boundary);
    EXPECT_EQ(session_->position().value(), backward->position);
}

/// Verifies TTD Step Over leaves a call site at the caller's return address instead of entering its callee.
TEST_F(ReplayTraceFixture, StepOverRunsThroughCallOnTheSelectedThread) {
    rewind_to_compute_value_call();
    const auto thread = session_->current_thread();
    ASSERT_TRUE(thread) << thread.error().message;
    const auto call_instruction = session_->instruction_pointer(*thread);
    ASSERT_TRUE(call_instruction) << call_instruction.error().message;
    const auto bytes = session_->read_memory(*call_instruction, 5U);
    ASSERT_TRUE(bytes) << bytes.error().message;
    ASSERT_TRUE(bytes->complete());
    // The unoptimized x64 fixture uses a five-byte direct CALL rel32, whose architectural fall-through is address+5.
    ASSERT_EQ(bytes->bytes.values().front(), 0xE8U);
    const recode::core::Address expected_return_address{recode::core::AddressSpaceId{"ram"},
                                                        call_instruction->offset + 5U};

    const auto stepped = session_->step_over();
    ASSERT_TRUE(stepped) << stepped.error().message;
    EXPECT_EQ(stepped->reason, recode::core::replay::StopReason::completed);
    EXPECT_GT(stepped->instructions_executed, 1U);
    const auto instruction = session_->instruction_pointer(*thread);
    ASSERT_TRUE(instruction) << instruction.error().message;
    EXPECT_EQ(*instruction, expected_return_address);
}

/// Verifies Step Over ignores an inner recursive return that reuses the selected call's fall-through address.
TEST_F(ReplayTraceFixture, StepOverWaitsForTheOriginalFrameAcrossMutualRecursion) {
    seek_to_first_function_entry("ttd_mutual_alpha");
    const auto beta = session_->resolve_symbol("ttd_mutual_beta");
    ASSERT_TRUE(beta) << beta.error().message;
    const std::array beta_breakpoint{*beta};
    const auto beta_entry = session_->continue_to_breakpoint(beta_breakpoint, true);
    ASSERT_TRUE(beta_entry) << beta_entry.error().message;
    ASSERT_EQ(beta_entry->reason, recode::core::replay::StopReason::watchpoint);

    const auto thread = session_->current_thread();
    ASSERT_TRUE(thread) << thread.error().message;
    ASSERT_TRUE(session_->select_thread(*thread));
    bool rewound_to_alpha_call = false;
    for (std::size_t attempt = 0U; attempt < 1'024U; ++attempt) {
        const auto moved = session_->step_backward();
        ASSERT_TRUE(moved) << moved.error().message;
        const auto instruction = session_->instruction_pointer(*thread);
        ASSERT_TRUE(instruction) << instruction.error().message;
        if (*instruction != *beta) {
            rewound_to_alpha_call = true;
            break;
        }
        if (moved->reason == recode::core::replay::StopReason::boundary)
            break;
    }
    ASSERT_TRUE(rewound_to_alpha_call) << "Reverse replay did not reach alpha's call to beta";
    const auto call_instruction = session_->instruction_pointer(*thread);
    ASSERT_TRUE(call_instruction) << call_instruction.error().message;
    const auto bytes = session_->read_memory(*call_instruction, 5U);
    ASSERT_TRUE(bytes) << bytes.error().message;
    ASSERT_TRUE(bytes->complete());
    ASSERT_EQ(bytes->bytes.values().front(), 0xE8U);
    // Decode the rel32 target so the regression cannot start at an unrelated callsite.
    std::uint32_t encoded_displacement{};
    for (std::size_t byte = 0U; byte < sizeof(encoded_displacement); ++byte)
        encoded_displacement |= static_cast<std::uint32_t>(bytes->bytes.values()[byte + 1U]) << (byte * 8U);
    const auto displacement = std::bit_cast<std::int32_t>(encoded_displacement);
    const auto decoded_target = static_cast<std::uint64_t>(static_cast<std::int64_t>(call_instruction->offset + 5U) +
                                                           static_cast<std::int64_t>(displacement));
    ASSERT_EQ(decoded_target, beta->offset) << "Reverse replay stopped at a CALL other than alpha's call to beta";
    const recode::core::Address expected_return_address{recode::core::AddressSpaceId{"ram"},
                                                        call_instruction->offset + 5U};
    const auto starting_stack_pointer = session_->read_register("rsp", *thread);
    ASSERT_TRUE(starting_stack_pointer) << starting_stack_pointer.error().message;
    const auto starting_stack_value = starting_stack_pointer->unsigned_value();
    ASSERT_TRUE(starting_stack_value.has_value());

    const auto stepped = session_->step_over();
    ASSERT_TRUE(stepped) << stepped.error().message;
    EXPECT_EQ(stepped->reason, recode::core::replay::StopReason::completed);
    const auto instruction = session_->instruction_pointer(*thread);
    ASSERT_TRUE(instruction) << instruction.error().message;
    EXPECT_EQ(*instruction, expected_return_address);
    const auto ending_stack_pointer = session_->read_register("rsp", *thread);
    ASSERT_TRUE(ending_stack_pointer) << ending_stack_pointer.error().message;
    EXPECT_EQ(ending_stack_pointer->unsigned_value(), starting_stack_value);
}

/// Verifies TTD Step Out returns to the address stored on the selected thread's entry stack after positioning at the
/// first recorded compute_value activation.
TEST_F(ReplayTraceFixture, StepOutReturnsToTheSelectedThreadCaller) {
    seek_to_first_function_entry("compute_value");
    const auto thread = session_->current_thread();
    ASSERT_TRUE(thread) << thread.error().message;
    const auto stack_pointer = session_->read_register("rsp", *thread);
    ASSERT_TRUE(stack_pointer) << stack_pointer.error().message;
    const auto stack_address = stack_pointer->unsigned_value();
    ASSERT_TRUE(stack_address.has_value());
    const auto return_slot = session_->read_memory(
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, *stack_address}, sizeof(std::uint64_t));
    ASSERT_TRUE(return_slot) << return_slot.error().message;
    ASSERT_TRUE(return_slot->complete());
    std::uint64_t expected_return_address{};
    // A CALL pushes the architectural return address as a little-endian x64 pointer at the callee's entry RSP.
    for (std::size_t index = 0; index < sizeof(expected_return_address); ++index)
        expected_return_address |= static_cast<std::uint64_t>(return_slot->bytes.values()[index]) << (index * 8U);

    const auto stepped = session_->step_out();
    ASSERT_TRUE(stepped) << stepped.error().message;
    EXPECT_EQ(stepped->reason, recode::core::replay::StopReason::completed);
    const auto instruction = session_->instruction_pointer(*thread);
    ASSERT_TRUE(instruction) << instruction.error().message;
    EXPECT_EQ(instruction->offset, expected_return_address);
}

/// Verifies callback-shaped event APIs do not pretend to provide an empty event stream.
TEST_F(ReplayTraceFixture, ReportsUnsupportedEventPollingExplicitly) {
    const auto events = session_->poll_events();
    ASSERT_FALSE(events);
    EXPECT_EQ(events.error().code, recode::core::DiagnosticCode::unsupported);
    const auto sink = session_->set_event_sink([](const model::DebugEvent&) {});
    ASSERT_FALSE(sink);
    EXPECT_EQ(sink.error().code, recode::core::DiagnosticCode::unsupported);
}

/// Verifies invalid positions fail and stack/symbol services return their supported result categories.
TEST_F(ReplayTraceFixture, RejectsInvalidPositionAndReportsStackFrames) {
    const auto invalid = session_->seek({std::numeric_limits<std::uint64_t>::max(), 0});
    ASSERT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto stack = session_->stack_trace();
    ASSERT_TRUE(stack) << stack.error().message;
    ASSERT_FALSE(stack->empty());
    EXPECT_EQ(stack->front().level, 0U);
    EXPECT_NE(stack->front().instruction.offset, 0U);
    const auto missing_symbol = session_->resolve_symbol("recode_symbol_that_does_not_exist_7f98c2");
    ASSERT_FALSE(missing_symbol);
    EXPECT_EQ(missing_symbol.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies a recorded call from debugger_test_entry into compute_value retains its nested caller frames.
TEST_F(ReplayTraceFixture, ReportsNestedCallStackFramesAtFunctionEntry) {
    seek_to_first_function_entry("compute_value");

    const auto selected_thread = session_->current_thread();
    ASSERT_TRUE(selected_thread) << selected_thread.error().message;
    const auto current_instruction = session_->instruction_pointer(*selected_thread);
    ASSERT_TRUE(current_instruction) << current_instruction.error().message;

    const auto stack = session_->stack_trace(*selected_thread, 16U);
    ASSERT_TRUE(stack) << stack.error().message;
    ASSERT_FALSE(stack->empty());
    ASSERT_TRUE(stack->front().stack_pointer.has_value());
    const auto saved_return_address = session_->read_memory(*stack->front().stack_pointer, sizeof(std::uint64_t));
    ASSERT_TRUE(saved_return_address) << saved_return_address.error().message;
    ASSERT_EQ(saved_return_address->transferred_size, sizeof(std::uint64_t));
    std::uint64_t caller_instruction{};
    for (std::size_t byte = 0; byte < sizeof(caller_instruction); ++byte)
        caller_instruction |= static_cast<std::uint64_t>(saved_return_address->bytes.values()[byte]) << (byte * 8U);
    ASSERT_GE(stack->size(), 3U)
        << "A frame at compute_value entry must include the debugger_test_entry caller frame; return address at RSP is "
        << std::hex << caller_instruction;
    EXPECT_EQ(stack->front().instruction.offset, current_instruction->offset);
    EXPECT_LT(stack->front().level, stack->at(1U).level);
    EXPECT_NE(stack->front().instruction.offset, stack->at(1U).instruction.offset);
    EXPECT_EQ(stack->at(1U).function, "debugger_test_entry");
    EXPECT_EQ(stack->at(2U).function, "debugger_main_entry");
    ASSERT_TRUE(stack->at(1U).stack_pointer.has_value());
    EXPECT_GT(stack->at(1U).stack_pointer->offset, stack->front().stack_pointer->offset);
    EXPECT_TRUE(stack->front().stack_pointer.has_value());
}

#endif

} // namespace
