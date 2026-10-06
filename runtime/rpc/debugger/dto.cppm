// Module purpose: This module converts debugger domain values to and from RPC DTOs, keeping wire-format concerns
// separate from debugger semantics.
export module recode.runtime.rpc.debugger.dto;

import recode.core;
import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc::debugger::dto {

namespace core = recode::core;
namespace model = recode::core::debugger;
namespace replay = recode::core::replay;

/// Formats a 64-bit target address as the canonical lowercase hexadecimal JSON string.
[[nodiscard]] std::string address_string(core::Address address) {
    std::array<char, 18> buffer{};
    buffer[0] = '0';
    buffer[1] = 'x';
    const auto [end, error] = std::to_chars(buffer.data() + 2U, buffer.data() + buffer.size(), address.offset, 16);
    if (error != std::errc{})
        return "0x0";
    return std::string{buffer.data(), end};
}

/// Encodes preserved register or memory bytes as lowercase hexadecimal with a `0x` prefix.
[[nodiscard]] std::string bytes_hex(std::span<const core::Byte> bytes) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string value{"0x"};
    value.reserve(2U + bytes.size() * 2U);
    for (const auto byte : bytes) {
        value.push_back(digits[byte >> 4U]);
        value.push_back(digits[byte & 0x0fU]);
    }
    return value;
}

/// Returns the stable frontend spelling for a debugger session lifecycle state.
[[nodiscard]] std::string_view session_state_name(model::SessionState state) {
    switch (state) {
        case model::SessionState::created:
            return "created";
        case model::SessionState::launching:
            return "launching";
        case model::SessionState::attaching:
            return "attaching";
        case model::SessionState::running:
            return "running";
        case model::SessionState::stopped:
            return "stopped";
        case model::SessionState::exiting:
            return "exiting";
        case model::SessionState::exited:
            return "exited";
        case model::SessionState::detached:
            return "detached";
        case model::SessionState::failed:
            return "failed";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for a target process lifecycle state.
[[nodiscard]] std::string_view process_state_name(model::ProcessState state) {
    switch (state) {
        case model::ProcessState::unknown:
            return "unknown";
        case model::ProcessState::created:
            return "created";
        case model::ProcessState::running:
            return "running";
        case model::ProcessState::stopped:
            return "stopped";
        case model::ProcessState::exited:
            return "exited";
        case model::ProcessState::detached:
            return "detached";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for a target thread lifecycle state.
[[nodiscard]] std::string_view thread_state_name(model::ThreadState state) {
    switch (state) {
        case model::ThreadState::unknown:
            return "unknown";
        case model::ThreadState::running:
            return "running";
        case model::ThreadState::stopped:
            return "stopped";
        case model::ThreadState::blocked:
            return "blocked";
        case model::ThreadState::exited:
            return "exited";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for a debugger execution outcome.
[[nodiscard]] std::string_view execution_state_name(model::ExecutionState state) {
    switch (state) {
        case model::ExecutionState::unknown:
            return "unknown";
        case model::ExecutionState::running:
            return "running";
        case model::ExecutionState::stopped:
            return "stopped";
        case model::ExecutionState::exited:
            return "exited";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for why a live target stopped.
[[nodiscard]] std::string_view stop_reason_name(model::StopReasonKind reason) {
    switch (reason) {
        case model::StopReasonKind::initial_stop:
            return "initialStop";
        case model::StopReasonKind::breakpoint:
            return "breakpoint";
        case model::StopReasonKind::watchpoint:
            return "watchpoint";
        case model::StopReasonKind::exception:
            return "exception";
        case model::StopReasonKind::pause:
            return "pause";
        case model::StopReasonKind::step_complete:
            return "stepComplete";
        case model::StopReasonKind::thread_event:
            return "threadEvent";
        case model::StopReasonKind::process_exit:
            return "processExit";
        case model::StopReasonKind::module_event:
            return "moduleEvent";
        case model::StopReasonKind::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for a queued debugger event category.
[[nodiscard]] std::string_view event_kind_name(model::EventKind kind) {
    switch (kind) {
        case model::EventKind::process_output:
            return "processOutput";
        case model::EventKind::process_created:
            return "processCreated";
        case model::EventKind::process_exited:
            return "processExited";
        case model::EventKind::thread_created:
            return "threadCreated";
        case model::EventKind::thread_exited:
            return "threadExited";
        case model::EventKind::module_loaded:
            return "moduleLoaded";
        case model::EventKind::module_unloaded:
            return "moduleUnloaded";
        case model::EventKind::breakpoint_hit:
            return "breakpointHit";
        case model::EventKind::watchpoint_hit:
            return "watchpointHit";
        case model::EventKind::exception:
            return "exception";
        case model::EventKind::execution_stopped:
            return "executionStopped";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for register sample byte order.
[[nodiscard]] std::string_view byte_order_name(model::ByteOrder order) {
    switch (order) {
        case model::ByteOrder::unknown:
            return "unknown";
        case model::ByteOrder::little:
            return "little";
        case model::ByteOrder::big:
            return "big";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for live and replay watchpoint access.
[[nodiscard]] std::string_view watchpoint_access_name(model::WatchpointAccess access) {
    switch (access) {
        case model::WatchpointAccess::execute:
            return "execute";
        case model::WatchpointAccess::read:
            return "read";
        case model::WatchpointAccess::write:
            return "write";
        case model::WatchpointAccess::read_write:
            return "readWrite";
    }
    return "unknown";
}

/// Returns the stable frontend spelling for a time-travel replay stop outcome.
[[nodiscard]] std::string_view trace_stop_reason_name(replay::StopReason reason) {
    switch (reason) {
        case replay::StopReason::completed:
            return "completed";
        case replay::StopReason::boundary:
            return "boundary";
        case replay::StopReason::watchpoint:
            return "watchpoint";
        case replay::StopReason::exception:
            return "exception";
        case replay::StopReason::thread_event:
            return "threadEvent";
        case replay::StopReason::error:
            return "error";
        case replay::StopReason::unknown:
            return "unknown";
    }
    return "unknown";
}

/// Serializes the opaque TTD cursor pair without implying that gaps can be advanced arithmetically.
[[nodiscard]] JsonValue serialize_position(replay::Position position) {
    return object({{"sequence", std::to_string(position.sequence)}, {"steps", std::to_string(position.steps)}});
}

/// Serializes trace lifetime and aggregate process metadata for replay clients.
[[nodiscard]] JsonValue serialize_trace_info(const replay::TraceInfo& info) {
    return object({{"firstPosition", serialize_position(info.lifetime.first)},
                   {"lastPosition", serialize_position(info.lifetime.last)},
                   {"processId", static_cast<std::int64_t>(info.process_id)},
                   {"pebAddress", address_string(core::Address{core::AddressSpaceId{"ram"}, info.peb_address})},
                   {"threadCount", static_cast<std::int64_t>(info.thread_count)},
                   {"moduleCount", static_cast<std::int64_t>(info.module_count)},
                   {"exceptionCount", static_cast<std::int64_t>(info.exception_count)},
                   {"keyframeCount", static_cast<std::int64_t>(info.keyframe_count)}});
}

/// Serializes replay progress, stop category, and opaque cursor positions.
[[nodiscard]] JsonValue serialize_step_result(const replay::StepResult& step) {
    return object({{"position", serialize_position(step.position)},
                   {"previousPosition", serialize_position(step.previous_position)},
                   {"reason", std::string{trace_stop_reason_name(step.reason)}},
                   {"stepsExecuted", static_cast<std::int64_t>(step.steps_executed)},
                   {"instructionsExecuted", static_cast<std::int64_t>(step.instructions_executed)}});
}

/// Serializes a portable process snapshot without converting its opaque identity to a number.
[[nodiscard]] JsonValue serialize_process(const model::Process& process) {
    JsonValue::Object value{{"id", process.id.value},
                            {"image", process.image},
                            {"commandLine", process.command_line},
                            {"state", std::string{process_state_name(process.state)}},
                            {"targetDescription", process.target_description}};
    if (process.exit_code)
        value.emplace("exitCode", *process.exit_code);
    return JsonValue{std::move(value)};
}

/// Serializes a portable thread snapshot and includes its instruction pointer only when known.
[[nodiscard]] JsonValue serialize_thread(const model::Thread& thread) {
    JsonValue::Object value{{"id", thread.id.value},
                            {"name", thread.name},
                            {"state", std::string{thread_state_name(thread.state)}},
                            {"current", thread.current}};
    if (thread.instruction_pointer)
        value.emplace("instructionPointer", address_string(*thread.instruction_pointer));
    return JsonValue{std::move(value)};
}

/// Serializes a module while retaining both its loaded address and symbol status.
[[nodiscard]] JsonValue serialize_module(const model::Module& module) {
    return object({{"name", module.name},
                   {"path", module.path},
                   {"base", address_string(module.base)},
                   {"size", static_cast<std::int64_t>(module.size)},
                   {"symbolsLoaded", module.symbols_loaded}});
}

/// Serializes architecture register metadata separately from the sampled value bytes.
[[nodiscard]] JsonValue serialize_register(const model::Register& reg) {
    return object({{"name", reg.name},
                   {"bitWidth", static_cast<std::int64_t>(reg.bit_width)},
                   {"generalPurpose", reg.general_purpose},
                   {"instructionPointer", reg.instruction_pointer},
                   {"stackPointer", reg.stack_pointer},
                   {"framePointer", reg.frame_pointer},
                   {"flags", reg.flags},
                   {"vector", reg.vector}});
}

/// Serializes a register value together with raw bytes and target byte-order metadata.
[[nodiscard]] JsonValue serialize_register_value(const model::RegisterValue& value) {
    return object({{"register", serialize_register(value.register_info)},
                   {"hexBytes", bytes_hex(value.raw_value.values())},
                   {"byteOrder", std::string{byte_order_name(value.byte_order)}}});
}

/// Serializes the generic reason that a live operation reached a stopping point.
[[nodiscard]] JsonValue serialize_stop_reason(const model::StopReason& reason) {
    JsonValue::Object value{{"kind", std::string{stop_reason_name(reason.kind)}}, {"description", reason.description}};
    if (reason.breakpoint)
        value.emplace("breakpointId", static_cast<std::int64_t>(reason.breakpoint->value));
    if (reason.watchpoint)
        value.emplace("watchpointId", static_cast<std::int64_t>(reason.watchpoint->value));
    if (reason.thread)
        value.emplace("threadId", reason.thread->value);
    if (reason.exception) {
        value.emplace("exception", object({{"code", static_cast<std::int64_t>(reason.exception->code)},
                                           {"location", address_string(reason.exception->location)},
                                           {"firstChance", reason.exception->first_chance},
                                           {"description", reason.exception->description}}));
    }
    return JsonValue{std::move(value)};
}

/// Serializes one queued core event into the session-neutral payload used by notifications.
[[nodiscard]] JsonValue serialize_event(const model::DebugEvent& event) {
    JsonValue::Object value{{"sequence", std::to_string(event.sequence)},
                            {"kind", std::string{event_kind_name(event.kind)}}};
    std::visit(
        [&value](const auto& payload) {
            using Payload = std::remove_cvref_t<decltype(payload)>;
            if constexpr (std::is_same_v<Payload, model::ProcessOutputEvent>) {
                // Preserve stream identity so DAP can route target output to stdout or stderr categories.
                value.emplace("stream", payload.stream == model::OutputStream::stdout_stream ? "stdout" : "stderr");
                value.emplace("text", payload.text);
            } else if constexpr (std::is_same_v<Payload, model::ProcessCreatedEvent>) {
                value.emplace("process", serialize_process(payload.process));
            } else if constexpr (std::is_same_v<Payload, model::ProcessExitedEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("exitCode", payload.exit_code);
            } else if constexpr (std::is_same_v<Payload, model::ThreadCreatedEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("thread", serialize_thread(payload.thread));
            } else if constexpr (std::is_same_v<Payload, model::ThreadExitedEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("threadId", payload.thread.value);
                value.emplace("exitCode", payload.exit_code);
            } else if constexpr (std::is_same_v<Payload, model::ModuleLoadedEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("module", serialize_module(payload.module));
            } else if constexpr (std::is_same_v<Payload, model::ModuleUnloadedEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("base", address_string(payload.base));
                value.emplace("name", payload.name);
            } else if constexpr (std::is_same_v<Payload, model::BreakpointHitEvent>) {
                value.emplace("breakpointId", static_cast<std::int64_t>(payload.breakpoint.id.value));
                value.emplace("address", address_string(payload.breakpoint.location));
                value.emplace("threadId", payload.thread.value);
            } else if constexpr (std::is_same_v<Payload, model::WatchpointHitEvent>) {
                value.emplace("watchpointId", static_cast<std::int64_t>(payload.watchpoint.id.value));
                value.emplace("address", address_string(payload.watchpoint.location));
                value.emplace("threadId", payload.thread.value);
            } else if constexpr (std::is_same_v<Payload, model::ExceptionEvent>) {
                value.emplace("processId", payload.process.value);
                value.emplace("threadId", payload.thread.value);
                value.emplace("exception", serialize_stop_reason(model::StopReason{model::StopReasonKind::exception,
                                                                                   {},
                                                                                   {},
                                                                                   payload.thread,
                                                                                   payload.exception,
                                                                                   payload.exception.description})
                                               .at("exception"));
            } else if constexpr (std::is_same_v<Payload, model::ExecutionStoppedEvent>) {
                value.emplace("reason", serialize_stop_reason(payload.reason));
                value.emplace("executionState", std::string{execution_state_name(payload.state)});
            }
        },
        event.payload);
    return JsonValue{std::move(value)};
}

/// Serializes one live or trace session's stable public lifecycle identity.
[[nodiscard]] JsonValue serialize_session(std::string_view session_id, std::string_view kind,
                                          model::SessionState state) {
    return object({{"sessionId", std::string{session_id}},
                   {"kind", std::string{kind}},
                   {"state", std::string{session_state_name(state)}}});
}

} // namespace recode::runtime::rpc::debugger::dto
