// Module purpose: This module owns RPC-facing live and replay session records and routes operations to their backends,
// preserving session identity across requests.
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
import recode.runtime.rpc.debugger.dto;
import recode.runtime.rpc.debugger.trace_sessions;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.protocol.parameters;
import recode.runtime.rpc.debugger_worker;
import recode.observability.telemetry;
import recode.service.debugger.win_dbg_eng;
import recode.service.debugger.win_ttd;
import std;

export namespace recode::runtime::rpc {

namespace debugger_contracts = recode::core::contracts;
namespace core = recode::core;
namespace model = recode::core::debugger;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_services = recode::runtime::rpc::debugger;
namespace replay = recode::core::replay;
namespace telemetry = recode::observability::telemetry;
namespace live_service = recode::services::debugger::win_dbg_eng;
namespace trace_service = recode::services::debugger::win_ttd;

namespace debugger_detail {
#if defined(_WIN32)
/// Owns one Windows kernel handle and closes it before releasing the associated process snapshot.
class ScopedProcessHandle final {
public:
    /// Takes exclusive ownership of one native process or snapshot handle.
    /// @param handle Native database, process, or socket handle owned by the wrapper.
    explicit ScopedProcessHandle(HANDLE handle) noexcept : handle_(handle) {}

    /// Closes a valid owned handle exactly once.
    ~ScopedProcessHandle() {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
    }

    /// Prevents copying native handle ownership.
    ScopedProcessHandle(
        const ScopedProcessHandle& /* Source wrapper whose native handle ownership cannot be copied. */) = delete;

    /// Prevents copying native handle ownership.
    ScopedProcessHandle& operator=(
        const ScopedProcessHandle& /* Source wrapper whose native handle ownership cannot be reassigned. */) = delete;

    /// Returns the underlying handle without transferring ownership.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

    /// Reports whether the owned handle can be used by a Windows API.
    [[nodiscard]] explicit operator bool() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

private:
    /// Owned Windows handle closed when this scoped wrapper is destroyed.
    HANDLE handle_{};
};

/// Converts a bounded Windows process image path to UTF-8 for the JSON-RPC contract.
/// @param image Binary image whose symbols or instructions are being processed.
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
using debugger_dto::address_string;
using debugger_dto::byte_order_name;
using debugger_dto::bytes_hex;
using debugger_dto::event_kind_name;
using debugger_dto::execution_state_name;
using debugger_dto::process_state_name;
using debugger_dto::serialize_event;
using debugger_dto::serialize_module;
using debugger_dto::serialize_process;
using debugger_dto::serialize_register;
using debugger_dto::serialize_register_value;
using debugger_dto::serialize_session;
using debugger_dto::serialize_stop_reason;
using debugger_dto::serialize_thread;
using debugger_dto::session_state_name;
using debugger_dto::stop_reason_name;
using debugger_dto::thread_state_name;
using debugger_dto::trace_stop_reason_name;
using debugger_dto::watchpoint_access_name;

using protocol::optional_boolean;
using protocol::optional_bounded_integer;
using protocol::optional_string;
using protocol::optional_unsigned_decimal;
using protocol::required_string;

/// Converts a portable error into a JSON-RPC diagnostic with remediation metadata.
/// @param error Failure value to format or propagate.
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
/// @param result Result value to inspect or return.
template <class Value> [[nodiscard]] inline Value require_result(core::Result<Value> result) {
    if (!result)
        throw_error(result.error());
    return std::move(*result);
}

/// Requires a successful void operation or raises its structured RPC diagnostic.
/// @param result Result value to inspect or return.
inline void require_result(core::Result<void> result) {
    if (!result)
        throw_error(result.error());
}

/// Converts UTF-8 request text to a native filesystem path without using the active ANSI code page.
[[nodiscard]] inline std::filesystem::path filesystem_path_utf8(std::string_view value) {
    if (value.empty() || value.find('\0') != std::string_view::npos)
        throw RpcError{-32602, "libraryPath must be a non-empty path without null characters"};
    std::u8string utf8;
    utf8.reserve(value.size());
    for (const unsigned char byte : value)
        utf8.push_back(static_cast<char8_t>(byte));
    return std::filesystem::path{utf8};
}

/// Reads an optional non-empty patch path from an opt-in launch or attach request.
[[nodiscard]] inline std::optional<std::filesystem::path> optional_runtime_patch_path(const JsonValue& params) {
    const auto* value = params.find("runtimePatchPath");
    if (value == nullptr)
        return std::nullopt;
    if (!value->is_string())
        throw RpcError{-32602, "runtimePatchPath must be a string"};
    return filesystem_path_utf8(value->string());
}

/// Serializes one portable runtime-library success into the stable RPC DTO shape.
[[nodiscard]] inline JsonValue serialize_runtime_library_result(std::string session_id,
                                                                const core::RuntimeLibraryLoadResult& result) {
    JsonValue::Object value{
        {"sessionId", std::move(session_id)},
        {"processId", result.process_id.value},
        {"moduleBase", address_string(core::Address{core::AddressSpaceId{"process"}, result.module_base})},
        {"alreadyLoaded", result.already_loaded},
        {"initialized", result.initialized}};
    if (result.initializer_status)
        value.emplace("initializerStatus", static_cast<std::int64_t>(*result.initializer_status));
    return JsonValue{std::move(value)};
}

/// Raises a structured JSON-RPC diagnostic for a portable runtime-library failure.
[[noreturn]] inline void throw_runtime_library_failure(const core::RuntimeLibraryLoadFailure& failure) {
    std::int64_t code = -32001;
    if (failure.code == core::RuntimeLibraryLoadErrorCode::invalid_request)
        code = -32602;
    else if (failure.code == core::RuntimeLibraryLoadErrorCode::unsupported ||
             failure.code == core::RuntimeLibraryLoadErrorCode::architecture_mismatch)
        code = -32002;
    else if (failure.code == core::RuntimeLibraryLoadErrorCode::duplicate_conflict)
        code = -32009;
    else if (failure.code == core::RuntimeLibraryLoadErrorCode::timed_out)
        code = -32010;
    JsonValue::Object data{{"runtimeLibraryFailureCode", static_cast<std::int64_t>(failure.code)}};
    if (!failure.remediation.empty())
        data.emplace("remediation", failure.remediation);
    throw RpcError{code, failure.message, JsonValue{std::move(data)}};
}

/// Parses a hexadecimal address while preserving the core's named address space.
/// @param value Address text to parse while preserving the selected address space.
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

/// Parses bounded hexadecimal byte strings without accepting odd nibbles or separators.
/// @param value Hexadecimal byte text to decode.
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
    /// @param hosting Debugger worker-hosting mode selected for the registry.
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
    /// @param publisher Event publisher used to notify runtime subscribers after commit.
    /// Installs the callback used for asynchronous stdio notifications and clears it during shutdown.
    /// @param publisher Event publisher used to notify runtime subscribers after commit.
    void set_event_publisher(EventPublisher publisher) {
        const std::scoped_lock lock(mutex_);
        publisher_ = std::move(publisher);
    }

    /// Adopts an initialized VM session into the same lifecycle, event queue, and RPC identity registry as native sessions.
    /// @param live Fully constructed debugger session whose process state is already stopped and inspectable.
    /// @return Normal debugger-session and process DTOs consumed by the existing DAP adapter.
    [[nodiscard]] JsonValue adopt_live_session(std::shared_ptr<debugger_contracts::ILiveDebugSession> live) {
        if (!live)
            throw RpcError{-32602, "A P-Code debugger session must provide a live session handle"};
        auto record = create_live_record({}, std::move(live));
        record->process_owned = true;
        try {
            const auto process = debugger_detail::require_result(record->live->process());
            record->ready.store(true, std::memory_order_release);
            return object({{"session", debugger_detail::serialize_session(record->id, "live", record->live->state())},
                           {"process", debugger_detail::serialize_process(process)}});
        } catch (...) {
            static_cast<void>(record->live->set_event_sink({}));
            static_cast<void>(record->live->terminate());
            erase_session(record->id);
            throw;
        }
    }
    /// Dispatches a typed debugger RPC method without holding the project-service mutex.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        if (method.starts_with("debug/session/") && method != "debug/session/close") {
            if (const auto* session_id = params.find("sessionId"); session_id != nullptr && session_id->is_string()) {
                const auto record = find_session(session_id->string());
                if (const auto worker = copy_worker(record); worker)
                    return forward_worker_request(method, params, record, worker);
            }
        }
        if (debugger_services::TraceSessionService::handles(method)) {
            const auto record = find_session_from(params);
            const debugger_services::TraceSessionContext context{
                .trace = record->trace,
                .enabled_breakpoints =
                    [record] {
                        const std::scoped_lock lock(record->mutex);
                        std::vector<core::Address> addresses;
                        addresses.reserve(record->breakpoints.size());
                        for (const auto& [id, breakpoint] : record->breakpoints) {
                            static_cast<void>(id);
                            if (breakpoint.enabled)
                                addresses.push_back(breakpoint.location);
                        }
                        return addresses;
                    },
                .consume_breakpoint_hit =
                    [this, record](core::Address address) { return consume_trace_breakpoint_hit(*record, address); },
                .parse_address = debugger_detail::parse_address,
                .require_trace_info =
                    [](core::Result<replay::TraceInfo> result) {
                        return debugger_detail::require_result(std::move(result));
                    },
                .require_position =
                    [](core::Result<replay::Position> result) {
                        return debugger_detail::require_result(std::move(result));
                    },
                .require_success =
                    [](core::Result<void> result) { debugger_detail::require_result(std::move(result)); },
                .require_step_result =
                    [](core::Result<replay::StepResult> result) {
                        return debugger_detail::require_result(std::move(result));
                    }};
            return debugger_services::TraceSessionService::handle(method, params, context);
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
        if (method == "debug/session/library/load")
            return load_runtime_library(params);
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
        if (method == "debug/session/source/resolve")
            return resolve_native_source_line(params);
        if (method == "debug/session/frame/variables")
            return native_frame_variables(params);
        if (method == "debug/session/frame/evaluate")
            return evaluate_native_expression(params);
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
                        static_cast<void>(record->live->pause(debugger_detail::current_operation_context()));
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
        /// Identity assigned to this debugger session.
        std::string id;
        /// Publishes fully initialized session fields before concurrent readers enumerate or route this record.
        std::atomic_bool ready{};
        /// Kind discriminator for the represented value.
        SessionKind kind{SessionKind::live};
        /// Live debugger session owned by this record.
        std::shared_ptr<debugger_contracts::ILiveDebugSession> live;
        /// Isolated debugger worker that hosts this record's live session.
        std::shared_ptr<DebuggerWorker> worker;
        /// Worker-local session identity mapped to the parent-visible session ID.
        std::string worker_session_id;
        /// Maximum duration allowed for an operation routed through this debugger session.
        std::chrono::milliseconds operation_timeout{30'000};
        /// Captured telemetry context restored by asynchronous work for this session.
        telemetry::ContextSnapshot operation_context;
        /// Whether session cleanup is allowed to terminate the launched debuggee process.
        bool process_owned{};
        /// Replay session represented by this record when the session uses a recorded trace.
        std::shared_ptr<debugger_contracts::IReplayDebugSession> trace;
        /// Protects mutable session state while requests and continuation work run concurrently.
        std::mutex mutex;
        /// Retained debugger event notifications awaiting delivery to polling clients.
        std::deque<JsonValue> events;
        /// Monotonic start time used to report event rate without depending on wall-clock adjustments.
        std::chrono::steady_clock::time_point event_telemetry_started_at{std::chrono::steady_clock::now()};
        /// Number of debugger notifications observed by this session's telemetry boundary.
        std::uint64_t telemetry_event_count{};
        /// Number of event spans emitted before repetitive-event sampling was applied.
        std::uint64_t telemetry_event_span_count{};
        /// Number of repetitive event spans emitted before the per-session cap was reached.
        std::uint64_t telemetry_repetitive_span_count{};
        /// Number of repetitive notifications whose event span was suppressed by the cap.
        std::uint64_t telemetry_suppressed_count{};
        /// Fixed event-kind totals used to explain rates without allocating from the event callback.
        std::array<std::uint64_t, 12> telemetry_event_counts_by_kind{};
        /// Total live notifications evicted from the bounded history during this session's lifetime.
        std::uint64_t event_history_evicted{};
        /// Engine breakpoints indexed by their session-local identities.
        std::map<std::uint64_t, model::Breakpoint> breakpoints;
        /// Next session-local identity assigned to an emulated trace breakpoint.
        std::uint64_t next_trace_breakpoint_id{1U};
        /// Breakpoint addresses grouped by their logical owner names.
        std::map<std::string, std::set<core::Address>> breakpoint_groups;
        /// Logical breakpoint groups that currently own each address.
        std::map<core::Address, std::set<std::string>> breakpoint_owners;
        /// Engine watchpoints indexed by their session-local identities.
        std::map<std::uint64_t, model::Watchpoint> watchpoints;
        /// Client-provided watchpoint labels indexed by watchpoint identity.
        std::map<std::uint64_t, std::string> watchpoint_names;
        /// Most recent stop reason observed for the session.
        std::optional<model::StopReason> last_stop;
        /// Indicates that asynchronous continue processing is active.
        std::atomic_bool continuation_active{};
        /// Indicates that an asynchronous source-line step is active.
        std::atomic_bool line_step_active{};
        /// Prevents overlapping runtime-library operations and session closure while a load is in progress.
        std::atomic_bool runtime_library_load_active{};
        /// Worker thread that advances an asynchronous continue operation.
        std::jthread continuation;
    };

    /// Describes one event's telemetry accounting while leaving functional delivery untouched.
    struct EventTelemetrySnapshot final {
        /// Stable event category from the bounded debugger event vocabulary.
        std::string_view event_kind_name;
        /// Total debugger events observed by the session so far.
        std::uint64_t session_event_count{};
        /// Events observed for this category so far.
        std::uint64_t event_kind_count{};
        /// Total event spans emitted before repetitive-event sampling.
        std::uint64_t event_span_count{};
        /// Repetitive event spans suppressed so far.
        std::uint64_t suppressed_count{};
        /// Cumulative session event rate in events per second.
        double session_event_rate_per_second{};
        /// Whether this event should create a detailed event span.
        bool emit_span{};
        /// Whether this suppression count should produce a checkpoint log.
        bool log_suppression_checkpoint{};
    };

    /// Normalizes a worker-supplied event kind into the finite debugger event vocabulary.
    /// @param event_kind Candidate event kind from the in-process event or worker notification.
    /// @return A known stable event kind or `unknown` when the value is outside the contract.
    [[nodiscard]] static std::string_view normalize_event_kind_name(std::string_view event_kind) noexcept {
        constexpr std::array known_event_kinds{"processOutput", "processCreated", "processExited", "threadCreated",
                                               "threadExited", "moduleLoaded", "moduleUnloaded", "breakpointHit",
                                               "watchpointHit", "exception", "executionStopped"};
        for (const auto known_kind : known_event_kinds) {
            if (event_kind == known_kind)
                return known_kind;
        }
        return "unknown";
    }

    /// Maps the stable debugger event vocabulary to fixed per-session counter slots.
    /// @param event_kind Normalized event category returned by `normalize_event_kind_name`.
    /// @return One of the eleven event slots or the final slot reserved for unknown values.
    [[nodiscard]] static std::size_t event_kind_index(std::string_view event_kind) noexcept {
        if (event_kind == "processOutput")
            return 0U;
        if (event_kind == "processCreated")
            return 1U;
        if (event_kind == "processExited")
            return 2U;
        if (event_kind == "threadCreated")
            return 3U;
        if (event_kind == "threadExited")
            return 4U;
        if (event_kind == "moduleLoaded")
            return 5U;
        if (event_kind == "moduleUnloaded")
            return 6U;
        if (event_kind == "breakpointHit")
            return 7U;
        if (event_kind == "watchpointHit")
            return 8U;
        if (event_kind == "exception")
            return 9U;
        if (event_kind == "executionStopped")
            return 10U;
        return 11U;
    }

    /// Identifies event kinds that may repeat quickly without changing debugger control state.
    /// @param event_kind Stable category name produced by `normalize_event_kind_name`.
    /// @return True for output, thread, and module notifications eligible for bounded span sampling.
    [[nodiscard]] static bool is_repetitive_event_kind(std::string_view event_kind) noexcept {
        return event_kind == "processOutput" || event_kind == "threadCreated" || event_kind == "threadExited" ||
               event_kind == "moduleLoaded" || event_kind == "moduleUnloaded";
    }

    /// Counts one event and decides whether its telemetry span fits the session's repetitive-event budget.
    /// @param record Session telemetry state protected by `record.mutex` for the duration of this call.
    /// @param event_kind Stable category name from the debugger event vocabulary.
    /// @return Snapshot with cumulative event rate and the span/log decisions for this event.
    [[nodiscard]] static EventTelemetrySnapshot account_event_telemetry_locked(SessionRecord& record,
                                                                               std::string_view event_kind) {
        constexpr std::uint64_t repetitive_span_cap = 128U;
        const auto stable_kind = normalize_event_kind_name(event_kind);
        const auto kind_count = ++record.telemetry_event_counts_by_kind[event_kind_index(stable_kind)];
        const auto session_event_count = ++record.telemetry_event_count;
        const auto repetitive = is_repetitive_event_kind(stable_kind);
        const auto emit_span = !repetitive || record.telemetry_repetitive_span_count < repetitive_span_cap;
        if (emit_span) {
            ++record.telemetry_event_span_count;
            if (repetitive)
                ++record.telemetry_repetitive_span_count;
        } else {
            ++record.telemetry_suppressed_count;
        }
        const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                                           record.event_telemetry_started_at)
                                 .count();
        const auto rate = elapsed > 0.0 ? static_cast<double>(session_event_count) / elapsed
                                        : static_cast<double>(session_event_count);
        const auto suppressed_count = record.telemetry_suppressed_count;
        return EventTelemetrySnapshot{stable_kind,
                                      session_event_count,
                                      kind_count,
                                      record.telemetry_event_span_count,
                                      suppressed_count,
                                      rate,
                                      emit_span,
                                      !emit_span && (suppressed_count == 1U || suppressed_count % 256U == 0U)};
    }

    /// Adds finite event-rate and sampling fields to a debugger event span.
    /// @param span Event span receiving aggregate telemetry attributes.
    /// @param session_id Stable session identity associated with the event.
    /// @param snapshot Cumulative event and sampling state captured under the session mutex.
    static void attach_event_telemetry(telemetry::Span& span, std::string_view session_id,
                                       const EventTelemetrySnapshot& snapshot) {
        span.attribute("recode.debugger.session", session_id);
        span.attribute("recode.debugger.event_kind_name", snapshot.event_kind_name);
        span.attribute("recode.debugger.event_kind_count", static_cast<std::int64_t>(snapshot.event_kind_count));
        span.attribute("recode.debugger.session_event_count", static_cast<std::int64_t>(snapshot.session_event_count));
        span.attribute("recode.debugger.session_event_rate_per_second", snapshot.session_event_rate_per_second);
        span.attribute("recode.debugger.telemetry_event_span_count",
                       static_cast<std::int64_t>(snapshot.event_span_count));
        span.attribute("recode.debugger.telemetry_suppressed_count",
                       static_cast<std::int64_t>(snapshot.suppressed_count));
        span.attribute("recode.debugger.telemetry_repetitive_span_cap", static_cast<std::int64_t>(128U));
    }

    /// Emits periodic, payload-free detail when repetitive debugger event spans are sampled out.
    /// @param session_id Stable debugger session identity that owns the sampling counters.
    /// @param snapshot Cumulative event totals and the suppression checkpoint decision.
    static void log_event_telemetry_suppression(std::string_view session_id,
                                                const EventTelemetrySnapshot& snapshot) {
        if (!snapshot.log_suppression_checkpoint)
            return;
        telemetry::log(telemetry::Severity::debug, "debugger",
                       "Debugger event telemetry sampled repetitive notifications",
                       std::array{telemetry::Field{"recode.debugger.session", std::string{session_id}},
                                  telemetry::Field{"recode.debugger.event_kind_name",
                                                   std::string{snapshot.event_kind_name}},
                                  telemetry::Field{"recode.debugger.event_kind_count",
                                                   static_cast<std::int64_t>(snapshot.event_kind_count)},
                                  telemetry::Field{"recode.debugger.session_event_count",
                                                   static_cast<std::int64_t>(snapshot.session_event_count)},
                                  telemetry::Field{"recode.debugger.session_event_rate_per_second",
                                                   snapshot.session_event_rate_per_second},
                                  telemetry::Field{"recode.debugger.telemetry_suppressed_count",
                                                   static_cast<std::int64_t>(snapshot.suppressed_count)},
                                  telemetry::Field{"recode.debugger.telemetry_repetitive_span_cap",
                                                   static_cast<std::int64_t>(128U)}});
    }

    /// Clears the per-session runtime-load guard when an RPC finishes or throws.
    struct RuntimeLibraryActivityGuard final {
        std::atomic_bool& active;

        /// Releases the session operation slot after the loader result is delivered.
        ~RuntimeLibraryActivityGuard() {
            active.store(false, std::memory_order_release);
        }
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

    /// Loads and initializes a runtime library through the portable live-session contract.
    [[nodiscard]] JsonValue apply_runtime_library(const std::shared_ptr<SessionRecord>& record,
                                                  std::filesystem::path library_path,
                                                  std::optional<std::string> initializer_symbol = std::nullopt) {
        telemetry::Span span{"debugger.library.load", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        if (!record || record->kind != SessionKind::live || !record->live)
            throw RpcError{-32002, "Runtime libraries can be loaded only into live debugger sessions"};
        if (record->runtime_library_load_active.exchange(true, std::memory_order_acq_rel))
            throw RpcError{-32009, "A runtime library operation is already active for this debugger session"};
        RuntimeLibraryActivityGuard guard{record->runtime_library_load_active};
        const auto process = debugger_detail::require_result(record->live->process());
        core::RuntimeLibraryLoadRequest request;
        request.session_id = record->live->identity();
        request.process_id = process.id;
        request.library_path = std::move(library_path);
        request.initialization = initializer_symbol ? core::RuntimeLibraryInitializationPolicy::exported_symbol
                                                    : core::RuntimeLibraryInitializationPolicy::automatic;
        request.initializer_symbol = std::move(initializer_symbol);
        auto outer = debugger_detail::require_result(
            record->live->load_runtime_library(std::move(request), debugger_detail::current_operation_context()));
        if (!outer) {
            span.attribute("recode.runtime_library.failure_code", static_cast<std::int64_t>(outer.error().code));
            span.fail("Runtime library load failed");
            debugger_detail::throw_runtime_library_failure(outer.error());
        }
        span.attribute("recode.debugger.session", record->id);
        span.attribute("recode.runtime_library.already_loaded", outer->already_loaded);
        span.attribute("recode.runtime_library.initialized", outer->initialized);
        span.result("ok");
        return debugger_detail::serialize_runtime_library_result(record->id, *outer);
    }

    /// Loads one runtime library into a named stopped live session.
    [[nodiscard]] JsonValue load_runtime_library(const JsonValue& params) {
        const auto record = find_session(debugger_detail::required_string(params, "sessionId", 128U));
        const auto library_path =
            debugger_detail::filesystem_path_utf8(debugger_detail::required_string(params, "libraryPath", 32'768U));
        std::optional<std::string> initializer_symbol;
        if (params.find("initializerSymbol") != nullptr)
            initializer_symbol = debugger_detail::required_string(params, "initializerSymbol", 512U);
        const auto worker = copy_worker(record);
        if (worker)
            return forward_worker_request("debug/session/library/load", params, record, worker);
        return apply_runtime_library(record, library_path, std::move(initializer_symbol));
    }

    /// Creates an isolated live session and launches its executable to the first debugger stop.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue launch(const JsonValue& params) {
        telemetry::Span span{"debugger.launch", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto runtime_patch_path = debugger_detail::optional_runtime_patch_path(params);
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
        auto launched = record->live->launch(std::move(request), debugger_detail::current_operation_context());
        if (!launched) {
            static_cast<void>(record->live->set_event_sink({}));
            erase_session(record->id);
            debugger_detail::throw_error(launched.error());
        }
        auto process = std::move(*launched);
        std::optional<JsonValue> runtime_library;
        try {
            if (runtime_patch_path)
                runtime_library = apply_runtime_library(record, *runtime_patch_path);
        } catch (...) {
            static_cast<void>(record->live->set_event_sink({}));
            if (record->live->state() != model::SessionState::exited)
                static_cast<void>(record->live->terminate());
            erase_session(record->id);
            throw;
        }
        record->ready.store(true, std::memory_order_release);
        span.attribute("recode.debugger.session", record->id);
        span.result("ok");
        JsonValue::Object result{
            {"session", debugger_detail::serialize_session(record->id, "live", record->live->state())},
            {"process", debugger_detail::serialize_process(process)}};
        if (runtime_library)
            result.emplace("runtimeLibrary", std::move(*runtime_library));
        return JsonValue{std::move(result)};
    }

    /// Creates an isolated live session and attaches by the opaque operating-system process ID.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue attach(const JsonValue& params) {
        telemetry::Span span{"debugger.attach", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto runtime_patch_path = debugger_detail::optional_runtime_patch_path(params);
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
        auto attached = record->live->attach(std::move(request), debugger_detail::current_operation_context());
        if (!attached) {
            static_cast<void>(record->live->set_event_sink({}));
            erase_session(record->id);
            debugger_detail::throw_error(attached.error());
        }
        auto process = std::move(*attached);
        std::optional<JsonValue> runtime_library;
        try {
            if (runtime_patch_path)
                runtime_library = apply_runtime_library(record, *runtime_patch_path);
        } catch (...) {
            static_cast<void>(record->live->set_event_sink({}));
            static_cast<void>(record->live->detach());
            erase_session(record->id);
            throw;
        }
        record->ready.store(true, std::memory_order_release);
        span.attribute("recode.debugger.session", record->id);
        span.result("ok");
        JsonValue::Object result{
            {"session", debugger_detail::serialize_session(record->id, "live", record->live->state())},
            {"process", debugger_detail::serialize_process(process)}};
        if (runtime_library)
            result.emplace("runtimeLibrary", std::move(*runtime_library));
        return JsonValue{std::move(result)};
    }

    /// Opens one isolated recorded trace through the optional Windows TTD Replay service.
    /// @param params JSON-RPC parameter object supplied by the caller.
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
                       {"trace", debugger_dto::serialize_trace_info(info)}});
    }

    /// Closes one session using the requested live detach/terminate or replay-close policy.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue close_session(const JsonValue& params) {
        const auto record = find_session(debugger_detail::required_string(params, "sessionId", 128U));
        if (record->runtime_library_load_active.load(std::memory_order_acquire))
            throw RpcError{-32009, "Cannot close a debugger session while a runtime library operation is active"};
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
                static_cast<void>(record->live->pause(debugger_detail::current_operation_context()));
            if (record->live->state() != model::SessionState::exited) {
                if (action == "detach")
                    debugger_detail::require_result(record->live->detach());
                else
                    debugger_detail::require_result(record->live->terminate());
            }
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
            if (auto* vm = record->live->virtual_machine_debug_control()) {
                auto position = vm->execution_position();
                if (position) {
                    result.emplace("pcodeInstructionAddress", debugger_detail::address_string(position->instruction));
                    result.emplace("pcodeOperationIndex", static_cast<std::int64_t>(position->operation_index));
                    if (position->source) {
                        result.emplace("pcodeSourcePath", position->source->path);
                        result.emplace("pcodeSourceLine", static_cast<std::int64_t>(position->source->line));
                    }
                }
            }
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
            result.emplace("tracePosition", debugger_dto::serialize_position(position));
        }
        return JsonValue{std::move(result)};
    }

    /// Enumerates threads belonging to the selected process or current trace cursor.
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue select_thread(const JsonValue& params) {
        const auto record = find_session_from(params);
        const model::ThreadId thread{debugger_detail::required_string(params, "threadId", 256U)};
        debugger_detail::require_result(record->live ? record->live->select_thread(thread)
                                                     : record->trace->select_thread(thread));
        return object({{"threadId", thread.value}, {"selected", true}});
    }

    /// Enumerates every target register and pairs it with the sampled value when requested.
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
                if (frame.native_source) {
                    item.emplace("nativeSource",
                                 object({{"provider", "pdb"},
                                         {"path", frame.native_source->path},
                                         {"line", static_cast<std::int64_t>(frame.native_source->line)},
                                         {"column", static_cast<std::int64_t>(frame.native_source->column)}}));
                }
                if (frame.module_base)
                    item.emplace("moduleBase", debugger_detail::address_string(*frame.module_base));
                if (frame.module_path)
                    item.emplace("modulePath", *frame.module_path);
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

    /// Resolves all PDB instruction addresses for one source path and line.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue resolve_native_source_line(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Native PDB source lookup requires a live debugger session"};
        const auto path = debugger_detail::required_string(params, "path", 32'768U);
        const auto line = debugger_detail::optional_bounded_integer(params, "line", 0U, 10'000'000U);
        if (line == 0U)
            throw RpcError{-32602, "line must be a one-based positive integer"};
        std::optional<core::Address> module_base;
        if (const auto* member = params.find("moduleBase"); member != nullptr && !member->is_null())
            module_base = debugger_detail::parse_address(debugger_detail::required_string(params, "moduleBase", 32U));
        telemetry::Span span{"debugger.native_source.resolve", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        span.attribute("recode.debugger.source.line", static_cast<std::int64_t>(line));
        const auto addresses = debugger_detail::require_result(
            record->live->resolve_native_source_line(path, static_cast<std::uint32_t>(line), module_base));
        JsonValue::Array result;
        result.reserve(addresses.size());
        for (const auto& entry : addresses)
            result.push_back(object({{"instruction", debugger_detail::address_string(entry.instruction)},
                                     {"moduleBase", debugger_detail::address_string(entry.module_base)},
                                     {"modulePath", entry.module_path}}));
        span.attribute("recode.debugger.source.address_count", static_cast<std::int64_t>(result.size()));
        span.result("ok");
        return JsonValue{std::move(result)};
    }

    /// Reads scoped native PDB values from the selected thread and stack frame.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue native_frame_variables(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Native PDB variables require a live debugger session"};
        const auto thread = model::ThreadId{debugger_detail::required_string(params, "threadId", 256U)};
        const auto frame_level = debugger_detail::optional_bounded_integer(params, "frameLevel", 0U, 1'024U);
        const auto scope_name = debugger_detail::optional_string(params, "scope", "locals", 16U);
        std::optional<model::NativeVariableScope> scope;
        if (scope_name == "locals")
            scope = model::NativeVariableScope::locals;
        else if (scope_name == "arguments")
            scope = model::NativeVariableScope::arguments;
        else if (scope_name == "children")
            scope = model::NativeVariableScope::children;
        if (!scope)
            throw RpcError{-32602, "scope must be 'locals', 'arguments', or 'children'"};
        std::optional<std::string> expression;
        if (const auto* member = params.find("expression"); member != nullptr && !member->is_null())
            expression = debugger_detail::required_string(params, "expression", 8'192U);
        if (*scope == model::NativeVariableScope::children && !expression)
            throw RpcError{-32602, "expression is required when scope is 'children'"};
        telemetry::Span span{"debugger.native_frame.variables", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        span.attribute("recode.debugger.frame_level", static_cast<std::int64_t>(frame_level));
        span.attribute("recode.debugger.variable_scope", scope_name);
        try {
            const auto variables = debugger_detail::require_result(record->live->native_frame_variables(
                thread, static_cast<std::uint32_t>(frame_level), *scope, expression));
            JsonValue::Array result;
            result.reserve(variables.size());
            for (const auto& variable : variables) {
                JsonValue::Object item{{"name", variable.name},
                                       {"type", variable.type},
                                       {"value", variable.value},
                                       {"expression", variable.expression},
                                       {"childCount", static_cast<std::int64_t>(variable.child_count)}};
                if (variable.address)
                    item.emplace("address", debugger_detail::address_string(*variable.address));
                result.emplace_back(std::move(item));
            }
            span.attribute("recode.debugger.variable_count", static_cast<std::int64_t>(result.size()));
            span.result("ok");
            return JsonValue{std::move(result)};
        } catch (...) {
            span.fail("Native frame variables could not be read");
            throw;
        }
    }

    /// Evaluates a C++ expression using the selected frame's native PDB scope.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue evaluate_native_expression(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Native PDB expression evaluation requires a live debugger session"};
        const auto thread = model::ThreadId{debugger_detail::required_string(params, "threadId", 256U)};
        const auto frame_level = debugger_detail::optional_bounded_integer(params, "frameLevel", 0U, 1'024U);
        const auto expression = debugger_detail::required_string(params, "expression", 8'192U);
        telemetry::Span span{"debugger.native_expression.evaluate", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        span.attribute("recode.debugger.frame_level", static_cast<std::int64_t>(frame_level));
        span.attribute("recode.debugger.expression_length", static_cast<std::int64_t>(expression.size()));
        try {
            const auto variable = debugger_detail::require_result(
                record->live->evaluate_native_expression(thread, static_cast<std::uint32_t>(frame_level), expression));
            JsonValue::Object result{{"name", variable.name},
                                     {"type", variable.type},
                                     {"value", variable.value},
                                     {"expression", variable.expression},
                                     {"childCount", static_cast<std::int64_t>(variable.child_count)}};
            if (variable.address)
                result.emplace("address", debugger_detail::address_string(*variable.address));
            span.result("ok");
            return JsonValue{std::move(result)};
        } catch (...) {
            span.fail("Native expression evaluation failed");
            throw;
        }
    }

    /// Enumerates readable/writable/executable target memory regions.
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue resolve_symbol(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto name = debugger_detail::required_string(params, "name", 4'096U);
        const auto address = debugger_detail::require_result(record->live ? record->live->resolve_symbol(name)
                                                                          : record->trace->resolve_symbol(name));
        return object({{"name", name}, {"address", debugger_detail::address_string(address)}});
    }

    /// Drains retained portable events for HTTP clients that cannot receive stdio notifications.
    /// @param params JSON-RPC parameter object supplied by the caller.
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

    /// Starts a runtime-owned thread for the synchronous continue contract so later pause RPCs remain dispatchable.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue continue_execution(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "Use debug/session/trace/step to advance a recorded trace"};
        bool expected = false;
        if (!record->continuation_active.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
            throw RpcError{-32009, "A continue operation is already active for this session"};
        telemetry::Span span{"debugger.continue", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        auto live = record->live;
        auto context = debugger_detail::current_operation_context();
        const auto publisher = event_publisher();
        const auto session_id = record->id;
        const std::weak_ptr<SessionRecord> weak_record{record};
        record->continuation = std::jthread([weak_record, live = std::move(live), context = std::move(context),
                                             publisher, session_id](std::stop_token) mutable {
                core::Result<model::StopReason> result =
                    std::unexpected{core::Error::make(core::DiagnosticCode::unknown,
                                                      "Continue operation did not complete")};
                try {
                    result = live->continue_execution(std::move(context));
                } catch (const std::exception&) {
                    result = std::unexpected{
                        core::Error::make(core::DiagnosticCode::unknown, "Continue operation raised an exception")};
                } catch (...) {
                    result = std::unexpected{
                        core::Error::make(core::DiagnosticCode::unknown, "Continue operation failed unexpectedly")};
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
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue pause(const JsonValue& params) {
        const auto record = find_session_from(params);
        if (!record->live)
            throw RpcError{-32002, "A recorded trace cannot be paused as a live process"};
        telemetry::Span span{"debugger.pause", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        const auto stopped = debugger_detail::require_result(
            record->live->pause(debugger_detail::current_operation_context()));
        span.result("ok");
        return debugger_detail::serialize_stop_reason(stopped);
    }

    /// Performs one live step or a replay step into, over, or out of the selected recorded thread.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue step(const JsonValue& params) {
        const auto record = find_session_from(params);
        const auto action = debugger_detail::optional_string(params, "action", "into", 16U);
        const bool source_level = debugger_detail::optional_boolean(params, "sourceLevel", false);
        const auto granularity = debugger_detail::optional_string(params, "granularity", "", 16U);
        if (!granularity.empty() && granularity != "operation" && granularity != "instruction" &&
            granularity != "sourceLine")
            throw RpcError{-32602, "granularity must be 'operation', 'instruction', or 'sourceLine'"};
        telemetry::Span span{"debugger.step", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "debugger"};
        span.attribute("recode.debugger.step.action", action);
        span.attribute("recode.debugger.step.source_level", source_level);
        if (!granularity.empty())
            span.attribute("recode.debugger.step.granularity", granularity);
        if (record->live) {
            const auto context = debugger_detail::current_operation_context();
            const auto step_result = [&]() -> core::Result<model::StopReason> {
                if (!granularity.empty()) {
                    auto* vm = record->live->virtual_machine_debug_control();
                    if (vm == nullptr)
                        throw RpcError{
                            -32002, "Requested step granularity is available only for virtual-machine sessions"};
                    const auto boundary = granularity == "operation" ? debugger_contracts::VmStepGranularity::operation
                                        : granularity == "instruction" ? debugger_contracts::VmStepGranularity::instruction
                                                                      : debugger_contracts::VmStepGranularity::source_line;
                    const auto policy = action == "into" ? debugger_contracts::VmStepAction::into
                                      : action == "over" ? debugger_contracts::VmStepAction::over
                                      : action == "out" ? debugger_contracts::VmStepAction::out
                                                        : static_cast<debugger_contracts::VmStepAction>(255U);
                    if (std::to_underlying(policy) > std::to_underlying(debugger_contracts::VmStepAction::out))
                        throw RpcError{-32602, "Live step action must be 'into', 'over', or 'out'"};
                    // VM stepping remains asynchronous because the emulator advances through its worker scheduler.
                    return vm->step_at_granularity(boundary, policy, context).get();
                }
                if (action == "into" && source_level)
                    return record->live->step_source_line(true, context);
                if (action == "over" && source_level)
                    return record->live->step_source_line(false, context);
                if (action == "into")
                    return record->live->step_into(context);
                if (action == "over")
                    return record->live->step_over(context);
                if (action == "out")
                    return record->live->step_out(context);
                throw RpcError{-32602, "Live step action must be 'into', 'over', or 'out'"};
            }();
            const auto stopped = debugger_detail::require_result(step_result);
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
        return debugger_dto::serialize_step_result(moved);
    }

    /// Steps over a bounded group of instructions while their runtime VAs remain mapped to one C source line.
    /// @param params JSON-RPC parameter object supplied by the caller.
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
                    stopped = debugger_detail::require_result(
                        record->live->step_over(debugger_detail::current_operation_context()));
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
            /// Address whose engine breakpoint is being temporarily replaced.
            core::Address address;
            /// Original engine breakpoint state needed to restore the replacement.
            model::Breakpoint previous;
            /// Logical breakpoint groups that owned the original breakpoint.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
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

    /// Increments and retires the logical trace breakpoint at an execution-watchpoint address.
    /// @param record Session record whose breakpoint hit state is updated.
    /// @param address Address where the trace breakpoint was hit.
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

    /// Starts one isolated worker and exposes its core live session through a stable parent-owned session ID.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param operation_timeout_ms Maximum debugger operation duration in milliseconds.
    /// @param process_owned Whether the worker owns and may terminate the launched process.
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
            if (auto* runtime_library = result.find("runtimeLibrary"); runtime_library != nullptr &&
                                                                       runtime_library->is_object() &&
                                                                       runtime_library->find("sessionId") != nullptr)
                runtime_library->at("sessionId") = record->id;
            record->ready.store(true, std::memory_order_release);
            return result;
        } catch (...) {
            erase_session(record->id);
            record->worker.reset();
            throw;
        }
    }

    /// Rewrites the per-worker session identity in a routed request and its session-bearing result fields.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param record Session record that owns the worker request and pending request table.
    /// @param worker Debugger worker that receives the forwarded request.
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
        else if (method == "debug/session/library/load")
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
    /// @param weak_record Weak reference to the telemetry record receiving the attribute.
    /// @param parent_session_id Parent debugger-session identity attached to the notification.
    /// @param notification JSON-RPC notification forwarded from the worker.
    void forward_worker_notification(const std::weak_ptr<SessionRecord>& weak_record,
                                     std::string_view parent_session_id, const JsonValue& notification) {
        const auto record = weak_record.lock();
        if (!record)
            return;
        telemetry::ContextSnapshot operation_context;
        auto event_kind = std::string_view{"unknown"};
        if (const auto* event = notification.find("event"); event != nullptr && event->is_object()) {
            if (const auto* kind = event->find("kind"); kind != nullptr && kind->is_string())
                event_kind = kind->string();
        }
        EventTelemetrySnapshot telemetry_snapshot;
        {
            const std::scoped_lock lock(record->mutex);
            operation_context = record->operation_context;
            telemetry_snapshot = account_event_telemetry_locked(*record, event_kind);
        }
        telemetry::ContextScope context{operation_context};
        auto forwarded = notification;
        if (forwarded.is_object() && forwarded.find("sessionId") != nullptr)
            forwarded.at("sessionId") = std::string{parent_session_id};
        const auto publisher = event_publisher();
        std::optional<telemetry::Span> span;
        if (telemetry_snapshot.emit_span) {
            span.emplace("debugger.worker.event", operation_context.operation_id(), telemetry::SpanKind::internal,
                         "debugger");
            attach_event_telemetry(*span, parent_session_id, telemetry_snapshot);
        }
        auto delivery = std::string_view{"no_publisher"};
        bool publication_failed{};
        if (publisher) {
            try {
                publisher(std::move(forwarded));
                delivery = "published";
            } catch (const std::exception& error) {
                delivery = "failed";
                publication_failed = true;
                if (span)
                    span->exception("debugger.publisher", error.what());
            } catch (...) {
                delivery = "failed";
                publication_failed = true;
                if (span)
                    span->exception("debugger.publisher", "Non-standard exception");
            }
        }
        if (publication_failed)
            telemetry::log(telemetry::Severity::error, "debugger", "Debugger worker event publication failed",
                           std::array{telemetry::Field{"recode.debugger.session", std::string{parent_session_id}}});
        if (span) {
            span->attribute("recode.debugger.delivery", delivery);
            if (publication_failed)
                span->fail("Debugger worker event publication failed");
            span->result(delivery);
        }
        log_event_telemetry_suppression(parent_session_id, telemetry_snapshot);
    }

    /// Creates and indexes a live core session before installing its event sink.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] std::shared_ptr<SessionRecord> create_live_record(
        model::SessionOptions options, std::shared_ptr<debugger_contracts::ILiveDebugSession> prepared = {}) {
        auto live = std::move(prepared);
        if (!live) {
            const auto debugger = require_live_debugger();
            live = debugger_detail::require_result(debugger->create_session(std::move(options)));
        }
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
                const auto event_kind_name = debugger_detail::event_kind_name(event.kind);
                auto payload = debugger_detail::serialize_event(event);
                EventTelemetrySnapshot telemetry_snapshot;
                std::size_t retained_event_count{};
                std::uint64_t evicted_event_count{};
                {
                    const std::scoped_lock lock(active_record->mutex);
                    telemetry_snapshot = account_event_telemetry_locked(*active_record, event_kind_name);
                    // DbgEng removes one-shot breakpoints immediately after the callback returns; retire their RPC
                    // owners now.
                    const auto* hit = std::get_if<model::BreakpointHitEvent>(&event.payload);
                    if (hit != nullptr && hit->breakpoint.one_shot) {
                        const auto address = hit->breakpoint.location;
                        const auto owners = active_record->breakpoint_owners.find(address);
                        if (owners != active_record->breakpoint_owners.end()) {
                            for (const auto& owner : owners->second) {
                                const auto group = active_record->breakpoint_groups.find(owner);
                                if (group == active_record->breakpoint_groups.end())
                                    continue;
                                group->second.erase(address);
                                if (group->second.empty())
                                    active_record->breakpoint_groups.erase(group);
                            }
                            active_record->breakpoint_owners.erase(owners);
                        }
                        active_record->breakpoints.erase(hit->breakpoint.id.value);
                    }
                    if (active_record->events.size() == 1'024U) {
                        active_record->events.pop_front();
                        ++active_record->event_history_evicted;
                    }
                    active_record->events.push_back(payload);
                    retained_event_count = active_record->events.size();
                    evicted_event_count = active_record->event_history_evicted;
                }
                std::optional<telemetry::Span> span;
                if (telemetry_snapshot.emit_span) {
                    span.emplace("debugger.event", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                 "debugger");
                    attach_event_telemetry(*span, session_id, telemetry_snapshot);
                    span->attribute("recode.debugger.event_kind", static_cast<std::int64_t>(event.kind));
                    if (stopped != nullptr)
                        span->attribute("recode.debugger.stop_reason",
                                        debugger_detail::stop_reason_name(stopped->reason.kind));
                    span->attribute("recode.debugger.history_retained_count",
                                    static_cast<std::int64_t>(retained_event_count));
                    span->attribute("recode.debugger.history_capacity", static_cast<std::int64_t>(1'024U));
                    span->attribute("recode.debugger.history_evicted_count",
                                    static_cast<std::int64_t>(evicted_event_count));
                }
                auto delivery = std::string_view{"no_publisher"};
                bool publication_failed{};
                if (publisher) {
                    try {
                        publisher(object({{"sessionId", session_id}, {"event", std::move(payload)}}));
                        delivery = "published";
                    } catch (const std::exception& error) {
                        delivery = "failed";
                        publication_failed = true;
                        if (span)
                            span->exception("debugger.publisher", error.what());
                    } catch (...) {
                        delivery = "failed";
                        publication_failed = true;
                        if (span)
                            span->exception("debugger.publisher", "Non-standard exception");
                    }
                    if (publication_failed)
                        telemetry::log(telemetry::Severity::error, "debugger", "Debugger event publication failed",
                                       std::array{telemetry::Field{"recode.debugger.session", session_id}});
                }
                if (span) {
                    span->attribute("recode.debugger.delivery", delivery);
                    if (publication_failed)
                        span->fail("Debugger event publication failed");
                    span->result(delivery);
                }
                log_event_telemetry_suppression(session_id, telemetry_snapshot);
                // The bounded queue overwrites old history independently of live delivery; report occasional
                // cumulative checkpoints so polling clients can explain missing old records without log floods.
                if (evicted_event_count == 1U || (evicted_event_count != 0U && evicted_event_count % 256U == 0U))
                    telemetry::log(telemetry::Severity::warning, "debugger",
                                   "Debugger event history evicted its oldest retained notification",
                                   std::array{telemetry::Field{"recode.debugger.session", session_id},
                                              telemetry::Field{"recode.debugger.history_evicted_count",
                                                               static_cast<std::int64_t>(evicted_event_count)},
                                              telemetry::Field{"recode.debugger.history_retained_count",
                                                               static_cast<std::int64_t>(retained_event_count)},
                                              telemetry::Field{"recode.debugger.history_capacity",
                                                               static_cast<std::int64_t>(1'024U)}});
            });
        if (!sink_result) {
            erase_session(record->id);
            debugger_detail::throw_error(sink_result.error());
        }
        return record;
    }

    /// Looks up one session while retaining it beyond the registry lock's lifetime.
    /// @param id Stable identity of the item to look up or change.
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
    /// @param record Telemetry or event record to update.
    [[nodiscard]] std::shared_ptr<DebuggerWorker> copy_worker(const std::shared_ptr<SessionRecord>& record) const {
        const std::scoped_lock lock(record->mutex);
        return record->worker;
    }

    /// Parses the common session ID parameter and retains the matching session record.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] std::shared_ptr<SessionRecord> find_session_from(const JsonValue& params) const {
        return find_session(debugger_detail::required_string(params, "sessionId", 128U));
    }

    /// Removes one session from the registry without invalidating existing in-flight handles.
    /// @param id Stable identity of the item to look up or change.
    void erase_session(std::string_view id) {
        const std::scoped_lock lock(mutex_);
        sessions_.erase(std::string{id});
    }

    /// Allocates an opaque monotonically increasing RPC identity across live and replay sessions.
    /// @param kind Breakpoint or value kind to create.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param maximum_count Maximum number of string elements accepted in the argument array.
    /// @param maximum_length Maximum number of characters accepted for the string.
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
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param maximum_count Maximum number of entries accepted in the environment map.
    /// @param maximum_length Maximum number of characters accepted in each environment key or value.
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

    /// Protects the session registry, debugger factories, and event publisher from concurrent access.
    mutable std::mutex mutex_;
    /// Optional live-debugger service used to create live sessions.
    std::shared_ptr<debugger_contracts::IDebugger> live_debugger_;
    /// Optional trace-replay service used to create recorded sessions.
    std::shared_ptr<debugger_contracts::IReplayDebugger> trace_debugger_;
    /// Diagnostic retained when the live-debugger service is unavailable.
    std::optional<core::Error> live_error_;
    /// Diagnostic retained when the trace-replay service is unavailable.
    std::optional<core::Error> trace_error_;
    /// Active debugger sessions indexed by their parent-visible session IDs.
    std::map<std::string, std::shared_ptr<SessionRecord>, std::less<>> sessions_;
    /// Callback that publishes asynchronous debugger event notifications.
    EventPublisher publisher_;
    /// Sequence value used to allocate the next parent-visible session ID.
    std::atomic<std::uint64_t> next_id_{1U};
    /// Policy that selects how live debugger sessions are hosted.
    DebuggerSessionHosting hosting_;
    /// Prevents new sessions while the registry closes its existing sessions.
    bool shutting_down_{};
};

} // namespace recode::runtime::rpc
