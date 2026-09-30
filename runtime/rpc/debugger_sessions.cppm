module;
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <tlhelp32.h>
#endif

export module recode.runtime.rpc.debugger_sessions;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.debugger_worker;
import recode.runtime.telemetry;
import recode.service.debugger.win_dbg_eng;
import recode.service.debugger.win_ttd;
import std;

export namespace recode::runtime::rpc {

namespace debugger_contracts = recode::core::contracts;
namespace core = recode::core;
namespace model = recode::core::debugger;
namespace replay = recode::core::replay;
namespace telemetry = recode::runtime::telemetry;
namespace live_service = recode::services::debugger::win_dbg_eng;
namespace trace_service = recode::services::debugger::win_ttd;

namespace debugger_detail {
#if defined(_WIN32)
/// Owns one Windows kernel handle and closes it before releasing the associated process snapshot.
class ScopedProcessHandle final {
public:
    /// Takes exclusive ownership of one native process or snapshot handle.
    explicit ScopedProcessHandle(HANDLE handle) noexcept : handle_(handle) {}

    /// Closes a valid owned handle exactly once.
    ~ScopedProcessHandle() {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
    }

    /// Prevents copying native handle ownership.
    ScopedProcessHandle(const ScopedProcessHandle&) = delete;

    /// Prevents copying native handle ownership.
    ScopedProcessHandle& operator=(const ScopedProcessHandle&) = delete;

    /// Returns the underlying handle without transferring ownership.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

    /// Reports whether the owned handle can be used by a Windows API.
    [[nodiscard]] explicit operator bool() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

private:
    HANDLE handle_{};
};

/// Converts a bounded Windows process image path to UTF-8 for the JSON-RPC contract.
[[nodiscard]] inline std::string process_image_utf8(std::wstring_view image) {
    if (image.empty())
        return {};
    const auto wide_length = static_cast<int>(image.size());
    const int required =
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, image.data(), wide_length, nullptr, 0, nullptr, nullptr);
    if (required <= 0)
        throw RpcError{-32001, "Unable to convert a process image path to UTF-8",
                       "Retry process discovery or attach by numeric process ID."};
    std::string result(static_cast<std::size_t>(required), '\0');
    const int written = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, image.data(), wide_length, result.data(),
                                            required, nullptr, nullptr);
    if (written != required)
        throw RpcError{-32001, "Unable to convert a process image path to UTF-8",
                       "Retry process discovery or attach by numeric process ID."};
    return result;
}

/// Enumerates visible local Windows processes without requiring a connected DbgEng target.
[[nodiscard]] inline std::vector<model::Process> enumerate_host_processes() {
    constexpr std::size_t maximum_processes = 16'384U;
    ScopedProcessHandle snapshot{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
    if (!snapshot)
        throw RpcError{-32001, "Windows process enumeration failed with Win32 error " + std::to_string(GetLastError()),
                       "Verify that the backend can enumerate local processes."};

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot.get(), &entry)) {
        const DWORD error = GetLastError();
        if (error == ERROR_NO_MORE_FILES)
            return {};
        throw RpcError{-32001, "Windows process enumeration failed with Win32 error " + std::to_string(error),
                       "Verify that the backend can enumerate local processes."};
    }

    std::vector<model::Process> result;
    result.reserve(512U);
    do {
        std::wstring image{entry.szExeFile};
        ScopedProcessHandle process{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID)};
        if (process) {
            std::wstring full_path(32'768U, L'\0');
            DWORD length = static_cast<DWORD>(full_path.size());
            if (QueryFullProcessImageNameW(process.get(), 0, full_path.data(), &length)) {
                full_path.resize(length);
                image = std::move(full_path);
            }
        }
        result.push_back(model::Process{model::ProcessId{std::to_string(entry.th32ProcessID)},
                                        process_image_utf8(image),
                                        {},
                                        model::ProcessState::unknown,
                                        std::nullopt,
                                        {}});
        if (result.size() > maximum_processes)
            throw RpcError{-32001, "The local process list exceeds the debugger's response limit",
                           "Attach by numeric process ID or reduce the number of visible processes."};
    } while (Process32NextW(snapshot.get(), &entry));

    const DWORD error = GetLastError();
    if (error != ERROR_NO_MORE_FILES)
        throw RpcError{-32001, "Windows process enumeration failed with Win32 error " + std::to_string(error),
                       "Verify that the backend can enumerate local processes."};
    std::ranges::sort(result, [](const model::Process& left, const model::Process& right) {
        if (left.image != right.image)
            return left.image < right.image;
        return left.id.value < right.id.value;
    });
    return result;
}
#endif
} // namespace debugger_detail

/// Selects whether this registry creates isolated live workers or serves one worker process directly.
enum class DebuggerSessionHosting : std::uint8_t { managed_workers, in_process_worker };

namespace debugger_detail {

/// Returns a required string member after checking the JSON value type and length.
[[nodiscard]] inline std::string required_string(const JsonValue& params, std::string_view key,
                                                 std::size_t maximum_length = 32'768U) {
    const auto* value = params.find(key);
    if (value == nullptr || !value->is_string() || value->string().empty() || value->string().size() > maximum_length)
        throw RpcError{-32602, std::string{key} + " must be a non-empty string within the supported length"};
    return value->string();
}

/// Returns an optional string member after validating its type and maximum length.
[[nodiscard]] inline std::string optional_string(const JsonValue& params, std::string_view key,
                                                 std::string fallback = {}, std::size_t maximum_length = 32'768U) {
    const auto* value = params.find(key);
    if (value == nullptr || value->is_null())
        return fallback;
    if (!value->is_string() || value->string().size() > maximum_length)
        throw RpcError{-32602, std::string{key} + " must be a string within the supported length"};
    return value->string();
}

/// Returns a required boolean member without accepting coercible JSON values.
[[nodiscard]] inline bool optional_boolean(const JsonValue& params, std::string_view key, bool fallback) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_boolean())
        throw RpcError{-32602, std::string{key} + " must be a boolean"};
    return value->boolean();
}

/// Returns a positive bounded integer member for counts, timeouts, and sizes.
[[nodiscard]] inline std::uint64_t optional_bounded_integer(const JsonValue& params, std::string_view key,
                                                            std::uint64_t fallback, std::uint64_t maximum) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_number())
        throw RpcError{-32602, std::string{key} + " must be an integer"};
    const auto integer = value->integer();
    if (integer < 0 || static_cast<std::uint64_t>(integer) > maximum)
        throw RpcError{-32602, std::string{key} + " must be between 0 and " + std::to_string(maximum)};
    return static_cast<std::uint64_t>(integer);
}

/// Parses an optional full-width unsigned value from decimal text without JavaScript precision loss.
[[nodiscard]] inline std::uint64_t optional_unsigned_decimal(const JsonValue& params, std::string_view key,
                                                             std::uint64_t fallback) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_string() || value->string().empty() || value->string().size() > 20U)
        throw RpcError{-32602, std::string{key} + " must be a decimal uint64 string"};
    std::uint64_t parsed{};
    const auto& digits = value->string();
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), parsed, 10);
    if (error != std::errc{} || end != digits.data() + digits.size())
        throw RpcError{-32602, std::string{key} + " must be a decimal uint64 string"};
    return parsed;
}

/// Converts a portable error into a JSON-RPC diagnostic with remediation metadata.
[[noreturn]] inline void throw_error(const core::Error& error) {
    auto code = -32001;
    switch (error.code) {
        case core::DiagnosticCode::invalid_argument:
            code = -32602;
            break;
        case core::DiagnosticCode::unsupported:
            code = -32002;
            break;
        case core::DiagnosticCode::conflict:
            code = -32009;
            break;
        case core::DiagnosticCode::timeout:
            code = -32010;
            break;
        case core::DiagnosticCode::cancelled:
            code = -32011;
            break;
        default:
            break;
    }
    JsonValue::Object data;
    data.emplace("diagnosticCode", static_cast<std::int64_t>(error.code));
    if (!error.remediation.empty())
        data.emplace("remediation", error.remediation);
    if (error.location) {
        if (error.location->resource)
            data.emplace("resource", *error.location->resource);
        if (error.location->offset)
            data.emplace("offset", static_cast<std::int64_t>(*error.location->offset));
    }
    throw RpcError{code, error.message, JsonValue{std::move(data)}};
}

/// Returns a successful portable result or raises its structured RPC diagnostic.
template <class Value> [[nodiscard]] inline Value require_result(core::Result<Value> result) {
    if (!result)
        throw_error(result.error());
    return std::move(*result);
}

/// Requires a successful void operation or raises its structured RPC diagnostic.
inline void require_result(core::Result<void> result) {
    if (!result)
        throw_error(result.error());
}

/// Parses a hexadecimal address while preserving the core's named address space.
[[nodiscard]] inline core::Address parse_address(std::string_view value) {
    auto digits = value;
    if (digits.starts_with("ram:"))
        digits.remove_prefix(4U);
    if (digits.starts_with("0x") || digits.starts_with("0X"))
        digits.remove_prefix(2U);
    if (digits.empty() || digits.size() > 16U)
        throw RpcError{-32602, "address must contain one to sixteen hexadecimal digits"};
    std::uint64_t offset{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        throw RpcError{-32602, "address must be a hexadecimal 64-bit value"};
    return {core::AddressSpaceId{"ram"}, offset};
}

/// Formats a 64-bit target address as the canonical hexadecimal JSON string.
[[nodiscard]] inline std::string address_string(core::Address address) {
    std::array<char, 18> buffer{};
    buffer[0] = '0';
    buffer[1] = 'x';
    const auto [end, error] = std::to_chars(buffer.data() + 2U, buffer.data() + buffer.size(), address.offset, 16);
    if (error != std::errc{})
        return "0x0";
    return std::string{buffer.data(), end};
}

/// Encodes preserved register or memory bytes as lowercase hexadecimal.
[[nodiscard]] inline std::string bytes_hex(std::span<const core::Byte> bytes) {
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string value{"0x"};
    value.reserve(2U + bytes.size() * 2U);
    for (const auto byte : bytes) {
        value.push_back(digits[byte >> 4U]);
        value.push_back(digits[byte & 0x0fU]);
    }
    return value;
}

/// Parses bounded hexadecimal byte strings without accepting odd nibbles or separators.
[[nodiscard]] inline std::vector<core::Byte> parse_bytes(std::string_view value) {
    if (value.starts_with("0x") || value.starts_with("0X"))
        value.remove_prefix(2U);
    if (value.size() % 2U != 0U || value.size() > 2U * 1024U * 1024U)
        throw RpcError{-32602, "hexBytes must contain an even number of at most 2,097,152 hexadecimal digits"};
    std::vector<core::Byte> result;
    result.reserve(value.size() / 2U);
    for (std::size_t index = 0; index < value.size(); index += 2U) {
        unsigned byte{};
        const auto [end, error] = std::from_chars(value.data() + index, value.data() + index + 2U, byte, 16);
        if (error != std::errc{} || end != value.data() + index + 2U)
            throw RpcError{-32602, "hexBytes contains a non-hexadecimal digit"};
        result.push_back(static_cast<core::Byte>(byte));
    }
    return result;
}

/// Returns a stable wire name for a debugger session lifecycle state.
[[nodiscard]] inline std::string_view session_state_name(model::SessionState state) {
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

/// Returns a stable wire name for a target process lifecycle state.
[[nodiscard]] inline std::string_view process_state_name(model::ProcessState state) {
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

/// Returns a stable wire name for a target thread lifecycle state.
[[nodiscard]] inline std::string_view thread_state_name(model::ThreadState state) {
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

/// Returns a stable wire name for an execution control outcome.
[[nodiscard]] inline std::string_view execution_state_name(model::ExecutionState state) {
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

/// Returns a stable wire name for the reason a live operation stopped.
[[nodiscard]] inline std::string_view stop_reason_name(model::StopReasonKind reason) {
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

/// Returns a stable wire name for an event retained by the debugger session.
[[nodiscard]] inline std::string_view event_kind_name(model::EventKind kind) {
    switch (kind) {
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

/// Returns a stable wire name for the target byte order of a register sample.
[[nodiscard]] inline std::string_view byte_order_name(model::ByteOrder order) {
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

/// Returns a stable wire name for live or trace watchpoint access modes.
[[nodiscard]] inline std::string_view watchpoint_access_name(model::WatchpointAccess access) {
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

/// Returns a stable wire name for a time-travel replay step outcome.
[[nodiscard]] inline std::string_view trace_stop_reason_name(replay::StopReason reason) {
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

/// Serializes a portable process snapshot without converting its opaque identity to a number.
[[nodiscard]] inline JsonValue serialize_process(const model::Process& process) {
    JsonValue::Object value{{"id", process.id.value},
                            {"image", process.image},
                            {"commandLine", process.command_line},
                            {"state", std::string{process_state_name(process.state)}},
                            {"targetDescription", process.target_description}};
    if (process.exit_code)
        value.emplace("exitCode", *process.exit_code);
    return JsonValue{std::move(value)};
}

/// Serializes a portable thread snapshot, including the last known instruction pointer when available.
[[nodiscard]] inline JsonValue serialize_thread(const model::Thread& thread) {
    JsonValue::Object value{{"id", thread.id.value},
                            {"name", thread.name},
                            {"state", std::string{thread_state_name(thread.state)}},
                            {"current", thread.current}};
    if (thread.instruction_pointer)
        value.emplace("instructionPointer", address_string(*thread.instruction_pointer));
    return JsonValue{std::move(value)};
}

/// Serializes a module and retains both its loaded runtime base and image identity.
[[nodiscard]] inline JsonValue serialize_module(const model::Module& module) {
    return object({{"name", module.name},
                   {"path", module.path},
                   {"base", address_string(module.base)},
                   {"size", static_cast<std::int64_t>(module.size)},
                   {"symbolsLoaded", module.symbols_loaded}});
}

/// Serializes architecture register metadata separately from any sampled value.
[[nodiscard]] inline JsonValue serialize_register(const model::Register& reg) {
    return object({{"name", reg.name},
                   {"bitWidth", static_cast<std::int64_t>(reg.bit_width)},
                   {"generalPurpose", reg.general_purpose},
                   {"instructionPointer", reg.instruction_pointer},
                   {"stackPointer", reg.stack_pointer},
                   {"framePointer", reg.frame_pointer},
                   {"flags", reg.flags},
                   {"vector", reg.vector}});
}

/// Serializes a register value with raw bytes and explicit endian metadata.
[[nodiscard]] inline JsonValue serialize_register_value(const model::RegisterValue& value) {
    return object({{"register", serialize_register(value.register_info)},
                   {"hexBytes", bytes_hex(value.raw_value.values())},
                   {"byteOrder", std::string{byte_order_name(value.byte_order)}}});
}

/// Serializes the generic reason that a live operation reached a stopping point.
[[nodiscard]] inline JsonValue serialize_stop_reason(const model::StopReason& reason) {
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

/// Serializes one queued core event into the session-neutral part of a debug notification.
[[nodiscard]] inline JsonValue serialize_event(const model::DebugEvent& event) {
    JsonValue::Object value{{"sequence", std::to_string(event.sequence)},
                            {"kind", std::string{event_kind_name(event.kind)}}};
    std::visit(
        [&value](const auto& payload) {
            using Payload = std::remove_cvref_t<decltype(payload)>;
            if constexpr (std::is_same_v<Payload, model::ProcessCreatedEvent>) {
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

/// Serializes one live or trace session's public lifecycle identity.
[[nodiscard]] inline JsonValue serialize_session(std::string_view session_id, std::string_view kind,
                                                 model::SessionState state) {
    return object({{"sessionId", std::string{session_id}},
                   {"kind", std::string{kind}},
                   {"state", std::string{session_state_name(state)}}});
}

/// Captures the active JSON-RPC logical operation ID for the debugger worker queue.
[[nodiscard]] inline debugger_contracts::OperationContext current_operation_context() {
    debugger_contracts::OperationContext context;
    context.operation_id = telemetry::current_operation_id();
    return context;
}

} // namespace debugger_detail

/// Owns independent live and replay session handles and adapts the generic debugger contract to JSON-RPC.
class DebugSessionRegistry final {
public:
    using EventPublisher = std::function<void(JsonValue)>;

    /// Initializes optional debugger factories while reserving direct live sessions for private workers.
    explicit DebugSessionRegistry(DebuggerSessionHosting hosting = DebuggerSessionHosting::managed_workers)
        : hosting_(hosting) {
        auto live = live_service::create_win_dbg_eng();
        if (live)
            live_debugger_ = std::move(*live);
        else
            live_error_ = live.error();
        auto trace = trace_service::create_win_ttd();
        if (trace)
            trace_debugger_ = std::move(*trace);
        else
            trace_error_ = trace.error();
#if !defined(_WIN32) || !defined(RECODE_HAS_TTD_REPLAY)
        trace_error_ = core::Error::make(
            core::DiagnosticCode::unsupported, "TTD replay requires the Microsoft TTD Replay API and runtime DLLs",
            "Provision the pinned TTD package and runtime, then rebuild the debugger service.");
#endif
    }

    /// Releases sessions and pending debugger operations before their RPC publisher is destroyed.
    ~DebugSessionRegistry() {
        shutdown();
    }

    /// Installs the callback used for asynchronous stdio notifications and clears it during shutdown.
    void set_event_publisher(EventPublisher publisher) {
        const std::scoped_lock lock(mutex_);
        publisher_ = std::move(publisher);
    }

    /// Dispatches a typed debugger RPC method without holding the project-service mutex.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        if (method.starts_with("debug/session/") && method != "debug/session/close") {
            if (const auto* session_id = params.find("sessionId"); session_id != nullptr && session_id->is_string()) {
                const auto record = find_session(session_id->string());
                if (const auto worker = copy_worker(record); worker)
                    return forward_worker_request(method, params, record, worker);
            }
        }
        if (method == "debug/capabilities")
            return capabilities();
        if (method == "debug/processes")
            return processes();
        if (method == "debug/sessions")
            return sessions();
        if (method == "debug/launch")
            return launch(params);
        if (method == "debug/attach")
            return attach(params);
        if (method == "debug/trace/open")
            return open_trace(params);
        if (method == "debug/session/close")
            return close_session(params);
        if (method == "debug/session/state")
            return session_state(params);
        if (method == "debug/session/threads")
            return session_threads(params);
        if (method == "debug/session/thread/select")
            return select_thread(params);
        if (method == "debug/session/registers")
            return session_registers(params);
        if (method == "debug/session/stackTrace")
            return session_stack_trace(params);
        if (method == "debug/session/memory/regions")
            return memory_regions(params);
        if (method == "debug/session/memory/read")
            return read_memory(params);
        if (method == "debug/session/memory/write")
            return write_memory(params);
        if (method == "debug/session/modules")
            return session_modules(params);
        if (method == "debug/session/symbol/resolve")
            return resolve_symbol(params);
        if (method == "debug/session/events")
            return session_events(params);
        if (method == "debug/session/continue")
            return continue_execution(params);
        if (method == "debug/session/pause")
            return pause(params);
        if (method == "debug/session/step")
            return step(params);
        if (method == "debug/session/stepLine")
            return step_line(params);
        if (method == "debug/session/breakpoints")
            return session_breakpoints(params);
        if (method == "debug/session/breakpoints/set")
            return set_breakpoint_group(params);
        if (method == "debug/session/breakpoint/enable")
            return enable_breakpoint(params);
        if (method == "debug/session/breakpoint/remove")
            return remove_breakpoint(params);
        if (method == "debug/session/watchpoints")
            return session_watchpoints(params);
        if (method == "debug/session/watchpoint/add")
            return add_watchpoint(params);
        if (method == "debug/session/watchpoint/enable")
            return enable_watchpoint(params);
        if (method == "debug/session/watchpoint/remove")
            return remove_watchpoint(params);
        if (method == "debug/session/trace/info")
            return trace_info(params);
        if (method == "debug/session/trace/position")
            return trace_position(params);
        if (method == "debug/session/trace/seek")
            return trace_seek(params);
        if (method == "debug/session/trace/step")
            return trace_step(params);
        if (method == "debug/session/trace/continue")
            return trace_continue(params);
        if (method == "debug/session/trace/watchpoint")
            return trace_watchpoint(params);
        throw RpcError{-32601, "Unknown debugger method: " + std::string{method}};
    }

    /// Drops the event publisher, closes every core session, and joins continuation waiters.
    void shutdown() noexcept {
        std::vector<std::shared_ptr<SessionRecord>> records;
        {
            const std::scoped_lock lock(mutex_);
            if (shutting_down_)
                return;
            shutting_down_ = true;
            publisher_ = {};
            for (auto& [id, record] : sessions_) {
                static_cast<void>(id);
                records.push_back(std::move(record));
            }
            sessions_.clear();
        }
        for (const auto& record : records)
            if (record->worker)
                record->worker->request_shutdown();
        for (const auto& record : records) {
            if (record->trace)
                static_cast<void>(record->trace->close_trace());
            if (record->worker) {
                record->worker->wait_for_shutdown();
                record->worker.reset();
            } else if (record->live) {
                if (record->continuation_active.load(std::memory_order_acquire)) {
                    try {
                        static_cast<void>(record->live->pause(debugger_detail::current_operation_context()).get());
                    } catch (...) {
                    }
                }
                static_cast<void>(record->live->set_event_sink({}));
                const auto state = record->live->state();
                if (state != model::SessionState::exited && state != model::SessionState::detached) {
                    try {
                        if (record->process_owned)
                            static_cast<void>(record->live->terminate());
                        else
                            static_cast<void>(record->live->detach());
                    } catch (...) {
                    }
                }
                record->live.reset();
            }
            record->trace.reset();
            if (record->continuation.joinable()) {
                record->continuation.request_stop();
                record->continuation.join();
            }
        }
    }

private:
    enum class SessionKind : std::uint8_t { live, trace };

    /// Keeps one core handle, its event queue, and breakpoint ownership isolated from other sessions.
    struct SessionRecord final {
        std::string id;
        /// Publishes fully initialized session fields before concurrent readers enumerate or route this record.
        std::atomic_bool ready{};
        SessionKind kind{SessionKind::live};
        std::shared_ptr<debugger_contracts::ILiveDebugSession> live;
        std::shared_ptr<DebuggerWorker> worker;
        std::string worker_session_id;
        std::chrono::milliseconds operation_timeout{30'000};
        telemetry::ContextSnapshot operation_context;
        bool process_owned{};
        std::shared_ptr<debugger_contracts::IReplayDebugSession> trace;
        std::mutex mutex;
        std::deque<JsonValue> events;
        std::map<std::uint64_t, model::Breakpoint> breakpoints;
        std::uint64_t next_trace_breakpoint_id{1U};
        std::map<std::string, std::set<core::Address>> breakpoint_groups;
        std::map<core::Address, std::set<std::string>> breakpoint_owners;
        std::map<std::uint64_t, model::Watchpoint> watchpoints;
        std::map<std::uint64_t, std::string> watchpoint_names;
        std::optional<model::StopReason> last_stop;
        std::atomic_bool continuation_active{};
        std::atomic_bool line_step_active{};
        std::jthread continuation;
    };

    /// Reports factory availability with actionable optional-dependency information.
    [[nodiscard]] JsonValue capabilities() const {
        const bool worker_available =
            hosting_ == DebuggerSessionHosting::in_process_worker || DebuggerWorker::is_available();
        const bool live_available = static_cast<bool>(live_debugger_) && worker_available;
        const auto live_diagnostic = live_error_        ? live_error_->message
                                     : worker_available ? std::string{}
                                                        : std::string{"The isolated debugger worker executable is "
                                                                      "missing beside the backend"};
        return object({{"liveAvailable", live_available},
                       {"liveDiagnostic", live_diagnostic},
                       {"traceAvailable", static_cast<bool>(trace_debugger_) && !trace_error_},
                       {"traceDiagnostic", trace_error_ ? trace_error_->message : ""},
                       {"sessionLimit", static_cast<std::int64_t>(128)},
                       {"maximumMemoryRead", static_cast<std::int64_t>(1024 * 1024)}});
    }

    /// Enumerates visible local Windows processes for native attach pickers.
    [[nodiscard]] JsonValue processes() {
        const auto debugger = require_live_debugger();
        telemetry::Span span{"debugger.processes", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
#if defined(_WIN32)
        static_cast<void>(debugger);
        const auto values = debugger_detail::enumerate_host_processes();
#else
        auto session = debugger_detail::require_result(debugger->create_session());
        auto values = debugger_detail::require_result(session->processes());
#endif
        JsonValue::Array result;
        result.reserve(std::min<std::size_t>(values.size(), 16'384U));
        for (const auto& process : values)
            result.push_back(debugger_detail::serialize_process(process));
        span.attribute("recode.debugger.process_count", static_cast<std::int64_t>(result.size()));
        span.result("ok");
        return JsonValue{std::move(result)};
    }

    /// Lists every retained live or trace session without selecting a process globally.
    [[nodiscard]] JsonValue sessions() const {
        std::vector<std::shared_ptr<SessionRecord>> records;
        {
            const std::scoped_lock lock(mutex_);
            for (const auto& [id, record] : sessions_) {
                static_cast<void>(id);
                records.push_back(record);
            }
        }
        JsonValue::Array result;
        result.reserve(records.size());
        for (const auto& record : records) {
            if (!record->ready.load(std::memory_order_acquire))
                continue;
            if (const auto worker = copy_worker(record); worker) {
                auto worker_sessions =
                    worker->request("debug/sessions", object({}), record->operation_timeout + std::chrono::seconds{5});
                for (auto& item : worker_sessions.array())
                    item.at("sessionId") = record->id;
                result.insert(result.end(), std::make_move_iterator(worker_sessions.array().begin()),
                              std::make_move_iterator(worker_sessions.array().end()));
                continue;
            }
            const auto state = record->live ? record->live->state() : record->trace->state();
            result.push_back(debugger_detail::serialize_session(
                record->id, record->kind == SessionKind::live ? "live" : "trace", state));
        }
        return JsonValue{std::move(result)};
    }

    /// Creates an isolated live session and launches its executable to the first debugger stop.
    [[nodiscard]] JsonValue launch(const JsonValue& params) {
        telemetry::Span span{"debugger.launch", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        model::SessionOptions options;
        options.target_description =
            debugger_detail::optional_string(params, "targetDescription", "ReCode live target", 512U);
        options.stop_on_first_chance_exceptions =
            debugger_detail::optional_boolean(params, "stopOnFirstChanceExceptions", true);
        const auto operation_timeout_ms =
            debugger_detail::optional_bounded_integer(params, "operationTimeoutMs", 30'000U, 300'000U);
        if (operation_timeout_ms == 0U)
            throw RpcError{-32602, "operationTimeoutMs must be greater than zero"};
        options.operation_timeout = std::chrono::milliseconds{operation_timeout_ms};
        model::LaunchRequest request;
        request.program = std::filesystem::path{debugger_detail::required_string(params, "program")};
        request.working_directory = std::filesystem::path{debugger_detail::optional_string(params, "workingDirectory")};
        request.inherit_environment = debugger_detail::optional_boolean(params, "inheritEnvironment", true);
        request.arguments = read_string_array(params, "arguments", 4'096U, 32'768U);
        request.environment = read_string_map(params, "environment", 4'096U, 32'768U);
        if (hosting_ == DebuggerSessionHosting::managed_workers) {
            auto result = launch_in_worker("debug/launch", params, operation_timeout_ms, true);
            span.attribute("recode.debugger.session", result.at("session").at("sessionId").string());
            span.result("ok");
            return result;
        }
        auto record = create_live_record(options);
        record->process_owned = true;
        auto launched = record->live->launch(std::move(request), debugger_detail::current_operation_context()).get();
        if (!launched) {
            static_cast<void>(record->live->set_event_sink({}));
            erase_session(record->id);
            debugger_detail::throw_error(launched.error());
        }
        auto process = std::move(*launched);
        record->ready.store(true, std::memory_order_release);
        span.attribute("recode.debugger.session", record->id);
        span.result("ok");
        return object({{"session", debugger_detail::serialize_session(record->id, "live", record->live->state())},
                       {"process", debugger_detail::serialize_process(process)}});
    }

    /// Creates an isolated live session and attaches by the opaque operating-system process ID.
    [[nodiscard]] JsonValue attach(const JsonValue& params) {
        telemetry::Span span{"debugger.attach", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        model::SessionOptions options;
        options.target_description =
            debugger_detail::optional_string(params, "targetDescription", "ReCode attached target", 512U);
        options.stop_on_first_chance_exceptions =
            debugger_detail::optional_boolean(params, "stopOnFirstChanceExceptions", true);
        const auto operation_timeout_ms =
            debugger_detail::optional_bounded_integer(params, "operationTimeoutMs", 30'000U, 300'000U);
        if (operation_timeout_ms == 0U)
            throw RpcError{-32602, "operationTimeoutMs must be greater than zero"};
        options.operation_timeout = std::chrono::milliseconds{operation_timeout_ms};
        model::AttachRequest request{model::ProcessId{debugger_detail::required_string(params, "processId", 64U)}};
        if (hosting_ == DebuggerSessionHosting::managed_workers) {
            auto result = launch_in_worker("debug/attach", params, operation_timeout_ms, false);
            span.attribute("recode.debugger.session", result.at("session").at("sessionId").string());
            span.result("ok");
            return result;
        }
        auto record = create_live_record(options);
        record->process_owned = false;
        auto attached = record->live->attach(std::move(request), debugger_detail::current_operation_context()).get();
        if (!attached) {
            static_cast<void>(record->live->set_event_sink({}));
            erase_session(record->id);
            debugger_detail::throw_error(attached.error());
        }
        auto process = std::move(*attached);
        record->ready.store(true, std::memory_order_release);
        span.attribute("recode.debugger.session", record->id);
        span.result("ok");
        return object({{"session", debugger_detail::serialize_session(record->id, "live", record->live->state())},
                       {"process", debugger_detail::serialize_process(process)}});
    }

    /// Opens one isolated recorded trace through the optional Windows TTD Replay service.
    [[nodiscard]] JsonValue open_trace(const JsonValue& params) {
        telemetry::Span span{"debugger.trace.open", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto debugger = require_trace_debugger();
        const auto path = debugger_detail::required_string(params, "tracePath");
        auto trace = debugger_detail::require_result(debugger->create_session());
        auto record = std::make_shared<SessionRecord>();
        record->id = next_session_id("trace");
        record->kind = SessionKind::trace;
        record->trace = std::move(trace);
        {
            const std::scoped_lock lock(mutex_);
            if (shutting_down_)
                throw RpcError{-32001, "Debugger service is shutting down"};
            if (sessions_.size() >= 128U)
                throw RpcError{-32009, "The backend debugger session limit has been reached"};
            sessions_.emplace(record->id, record);
        }
        replay::TraceInfo info;
        try {
            debugger_detail::require_result(record->trace->open_trace(std::filesystem::path{path}));
            info = debugger_detail::require_result(record->trace->trace_info());
        } catch (...) {
            static_cast<void>(record->trace->close_trace());
            erase_session(record->id);
            throw;
        }
        record->ready.store(true, std::memory_order_release);
        span.attribute("recode.debugger.session", record->id);
        span.result("ok");
        return object({{"session", debugger_detail::serialize_session(record->id, "trace", record->trace->state())},
                       {"trace", serialize_trace_info(info)}});
    }

    /// Closes one session using the requested live detach/terminate or replay-close policy.
    [[nodiscard]] JsonValue close_session(const JsonValue& params) {
        const auto record = find_session(debugger_detail::required_string(params, "sessionId", 128U));
        const auto worker = copy_worker(record);
        const auto default_action = record->live || worker ? record->process_owned ? "terminate" : "detach" : "close";
        const auto action = debugger_detail::optional_string(params, "action", default_action, 16U);
        if (worker) {
            if (action != "detach" && action != "terminate")
                throw RpcError{-32602, "Live session close action must be 'detach' or 'terminate'"};
            auto result = forward_worker_request("debug/session/close", params, record, worker);
            erase_session(record->id);
            {
                const std::scoped_lock lock(record->mutex);
                record->worker.reset();
            }
            worker->shutdown();
            return result;
        }
        if (record->live) {
            if (action != "detach" && action != "terminate")
                throw RpcError{-32602, "Live session close action must be 'detach' or 'terminate'"};
            if (record->continuation_active.load(std::memory_order_acquire))
                static_cast<void>(record->live->pause(debugger_detail::current_operation_context()).get());
            if (action == "detach")
                debugger_detail::require_result(record->live->detach());
            else
                debugger_detail::require_result(record->live->terminate());
            static_cast<void>(record->live->set_event_sink({}));
        } else {
            if (action != "close")
                throw RpcError{-32602, "Trace session close action must be 'close'"};
            debugger_detail::require_result(record->trace->close_trace());
        }
        erase_session(record->id);
        if (record->continuation.joinable())
            record->continuation.join();
        return object({{"sessionId", record->id}, {"closed", true}, {"action", action}});
    }

    /// Returns lifecycle state and the current process/thread/instruction snapshots when stopped.
    [[nodiscard]] JsonValue session_state(const JsonValue& params) {
        const auto record = find_session_from(params);
        JsonValue::Object result{{"session", debugger_detail::serialize_session(
                                                 record->id, record->kind == SessionKind::live ? "live" : "trace",
                                                 record->live ? record->live->state() : record->trace->state())},
                                 {"continuationActive", record->continuation_active.load(std::memory_order_acquire)}};
        if (record->live) {
            auto process = record->live->process();
            if (process)
                result.emplace("process", debugger_detail::serialize_process(*process));
            auto thread = record->live->current_thread();
            if (thread)
                result.emplace("currentThreadId", thread->value);
            auto instruction = record->live->instruction_pointer();
            if (instruction)
                result.emplace("instructionPointer", debugger_detail::address_string(*instruction));
        } else {
            auto process = record->trace->process();
            if (process)
                result.emplace("process", debugger_detail::serialize_process(*process));
            auto thread = record->trace->current_thread();
            if (thread)
                result.emplace("currentThreadId", thread->value);
            auto instruction = record->trace->instruction_pointer(thread ? std::optional{*thread} : std::nullopt);
            if (instruction)
                result.emplace("instructionPointer", debugger_detail::address_string(*instruction));
            const auto position = debugger_detail::require_result(record->trace->position());
            result.emplace("tracePosition", serialize_position(position));
        }
        return JsonValue{std::move(result)};
    }

    /// Enumerates threads belonging to the selected process or current trace cursor.
    [[nodiscard]] JsonValue session_threads(const JsonValue& params) {
        const auto record = find_session_from(params);
        auto threads =
            debugger_detail::require_result(record->live ? record->live->threads() : record->trace->threads());
        JsonValue::Array result;
        result.reserve(threads.size());
        for (const auto& thread : threads)
            result.push_back(debugger_detail::serialize_thread(thread));
        return JsonValue{std::move(result)};
    }

    /// Selects one target thread by its backend-neutral string identity.
    [[nodiscard]] JsonValue select_thread(const JsonValue& params) {
        const auto record = find_session_from(params);
        const model::ThreadId thread{debugger_detail::required_string(params, "threadId", 256U)};
        debugger_detail::require_result(record->live ? record->live->select_thread(thread)
                                                     : record->trace->select_thread(thread));
        return object({{"threadId", thread.value}, {"selected", true}});
    }

    /// Enumerates every target register and pairs it with the sampled value when requested.
    [[nodiscard]] JsonValue session_registers(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto* thread_member = params.find("threadId");
        const std::optional<model::ThreadId> thread =
            thread_member == nullptr
                ? std::nullopt
                : std::optional{model::ThreadId{debugger_detail::required_string(params, "threadId", 256U)}};
        const auto descriptors = debugger_detail::require_result(record->live ? record->live->registers(thread)
                                                                              : record->trace->registers(thread));
        const auto values = debugger_detail::require_result(record->live ? record->live->read_registers(thread)
                                                                         : record->trace->read_registers(thread));
        std::map<std::string, model::RegisterValue, std::less<>> value_by_name;
        for (const auto& value : values)
            value_by_name.emplace(value.register_info.name, value);
        JsonValue::Array result;
        result.reserve(descriptors.size());
        for (const auto& descriptor : descriptors) {
            JsonValue::Object item = debugger_detail::serialize_register(descriptor).object();
            const auto value = value_by_name.find(descriptor.name);
            if (value != value_by_name.end()) {
                item.emplace("hexBytes", debugger_detail::bytes_hex(value->second.raw_value.values()));
                item.emplace("byteOrder", std::string{debugger_detail::byte_order_name(value->second.byte_order)});
            }
            result.emplace_back(std::move(item));
        }
        return JsonValue{std::move(result)};
    }

    /// Walks one thread's stack with a caller-specified frame cap.
    [[nodiscard]] JsonValue session_stack_trace(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto* thread_member = params.find("threadId");
        const std::optional<model::ThreadId> thread =
            thread_member == nullptr
                ? std::nullopt
                : std::optional{model::ThreadId{debugger_detail::required_string(params, "threadId", 256U)}};
        const auto maximum = debugger_detail::optional_bounded_integer(params, "maximumFrames", 64U, 1'024U);
        telemetry::Span span{"debugger.stack_trace", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        span.attribute("recode.debugger.maximum_frames", static_cast<std::int64_t>(maximum));
        try {
            const auto frames = debugger_detail::require_result(
                record->live ? record->live->stack_trace(thread, static_cast<std::size_t>(maximum))
                             : record->trace->stack_trace(thread, static_cast<std::size_t>(maximum)));
            JsonValue::Array result;
            result.reserve(frames.size());
            for (const auto& frame : frames) {
                JsonValue::Object item{{"level", static_cast<std::int64_t>(frame.level)},
                                       {"instruction", debugger_detail::address_string(frame.instruction)},
                                       {"function", frame.function},
                                       {"module", frame.module},
                                       {"source", frame.source}};
                if (frame.stack_pointer)
                    item.emplace("stackPointer", debugger_detail::address_string(*frame.stack_pointer));
                if (frame.frame_pointer)
                    item.emplace("framePointer", debugger_detail::address_string(*frame.frame_pointer));
                result.emplace_back(std::move(item));
            }
            span.attribute("recode.debugger.frame_count", static_cast<std::int64_t>(result.size()));
            span.result("ok");
            return JsonValue{std::move(result)};
        } catch (...) {
            span.fail("Debugger stack snapshot failed");
            throw;
        }
    }

    /// Enumerates readable/writable/executable target memory regions.
    [[nodiscard]] JsonValue memory_regions(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto regions = debugger_detail::require_result(record->live ? record->live->memory_regions()
                                                                          : record->trace->memory_regions());
        JsonValue::Array result;
        result.reserve(regions.size());
        for (const auto& region : regions)
            result.push_back(object({{"start", debugger_detail::address_string(region.start)},
                                     {"size", static_cast<std::int64_t>(region.size)},
                                     {"readable", region.readable},
                                     {"writable", region.writable},
                                     {"executable", region.executable},
                                     {"name", region.name}}));
        return JsonValue{std::move(result)};
    }

    /// Reads at most one MiB of target memory and reports transfer completeness.
    [[nodiscard]] JsonValue read_memory(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto address = debugger_detail::parse_address(debugger_detail::required_string(params, "address", 32U));
        const auto size = debugger_detail::optional_bounded_integer(params, "size", 1U, 1024U * 1024U);
        if (size == 0U)
            throw RpcError{-32602, "size must be greater than zero"};
        const auto read = debugger_detail::require_result(
            record->live ? record->live->read_memory(address, static_cast<std::size_t>(size))
                         : record->trace->read_memory(address, static_cast<std::size_t>(size)));
        return object({{"address", debugger_detail::address_string(read.start)},
                       {"requestedSize", static_cast<std::int64_t>(read.requested_size)},
                       {"transferredSize", static_cast<std::int64_t>(read.transferred_size)},
                       {"complete", read.complete()},
                       {"hexBytes", debugger_detail::bytes_hex(read.bytes.values())}});
    }

    /// Writes a bounded hexadecimal buffer to live memory and rejects writes to replay-only sessions.
    [[nodiscard]] JsonValue write_memory(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Recorded trace memory is read-only"};
        const auto address = debugger_detail::parse_address(debugger_detail::required_string(params, "address", 32U));
        const auto bytes =
            debugger_detail::parse_bytes(debugger_detail::required_string(params, "hexBytes", 2U * 1024U * 1024U));
        if (bytes.empty())
            throw RpcError{-32602, "hexBytes must contain at least one byte"};
        debugger_detail::require_result(record->live->write_memory(address, core::BytesView{bytes}));
        return object({{"address", debugger_detail::address_string(address)},
                       {"writtenSize", static_cast<std::int64_t>(bytes.size())}});
    }

    /// Enumerates modules loaded in the current process or recorded trace.
    [[nodiscard]] JsonValue session_modules(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto modules =
            debugger_detail::require_result(record->live ? record->live->modules() : record->trace->modules());
        JsonValue::Array result;
        result.reserve(modules.size());
        for (const auto& module : modules)
            result.push_back(debugger_detail::serialize_module(module));
        return JsonValue{std::move(result)};
    }

    /// Resolves one target symbol through the current module and symbol service.
    [[nodiscard]] JsonValue resolve_symbol(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto name = debugger_detail::required_string(params, "name", 4'096U);
        const auto address = debugger_detail::require_result(record->live ? record->live->resolve_symbol(name)
                                                                          : record->trace->resolve_symbol(name));
        return object({{"name", name}, {"address", debugger_detail::address_string(address)}});
    }

    /// Drains retained portable events for HTTP clients that cannot receive stdio notifications.
    [[nodiscard]] JsonValue session_events(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto maximum = debugger_detail::optional_bounded_integer(params, "maximumEvents", 256U, 1'024U);
        JsonValue::Array result;
        {
            const std::scoped_lock lock(record->mutex);
            result.reserve(std::min<std::size_t>(record->events.size(), static_cast<std::size_t>(maximum)));
            while (!record->events.empty() && result.size() < maximum) {
                result.push_back(std::move(record->events.front()));
                record->events.pop_front();
            }
        }
        return JsonValue{std::move(result)};
    }

    /// Starts a live continue task asynchronously so later pause requests remain dispatchable.
    [[nodiscard]] JsonValue continue_execution(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Use debug/session/trace/step to advance a recorded trace"};
        bool expected = false;
        if (!record->continuation_active.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
            throw RpcError{-32009, "A continue operation is already active for this session"};
        telemetry::Span span{"debugger.continue", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        auto task = record->live->continue_execution(debugger_detail::current_operation_context());
        const auto publisher = event_publisher();
        const auto session_id = record->id;
        const std::weak_ptr<SessionRecord> weak_record{record};
        record->continuation =
            std::jthread([weak_record, task = std::move(task), publisher, session_id](std::stop_token) mutable {
                core::Result<model::StopReason> result =
                    std::unexpected{core::Error::make(core::DiagnosticCode::unknown, "Continue task did not complete")};
                try {
                    result = task.get();
                } catch (const std::exception&) {
                    result = std::unexpected{
                        core::Error::make(core::DiagnosticCode::unknown, "Continue task raised an exception")};
                } catch (...) {
                    result = std::unexpected{
                        core::Error::make(core::DiagnosticCode::unknown, "Continue task failed unexpectedly")};
                }
                const auto active = weak_record.lock();
                if (active) {
                    active->continuation_active.store(false, std::memory_order_release);
                    if (result) {
                        active->last_stop = *result;
                    }
                }
                JsonValue notification;
                if (result) {
                    notification = object({{"sessionId", session_id},
                                           {"operation", "continue"},
                                           {"success", true},
                                           {"stopReason", debugger_detail::serialize_stop_reason(*result)}});
                } else {
                    notification = object({{"sessionId", session_id},
                                           {"operation", "continue"},
                                           {"success", false},
                                           {"message", result.error().message},
                                           {"diagnosticCode", static_cast<std::int64_t>(result.error().code)}});
                }
                if (active) {
                    const std::scoped_lock lock(active->mutex);
                    active->events.push_back(object({{"kind", "operationCompleted"}, {"result", notification}}));
                    while (active->events.size() > 1'024U)
                        active->events.pop_front();
                }
                if (publisher) {
                    try {
                        publisher(std::move(notification));
                    } catch (...) {
                        telemetry::log(telemetry::Severity::error, "debugger", "Continue completion publication failed",
                                       std::array{telemetry::Field{"recode.debugger.session", session_id}});
                    }
                }
            });
        span.result("started");
        return object({{"sessionId", record->id}, {"running", true}});
    }

    /// Interrupts an active live wait and returns the resulting stop reason.
    [[nodiscard]] JsonValue pause(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "A recorded trace cannot be paused as a live process"};
        telemetry::Span span{"debugger.pause", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto stopped =
            debugger_detail::require_result(record->live->pause(debugger_detail::current_operation_context()).get());
        span.result("ok");
        return debugger_detail::serialize_stop_reason(stopped);
    }

    /// Performs one live step or a replay step into, over, or out of the selected recorded thread.
    [[nodiscard]] JsonValue step(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto action = debugger_detail::optional_string(params, "action", "into", 16U);
        telemetry::Span span{"debugger.step", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        span.attribute("recode.debugger.step.action", action);
        if (record->live) {
            auto task = action == "into"   ? record->live->step_into(debugger_detail::current_operation_context())
                        : action == "over" ? record->live->step_over(debugger_detail::current_operation_context())
                        : action == "out"  ? record->live->step_out(debugger_detail::current_operation_context())
                                           : debugger_contracts::Task<core::Result<model::StopReason>>{};
            if (!task.valid())
                throw RpcError{-32602, "Live step action must be 'into', 'over', or 'out'"};
            const auto stopped = debugger_detail::require_result(task.get());
            span.result("ok");
            return debugger_detail::serialize_stop_reason(stopped);
        }
        if (action != "into" && action != "over" && action != "out" && action != "forward" && action != "back")
            throw RpcError{-32602, "Trace step action must be 'into', 'over', 'out', 'forward', or 'back'"};
        replay::StepResult moved{};
        if (action == "over") {
            moved = debugger_detail::require_result(record->trace->step_over());
        } else if (action == "out") {
            moved = debugger_detail::require_result(record->trace->step_out());
        } else {
            const auto count = debugger_detail::optional_bounded_integer(params, "count", 1U, 1'000'000U);
            if (count == 0U)
                throw RpcError{-32602, "count must be greater than zero"};
            moved = action == "back" ? debugger_detail::require_result(record->trace->step_backward(count))
                                     : debugger_detail::require_result(record->trace->step_forward(count));
        }
        if ((action == "over" || action == "out") && moved.reason == replay::StopReason::completed) {
            const auto instruction = record->trace->instruction_pointer();
            if (instruction && consume_trace_breakpoint_hit(*record, *instruction))
                moved.reason = replay::StopReason::watchpoint;
        }
        span.attribute("recode.debugger.trace.steps", static_cast<std::int64_t>(moved.steps_executed));
        span.result(std::string{debugger_detail::trace_stop_reason_name(moved.reason)});
        return serialize_step_result(moved);
    }

    /// Steps over a bounded group of instructions while their runtime VAs remain mapped to one C source line.
    [[nodiscard]] JsonValue step_line(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Line-level stepping is available only for a live debugger session"};
        const auto* requested_addresses = params.find("addresses");
        if (requested_addresses == nullptr || !requested_addresses->is_array() ||
            requested_addresses->array().empty() || requested_addresses->array().size() > 65'536U)
            throw RpcError{-32602, "Line-step addresses must be a non-empty array with at most 65,536 entries"};
        const auto maximum_instructions =
            debugger_detail::optional_bounded_integer(params, "maximumInstructions", 32U, 256U);
        if (maximum_instructions == 0U)
            throw RpcError{-32602, "maximumInstructions must be greater than zero"};

        std::unordered_set<std::uint64_t> line_addresses;
        line_addresses.reserve(requested_addresses->array().size());
        for (const auto& value : requested_addresses->array()) {
            if (!value.is_string())
                throw RpcError{-32602, "Every line-step address must be a string"};
            line_addresses.insert(debugger_detail::parse_address(value.string()).offset);
        }

        telemetry::Span span{"debugger.step_line", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        span.attribute("recode.debugger.step.batch_limit", static_cast<std::int64_t>(maximum_instructions));
        span.attribute("recode.debugger.step.line_address_count", static_cast<std::int64_t>(line_addresses.size()));
        bool expected = false;
        if (!record->line_step_active.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            span.fail("Another line-level step is already active");
            throw RpcError{-32009, "A line-level step is already active for this session"};
        }

        JsonValue result;
        try {
            result = [&]() -> JsonValue {
                const auto current = debugger_detail::require_result(record->live->instruction_pointer());
                if (!line_addresses.contains(current.offset)) {
                    model::StopReason stale_mapping;
                    stale_mapping.kind = model::StopReasonKind::step_complete;
                    stale_mapping.description = "The current instruction no longer belongs to the selected source line";
                    span.attribute("recode.debugger.step.instructions_executed", std::int64_t{0});
                    span.result("stale_mapping");
                    return object({{"reason", debugger_detail::serialize_stop_reason(stale_mapping)},
                                   {"instructionsExecuted", std::int64_t{0}},
                                   {"lineChanged", true}});
                }

                model::StopReason stopped;
                std::uint64_t instructions_executed{};
                bool line_changed = false;
                while (instructions_executed < maximum_instructions) {
                    auto task = record->live->step_over(debugger_detail::current_operation_context());
                    if (!task.valid())
                        throw RpcError{-32001, "The debugger could not queue a line-step instruction"};
                    stopped = debugger_detail::require_result(task.get());
                    ++instructions_executed;
                    if (stopped.kind != model::StopReasonKind::step_complete)
                        break;

                    const auto next = debugger_detail::require_result(record->live->instruction_pointer());
                    if (!line_addresses.contains(next.offset)) {
                        line_changed = true;
                        break;
                    }
                }

                span.attribute("recode.debugger.step.instructions_executed",
                               static_cast<std::int64_t>(instructions_executed));
                span.result(stopped.kind != model::StopReasonKind::step_complete ? "interrupted"
                            : line_changed                                       ? "line_changed"
                                                                                 : "batch_complete");
                return object({{"reason", debugger_detail::serialize_stop_reason(stopped)},
                               {"instructionsExecuted", static_cast<std::int64_t>(instructions_executed)},
                               {"lineChanged", line_changed}});
            }();
        } catch (...) {
            span.fail("Line-level stepping failed");
            record->line_step_active.store(false, std::memory_order_release);
            throw;
        }
        record->line_step_active.store(false, std::memory_order_release);
        return result;
    }

    /// Lists session-local engine breakpoints together with their independent logical owners.
    [[nodiscard]] JsonValue session_breakpoints(const JsonValue& params) {
        const auto record = find_session_from(params);
        const std::scoped_lock lock(record->mutex);
        JsonValue::Array result;
        result.reserve(record->breakpoints.size());
        for (const auto& [id, breakpoint] : record->breakpoints) {
            JsonValue::Array owners;
            for (const auto& owner : record->breakpoint_owners[breakpoint.location])
                owners.emplace_back(owner);
            result.push_back(object({{"id", static_cast<std::int64_t>(id)},
                                     {"address", debugger_detail::address_string(breakpoint.location)},
                                     {"enabled", breakpoint.enabled},
                                     {"oneShot", breakpoint.one_shot},
                                     {"hitCount", static_cast<std::int64_t>(breakpoint.hit_count)},
                                     {"owners", std::move(owners)}}));
        }
        return JsonValue{std::move(result)};
    }

    /// Replaces one breakpoint owner group and retains failed removals for a safe retry.
    [[nodiscard]] JsonValue set_breakpoint_group(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto group = debugger_detail::required_string(params, "groupId", 4'096U);
        const auto* addresses = params.find("addresses");
        const auto* breakpoint_options = params.find("breakpoints");
        if ((addresses == nullptr) == (breakpoint_options == nullptr))
            throw RpcError{-32602, "provide exactly one of addresses or breakpoints"};
        const auto* requested = addresses != nullptr ? addresses : breakpoint_options;
        if (!requested->is_array() || requested->array().size() > 4'096U)
            throw RpcError{-32602, "breakpoint list must be an array with at most 4,096 entries"};
        std::map<core::Address, bool> desired_options;
        for (const auto& value : requested->array()) {
            if (addresses != nullptr) {
                if (!value.is_string())
                    throw RpcError{-32602, "every breakpoint address must be a string"};
                const auto address = debugger_detail::parse_address(value.string());
                const auto [position, inserted] = desired_options.emplace(address, false);
                if (!inserted && position->second)
                    throw RpcError{-32602,
                                   "Duplicate breakpoint addresses cannot request conflicting one-shot settings"};
                continue;
            }
            if (!value.is_object())
                throw RpcError{-32602, "every breakpoint option must be an object"};
            const auto address =
                debugger_detail::parse_address(debugger_detail::required_string(value, "address", 32U));
            const auto one_shot = debugger_detail::optional_boolean(value, "oneShot", false);
            const auto [position, inserted] = desired_options.emplace(address, one_shot);
            if (!inserted && position->second != one_shot)
                throw RpcError{-32602, "Duplicate breakpoint addresses cannot request conflicting one-shot settings"};
        }
        if (!record->live)
            for (const auto& [address, one_shot] : desired_options) {
                static_cast<void>(one_shot);
                if (address.space.name() != "ram" || address.offset == 0U)
                    throw RpcError{-32602, "Trace execution breakpoints require non-zero ram addresses"};
            }
        std::set<core::Address> desired;
        for (const auto& [address, one_shot] : desired_options) {
            static_cast<void>(one_shot);
            desired.insert(address);
        }
        const std::scoped_lock lock(record->mutex);
        const auto previous = record->breakpoint_groups[group];
        const auto add_engine_breakpoint = [&](core::Address address,
                                               bool one_shot) -> core::Result<model::Breakpoint> {
            if (record->live)
                return record->live->add_breakpoint(address, model::BreakpointKind::software, one_shot);
            const auto id = record->next_trace_breakpoint_id++;
            return model::Breakpoint{
                model::BreakpointId{id}, model::BreakpointKind::software, address, true, one_shot, 0U, {}};
        };
        const auto remove_engine_breakpoint = [&](const model::Breakpoint& breakpoint) -> core::Result<void> {
            if (record->live)
                return record->live->remove_breakpoint(breakpoint.id);
            return {};
        };
        /// Retains the removed engine record so failed reconfiguration can restore its previous behavior.
        struct ReplacedBreakpoint {
            core::Address address;
            model::Breakpoint previous;
            std::set<std::string> owners;
        };
        std::vector<ReplacedBreakpoint> replaced;
        // Restores replaced entries if a later operation cannot preserve this owner's group.
        const auto restore_replaced = [&] {
            for (const auto& item : replaced) {
                auto restored = add_engine_breakpoint(item.address, item.previous.one_shot);
                if (restored) {
                    const auto id = restored->id.value;
                    record->breakpoints.emplace(id, *restored);
                    record->breakpoint_owners[item.address] = item.owners;
                    continue;
                }
                const auto owner_group = record->breakpoint_groups.find(group);
                if (owner_group != record->breakpoint_groups.end()) {
                    owner_group->second.erase(item.address);
                    if (owner_group->second.empty())
                        record->breakpoint_groups.erase(owner_group);
                }
            }
        };
        // All shared owners use one engine breakpoint; a sole owner may replace its one-shot setting.
        for (const auto& [address, one_shot] : desired_options) {
            if (!record->breakpoint_owners.contains(address))
                continue;
            const auto installed = std::ranges::find_if(
                record->breakpoints, [&](const auto& item) { return item.second.location == address; });
            if (installed == record->breakpoints.end()) {
                restore_replaced();
                throw RpcError{-32603, "Owned breakpoint is missing from the native session registry"};
            }
            if (installed->second.one_shot == one_shot)
                continue;
            const auto owners = record->breakpoint_owners.find(address);
            // A persisted listing option is authoritative when DAP and listing groups share one engine breakpoint.
            const bool listing_owner = group.starts_with("listing:");
            if (owners == record->breakpoint_owners.end() || !owners->second.contains(group) ||
                (owners->second.size() != 1U && !listing_owner)) {
                restore_replaced();
                throw RpcError{-32602,
                               "A breakpoint at this address is already owned with a different one-shot setting"};
            }
            const auto previous_owners = owners->second;
            const auto removed = remove_engine_breakpoint(installed->second);
            if (!removed) {
                restore_replaced();
                debugger_detail::throw_error(removed.error());
            }
            replaced.push_back(ReplacedBreakpoint{address, installed->second, previous_owners});
            record->breakpoints.erase(installed);
            record->breakpoint_owners.erase(owners);
        }
        std::vector<std::pair<core::Address, std::uint64_t>> added;
        for (const auto& [address, one_shot] : desired_options) {
            if (record->breakpoint_owners.contains(address))
                continue;
            auto breakpoint = add_engine_breakpoint(address, one_shot);
            if (!breakpoint) {
                for (const auto& [rollback_address, rollback_id] : added) {
                    const auto found = record->breakpoints.find(rollback_id);
                    if (found != record->breakpoints.end()) {
                        static_cast<void>(remove_engine_breakpoint(found->second));
                        record->breakpoints.erase(found);
                    }
                    record->breakpoint_owners.erase(rollback_address);
                }
                restore_replaced();
                debugger_detail::throw_error(breakpoint.error());
            }
            const auto id = breakpoint->id.value;
            record->breakpoints.emplace(id, *breakpoint);
            const auto replaced_breakpoint =
                std::ranges::find_if(replaced, [&](const auto& item) { return item.address == address; });
            if (replaced_breakpoint == replaced.end())
                record->breakpoint_owners[address];
            else
                record->breakpoint_owners[address] = replaced_breakpoint->owners;
            added.emplace_back(address, id);
        }
        for (const auto address : desired)
            record->breakpoint_owners[address].insert(group);
        auto retained = desired;
        std::optional<core::Error> removal_error;
        for (const auto address : previous) {
            if (desired.contains(address))
                continue;
            auto owners = record->breakpoint_owners.find(address);
            if (owners == record->breakpoint_owners.end())
                continue;
            if (owners->second.erase(group) == 0U)
                continue;
            if (!owners->second.empty())
                continue;
            const auto breakpoint = std::ranges::find_if(
                record->breakpoints, [&](const auto& value) { return value.second.location == address; });
            if (breakpoint != record->breakpoints.end()) {
                auto removed = remove_engine_breakpoint(breakpoint->second);
                if (!removed) {
                    owners->second.insert(group);
                    retained.insert(address);
                    if (!removal_error)
                        removal_error = removed.error();
                    continue;
                }
                record->breakpoints.erase(breakpoint);
            }
            record->breakpoint_owners.erase(owners);
        }
        if (retained.empty())
            record->breakpoint_groups.erase(group);
        else
            record->breakpoint_groups[group] = std::move(retained);
        if (removal_error)
            debugger_detail::throw_error(*removal_error);
        JsonValue::Array result;
        for (const auto address : desired) {
            const auto breakpoint = std::ranges::find_if(
                record->breakpoints, [&](const auto& value) { return value.second.location == address; });
            if (breakpoint != record->breakpoints.end())
                result.push_back(object({{"id", static_cast<std::int64_t>(breakpoint->first)},
                                         {"address", debugger_detail::address_string(address)},
                                         {"verified", true},
                                         {"oneShot", breakpoint->second.one_shot},
                                         {"groupId", group}}));
        }
        return JsonValue{std::move(result)};
    }

    /// Enables or disables one active core code breakpoint by its session-local identity.
    [[nodiscard]] JsonValue enable_breakpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto id = debugger_detail::optional_bounded_integer(params, "breakpointId", 0U,
                                                                  std::numeric_limits<std::int64_t>::max());
        const auto enabled = debugger_detail::optional_boolean(params, "enabled", true);
        const std::scoped_lock lock(record->mutex);
        const auto found = record->breakpoints.find(id);
        if (found == record->breakpoints.end())
            throw RpcError{-32602, "Unknown breakpoint ID for this session"};
        if (record->live)
            debugger_detail::require_result(record->live->enable_breakpoint(found->second.id, enabled));
        found->second.enabled = enabled;
        return object({{"breakpointId", static_cast<std::int64_t>(id)}, {"enabled", enabled}});
    }

    /// Removes one engine breakpoint and clears only the logical owners that refer to that identity.
    [[nodiscard]] JsonValue remove_breakpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto id = debugger_detail::optional_bounded_integer(params, "breakpointId", 0U,
                                                                  std::numeric_limits<std::int64_t>::max());
        const std::scoped_lock lock(record->mutex);
        const auto found = record->breakpoints.find(id);
        if (found == record->breakpoints.end())
            throw RpcError{-32602, "Unknown breakpoint ID for this session"};
        const auto address = found->second.location;
        if (record->live)
            debugger_detail::require_result(record->live->remove_breakpoint(found->second.id));
        record->breakpoints.erase(found);
        record->breakpoint_owners.erase(address);
        for (auto group = record->breakpoint_groups.begin(); group != record->breakpoint_groups.end();) {
            group->second.erase(address);
            if (group->second.empty())
                group = record->breakpoint_groups.erase(group);
            else
                ++group;
        }
        return object({{"breakpointId", static_cast<std::int64_t>(id)}, {"removed", true}});
    }

    /// Lists data watchpoints tracked by the selected live session.
    [[nodiscard]] JsonValue session_watchpoints(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            return JsonValue{JsonValue::Array{}};
        const std::scoped_lock lock(record->mutex);
        JsonValue::Array result;
        result.reserve(record->watchpoints.size());
        for (const auto& [id, watchpoint] : record->watchpoints)
            result.push_back(
                object({{"id", static_cast<std::int64_t>(id)},
                        {"address", debugger_detail::address_string(watchpoint.location)},
                        {"size", static_cast<std::int64_t>(watchpoint.size)},
                        {"access", std::string{debugger_detail::watchpoint_access_name(watchpoint.access)}},
                        {"name",
                         record->watchpoint_names.contains(id) ? record->watchpoint_names.at(id) : "Memory watchpoint"},
                        {"enabled", watchpoint.enabled},
                        {"hitCount", static_cast<std::int64_t>(watchpoint.hit_count)}}));
        return JsonValue{std::move(result)};
    }

    /// Adds a live data watchpoint with validated access and bounded byte length.
    [[nodiscard]] JsonValue add_watchpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Recorded trace watchpoints use debug/session/trace/watchpoint"};
        const auto address = debugger_detail::parse_address(debugger_detail::required_string(params, "address", 32U));
        auto name = debugger_detail::optional_string(params, "name", "", 128U);
        if (name.empty())
            name = "Memory watchpoint at " + debugger_detail::address_string(address);
        const auto size = debugger_detail::optional_bounded_integer(params, "size", 1U, 8U);
        if (size == 0U)
            throw RpcError{-32602, "watchpoint size must be between one and eight bytes"};
        const auto access_name = debugger_detail::optional_string(params, "access", "write", 16U);
        model::WatchpointAccess access{};
        if (access_name == "execute")
            access = model::WatchpointAccess::execute;
        else if (access_name == "read")
            access = model::WatchpointAccess::read;
        else if (access_name == "write")
            access = model::WatchpointAccess::write;
        else if (access_name == "readWrite")
            access = model::WatchpointAccess::read_write;
        else
            throw RpcError{-32602, "access must be execute, read, write, or readWrite"};
        auto watchpoint = debugger_detail::require_result(
            record->live->add_watchpoint(address, static_cast<std::size_t>(size), access));
        {
            const std::scoped_lock lock(record->mutex);
            record->watchpoints.emplace(watchpoint.id.value, watchpoint);
            record->watchpoint_names.emplace(watchpoint.id.value, name);
        }
        return object({{"id", static_cast<std::int64_t>(watchpoint.id.value)},
                       {"address", debugger_detail::address_string(watchpoint.location)},
                       {"size", static_cast<std::int64_t>(watchpoint.size)},
                       {"access", std::string{debugger_detail::watchpoint_access_name(watchpoint.access)}},
                       {"name", name},
                       {"enabled", watchpoint.enabled}});
    }

    /// Enables or disables a data watchpoint belonging to the selected session.
    [[nodiscard]] JsonValue enable_watchpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Recorded traces do not support persistent live watchpoints"};
        const auto id = debugger_detail::optional_bounded_integer(params, "watchpointId", 0U,
                                                                  std::numeric_limits<std::int64_t>::max());
        const auto enabled = debugger_detail::optional_boolean(params, "enabled", true);
        const std::scoped_lock lock(record->mutex);
        const auto found = record->watchpoints.find(id);
        if (found == record->watchpoints.end())
            throw RpcError{-32602, "Unknown watchpoint ID for this session"};
        debugger_detail::require_result(record->live->enable_watchpoint(found->second.id, enabled));
        found->second.enabled = enabled;
        return object({{"watchpointId", static_cast<std::int64_t>(id)}, {"enabled", enabled}});
    }

    /// Removes a data watchpoint from the engine and the session-local registry.
    [[nodiscard]] JsonValue remove_watchpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Recorded traces do not support persistent live watchpoints"};
        const auto id = debugger_detail::optional_bounded_integer(params, "watchpointId", 0U,
                                                                  std::numeric_limits<std::int64_t>::max());
        const std::scoped_lock lock(record->mutex);
        const auto found = record->watchpoints.find(id);
        if (found == record->watchpoints.end())
            throw RpcError{-32602, "Unknown watchpoint ID for this session"};
        debugger_detail::require_result(record->live->remove_watchpoint(found->second.id));
        record->watchpoints.erase(found);
        record->watchpoint_names.erase(id);
        return object({{"watchpointId", static_cast<std::int64_t>(id)}, {"removed", true}});
    }

    /// Returns TTD process, lifetime, thread, module, and exception metadata for one trace session.
    [[nodiscard]] JsonValue trace_info(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace metadata is available only for recorded sessions"};
        return serialize_trace_info(debugger_detail::require_result(record->trace->trace_info()));
    }

    /// Returns the current trace cursor's opaque sequence/step pair.
    [[nodiscard]] JsonValue trace_position(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace positions are available only for recorded sessions"};
        return serialize_position(debugger_detail::require_result(record->trace->position()));
    }

    /// Seeks one replay session to an opaque position without inventing arithmetic over trace indexes.
    [[nodiscard]] JsonValue trace_seek(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace seeking is available only for recorded sessions"};
        const auto sequence = debugger_detail::optional_unsigned_decimal(params, "sequence", 0U);
        const auto steps = debugger_detail::optional_unsigned_decimal(params, "steps", 0U);
        const replay::Position position{sequence, steps};
        debugger_detail::require_result(record->trace->seek(position));
        return serialize_position(debugger_detail::require_result(record->trace->position()));
    }

    /// Advances or reverses a recorded cursor by the requested bounded number of positions.
    [[nodiscard]] JsonValue trace_step(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace stepping is available only for recorded sessions"};
        telemetry::Span span{"debugger.trace.step", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto direction = debugger_detail::optional_string(params, "direction", "forward", 16U);
        const auto count = debugger_detail::optional_bounded_integer(params, "count", 1U, 1'000'000U);
        if (count == 0U)
            throw RpcError{-32602, "count must be greater than zero"};
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        const auto result = direction == "forward"
                                ? debugger_detail::require_result(record->trace->step_forward(count))
                                : debugger_detail::require_result(record->trace->step_backward(count));
        span.attribute("recode.debugger.trace.steps", static_cast<std::int64_t>(result.steps_executed));
        span.result(std::string{debugger_detail::trace_stop_reason_name(result.reason)});
        return serialize_step_result(result);
    }

    /// Replays forward or backward until an enabled session breakpoint, exception, or trace boundary.
    [[nodiscard]] JsonValue trace_continue(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace continuation is available only for recorded sessions"};
        telemetry::Span span{"debugger.trace.continue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        const auto direction = debugger_detail::optional_string(params, "direction", "forward", 16U);
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        std::vector<core::Address> addresses;
        {
            const std::scoped_lock lock(record->mutex);
            addresses.reserve(record->breakpoints.size());
            for (const auto& [id, breakpoint] : record->breakpoints) {
                static_cast<void>(id);
                if (breakpoint.enabled)
                    addresses.push_back(breakpoint.location);
            }
        }
        const auto result =
            debugger_detail::require_result(record->trace->continue_to_breakpoint(addresses, direction == "forward"));
        if (result.reason == replay::StopReason::watchpoint) {
            const auto instruction = record->trace->instruction_pointer();
            if (instruction)
                static_cast<void>(consume_trace_breakpoint_hit(*record, *instruction));
        }
        span.attribute("recode.debugger.trace.breakpoint_count", static_cast<std::int64_t>(addresses.size()));
        span.attribute("recode.debugger.trace.steps", static_cast<std::int64_t>(result.steps_executed));
        span.result(std::string{debugger_detail::trace_stop_reason_name(result.reason)});
        return serialize_step_result(result);
    }

    /// Increments and retires the logical trace breakpoint at an execution-watchpoint address.
    [[nodiscard]] bool consume_trace_breakpoint_hit(SessionRecord& record, core::Address address) {
        const std::scoped_lock lock(record.mutex);
        const auto breakpoint = std::ranges::find_if(record.breakpoints, [&](const auto& item) {
            return item.second.location == address && item.second.enabled;
        });
        if (breakpoint == record.breakpoints.end())
            return false;
        const auto breakpoint_id = breakpoint->first;
        const auto one_shot = breakpoint->second.one_shot;
        ++breakpoint->second.hit_count;
        if (!one_shot)
            return true;
        const auto owners = record.breakpoint_owners.find(address);
        if (owners != record.breakpoint_owners.end()) {
            for (const auto& owner : owners->second) {
                const auto group = record.breakpoint_groups.find(owner);
                if (group == record.breakpoint_groups.end())
                    continue;
                group->second.erase(address);
                if (group->second.empty())
                    record.breakpoint_groups.erase(group);
            }
            record.breakpoint_owners.erase(owners);
        }
        record.breakpoints.erase(breakpoint_id);
        return true;
    }

    /// Searches one trace in either direction for a bounded memory access query.
    [[nodiscard]] JsonValue trace_watchpoint(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->trace)
            throw RpcError{-32002, "Trace watchpoint search is available only for recorded sessions"};
        const auto address = debugger_detail::parse_address(debugger_detail::required_string(params, "address", 32U));
        const auto size = debugger_detail::optional_bounded_integer(params, "size", 1U, 1U << 20U);
        if (size == 0U)
            throw RpcError{-32602, "size must be greater than zero"};
        const auto access_name = debugger_detail::optional_string(params, "access", "write", 16U);
        const auto direction = debugger_detail::optional_string(params, "direction", "forward", 16U);
        model::WatchpointAccess access{};
        if (access_name == "execute")
            access = model::WatchpointAccess::execute;
        else if (access_name == "read")
            access = model::WatchpointAccess::read;
        else if (access_name == "write")
            access = model::WatchpointAccess::write;
        else if (access_name == "readWrite")
            access = model::WatchpointAccess::read_write;
        else
            throw RpcError{-32602, "access must be execute, read, write, or readWrite"};
        if (direction != "forward" && direction != "backward")
            throw RpcError{-32602, "direction must be 'forward' or 'backward'"};
        const auto result = debugger_detail::require_result(
            record->trace->seek_watchpoint(address, static_cast<std::size_t>(size), access, direction == "forward"));
        return serialize_step_result(result);
    }

    /// Starts one isolated worker and exposes its core live session through a stable parent-owned session ID.
    [[nodiscard]] JsonValue launch_in_worker(std::string_view method, const JsonValue& params,
                                             std::uint64_t operation_timeout_ms, bool process_owned) {
        auto record = std::make_shared<SessionRecord>();
        record->id = next_session_id("live");
        record->kind = SessionKind::live;
        record->process_owned = process_owned;
        record->operation_timeout = std::chrono::milliseconds{operation_timeout_ms};
        record->operation_context = telemetry::capture_context();
        {
            const std::scoped_lock lock(mutex_);
            if (shutting_down_)
                throw RpcError{-32001, "Debugger service is shutting down"};
            if (sessions_.size() >= 128U)
                throw RpcError{-32009, "The backend debugger session limit has been reached"};
            sessions_.emplace(record->id, record);
        }

        const std::weak_ptr<SessionRecord> weak_record{record};
        const auto parent_session_id = record->id;
        try {
            record->worker =
                std::make_shared<DebuggerWorker>([this, weak_record, parent_session_id](const JsonValue& notification) {
                    forward_worker_notification(weak_record, parent_session_id, notification);
                });
            auto result = record->worker->request(method, params, record->operation_timeout + std::chrono::seconds{5});
            const auto* session = result.find("session");
            const auto* child_id = session == nullptr ? nullptr : session->find("sessionId");
            if (child_id == nullptr || !child_id->is_string() || child_id->string().empty())
                throw RpcError{-32001, "Debugger worker returned a malformed session identity"};
            record->worker_session_id = child_id->string();
            result.at("session").at("sessionId") = record->id;
            record->ready.store(true, std::memory_order_release);
            return result;
        } catch (...) {
            erase_session(record->id);
            record->worker.reset();
            throw;
        }
    }

    /// Rewrites the per-worker session identity in a routed request and its session-bearing result fields.
    [[nodiscard]] JsonValue forward_worker_request(std::string_view method, const JsonValue& params,
                                                   const std::shared_ptr<SessionRecord>& record,
                                                   const std::shared_ptr<DebuggerWorker>& worker) {
        if (!worker || record->worker_session_id.empty())
            throw RpcError{-32001, "Debugger session worker is not ready"};
        if (method == "debug/session/continue" || method == "debug/session/pause" || method == "debug/session/step" ||
            method == "debug/session/stepLine") {
            const auto context = telemetry::capture_context();
            const std::scoped_lock lock(record->mutex);
            record->operation_context = context;
        }
        auto worker_params = params;
        worker_params.object().insert_or_assign("sessionId", record->worker_session_id);
        auto result = worker->request(method, worker_params, record->operation_timeout + std::chrono::seconds{5});
        if (method == "debug/session/state")
            result.at("session").at("sessionId") = record->id;
        else if (method == "debug/session/continue")
            result.at("sessionId") = record->id;
        else if (method == "debug/session/close")
            result.at("sessionId") = record->id;
        else if (method == "debug/session/events") {
            for (auto& event : result.array()) {
                if (const auto* nested = event.find("result");
                    nested != nullptr && nested->is_object() && event.at("result").find("sessionId") != nullptr)
                    event.at("result").at("sessionId") = record->id;
            }
        }
        return result;
    }

    /// Maps a worker event envelope to its parent session and publishes it through the backend server.
    void forward_worker_notification(const std::weak_ptr<SessionRecord>& weak_record,
                                     std::string_view parent_session_id, const JsonValue& notification) {
        const auto record = weak_record.lock();
        if (!record)
            return;
        telemetry::ContextSnapshot operation_context;
        {
            const std::scoped_lock lock(record->mutex);
            operation_context = record->operation_context;
        }
        telemetry::ContextScope context{operation_context};
        telemetry::Span span{"debugger.worker.event", operation_context.operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        span.attribute("recode.debugger.session", parent_session_id);
        auto forwarded = notification;
        if (forwarded.is_object() && forwarded.find("sessionId") != nullptr)
            forwarded.at("sessionId") = std::string{parent_session_id};
        const auto publisher = event_publisher();
        if (!publisher) {
            span.result("no_publisher");
            return;
        }
        try {
            publisher(std::move(forwarded));
            span.result("ok");
        } catch (...) {
            span.fail("Debugger worker event publication failed");
            telemetry::log(telemetry::Severity::error, "debugger", "Debugger worker event publication failed",
                           std::array{telemetry::Field{"recode.debugger.session", std::string{parent_session_id}}});
        }
    }

    /// Creates and indexes a live core session before installing its event sink.
    [[nodiscard]] std::shared_ptr<SessionRecord> create_live_record(model::SessionOptions options) {
        const auto debugger = require_live_debugger();
        auto live = debugger_detail::require_result(debugger->create_session(std::move(options)));
        auto record = std::make_shared<SessionRecord>();
        record->id = next_session_id("live");
        record->kind = SessionKind::live;
        record->live = std::move(live);
        {
            const std::scoped_lock lock(mutex_);
            if (shutting_down_)
                throw RpcError{-32001, "Debugger service is shutting down"};
            if (sessions_.size() >= 128U)
                throw RpcError{-32009, "The backend debugger session limit has been reached"};
            sessions_.emplace(record->id, record);
        }
        const auto publisher = event_publisher();
        const std::weak_ptr<SessionRecord> weak_record{record};
        const auto session_id = record->id;
        auto sink_result =
            record->live->set_event_sink([weak_record, publisher, session_id](const model::DebugEvent& event) {
                const auto active_record = weak_record.lock();
                if (!active_record)
                    return;
                const auto* stopped = std::get_if<model::ExecutionStoppedEvent>(&event.payload);
                if (active_record->line_step_active.load(std::memory_order_acquire) &&
                    event.kind == model::EventKind::execution_stopped && stopped != nullptr &&
                    stopped->reason.kind == model::StopReasonKind::step_complete)
                    return;
                telemetry::ContextScope context{telemetry::capture_context()};
                telemetry::Span span{"debugger.event", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                     "debugger"};
                span.attribute("recode.debugger.session", session_id);
                span.attribute("recode.debugger.event_kind", static_cast<std::int64_t>(event.kind));
                auto payload = debugger_detail::serialize_event(event);
                const auto record = weak_record.lock();
                if (record) {
                    std::scoped_lock lock(record->mutex);
                    // DbgEng removes one-shot breakpoints immediately after the callback returns; retire their RPC
                    // owners now.
                    const auto* hit = std::get_if<model::BreakpointHitEvent>(&event.payload);
                    if (hit != nullptr && hit->breakpoint.one_shot) {
                        const auto address = hit->breakpoint.location;
                        const auto owners = record->breakpoint_owners.find(address);
                        if (owners != record->breakpoint_owners.end()) {
                            for (const auto& owner : owners->second) {
                                const auto group = record->breakpoint_groups.find(owner);
                                if (group == record->breakpoint_groups.end())
                                    continue;
                                group->second.erase(address);
                                if (group->second.empty())
                                    record->breakpoint_groups.erase(group);
                            }
                            record->breakpoint_owners.erase(owners);
                        }
                        record->breakpoints.erase(hit->breakpoint.id.value);
                    }
                    if (record->events.size() == 1'024U)
                        record->events.pop_front();
                    record->events.push_back(payload);
                }
                if (publisher) {
                    try {
                        publisher(object({{"sessionId", session_id}, {"event", std::move(payload)}}));
                    } catch (...) {
                        telemetry::log(telemetry::Severity::error, "debugger", "Debugger event publication failed",
                                       std::array{telemetry::Field{"recode.debugger.session", session_id}});
                    }
                }
                span.result("ok");
            });
        if (!sink_result) {
            erase_session(record->id);
            debugger_detail::throw_error(sink_result.error());
        }
        return record;
    }

    /// Looks up one session while retaining it beyond the registry lock's lifetime.
    [[nodiscard]] std::shared_ptr<SessionRecord> find_session(std::string id) const {
        const std::scoped_lock lock(mutex_);
        const auto found = sessions_.find(id);
        if (found == sessions_.end())
            throw RpcError{-32602, "Unknown debugger session ID"};
        if (!found->second->ready.load(std::memory_order_acquire))
            throw RpcError{-32001, "Debugger session is still initializing"};
        return found->second;
    }

    /// Copies a worker reference under the session lock so close can safely retire it during concurrent RPC calls.
    [[nodiscard]] std::shared_ptr<DebuggerWorker> copy_worker(const std::shared_ptr<SessionRecord>& record) const {
        const std::scoped_lock lock(record->mutex);
        return record->worker;
    }

    /// Parses the common session ID parameter and retains the matching session record.
    [[nodiscard]] std::shared_ptr<SessionRecord> find_session_from(const JsonValue& params) const {
        return find_session(debugger_detail::required_string(params, "sessionId", 128U));
    }

    /// Removes one session from the registry without invalidating existing in-flight handles.
    void erase_session(std::string_view id) {
        const std::scoped_lock lock(mutex_);
        sessions_.erase(std::string{id});
    }

    /// Allocates an opaque monotonically increasing RPC identity across live and replay sessions.
    [[nodiscard]] std::string next_session_id(std::string_view kind) {
        return std::string{kind} + "-" + std::to_string(next_id_.fetch_add(1U, std::memory_order_relaxed));
    }

    /// Copies the current event callback without retaining the session-registry lock during publication.
    [[nodiscard]] EventPublisher event_publisher() const {
        const std::scoped_lock lock(mutex_);
        return publisher_;
    }

    /// Returns the live factory or its stored unsupported/platform diagnostic.
    [[nodiscard]] std::shared_ptr<debugger_contracts::IDebugger> require_live_debugger() const {
        if (live_debugger_)
            return live_debugger_;
        if (live_error_)
            debugger_detail::throw_error(*live_error_);
        throw RpcError{-32002, "Live debugging is unavailable on this platform"};
    }

    /// Returns the replay factory or its stored optional-dependency diagnostic.
    [[nodiscard]] std::shared_ptr<debugger_contracts::IReplayDebugger> require_trace_debugger() const {
        if (trace_error_)
            debugger_detail::throw_error(*trace_error_);
        if (trace_debugger_)
            return trace_debugger_;
        throw RpcError{-32002, "TTD replay is unavailable; install its optional API/runtime dependencies"};
    }

    /// Validates and copies a bounded array of string launch arguments.
    [[nodiscard]] static std::vector<std::string> read_string_array(const JsonValue& params, std::string_view key,
                                                                    std::size_t maximum_count,
                                                                    std::size_t maximum_length) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_array() || value->array().size() > maximum_count)
            throw RpcError{-32602, std::string{key} + " must be a bounded array of strings"};
        std::vector<std::string> result;
        result.reserve(value->array().size());
        for (const auto& item : value->array()) {
            if (!item.is_string() || item.string().size() > maximum_length)
                throw RpcError{-32602, std::string{key} + " contains an invalid string"};
            result.push_back(item.string());
        }
        return result;
    }

    /// Validates and copies bounded string-valued environment variables.
    [[nodiscard]] static std::map<std::string, std::string> read_string_map(const JsonValue& params,
                                                                            std::string_view key,
                                                                            std::size_t maximum_count,
                                                                            std::size_t maximum_length) {
        const auto* value = params.find(key);
        if (value == nullptr)
            return {};
        if (!value->is_object() || value->object().size() > maximum_count)
            throw RpcError{-32602, std::string{key} + " must be an object with a bounded number of string values"};
        std::map<std::string, std::string> result;
        for (const auto& [name, item] : value->object()) {
            if (name.empty() || name.size() > maximum_length || !item.is_string() ||
                item.string().size() > maximum_length)
                throw RpcError{-32602, std::string{key} + " contains an invalid environment entry"};
            result.emplace(name, item.string());
        }
        return result;
    }

    /// Serializes the opaque TTD position without encouraging arithmetic over gaps.
    [[nodiscard]] static JsonValue serialize_position(replay::Position position) {
        return object({{"sequence", std::to_string(position.sequence)}, {"steps", std::to_string(position.steps)}});
    }

    /// Serializes trace lifetime and aggregate process metadata for replay clients.
    [[nodiscard]] static JsonValue serialize_trace_info(const replay::TraceInfo& info) {
        return object({{"firstPosition", serialize_position(info.lifetime.first)},
                       {"lastPosition", serialize_position(info.lifetime.last)},
                       {"processId", static_cast<std::int64_t>(info.process_id)},
                       {"pebAddress",
                        debugger_detail::address_string(core::Address{core::AddressSpaceId{"ram"}, info.peb_address})},
                       {"threadCount", static_cast<std::int64_t>(info.thread_count)},
                       {"moduleCount", static_cast<std::int64_t>(info.module_count)},
                       {"exceptionCount", static_cast<std::int64_t>(info.exception_count)},
                       {"keyframeCount", static_cast<std::int64_t>(info.keyframe_count)}});
    }

    /// Serializes replay progress and the opaque cursor positions returned by TTD.
    [[nodiscard]] static JsonValue serialize_step_result(const replay::StepResult& step) {
        return object({{"position", serialize_position(step.position)},
                       {"previousPosition", serialize_position(step.previous_position)},
                       {"reason", std::string{debugger_detail::trace_stop_reason_name(step.reason)}},
                       {"stepsExecuted", static_cast<std::int64_t>(step.steps_executed)},
                       {"instructionsExecuted", static_cast<std::int64_t>(step.instructions_executed)}});
    }

    mutable std::mutex mutex_;
    std::shared_ptr<debugger_contracts::IDebugger> live_debugger_;
    std::shared_ptr<debugger_contracts::IReplayDebugger> trace_debugger_;
    std::optional<core::Error> live_error_;
    std::optional<core::Error> trace_error_;
    std::map<std::string, std::shared_ptr<SessionRecord>, std::less<>> sessions_;
    EventPublisher publisher_;
    std::atomic<std::uint64_t> next_id_{1U};
    DebuggerSessionHosting hosting_;
    bool shutting_down_{};
};

} // namespace recode::runtime::rpc
