// Implements the Windows DbgEng adapter for the portable debugger contract. The module owns DbgEng interfaces and
// callbacks on one engine thread, translates native target events and redirected process output into generic values,
// and coordinates breakpoint, memory, stepping, and runtime-library operations without leaking Windows types.
module;

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <dbgeng.h>
#include <dbghelp.h>
#include <tlhelp32.h>
#include <windows.h>
#endif

export module recode.service.debugger.win_dbg_eng;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.service.debugger.win_dbg_eng.pdb_symbols;

// Implementation references:
// * Ghidra/Debug/Debugger-agent-dbgeng/src/main/py/src/ghidradbg/util.py
//   (the DbgWorker and same-thread dispatch model)
// * Ghidra/Debug/Debugger-agent-dbgeng/src/main/py/src/ghidradbg/commands.py
//   (target enumeration, register/memory/stack/module mapping, and breakpoint
//   semantics)
// * Ghidra/Debug/Debugger-agent-dbgeng/src/main/py/src/ghidradbg/hooks.py
//   (event-to-trace translation and lightweight callback rules)
// * Microsoft DbgEng documentation for DebugCreate, SetExecutionStatus,
//   WaitForEvent, callback objects, and IDebugControl breakpoint methods.
//
// The C++ service uses those behavioral mappings but exposes only the generic
// core debugger contract.  All native interface pointers and Windows values
// remain in this implementation module.

export namespace recode::services::debugger::win_dbg_eng {

namespace core = recode::core;
namespace api = recode::core::contracts;
namespace model = recode::core::debugger;
namespace telemetry = recode::observability::telemetry;

namespace detail {

/// Builds a boundary-safe diagnostic for a failed DbgEng or Win32 operation.
/// @param operation Short operation name included in the message; callers should not pass target data or secrets.
/// @param detail Sanitized native failure detail, usually an HRESULT or Win32 error description.
/// @return A resource-unavailable error with remediation guidance and no native handle ownership.
[[nodiscard]] inline core::Error native_error(std::string_view operation, std::string detail) {
    return core::Error::make(
        core::DiagnosticCode::resource_unavailable,
        "WinDbgEng " + std::string(operation) + " failed: " + std::move(detail),
        "Verify that the Windows debugging tools are installed and that the target is accessible.");
}

/// Returns the shared diagnostic used by non-Windows stubs and Windows-only entry points on unsupported builds.
/// @return An unsupported-operation error explaining the platform requirement and backend alternative.
[[nodiscard]] inline core::Error unsupported_platform() {
    return core::Error::make(core::DiagnosticCode::unsupported,
                             "WinDbgEng is available only on Windows builds with DbgEng installed.",
                             "Use a debugger backend appropriate for the current platform.");
}

/// Creates a conflict diagnostic when a session lifecycle transition is invalid.
/// @param state Cached lifecycle state observed by the caller; the value is rendered numerically for stable
/// diagnostics.
/// @param operation Verb describing the requested transition, such as `launch` or `detach`.
/// @return A conflict error that directs the caller to finish or terminate the active debugger operation.
[[nodiscard]] inline core::Error invalid_state(model::SessionState state, std::string_view operation) {
    return core::Error::make(core::DiagnosticCode::conflict,
                             "WinDbgEng cannot " + std::string(operation) + " in session state " +
                                 std::to_string(static_cast<unsigned>(state)),
                             "Complete or terminate the current debugger operation before retrying.");
}

/// Delivers ordered debugger events to both RPC polling clients and an optional live subscriber.
/// It serializes sequence assignment across DbgEng callbacks and independent stdout/stderr reader threads.
class EventDelivery final {
public:
    /// Assigns one sequence, retains the event in a bounded queue, and returns the owned copy for immediate delivery.
    /// @param event Event payload whose caller-supplied sequence is replaced by the shared ordering counter.
    /// @return The sequenced event, also retained for the next polling read.
    [[nodiscard]] model::DebugEvent record(model::DebugEvent event) {
        const std::scoped_lock lock(mutex_);
        event.sequence = next_sequence_++;
        if (events_.size() == maximum_events_)
            events_.pop_front();
        events_.push_back(event);
        return event;
    }

    /// Atomically transfers the retained event history to one polling consumer.
    /// @return Events in assigned sequence order; the internal queue is empty on return, while the live sink remains
    /// installed.
    [[nodiscard]] std::vector<model::DebugEvent> drain() {
        const std::scoped_lock lock(mutex_);
        std::vector<model::DebugEvent> result;
        result.reserve(events_.size());
        while (!events_.empty()) {
            result.push_back(std::move(events_.front()));
            events_.pop_front();
        }
        return result;
    }

    /// Replaces the live subscriber under the same lock used by output-reader callbacks.
    /// @param sink Callback invoked for newly recorded events after all queue locks are released.
    void set_sink(api::DebugEventSink sink) {
        const std::scoped_lock lock(mutex_);
        sink_ = std::move(sink);
    }

    /// Takes a synchronized subscriber snapshot so invocation can happen after releasing the queue lock.
    /// @return A copy of the installed callback, or an empty callback when polling is the only delivery mode.
    [[nodiscard]] api::DebugEventSink sink() const {
        const std::scoped_lock lock(mutex_);
        return sink_;
    }

private:
    /// Bounds retained events so a client that stops polling cannot grow session memory without limit.
    static constexpr std::size_t maximum_events_ = 1'024U;
    /// Protects sequence allocation, retained history, and the live subscriber snapshot.
    mutable std::mutex mutex_;
    /// Stores recent events for polling consumers that do not subscribe to live notifications.
    std::deque<model::DebugEvent> events_;
    /// Receives events as soon as they have been assigned their cross-thread sequence number.
    api::DebugEventSink sink_;
    /// Next event sequence shared by native callbacks and asynchronous pipe readers.
    std::uint64_t next_sequence_{1U};
};

#ifdef _WIN32
inline constexpr std::uint32_t execution_go = DEBUG_STATUS_GO;
inline constexpr std::uint32_t execution_break = DEBUG_STATUS_BREAK;
inline constexpr std::uint32_t execution_step_into = DEBUG_STATUS_STEP_INTO;
inline constexpr std::uint32_t execution_step_over = DEBUG_STATUS_STEP_OVER;
#else
inline constexpr std::uint32_t execution_go = 0;
inline constexpr std::uint32_t execution_break = 0;
inline constexpr std::uint32_t execution_step_into = 0;
inline constexpr std::uint32_t execution_step_over = 0;
#endif

#ifdef _WIN32

/// Converts a failed HRESULT into a diagnostic that preserves the hexadecimal status for native troubleshooting.
/// @param operation DbgEng or COM operation whose failure is being reported.
/// @param result Native HRESULT returned by that operation; callers use this helper only for failed statuses.
/// @return A resource-unavailable diagnostic that carries the operation name and hexadecimal HRESULT.
[[nodiscard]] inline core::Error hresult_error(std::string_view operation, HRESULT result) {
    std::ostringstream text;
    text << "HRESULT 0x" << std::hex << static_cast<unsigned long>(result);
    return native_error(operation, text.str());
}

/// Validates a launch string and converts it to the UTF-16 representation required by DbgEng's wide APIs.
/// @param value UTF-8 bytes from a launch request; embedded NULs are rejected because Win32 strings are terminated.
/// @param field Human-readable request field name used in diagnostics, never interpreted as path or argument data.
/// @return The converted wide string, including an empty value for empty input, or an invalid-argument error for
/// malformed UTF-8.
[[nodiscard]] inline core::Result<std::wstring> utf8_to_wide(std::string_view value, std::string_view field) {
    if (value.find('\0') != std::string_view::npos)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Debugger launch " + std::string{field} + " contains a null byte"));
    if (value.empty())
        return std::wstring{};
    const int required =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Debugger launch " + std::string{field} + " is not valid UTF-8"));
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(),
                            required) != required)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Debugger launch " + std::string{field} + " could not be converted"));
    return result;
}

/// Converts a Windows wide string to strict UTF-8 before it crosses the portable debugger boundary.
/// @param value Native UTF-16 text whose length must fit the Win32 conversion API's signed-int limit.
/// @return UTF-8 text when every code unit is valid, or no value for empty, oversized, or malformed input.
[[nodiscard]] inline std::optional<std::string> wide_to_utf8(std::wstring_view value) {
    if (value.empty() || value.size() > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        return std::nullopt;
    const auto length = static_cast<int>(value.size());
    const int required =
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), length, nullptr, 0, nullptr, nullptr);
    if (required <= 0)
        return std::nullopt;
    std::string result(static_cast<std::size_t>(required), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), length, result.data(), required, nullptr,
                            nullptr) != required)
        return std::nullopt;
    return result;
}

/// Owns one COM-style DbgEng interface on the engine thread and balances its reference count exactly once.
/// Copying is disabled because a raw interface pointer has one explicit owner; moves transfer that ownership.
/// @tparam Interface DbgEng interface type exposing the COM `Release` operation.
template <class Interface> class NativePtr final {
public:
    /// Constructs an empty native interface owner.
    NativePtr() = default;

    /// Releases the owned interface at scope exit; an empty owner is a no-op.
    ~NativePtr() {
        reset();
    }

    /// Prevents accidental interface copying.
    NativePtr(const NativePtr&) = delete;

    /// Prevents accidental interface copying.
    NativePtr& operator=(const NativePtr&) = delete;

    /// Transfers the sole interface reference and leaves the source empty.
    /// @param other Owner whose interface reference is stolen; no `AddRef` is performed.
    NativePtr(NativePtr&& other) noexcept : pointer_(std::exchange(other.pointer_, nullptr)) {}

    /// Releases any current interface and then takes the source owner's reference.
    /// @param other Owner whose reference is transferred; self-move leaves this owner unchanged.
    /// @return This owner after the transfer.
    NativePtr& operator=(NativePtr&& other) noexcept {
        if (this != &other) {
            reset();
            pointer_ = std::exchange(other.pointer_, nullptr);
        }
        return *this;
    }

    /// Borrows the interface for a call that must remain on the DbgEng engine thread.
    /// @return The owned pointer, or null when this owner is empty; ownership is not transferred.
    [[nodiscard]] Interface* get() const noexcept {
        return pointer_;
    }

    /// Clears the current reference before exposing a slot to a COM factory or `QueryInterface` call.
    /// @return Address of the owned pointer slot; the native call must initialize it with one owned reference.
    [[nodiscard]] Interface** put() noexcept {
        reset();
        return &pointer_;
    }

    /// Releases the current COM reference and returns the owner to its empty state.
    /// @post `get()` returns null, so repeated calls and destruction are safe.
    void reset() noexcept {
        if (pointer_ != nullptr) {
            pointer_->Release();
            pointer_ = nullptr;
        }
    }

    /// Tests whether this object currently owns a non-null interface reference.
    /// @return True exactly when `get()` is non-null.
    [[nodiscard]] explicit operator bool() const noexcept {
        return pointer_ != nullptr;
    }

private:
    /// Sole owned COM reference; only the engine thread may invoke methods through this pointer.
    Interface* pointer_{};
};

/// Owns one Windows kernel handle inside the debugger boundary and closes it unless ownership is released.
/// The invalid sentinel and null are both treated as empty, matching the different failure conventions of Win32 APIs.
class ScopedHandle final {
public:
    /// Adopts a handle returned by a Win32 API without duplicating it.
    /// @param handle Handle to own; null and `INVALID_HANDLE_VALUE` represent an empty owner.
    explicit ScopedHandle(HANDLE handle = nullptr) noexcept : handle_(handle) {}

    /// Closes the owned handle once when the scope ends.
    ~ScopedHandle() {
        reset();
    }

    /// Prevents two objects from closing the same native handle.
    ScopedHandle(const ScopedHandle&) = delete;

    /// Prevents copying native handle ownership.
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    /// Transfers the handle and leaves the source empty so only one destructor can close it.
    /// @param other Owner whose handle is stolen.
    ScopedHandle(ScopedHandle&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}

    /// Closes the current handle before adopting the source handle; self-move is harmless.
    /// @param other Owner whose handle is transferred.
    /// @return This owner after transfer.
    ScopedHandle& operator=(ScopedHandle&& other) noexcept {
        if (this != &other) {
            reset();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    /// Borrows the raw handle for a Win32 call while retaining responsibility for closing it.
    /// @return The stored handle, which may be null or `INVALID_HANDLE_VALUE` when empty.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

    /// Transfers the raw handle to a caller that will assume responsibility for closing it.
    /// @return The previous handle; this owner becomes empty and will not close it.
    [[nodiscard]] HANDLE release() noexcept {
        return std::exchange(handle_, nullptr);
    }

    /// Closes the current valid handle before adopting a replacement.
    /// @param handle Replacement handle to own; the default clears ownership. Passing the currently owned raw value is
    /// not supported.
    void reset(HANDLE handle = nullptr) noexcept {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            static_cast<void>(CloseHandle(handle_));
        handle_ = handle;
    }

    /// Tests whether the stored value can be passed as an owned Win32 handle.
    /// @return False for null and `INVALID_HANDLE_VALUE`; true for every other handle value.
    [[nodiscard]] explicit operator bool() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

private:
    /// Sole owned kernel handle; closing it is the destructor's only resource-release responsibility.
    HANDLE handle_{};
};

/// Supplies the process-wide lock required because Win32 standard handles are global to this backend process.
/// @return A function-local mutex shared by every session that temporarily redirects child standard streams.
[[nodiscard]] inline std::mutex& process_standard_handle_mutex() noexcept {
    static std::mutex mutex;
    return mutex;
}

/// Temporarily gives DbgEng private child standard handles without inheriting backend RPC pipe handles.
class ScopedStandardHandleRedirect final {
public:
    /// Temporarily installs child-only standard streams while saving original handles and their inherit bits.
    /// The process-wide lock spans DbgEng creation so concurrent sessions cannot cross-wire their redirected pipes.
    /// @param input Inheritable NUL handle used so the debuggee cannot consume backend RPC input.
    /// @param output Inheritable pipe write handle for the debuggee's standard output.
    /// @param error Inheritable pipe write handle for the debuggee's standard error.
    ScopedStandardHandleRedirect(HANDLE input, HANDLE output, HANDLE error)
        : process_lock_{process_standard_handle_mutex()},
          original_{GetStdHandle(STD_INPUT_HANDLE), GetStdHandle(STD_OUTPUT_HANDLE), GetStdHandle(STD_ERROR_HANDLE)} {
        for (const HANDLE handle : original_) {
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE || contains(handle))
                continue;
            DWORD flags{};
            if (!GetHandleInformation(handle, &flags)) {
                error_ = GetLastError();
                restore();
                return;
            }
            inherited_handles_[inherited_count_] = handle;
            inheritance_flags_[inherited_count_] = flags & HANDLE_FLAG_INHERIT;
            ++inherited_count_;
            if (!SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0U)) {
                error_ = GetLastError();
                restore();
                return;
            }
        }
        if (!SetStdHandle(STD_INPUT_HANDLE, input) || !SetStdHandle(STD_OUTPUT_HANDLE, output) ||
            !SetStdHandle(STD_ERROR_HANDLE, error)) {
            error_ = GetLastError();
            restore();
            return;
        }
        redirected_ = true;
    }

    /// Restores the backend's standard-handle slots and inheritance bits before releasing the process-wide lock.
    /// Idempotent restoration supports both partial-construction failure and normal destruction.
    ~ScopedStandardHandleRedirect() {
        restore();
    }

    /// Reports whether all child handles were installed for the DbgEng process-creation call.
    /// @return True when all three standard handles were redirected successfully.
    [[nodiscard]] explicit operator bool() const noexcept {
        return redirected_;
    }

    /// Returns the Win32 failure captured while preparing standard handles.
    /// @return The Win32 error code from the first failed preparation operation.
    [[nodiscard]] DWORD error() const noexcept {
        return error_;
    }

private:
    /// Avoids saving and modifying the same kernel handle twice when standard streams alias one handle.
    /// @param handle Handle whose identity is compared against previously saved originals.
    /// @return True when the handle is already represented in the restoration arrays.
    [[nodiscard]] bool contains(HANDLE handle) const noexcept {
        for (std::size_t index = 0U; index < inherited_count_; ++index) {
            if (inherited_handles_[index] == handle)
                return true;
        }
        return false;
    }

    /// Restores every original standard-handle slot and each successfully saved inherit bit exactly once.
    /// Partial construction is supported: only metadata captured before a preparation failure is restored.
    void restore() noexcept {
        if (restored_)
            return;
        static_cast<void>(SetStdHandle(STD_INPUT_HANDLE, original_[0]));
        static_cast<void>(SetStdHandle(STD_OUTPUT_HANDLE, original_[1]));
        static_cast<void>(SetStdHandle(STD_ERROR_HANDLE, original_[2]));
        for (std::size_t index = 0U; index < inherited_count_; ++index)
            static_cast<void>(
                SetHandleInformation(inherited_handles_[index], HANDLE_FLAG_INHERIT, inheritance_flags_[index]));
        restored_ = true;
    }

    /// Prevents concurrent DbgEng sessions from assigning one launch's pipes to another target.
    std::unique_lock<std::mutex> process_lock_;
    /// Original process standard handles restored before the next backend RPC output write.
    std::array<HANDLE, 3U> original_{};
    /// Unique original handles whose inherit flags were temporarily cleared.
    std::array<HANDLE, 3U> inherited_handles_{};
    /// Original inheritance bits aligned with the saved handle list.
    std::array<DWORD, 3U> inheritance_flags_{};
    /// Prefix length of the aligned restoration arrays; never exceeds their three standard-stream slots.
    std::size_t inherited_count_{};
    /// Win32 error captured before restoration can change last-error state.
    DWORD error_{};
    /// True only after all three child standard handles were installed.
    bool redirected_{};
    /// Guards against restoring handle state more than once.
    bool restored_{};
};

/// Owns both ends of one anonymous pipe used for a child standard stream.
/// The read end stays private to the backend; the write end is inherited temporarily by the debuggee.
struct ProcessOutputPipe final {
    /// Non-inheritable parent read end transferred to the detached stream reader after launch succeeds.
    ScopedHandle reader;
    /// Inheritable child write end installed only during process creation, then closed in the parent to permit EOF.
    ScopedHandle writer;
};

/// Creates an anonymous stream pipe while keeping its read end private to the debugger process.
/// @param stream Stable stream label (`stdout` or `stderr`) used only in an actionable creation diagnostic.
/// @return The owned reader and writer handles, or a resource error with a remediation hint.
[[nodiscard]] inline core::Result<ProcessOutputPipe> create_process_output_pipe(std::string_view stream) {
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE reader{};
    HANDLE writer{};
    if (!CreatePipe(&reader, &writer, &security, 0U))
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "Unable to create the debuggee " + std::string{stream} + " pipe (Win32 error " +
                                  std::to_string(GetLastError()) + ")",
                              "Close other debugger sessions or retry after freeing system resources."));
    ScopedHandle reader_owner{reader};
    ScopedHandle writer_owner{writer};
    if (!SetHandleInformation(reader_owner.get(), HANDLE_FLAG_INHERIT, 0U))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Unable to protect the debuggee " + std::string{stream} +
                                                     " pipe reader (Win32 error " + std::to_string(GetLastError()) +
                                                     ")",
                                                 "Retry the launch after closing other debugger sessions."));
    return ProcessOutputPipe{std::move(reader_owner), std::move(writer_owner)};
}

/// Decodes complete UTF-8 sequences while preserving an incomplete trailing character for the next pipe read.
/// Invalid byte sequences are replaced so DAP consumers always receive valid UTF-8 text. `consumed` marks only bytes
/// that can be erased safely, allowing a multibyte code point split across pipe reads to be reconstructed.
/// @param input Pending bytes not yet emitted to the Debug Console.
/// @param flush_incomplete True when end-of-stream requires replacing an unfinished multibyte sequence.
/// @param consumed Receives the byte count that can be erased from the caller's pending buffer.
/// @return Valid UTF-8 text from the complete prefix, including replacement characters for invalid input.
[[nodiscard]] inline std::string decode_utf8_prefix(std::string_view input, bool flush_incomplete,
                                                    std::size_t& consumed) {
    constexpr std::string_view replacement{"\xef\xbf\xbd"};
    std::string output;
    std::size_t index{};
    while (index < input.size()) {
        const auto lead = static_cast<unsigned char>(input[index]);
        if (lead <= 0x7fU) {
            output.push_back(static_cast<char>(lead));
            ++index;
            continue;
        }
        const std::size_t length = lead >= 0xc2U && lead <= 0xdfU   ? 2U
                                   : lead >= 0xe0U && lead <= 0xefU ? 3U
                                   : lead >= 0xf0U && lead <= 0xf4U ? 4U
                                                                    : 0U;
        if (length == 0U) {
            output.append(replacement);
            ++index;
            continue;
        }
        if (input.size() - index < length) {
            if (!flush_incomplete)
                break;
            output.append(replacement);
            ++index;
            continue;
        }
        std::uint32_t code_point = lead & (length == 2U ? 0x1fU : length == 3U ? 0x0fU : 0x07U);
        bool valid = true;
        for (std::size_t offset = 1U; offset < length; ++offset) {
            const auto continuation = static_cast<unsigned char>(input[index + offset]);
            if ((continuation & 0xc0U) != 0x80U) {
                valid = false;
                break;
            }
            code_point = (code_point << 6U) | (continuation & 0x3fU);
        }
        const bool scalar_value =
            (length == 2U && code_point >= 0x80U) ||
            (length == 3U && code_point >= 0x800U && (code_point < 0xd800U || code_point > 0xdfffU)) ||
            (length == 4U && code_point >= 0x10000U && code_point <= 0x10ffffU);
        if (!valid || !scalar_value) {
            output.append(replacement);
            ++index;
            continue;
        }
        output.append(input.substr(index, length));
        index += length;
    }
    consumed = index;
    return output;
}

/// Owns a parent pipe reader until EOF, repairs invalid UTF-8, and publishes chunks without logging target text.
/// The shared event channel may outlive the session, so this worker does not capture a raw session pointer.
/// @param pipe Parent read handle whose lifetime ends when the child closes its stream.
/// @param delivery Shared sequencer and subscriber state that can outlive a detached session.
/// @param stream Distinguishes stdout from stderr in RPC and DAP events.
/// @param context Captured operation context propagated to asynchronous lifecycle telemetry.
inline void read_process_output(ScopedHandle pipe, std::shared_ptr<EventDelivery> delivery, model::OutputStream stream,
                                telemetry::ContextSnapshot context) {
    telemetry::ContextScope active_context{context};
    const std::string_view stream_name =
        stream == model::OutputStream::stdout_stream ? std::string_view{"stdout"} : std::string_view{"stderr"};
    telemetry::log(telemetry::Severity::info, "debugger", "Started capturing debuggee standard stream",
                   std::array{telemetry::Field{"recode.debugger.output_stream", std::string{stream_name}}});
    std::array<char, 4'096U> buffer{};
    std::string pending;
    std::uint64_t byte_count{};
    DWORD read_error{};
    try {
        while (true) {
            DWORD transferred{};
            if (!ReadFile(pipe.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &transferred, nullptr)) {
                read_error = GetLastError();
                break;
            }
            if (transferred == 0U)
                break;
            byte_count += transferred;
            pending.append(buffer.data(), transferred);
            std::size_t consumed{};
            auto text = decode_utf8_prefix(pending, false, consumed);
            pending.erase(0U, consumed);
            if (text.empty())
                continue;
            const auto event = delivery->record(model::DebugEvent{0U, model::EventKind::process_output,
                                                                  model::ProcessOutputEvent{stream, std::move(text)}});
            if (const auto sink = delivery->sink(); sink) {
                try {
                    sink(event);
                } catch (...) {
                    telemetry::log(telemetry::Severity::error, "debugger", "Debuggee output subscriber failed");
                }
            }
        }
        if (!pending.empty()) {
            std::size_t consumed{};
            auto text = decode_utf8_prefix(pending, true, consumed);
            if (!text.empty()) {
                const auto event = delivery->record(model::DebugEvent{
                    0U, model::EventKind::process_output, model::ProcessOutputEvent{stream, std::move(text)}});
                if (const auto sink = delivery->sink(); sink) {
                    try {
                        sink(event);
                    } catch (...) {
                        telemetry::log(telemetry::Severity::error, "debugger", "Debuggee output subscriber failed");
                    }
                }
            }
        }
    } catch (...) {
        read_error = ERROR_NOT_ENOUGH_MEMORY;
    }
    const bool expected_close = read_error == ERROR_SUCCESS || read_error == ERROR_BROKEN_PIPE;
    const auto maximum_signed_byte_count = static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());
    const auto safe_byte_count = byte_count < maximum_signed_byte_count ? byte_count : maximum_signed_byte_count;
    const auto bounded_byte_count = static_cast<std::int64_t>(safe_byte_count);
    telemetry::log(expected_close ? telemetry::Severity::info : telemetry::Severity::warning, "debugger",
                   expected_close ? "Finished capturing debuggee standard stream"
                                  : "Debuggee standard stream capture ended unexpectedly",
                   std::array{telemetry::Field{"recode.debugger.output_stream", std::string{stream_name}},
                              telemetry::Field{"recode.debugger.output_bytes", bounded_byte_count},
                              telemetry::Field{"recode.debugger.output_error", static_cast<std::int64_t>(read_error)}});
}

/// Starts a detached reader whose shared event channel can outlive the session after the target closes its pipe.
/// @param pipe Parent read handle transferred to the new thread.
/// @param delivery Shared sequence/history/sink state for the owning debugger session.
/// @param stream Standard stream identity attached to each emitted text chunk.
/// @param context Captured operation context restored on the asynchronous worker thread.
/// @return Success after the reader starts, or a resource error when thread creation fails.
/// @throws No exception escapes the detached thread; startup allocation failures become a diagnostic.
[[nodiscard]] inline core::Result<void> start_process_output_reader(ScopedHandle pipe,
                                                                    std::shared_ptr<EventDelivery> delivery,
                                                                    model::OutputStream stream,
                                                                    telemetry::ContextSnapshot context) {
    try {
        std::thread([pipe = std::move(pipe), delivery = std::move(delivery), stream,
                     context = std::move(context)]() mutable {
            try {
                read_process_output(std::move(pipe), std::move(delivery), stream, std::move(context));
            } catch (...) {
                // A detached reader must never let telemetry or allocation failures terminate the host process.
                try {
                    telemetry::log(telemetry::Severity::error, "debugger",
                                   "Debuggee output reader exited after an internal failure");
                } catch (...) {
                }
            }
        }).detach();
        return {};
    } catch (const std::exception& error) {
        const std::string_view stream_name =
            stream == model::OutputStream::stdout_stream ? std::string_view{"stdout"} : std::string_view{"stderr"};
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Unable to start debuggee " + std::string{stream_name} + " capture: " + error.what(),
            "Close other debugger sessions or retry the launch after freeing system thread resources."));
    } catch (...) {
        const std::string_view stream_name =
            stream == model::OutputStream::stdout_stream ? std::string_view{"stdout"} : std::string_view{"stderr"};
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "Unable to start debuggee " + std::string{stream_name} + " capture due to an unknown system error",
            "Close other debugger sessions or retry the launch after freeing system thread resources."));
    }
}

/// Carries a target module's address range after path-based Toolhelp enumeration.
/// This is target-space metadata, so its base must never be reused as a local module address.
struct RemoteModule final {
    /// Target-process base address used as the starting point for a checked export RVA.
    std::uintptr_t base{};
    /// Target image extent; export RVAs outside this range are rejected before address arithmetic.
    std::size_t size{};
};

/// Expands a bounded Windows path into a stable absolute spelling for path-based module identity checks.
/// @param path Candidate local image path; empty or beyond the Win32 maximum path buffer is rejected.
/// @return Canonical absolute path, or no value when Win32 normalization fails or the result is truncated.
[[nodiscard]] inline std::optional<std::wstring> canonical_path(std::wstring_view path) {
    if (path.empty() || path.size() >= 32'768U)
        return std::nullopt;
    std::wstring source{path};
    std::wstring result(32'768U, L'\0');
    const DWORD written = GetFullPathNameW(source.c_str(), static_cast<DWORD>(result.size()), result.data(), nullptr);
    if (written == 0 || written >= result.size())
        return std::nullopt;
    result.resize(written);
    return result;
}

/// Compares two already-normalized Windows paths using ordinal, case-insensitive semantics.
/// @param left First canonical path; its length must fit the Win32 signed-int comparison API.
/// @param right Second canonical path under the same length constraint.
/// @return True only when `CompareStringOrdinal` reports equality; invalid or oversized inputs compare false.
[[nodiscard]] inline bool same_path(std::wstring_view left, std::wstring_view right) noexcept {
    return left.size() <= static_cast<std::size_t>((std::numeric_limits<int>::max)()) &&
           right.size() <= static_cast<std::size_t>((std::numeric_limits<int>::max)()) &&
           CompareStringOrdinal(left.data(), static_cast<int>(left.size()), right.data(),
                                static_cast<int>(right.size()), TRUE) == CSTR_EQUAL;
}

/// Finds a target module by canonical image path, using the target snapshot's base rather than a local address.
/// @param process_id Local Windows process ID whose module list is snapshotted.
/// @param image_path Local path used as the identity key after absolute-path normalization.
/// @return Target base and image size for an exact path match, or no value when enumeration or matching fails.
[[nodiscard]] inline std::optional<RemoteModule> find_remote_module(DWORD process_id, std::wstring_view image_path) {
    const auto wanted = canonical_path(image_path);
    if (!wanted)
        return std::nullopt;
    ScopedHandle snapshot{CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, process_id)};
    if (!snapshot)
        return std::nullopt;
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Module32FirstW(snapshot.get(), &entry))
        return std::nullopt;
    do {
        const auto candidate = canonical_path(entry.szExePath);
        if (candidate && same_path(*candidate, *wanted))
            return RemoteModule{reinterpret_cast<std::uintptr_t>(entry.modBaseAddr), entry.modBaseSize};
    } while (Module32NextW(snapshot.get(), &entry));
    return std::nullopt;
}

/// Maps a local system-function pointer into the matching target module using a checked export-relative offset.
/// @param process_id Target process whose corresponding system image must already be loaded.
/// @param function Local function pointer returned by a Windows loader lookup; null is rejected.
/// @return Target-process address when module identity and RVA bounds agree, or no value on any mismatch.
[[nodiscard]] inline std::optional<std::uintptr_t> resolve_remote_system_function(DWORD process_id, FARPROC function) {
    if (function == nullptr)
        return std::nullopt;
    HMODULE owner{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(function), &owner))
        return std::nullopt;
    std::wstring image_path(32'768U, L'\0');
    const DWORD image_length = GetModuleFileNameW(owner, image_path.data(), static_cast<DWORD>(image_path.size()));
    if (image_length == 0 || image_length >= image_path.size())
        return std::nullopt;
    image_path.resize(image_length);
    const auto local_base = reinterpret_cast<std::uintptr_t>(owner);
    const auto local_address = reinterpret_cast<std::uintptr_t>(function);
    if (local_address < local_base)
        return std::nullopt;
    const auto rva = local_address - local_base;
    const auto module = find_remote_module(process_id, image_path);
    if (!module || rva >= module->size || module->base > (std::numeric_limits<std::uintptr_t>::max)() - rva)
        return std::nullopt;
    return module->base + rva;
}

/// Reads one patch export RVA without running the candidate DLL's `DllMain` or static initializers in the backend.
/// @param image_path Canonical local library path opened with `DONT_RESOLVE_DLL_REFERENCES`.
/// @param symbol Bounded NUL-free export name to look up; it is not evaluated as an expression.
/// @return RVA relative to the temporary local image base, or no value when load, lookup, or range checks fail.
[[nodiscard]] inline std::optional<std::uintptr_t> resolve_library_export_rva(const std::wstring& image_path,
                                                                              std::string_view symbol) {
    if (symbol.empty() || symbol.size() > 512U || symbol.find('\0') != std::string_view::npos)
        return std::nullopt;
    const std::string symbol_name{symbol};
    HMODULE image = LoadLibraryExW(image_path.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (image == nullptr)
        return std::nullopt;
    const FARPROC address = GetProcAddress(image, symbol_name.c_str());
    if (address == nullptr) {
        static_cast<void>(FreeLibrary(image));
        return std::nullopt;
    }
    const auto base = reinterpret_cast<std::uintptr_t>(image);
    const auto value = reinterpret_cast<std::uintptr_t>(address);
    static_cast<void>(FreeLibrary(image));
    return value >= base ? std::optional<std::uintptr_t>{value - base} : std::nullopt;
}

/// Detects whether the selected process already maps the requested normalized library path.
/// @param process_id Target process to inspect.
/// @param image_path Normalized library path used for exact case-insensitive identity matching.
/// @return Existing target base and size, or no value when the image is absent or cannot be enumerated.
[[nodiscard]] inline std::optional<RemoteModule> find_loaded_library(DWORD process_id, const std::wstring& image_path) {
    return find_remote_module(process_id, image_path);
}

/// Parses a portable process identity only when it is a complete, nonzero decimal local PID.
/// @param value Opaque contract identity text; signs, suffixes, overflow, and zero are rejected.
/// @return Native `DWORD` PID for a complete valid decimal value, or no value on parse failure.
[[nodiscard]] inline std::optional<DWORD> parse_process_id(std::string_view value) noexcept {
    DWORD process_id{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), process_id);
    if (error != std::errc{} || end != value.data() + value.size() || process_id == 0)
        return std::nullopt;
    return process_id;
}

/// Reads the PE COFF machine field from disk without mapping or executing the candidate library.
/// @param image_path File path to inspect; the file is opened read-only and shared with readers/deleters.
/// @return Machine identifier for a reachable PE header, or no value for I/O or header validation failure.
[[nodiscard]] inline std::optional<WORD> read_image_machine(const std::wstring& image_path) noexcept {
    ScopedHandle file{CreateFileW(image_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
        return std::nullopt;
    IMAGE_DOS_HEADER dos{};
    DWORD transferred{};
    if (!ReadFile(file.get(), &dos, sizeof(dos), &transferred, nullptr) || transferred != sizeof(dos) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < static_cast<LONG>(sizeof(dos)) || dos.e_lfanew > 1'048'576)
        return std::nullopt;
    LARGE_INTEGER offset{};
    offset.QuadPart = dos.e_lfanew;
    if (!SetFilePointerEx(file.get(), offset, nullptr, FILE_BEGIN))
        return std::nullopt;
    DWORD signature{};
    IMAGE_FILE_HEADER header{};
    if (!ReadFile(file.get(), &signature, sizeof(signature), &transferred, nullptr) ||
        transferred != sizeof(signature) || signature != IMAGE_NT_SIGNATURE ||
        !ReadFile(file.get(), &header, sizeof(header), &transferred, nullptr) || transferred != sizeof(header))
        return std::nullopt;
    return header.Machine;
}

/// Reads the x64 PE entry-point RVA needed to stop a launched target before application code runs.
/// @param image_path Executable path; only AMD64 PE32+ headers with a nonzero entry point are accepted.
/// @return Entry-point RVA, or no value when the file is inaccessible, malformed, non-x64, or has no entry point.
[[nodiscard]] inline std::optional<std::uint32_t> read_x64_entrypoint_rva(const std::wstring& image_path) noexcept {
    ScopedHandle file{CreateFileW(image_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
        return std::nullopt;
    IMAGE_DOS_HEADER dos{};
    DWORD transferred{};
    if (!ReadFile(file.get(), &dos, sizeof(dos), &transferred, nullptr) || transferred != sizeof(dos) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < static_cast<LONG>(sizeof(dos)) || dos.e_lfanew > 1'048'576)
        return std::nullopt;
    LARGE_INTEGER offset{};
    offset.QuadPart = dos.e_lfanew;
    if (!SetFilePointerEx(file.get(), offset, nullptr, FILE_BEGIN))
        return std::nullopt;
    DWORD signature{};
    IMAGE_FILE_HEADER header{};
    IMAGE_OPTIONAL_HEADER64 optional{};
    if (!ReadFile(file.get(), &signature, sizeof(signature), &transferred, nullptr) ||
        transferred != sizeof(signature) || signature != IMAGE_NT_SIGNATURE ||
        !ReadFile(file.get(), &header, sizeof(header), &transferred, nullptr) || transferred != sizeof(header) ||
        header.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        !ReadFile(file.get(), &optional, sizeof(optional), &transferred, nullptr) || transferred != sizeof(optional) ||
        optional.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || optional.AddressOfEntryPoint == 0)
        return std::nullopt;
    return optional.AddressOfEntryPoint;
}

/// Checks the effective process machine reported by Windows before applying this loader's x64 ABI assumptions.
/// @param process Open process handle with rights sufficient for `IsWow64Process2`.
/// @return True only for an AMD64 target; query failures and other architectures return false.
[[nodiscard]] inline bool is_x64_process(HANDLE process) noexcept {
    USHORT process_machine{};
    USHORT native_machine{};
    if (!IsWow64Process2(process, &process_machine, &native_machine))
        return false;
    const USHORT effective_machine = process_machine == IMAGE_FILE_MACHINE_UNKNOWN ? native_machine : process_machine;
    return effective_machine == IMAGE_FILE_MACHINE_AMD64;
}

/// Packages a sanitized loader failure in the runtime-library result channel.
/// @param code Stable failure category consumed by callers; do not encode a native pointer or handle here.
/// @param message User-safe explanation of the failed stage, without binary contents or secrets.
/// @param remediation Concrete next action that can help the caller retry or diagnose the failure.
/// @return An unexpected runtime-library outcome owning the supplied message and remediation.
[[nodiscard]] inline core::RuntimeLibraryLoadOutcome library_failure(core::RuntimeLibraryLoadErrorCode code,
                                                                     std::string message, std::string remediation) {
    return std::unexpected(core::RuntimeLibraryLoadFailure{code, std::move(message), std::move(remediation)});
}

/// Retains a callback object for the lifetime of the engine thread.
class CallbackBase {
public:
    /// Starts with one owner reference held by the session object.
    CallbackBase() = default;

    /// Prevents copying callback state.
    CallbackBase(const CallbackBase&) = delete;

    /// Prevents copying callback state.
    CallbackBase& operator=(const CallbackBase&) = delete;

    /// Adds one COM-style lifetime reference without transferring ownership of the containing member object.
    /// @return The new reference count observed by DbgEng.
    ULONG AddRef() noexcept {
        return ++references_;
    }

    /// Drops one DbgEng reference while leaving deletion to the session's owning `unique_ptr`.
    /// @return Remaining reference count, clamped at zero for defensive tolerance of duplicate releases.
    ULONG Release() noexcept {
        return references_ > 0 ? --references_ : 0;
    }

private:
    /// COM-compatible count initialized for the session owner; atomic because DbgEng may adjust it on another thread.
    std::atomic<ULONG> references_{1};
};

#endif

} // namespace detail

/// Implements the portable debugger-session contract around one DbgEng client and one serialized engine thread.
/// All ordinary DbgEng interfaces are engine-thread-owned; only the documented interrupt path and process-output
/// readers run elsewhere. Callback code captures values and defers user code until `WaitForEvent` returns.
class WinDbgEngSession final : public api::IDebugSession {
public:
    /// Creates a session, starts its engine-owned DbgEng thread, and waits until native initialization succeeds or
    /// fails.
    /// @param id Stable portable identity assigned to this session by the debugger factory.
    /// @param options Target description and behavior controls retained for the session lifetime.
    /// @throws std::runtime_error when engine-thread startup or native initialization fails; no partially initialized
    /// session escapes.
    explicit WinDbgEngSession(model::SessionId id, model::SessionOptions options)
        : id_(id), options_(std::move(options)) {
        std::promise<core::Result<void>> ready;
        auto future = ready.get_future();
        engine_ = std::jthread(
            [this, ready = std::move(ready)](std::stop_token stop) mutable { engine_loop(stop, std::move(ready)); });
        const auto result = future.get();
        if (!result)
            throw std::runtime_error(result.error().message);
#ifdef _WIN32
        interrupt_ = std::jthread([this](std::stop_token stop) { interrupt_loop(stop); });
#endif
    }

    /// Requests both worker threads to stop, interrupts a blocked DbgEng wait, and joins before releasing session
    /// state. Native callbacks are unregistered on the engine thread before their owner objects are destroyed.
    ~WinDbgEngSession() override {
        stopping_.store(true, std::memory_order_release);
        queue_condition_.notify_all();
#ifdef _WIN32
        request_interrupt();
        interrupt_condition_.notify_all();
#endif
        if (engine_.joinable()) {
            engine_.request_stop();
            engine_.join();
        }
#ifdef _WIN32
        if (interrupt_.joinable()) {
            interrupt_.request_stop();
            interrupt_.join();
        }
#endif
    }

    /// Prevents copying a thread-owning debugger session.
    WinDbgEngSession(const WinDbgEngSession&) = delete;

    /// Prevents copying a thread-owning debugger session.
    WinDbgEngSession& operator=(const WinDbgEngSession&) = delete;

    /// Returns the immutable portable identity assigned when this session was created.
    /// @return The session ID; this query does not enter DbgEng or mutate lifecycle state.
    [[nodiscard]] model::SessionId identity() const noexcept override {
        return id_;
    }

    /// Reads the atomically cached lifecycle state without entering DbgEng from the caller thread.
    /// @return The most recently published state; it may advance after this snapshot is read.
    [[nodiscard]] model::SessionState state() const noexcept override {
        return state_.load(std::memory_order_acquire);
    }

    /// Queues process creation and resolves only after DbgEng returns from the launch's initial stop event.
    /// @param request Executable, arguments, working directory, and environment policy for the child process.
    /// @param context Read-only cancellation and logical operation identity propagated through stop completion.
    /// @return Launched process snapshot, or a structured validation/native failure.
    [[nodiscard]] core::Result<model::Process> launch(model::LaunchRequest request,
                                                      api::OperationContext context) override {
        return enqueue_wait<model::Process>([this, request = std::move(request)] { return begin_launch(request); },
                                            [this](const model::StopReason&) { return current_process_native(); },
                                            std::move(context));
    }

    /// Queues attachment to a local process and resolves after DbgEng reports its initial attach stop.
    /// @param request Process identity and attach policy supplied by the portable debugger contract.
    /// @param context Read-only cancellation and logical operation identity propagated through stop completion.
    /// @return Attached process snapshot, or a structured validation/native failure.
    [[nodiscard]] core::Result<model::Process> attach(model::AttachRequest request,
                                                      api::OperationContext context) override {
        return enqueue_wait<model::Process>([this, request] { return begin_attach(request); },
                                            [this](const model::StopReason&) { return current_process_native(); },
                                            std::move(context));
    }

    /// Queues a GO request and leaves the task pending until the engine reports the next target stop.
    /// @param context Read-only cancellation and logical operation identity for this execution interval.
    /// @return Translated stop reason, or an error if execution cannot begin or wait safely.
    [[nodiscard]] core::Result<model::StopReason>
    continue_execution(api::OperationContext context) override {
        return enqueue_execution_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_go, model::StopReasonKind::unknown); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests a target break, including through the documented interrupt path when DbgEng is already waiting.
    /// @param context Read-only cancellation and logical operation identity for this pause request.
    /// @return Resulting stop reason, or an error if the pause conflicts with session state.
    [[nodiscard]] core::Result<model::StopReason> pause(api::OperationContext context) override {
#ifdef _WIN32
        if (state() == model::SessionState::running) {
            pause_requested_hint_.store(true, std::memory_order_release);
            request_interrupt();
        }
#endif
        return enqueue_pause(std::move(context));
    }

    /// Requests DbgEng's instruction-level step-into status and waits for its resulting stop event.
    /// @param context Read-only cancellation and logical operation identity for this execution interval.
    /// @return Translated step stop, or a structured error when stepping cannot start.
    [[nodiscard]] core::Result<model::StopReason> step_into(api::OperationContext context) override {
        return enqueue_execution_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_step_into, model::StopReasonKind::step_complete); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests DbgEng's instruction-level step-over status and waits for its resulting stop event.
    /// @param context Read-only cancellation and logical operation identity for this execution interval.
    /// @return Translated step stop, or a structured error when stepping cannot start.
    [[nodiscard]] core::Result<model::StopReason> step_over(api::OperationContext context) override {
        return enqueue_execution_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_step_over, model::StopReasonKind::step_complete); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests one PDB source-line step and restores the engine's prior interpretation level when the stop returns.
    /// @param step_into True to enter a called source function; false to run over it.
    /// @param context Read-only cancellation and logical identity propagated through the queued wait.
    /// @return Translated stop reason or a validation/native execution error.
    [[nodiscard]] core::Result<model::StopReason> step_source_line(bool step_into,
                                                                   api::OperationContext context) override {
        return enqueue_execution_wait<model::StopReason>(
            [this, step_into] { return begin_source_line_step(step_into); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Implements step-out with a temporary caller return-address breakpoint because DbgEng has no generic step-out
    /// status.
    /// @param context Cancellation and operation identity for the wait that begins after the return breakpoint is
    /// armed.
    /// @return Stop at the caller, or an error when no caller frame or breakpoint is available.
    [[nodiscard]] core::Result<model::StopReason> step_out(api::OperationContext context) override {
        return enqueue_execution_wait<model::StopReason>(
            [this] { return begin_step_out(); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Reads scoped native PDB variables or one expression's direct children on the DbgEng engine thread.
    /// @param thread Thread whose stack contains the requested frame.
    /// @param frame_level Zero-based frame depth returned by `stack_trace` for that thread.
    /// @param scope Selects locals, arguments, or direct children of an expression.
    /// @param expression Parent expression required for child scope; absent is valid for locals and arguments.
    /// @return Bounded portable variable records; PDB/frame errors do not retain native symbol handles.
    [[nodiscard]] core::Result<std::vector<model::NativeVariable>>
    native_frame_variables(model::ThreadId thread, std::uint32_t frame_level, model::NativeVariableScope scope,
                           std::optional<std::string> expression) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::NativeVariable>>(
            [self, thread = std::move(thread), frame_level, scope, expression = std::move(expression)] {
                return self->native_frame_variables_native(thread, frame_level, scope, expression);
            });
    }

    /// Evaluates a C++ expression with DbgEng in the selected frame's PDB scope.
    /// @param thread Thread whose stack contains the requested frame.
    /// @param frame_level Zero-based frame depth returned by `stack_trace` for that thread.
    /// @param expression C++ expression to evaluate in that frame's current symbol scope.
    /// @return Portable type/value/child-count metadata and an optional storage address, or a thread/PDB evaluation
    /// error.
    [[nodiscard]] core::Result<model::NativeVariable>
    evaluate_native_expression(model::ThreadId thread, std::uint32_t frame_level,
                               std::string_view expression) const override {
        const std::string requested{expression};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::NativeVariable>([self, thread = std::move(thread), frame_level, requested] {
            return self->evaluate_native_expression_native(thread, frame_level, requested);
        });
    }

    /// Detaches synchronously through the engine thread and lets DbgEng apply its detach/resume semantics.
    /// @return Success after native detach, or a lifecycle/native error; an active loader is completed as abandoned.
    [[nodiscard]] core::Result<void> detach() override {
        return invoke_sync<void>([this] { return detach_native(); });
    }

    /// Terminates every process owned by this DbgEng client and updates the cached session state.
    /// @return Success after DbgEng accepts termination, or a lifecycle/native error.
    [[nodiscard]] core::Result<void> terminate() override {
        return invoke_sync<void>([this] { return terminate_native(); });
    }

    /// Queries the selected target process on the engine thread.
    /// @return A portable process snapshot or the native query error.
    [[nodiscard]] core::Result<model::Process> process() const override {
        return invoke_sync<model::Process>([this] { return current_process_native(); });
    }

    /// Enumerates process identities known to the DbgEng client and enriches the selected process when possible.
    /// @return Process snapshots; enumeration failures are returned as structured native errors.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Process>>([self] { return self->processes_native(); });
    }

    /// Selects a target by its portable system PID while keeping DbgEng's transient engine index private.
    /// @param process Decimal local process identity; opaque remote locators are unsupported by this backend.
    /// @return Success when the PID is present and selected, or an invalid-identity/native error.
    [[nodiscard]] core::Result<void> select_process(model::ProcessId process) override {
        return invoke_sync<void>([this, process] { return select_process_native(process); });
    }

    /// Reads and caches the selected target's operating-system process identity.
    /// @return Decimal local PID or the native system-object query error.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::ProcessId>([self] { return self->current_process_id_native(); });
    }

    /// Enumerates target thread identities without exposing DbgEng's transient thread indexes.
    /// @return Thread snapshots with the cached current selection marked, or a native enumeration error.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Thread>>([self] { return self->threads_native(); });
    }

    /// Selects a target thread by portable system ID on the engine thread.
    /// @param thread Decimal local operating-system thread identity; IDs absent from the selected process are rejected.
    /// @return Success when the thread is present and selected, or an invalid-identity/native error.
    [[nodiscard]] core::Result<void> select_thread(model::ThreadId thread) override {
        return invoke_sync<void>([this, thread] { return select_thread_native(thread); });
    }

    /// Reads and caches the selected target thread's operating-system identity.
    /// @return Decimal local thread ID or the native system-object query error.
    [[nodiscard]] core::Result<model::ThreadId> current_thread() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::ThreadId>([self] { return self->current_thread_native(); });
    }

    /// Enumerates register descriptors for the requested thread context and derives portable role flags from names.
    /// @param thread Optional system thread ID to select before querying; an empty value keeps the current selection.
    /// @return Register metadata for entries DbgEng can describe, or a selection/enumeration error.
    [[nodiscard]] core::Result<std::vector<model::Register>>
    registers(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Register>>([self, thread] { return self->registers_native(thread); });
    }

    /// Reads one named register through `IDebugRegisters` on the engine thread.
    /// @param name Portable register spelling; `RFLAGS` is mapped to DbgEng's `efl` alias when needed.
    /// @param thread Optional system thread ID to select first; an empty value reads the current thread context.
    /// @return Register descriptor and little-endian bytes, or a selection/name/value error.
    [[nodiscard]] core::Result<model::RegisterValue>
    read_register(std::string_view name, std::optional<model::ThreadId> thread) const override {
        const std::string requested{name};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::RegisterValue>(
            [self, requested, thread] { return self->read_register_native(requested, thread); });
    }

    /// Reads each describable register while retaining successful values if individual registers cannot be read.
    /// @param thread Optional system thread ID whose context is selected for the query.
    /// @return Successfully read register values, or an error if context selection or descriptor enumeration fails.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::RegisterValue>>(
            [self, thread] { return self->read_registers_native(thread); });
    }

    /// Reads the instruction offset from the requested or currently selected target thread.
    /// @param thread Optional system thread ID to select before reading.
    /// @return Address in this session's process address space, or a selection/native register error.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<core::Address>([self, thread] { return self->instruction_pointer_native(thread); });
    }

    /// Reads a bounded range from target virtual memory without assuming a full transfer.
    /// @param address Target address and address-space identity; the native request uses its offset.
    /// @param size Requested byte count, bounded by DbgEng's native transfer width.
    /// @return Requested and transferred sizes plus the bytes read, including valid partial reads.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory(core::Address address,
                                                                    std::size_t size) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::MemoryReadResult>(
            [self, address, size] { return self->read_memory_native(address, size); });
    }

    /// Writes a copied byte range to target virtual memory on the engine thread.
    /// @param address Target address and address-space identity; the native request uses its offset.
    /// @param bytes Immutable source view copied before the asynchronous engine-thread handoff.
    /// @return Success only for a complete write, or an argument/native/partial-transfer error.
    [[nodiscard]] core::Result<void> write_memory(core::Address address, core::BytesView bytes) override {
        std::vector<core::Byte> copy(bytes.span().begin(), bytes.span().end());
        return invoke_sync<void>(
            [this, address, copy = std::move(copy)] { return write_memory_native(address, copy); });
    }

    /// Enumerates committed target virtual-memory mappings, stopping at the first unqueryable or invalid range.
    /// @return Portable region permissions and extents; DbgEng query failure ends the best-effort scan.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::MemoryRegion>>([self] { return self->memory_regions_native(); });
    }

    /// Walks the requested thread's native stack and enriches frames with best-effort symbols and source locations.
    /// @param thread Optional system thread ID to select before walking; empty uses the current thread.
    /// @param maximum_frames Caller limit, clamped to the backend's 256-frame safety bound.
    /// @return Frames in stack order, or a selection/DbgEng stack-walk error.
    [[nodiscard]] core::Result<std::vector<model::StackFrame>> stack_trace(std::optional<model::ThreadId> thread,
                                                                           std::size_t maximum_frames) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::StackFrame>>(
            [self, thread, maximum_frames] { return self->stack_trace_native(thread, maximum_frames); });
    }

    /// Resolves native source locations through DbgEng's loaded CodeView/PDB line tables.
    /// @param path Source path supplied by the DAP source identity.
    /// @param line One-based line number from the native source file.
    /// @param module_base Optional runtime base used to disambiguate duplicate source paths.
    /// @return Matching native source addresses, or an empty successful result when no line-table entry matches.
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_native_source_line(std::string_view path, std::uint32_t line,
                               std::optional<core::Address> module_base) const override {
        const std::string source_path{path};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::NativeSourceAddress>>([self, source_path, line, module_base] {
            return self->resolve_native_source_line_native(source_path, line, module_base);
        });
    }

    /// Enumerates loaded module identities, extents, and whether usable symbols are currently available.
    /// @return Modules returned by DbgEng; native enumeration failure is reported as an error.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Module>>([self] { return self->modules_native(); });
    }

    /// Resolves a name through DbgEng's current symbol provider.
    /// @param name Symbol spelling accepted by DbgEng; it is copied before the engine-thread handoff.
    /// @return Resolved process-space address, or a native symbol lookup error.
    [[nodiscard]] core::Result<core::Address> resolve_symbol(std::string_view name) const override {
        const std::string requested{name};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<core::Address>([self, requested] { return self->resolve_symbol_native(requested); });
    }

    /// Installs a code breakpoint and maintains the mapping between portable and DbgEng breakpoint IDs.
    /// @param address Target code address in this session's process space.
    /// @param kind Portable breakpoint kind retained in the model; native DbgEng currently installs a code breakpoint.
    /// @param one_shot Whether the event path removes this breakpoint after its first hit.
    /// @return Installed portable breakpoint record, or a native configuration error.
    [[nodiscard]] core::Result<model::Breakpoint> add_breakpoint(core::Address address, model::BreakpointKind kind,
                                                                 bool one_shot) override {
        return invoke_sync<model::Breakpoint>(
            [this, address, kind, one_shot] { return add_breakpoint_native(address, kind, one_shot); });
    }

    /// Changes the enabled flag of an installed portable code breakpoint.
    /// @param id Portable breakpoint identity returned by `add_breakpoint`.
    /// @param enabled True to arm the native breakpoint; false to keep it installed but inactive.
    /// @return Success after native and cached states agree, or an unknown-ID/native error.
    [[nodiscard]] core::Result<void> enable_breakpoint(model::BreakpointId id, bool enabled) override {
        return invoke_sync<void>([this, id, enabled] { return set_breakpoint_enabled_native(id, enabled); });
    }

    /// Removes the native code breakpoint and all portable-to-native lookup entries.
    /// @param id Portable breakpoint identity returned by `add_breakpoint`.
    /// @return Success after removal, or an unknown-ID/native error.
    [[nodiscard]] core::Result<void> remove_breakpoint(model::BreakpointId id) override {
        return invoke_sync<void>([this, id] { return remove_breakpoint_native(id); });
    }

    /// Installs a native data breakpoint for the requested read/write access mode.
    /// @param address First watched target byte in this session's process space.
    /// @param size Watched byte width accepted by DbgEng's data-breakpoint API.
    /// @param access Read, write, or read/write mode; execute-only access is unsupported here.
    /// @return Installed portable watchpoint, or an unsupported-size/native configuration error.
    [[nodiscard]] core::Result<model::Watchpoint> add_watchpoint(core::Address address, std::size_t size,
                                                                 model::WatchpointAccess access) override {
        return invoke_sync<model::Watchpoint>(
            [this, address, size, access] { return add_watchpoint_native(address, size, access); });
    }

    /// Toggles the native enabled flag for an installed data breakpoint.
    /// @param id Portable watchpoint identity returned by `add_watchpoint`.
    /// @param enabled True to observe accesses; false to retain the mapping while disarmed.
    /// @return Success after native and cached state update, or an unknown-ID/native error.
    [[nodiscard]] core::Result<void> enable_watchpoint(model::WatchpointId id, bool enabled) override {
        return invoke_sync<void>([this, id, enabled] { return set_watchpoint_enabled_native(id, enabled); });
    }

    /// Removes the native data breakpoint and all portable-to-native lookup entries.
    /// @param id Portable watchpoint identity returned by `add_watchpoint`.
    /// @return Success after removal, or an unknown-ID/native error.
    [[nodiscard]] core::Result<void> remove_watchpoint(model::WatchpointId id) override {
        return invoke_sync<void>([this, id] { return remove_watchpoint_native(id); });
    }

    /// Drains the bounded translated-event history for polling clients.
    /// @return Events in global delivery-sequence order; draining does not uninstall a live subscriber.
    [[nodiscard]] core::Result<std::vector<model::DebugEvent>> poll_events() override {
        return invoke_sync<std::vector<model::DebugEvent>>(
            [this] { return core::Result<std::vector<model::DebugEvent>>{event_delivery_->drain()}; });
    }

    /// Installs or clears the live callback used after native event callbacks have returned.
    /// @param sink Callback invoked with immutable generic events; an empty callback switches to polling-only delivery.
    /// @return Success after the synchronized subscriber snapshot changes, or a queue/shutdown error.
    [[nodiscard]] core::Result<void> set_event_sink(api::DebugEventSink sink) override {
        return invoke_sync<void>([this, sink = std::move(sink)]() mutable {
            event_delivery_->set_sink(std::move(sink));
            return core::Result<void>{};
        });
    }

    /// Loads a library into the selected stopped process and waits for its requested initializer to finish.
    /// @param request Session/process identity, library path, and initializer policy validated before remote work
    /// begins.
    /// @param context Read-only cancellation query and operation identity propagated through helper-thread and event
    /// completion.
    /// @return Loaded module/initializer outcome, or a structured validation, loader, cancellation, or timeout failure.
    [[nodiscard]] core::Result<core::RuntimeLibraryLoadOutcome>
    load_runtime_library(core::RuntimeLibraryLoadRequest request, api::OperationContext context) override {
        using Outcome = core::RuntimeLibraryLoadOutcome;
        const auto operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(operation_id);
        auto cancellation = std::move(context.cancellation);
        auto promise = std::make_shared<std::promise<core::Result<Outcome>>>();
        auto future = promise->get_future();
        Command command = [this, request = std::move(request), promise, cancellation, context_snapshot]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.library.load", context_snapshot.operation_id(),
                                 telemetry::SpanKind::internal, "debugger"};
            if (cancellation.stop_requested()) {
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::cancelled, "Runtime library load was cancelled before it started")));
                span.result("cancelled");
                return;
            }
            if (runtime_library_load_) {
                complete_library(promise,
                                      detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                              "Another runtime library operation is active",
                                                              "Wait for the active load to finish before retrying."));
                span.result("rejected");
                return;
            }
            if (request.session_id != id_) {
                complete_library(
                    promise,
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::invalid_request,
                                            "The runtime library request names a different debugger session",
                                            "Use the session identity returned by this debugger session."));
                span.result("invalid_request");
                return;
            }
            if (state() != model::SessionState::stopped) {
                complete_library(
                    promise,
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::process_unavailable,
                                            "The target must be stopped before a runtime library can be loaded",
                                            "Pause the target and retry the load."));
                span.result("invalid_state");
                return;
            }
            if (cancellation.stop_requested()) {
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::cancelled, "Runtime library load was cancelled before it started")));
                span.result("cancelled");
                return;
            }
            auto started = begin_runtime_library_load(std::move(request), promise, context_snapshot);
            if (!started) {
                complete_library(promise,
                                      detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                              started.error().message, started.error().remediation));
                span.fail("WinDbgEng could not start the runtime library operation");
                return;
            }
            span.result(runtime_library_load_ ? "waiting_for_loader_events" : "completed");
        };
        enqueue(std::move(command), promise, context_snapshot);
        return future.get();
    }

private:
    using Command = std::function<void()>;

    /// Identifies which asynchronous loader boundary is currently awaited by the remote-load state machine.
    /// The stage determines how a stop, timeout, and remote thread exit are interpreted.
    enum class RuntimeLibraryStage : std::uint8_t {
        /// The launched process must reach its PE entry point before its library loader is invoked.
        waiting_for_entrypoint,
        /// A remote `LoadLibraryW` call is in progress and owns the remote UTF-16 path allocation.
        loading,
        /// The selected exported initializer is executing in a remote thread.
        initializing
    };

    /// Identifies the most recent callback payload buffered until `WaitForEvent` returns to the engine thread.
    enum class ThreadEventKind : std::uint8_t {
        /// No lifecycle callback is pending; reset paths return the buffer to this value.
        none,
        /// A thread-create callback is pending and its start address may identify the remote loader thread.
        created,
        /// A thread-exit callback is pending and its OS thread handle may provide the authoritative exit code.
        exited
    };

    /// Transfers remote-thread creation state from the Win32 helper to the DbgEng owner thread.
    /// The mutex protects every payload field; `completed` is published before notification, and an abandoned result
    /// must close a late thread handle in the helper instead of transferring it to a session being torn down.
    struct RemoteThreadCreationResult final {
        /// Protects the payload and the `completed`/`abandoned` handoff decision shared by both threads.
        std::mutex mutex;
        /// Wakes an engine-thread waiter after the helper has published success or failure.
        std::condition_variable condition;
        /// Created remote thread handle transferred to the operation, or null when creation failed or was abandoned.
        HANDLE thread{};
        /// System thread ID paired with `thread`; meaningful only after successful creation.
        DWORD thread_id{};
        /// Win32 error captured immediately after a failed `CreateRemoteThread` call.
        DWORD error{};
        /// Set under `mutex` after all result fields have been written.
        bool completed{};
        /// Set under `mutex` during operation cleanup so a late helper result is closed locally.
        bool abandoned{};
    };

    /// Owns request state, completion signaling, and native resources for one in-flight remote load.
    /// All mutation occurs on the engine thread except the explicitly synchronized `remote_thread_creation` handoff.
    struct RuntimeLibraryOperation final {
        /// Original contract request retained for its process identity and final result construction.
        core::RuntimeLibraryLoadRequest request;
        /// Promise completed exactly once when the operation succeeds, fails safely, or is explicitly abandoned.
        std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>> promise;
        /// Captured logical operation context restored around later callback-driven completion.
        telemetry::ContextSnapshot context;
        /// Loader phase used to interpret callbacks, timeouts, and the expected remote thread exit.
        RuntimeLibraryStage stage{RuntimeLibraryStage::loading};
        /// Canonical UTF-16 path passed to target `LoadLibraryW` and retained through its completion.
        std::wstring library_path;
        /// Export name to invoke after load; empty means the request is load-only.
        std::string initializer_symbol;
#ifdef _WIN32
        /// Local PID matching the currently selected DbgEng process; used for Toolhelp and thread matching.
        DWORD process_id{};
        /// Owned process handle with thread/query/VM rights needed for injection and result inspection.
        HANDLE process{};
        /// Owned remote call thread handle, retained until its exit is observed and queried.
        HANDLE thread{};
        /// Holds the launched application thread at its PE entry point while patch setup runs.
        HANDLE suspended_entrypoint_thread{};
        /// System ID of the remote loader or initializer thread, learned from the helper result.
        DWORD remote_thread_id{};
        /// Diagnostic count of thread-create callbacks observed during the remote call.
        std::uint32_t remote_thread_create_events{};
        /// Diagnostic count of thread-exit callbacks observed during the remote call.
        std::uint32_t remote_thread_exit_events{};
        /// Start address from the most recently buffered thread callback for loader diagnostics.
        std::uintptr_t last_thread_event_start{};
        /// String form of the most recently mapped event-thread system ID for sanitized diagnostics.
        std::string last_thread_event_id;
        /// Cross-thread result slot whose mutex governs CreateRemoteThread handle ownership transfer.
        std::shared_ptr<RemoteThreadCreationResult> remote_thread_creation;
        /// Target allocation containing the UTF-16 path; freed only after LoadLibraryW no longer reads it.
        void* remote_path{};
        /// Exact function address expected for the next remote thread create callback.
        std::uintptr_t expected_thread_start{};
#else
        /// Portable process identity retained by the non-Windows stub representation.
        std::string process_id;
#endif
        /// Temporary breakpoint used to defer injection until the launched image entry point.
        std::optional<model::BreakpointId> entrypoint_breakpoint_id;
        /// Primary failure held until DbgEng produces a visible stop at a safe cleanup boundary.
        std::optional<core::RuntimeLibraryLoadOutcome> deferred_failure;
        /// Target module base used to compute the initializer's remote address.
        std::uint64_t module_base{};
        /// Records that the exact image path was present before this request began.
        bool already_loaded{};
        /// Prevents double completion when the caller is failed before the remote thread can be reaped.
        bool caller_completed{};
    };

    /// Resolves an immediate runtime-library result exactly once.
    /// @param promise Caller-facing promise that receives either the load outcome or its structured failure.
    /// @param outcome Owned success/failure value moved into the promise; success means no remote work remains pending.
    static void
    complete_library(const std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>>& promise,
                     core::RuntimeLibraryLoadOutcome outcome) {
        promise->set_value(core::Result<core::RuntimeLibraryLoadOutcome>{std::move(outcome)});
    }

    /// Releases operation-owned remote resources after their last possible use and resumes a held launch thread.
    /// Freeing the remote path is conditional because a timed-out `LoadLibraryW` may still be reading it.
    /// @param operation Owns the target process, remote thread, remote path, and optional entry-point thread handles.
    /// @param release_remote_path Whether the remote path allocation is no longer in use by LoadLibraryW.
    /// @return The Win32 error from a failed entry-point resume, if a live target thread could not be resumed.
    [[nodiscard]] static std::optional<DWORD> release_runtime_library_resources(RuntimeLibraryOperation& operation,
                                                                                bool release_remote_path) noexcept {
#ifdef _WIN32
        std::optional<DWORD> entrypoint_resume_error;
        if (release_remote_path && operation.process != nullptr && operation.remote_path != nullptr)
            static_cast<void>(VirtualFreeEx(operation.process, operation.remote_path, 0, MEM_RELEASE));
        operation.remote_path = nullptr;
        if (operation.remote_thread_creation) {
            auto creation = operation.remote_thread_creation;
            {
                const std::scoped_lock lock{creation->mutex};
                creation->abandoned = true;
                if (creation->thread != nullptr) {
                    static_cast<void>(CloseHandle(creation->thread));
                    creation->thread = nullptr;
                }
            }
            operation.remote_thread_creation.reset();
        }
        if (operation.thread != nullptr) {
            static_cast<void>(CloseHandle(operation.thread));
            operation.thread = nullptr;
            operation.remote_thread_id = 0;
        }
        if (operation.suspended_entrypoint_thread != nullptr) {
            // Resume only the thread that was held at the PE entry point; the remote loader thread has already
            // completed before normal completion reaches this cleanup path.
            if (operation.process == nullptr || WaitForSingleObject(operation.process, 0U) != WAIT_OBJECT_0) {
                if (ResumeThread(operation.suspended_entrypoint_thread) == static_cast<DWORD>(-1))
                    entrypoint_resume_error = GetLastError();
            }
            static_cast<void>(CloseHandle(operation.suspended_entrypoint_thread));
            operation.suspended_entrypoint_thread = nullptr;
        }
        if (operation.process != nullptr) {
            static_cast<void>(CloseHandle(operation.process));
            operation.process = nullptr;
        }
        return entrypoint_resume_error;
#else
        static_cast<void>(operation);
        static_cast<void>(release_remote_path);
        return std::nullopt;
#endif
    }

    /// Completes and removes the active loader state after a safe boundary permits resource cleanup.
    /// @param outcome Final load result or primary failure to deliver; cleanup failures may replace or augment it.
    /// @param release_remote_path True only after the remote loader can no longer read its path allocation.
    void finish_runtime_library(core::RuntimeLibraryLoadOutcome outcome, bool release_remote_path = true) {
        if (!runtime_library_load_)
            return;
        auto operation = std::move(*runtime_library_load_);
        runtime_library_load_.reset();
        const auto entrypoint_resume_error = release_runtime_library_resources(operation, release_remote_path);
        if (entrypoint_resume_error) {
            const auto detail_text = "The launched process entry-point thread could not be resumed (Win32 error " +
                                     std::to_string(*entrypoint_resume_error) + ")";
            const auto message = outcome ? detail_text : outcome.error().message + "; additionally, " + detail_text;
            const auto remediation = outcome ? "Verify the debugger can resume target threads; the process may remain "
                                               "suspended."
                                             : outcome.error().remediation +
                                                   " Verify the debugger can resume target threads; the process may "
                                                   "remain suspended.";
            outcome =
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable, message, remediation);
        }
        clear_deadline();
        if (!operation.caller_completed) {
            telemetry::ContextScope active_context{operation.context};
            telemetry::Span span{"debugger.library.complete", operation.context.operation_id(),
                                 telemetry::SpanKind::internal, "debugger"};
            if (outcome) {
                span.attribute("recode.runtime_library.already_loaded", outcome->already_loaded);
                span.attribute("recode.runtime_library.initialized", outcome->initialized);
                span.result("ok");
            } else {
                span.attribute("recode.runtime_library.failure_code", static_cast<std::int64_t>(outcome.error().code));
                span.fail("Runtime library operation failed");
            }
            complete_library(operation.promise, std::move(outcome));
        }
    }

    /// Reports a caller-visible failure but retains handles and remote memory until the thread reaches a safe cleanup
    /// event.
    /// @param outcome Structured failure to deliver now; later target callbacks still own native-resource cleanup.
    void abandon_runtime_library(core::RuntimeLibraryLoadOutcome outcome) {
        if (!runtime_library_load_ || runtime_library_load_->caller_completed)
            return;
        auto& operation = *runtime_library_load_;
        operation.caller_completed = true;
        operation.promise->set_value(core::Result<core::RuntimeLibraryLoadOutcome>{std::move(outcome)});
    }

    /// Validates the request, verifies the selected target and image architecture, and starts the first loader stage.
    /// A successful return can mean an immediate result was completed or an asynchronous operation is stored in the
    /// session.
    /// @param request Request to consume; its process and path are checked before remote memory is touched.
    /// @param promise Caller completion channel for immediate validation results and later callback-driven completion.
    /// @param context Captured operation context propagated to subsequent loader events and telemetry.
    /// @return Success when accepted or completed through the loader result channel; an error for direct setup
    /// failures.
    [[nodiscard]] core::Result<void> begin_runtime_library_load(
        core::RuntimeLibraryLoadRequest request,
        const std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>>& promise,
        telemetry::ContextSnapshot context) {
#ifndef _WIN32
        static_cast<void>(request);
        static_cast<void>(promise);
        static_cast<void>(context);
        return std::unexpected(detail::unsupported_platform());
#else
        using Failure = core::RuntimeLibraryLoadFailure;
        const auto process_id = detail::parse_process_id(request.process_id.value);
        if (!process_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime library loading requires a numeric local process ID"));
        ULONG current_process{};
        if (const HRESULT status = system_objects_.get()->GetCurrentProcessSystemId(&current_process); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentProcessSystemId", status));
        if (*process_id != current_process)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The requested process is not the process currently selected by this debugger session",
                "Select the intended process in the session and retry."));
        if (request.library_path.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime library loading requires a non-empty library path"));
        const auto canonical = detail::canonical_path(request.library_path.native());
        if (!canonical)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime library path could not be normalized"));
        const DWORD attributes = GetFileAttributesW(canonical->c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            const DWORD error = GetLastError();
            complete_library(
                promise,
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::library_not_found,
                                        "Runtime library file was not found or is not a file (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Build the patch DLL and verify its configured output path."));
            return {};
        }
        if (detail::read_image_machine(*canonical) != IMAGE_FILE_MACHINE_AMD64) {
            complete_library(
                promise,
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::architecture_mismatch,
                                        "The runtime library is not a valid x64 PE image",
                                        "Build the patch DLL for the same x64 architecture as the target."));
            return {};
        }
        detail::ScopedHandle process{OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                                                     PROCESS_VM_OPERATION | PROCESS_VM_READ | PROCESS_VM_WRITE |
                                                     SYNCHRONIZE,
                                                 FALSE, *process_id)};
        if (!process) {
            const DWORD error = GetLastError();
            complete_library(
                promise,
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::access_denied,
                                        "Unable to open the target process for runtime library loading (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Run the backend with rights to create threads and write target memory."));
            return {};
        }
        if (!detail::is_x64_process(process.get())) {
            complete_library(
                promise,
                detail::library_failure(
                    core::RuntimeLibraryLoadErrorCode::architecture_mismatch,
                    "The selected target is not an x64 process or its architecture could not be queried",
                    "Use an x64 target and a backend built for the x64 Windows SDK."));
            return {};
        }

        std::string initializer;
        switch (request.initialization) {
            case core::RuntimeLibraryInitializationPolicy::automatic:
                initializer = request.initializer_symbol.value_or("ReCodePatchInitialize");
                break;
            case core::RuntimeLibraryInitializationPolicy::exported_symbol:
                if (!request.initializer_symbol)
                    return std::unexpected(
                        core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "An explicit initializer policy requires initializerSymbol"));
                initializer = *request.initializer_symbol;
                break;
            case core::RuntimeLibraryInitializationPolicy::load_only:
                if (request.initializer_symbol)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A load-only request cannot include initializerSymbol"));
                break;
            default:
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Runtime library initialization policy is not supported"));
        }
        if (!initializer.empty() && (initializer.size() > 512U || initializer.find('\0') != std::string::npos))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Runtime library initializer symbol is invalid"));

        RuntimeLibraryOperation operation;
        operation.request = std::move(request);
        operation.promise = promise;
        operation.context = std::move(context);
        operation.library_path = *canonical;
        operation.initializer_symbol = std::move(initializer);
        operation.process_id = *process_id;
        operation.process = process.release();
        if (const auto loaded = detail::find_loaded_library(*process_id, operation.library_path); loaded) {
            operation.module_base = loaded->base;
            operation.already_loaded = true;
        }

        runtime_library_load_.emplace(std::move(operation));
        if (launch_entrypoint_pending_) {
            runtime_library_load_->stage = RuntimeLibraryStage::waiting_for_entrypoint;
            const auto started = start_runtime_entrypoint_wait();
            if (!started && runtime_library_load_)
                finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                               started.error().message, started.error().remediation));
            return {};
        }
        if (runtime_library_load_->already_loaded) {
            if (runtime_library_load_->initializer_symbol.empty()) {
                finish_runtime_library(core::RuntimeLibraryLoadResult{id_, runtime_library_load_->request.process_id,
                                                                      runtime_library_load_->module_base, true, false,
                                                                      std::nullopt});
                return {};
            }
            const auto started = start_runtime_initializer();
            if (!started && runtime_library_load_)
                finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::initializer_failed,
                                                               started.error().message, started.error().remediation));
            return {};
        }
        const auto started = start_runtime_load_thread();
        if (!started && runtime_library_load_)
            finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                           started.error().message, started.error().remediation));
        return {};
#endif
    }

    /// Continues a new process to its PE entry point so Windows static loader initialization finishes before injection.
    /// @return Success after arming the private breakpoint and starting the wait, or a state/path/breakpoint error.
    [[nodiscard]] core::Result<void> start_runtime_entrypoint_wait() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (!runtime_library_load_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "Runtime library operation state is missing"));
        const auto image_path = detail::canonical_path(launch_program_path_.native());
        if (!image_path)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Launched executable path could not be normalized"));
        const auto entrypoint_rva = detail::read_x64_entrypoint_rva(*image_path);
        const auto image = detail::find_remote_module(runtime_library_load_->process_id, *image_path);
        if (!entrypoint_rva || !image || image->base > (std::numeric_limits<std::uintptr_t>::max)() - *entrypoint_rva)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Unable to resolve the launched executable's x64 entry point in the target",
                "Verify that the target image is x64 and that DbgEng has reached its initial system breakpoint."));
        const auto address = core::Address{process_space_, image->base + *entrypoint_rva};
        auto breakpoint = add_breakpoint_native(address, model::BreakpointKind::temporary, true);
        if (!breakpoint)
            return std::unexpected(breakpoint.error());
        runtime_library_load_->entrypoint_breakpoint_id = breakpoint->id;
        return begin_execution(DEBUG_STATUS_GO, model::StopReasonKind::unknown);
#endif
    }

    /// Allocates the target path and starts `LoadLibraryW` at the matching target system-module RVA.
    /// @return Success once the remote call is scheduled; setup failures are completed through the active load
    /// operation.
    [[nodiscard]] core::Result<void> start_runtime_load_thread() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (!runtime_library_load_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "Runtime library operation state is missing"));
        auto& operation = *runtime_library_load_;
        HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
        const FARPROC local_load_library = kernel == nullptr ? nullptr : GetProcAddress(kernel, "LoadLibraryW");
        const auto remote_load_library =
            detail::resolve_remote_system_function(operation.process_id, local_load_library);
        if (!remote_load_library) {
            finish_runtime_library(detail::library_failure(
                core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                "Unable to resolve LoadLibraryW in the target using the matching system-module RVA",
                "Verify that the target has loaded its Windows system libraries and matches the backend "
                "architecture."));
            return {};
        }
        const auto path_bytes = (operation.library_path.size() + 1U) * sizeof(wchar_t);
        operation.remote_path =
            VirtualAllocEx(operation.process, nullptr, path_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (operation.remote_path == nullptr) {
            const DWORD error = GetLastError();
            finish_runtime_library(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::access_denied,
                                        "Unable to allocate target memory for the Unicode library path (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Verify that the debugger can allocate and write target memory."));
            return {};
        }
        SIZE_T written{};
        if (!WriteProcessMemory(operation.process, operation.remote_path, operation.library_path.c_str(), path_bytes,
                                &written) ||
            written != path_bytes) {
            const DWORD error = GetLastError();
            finish_runtime_library(detail::library_failure(
                core::RuntimeLibraryLoadErrorCode::access_denied,
                "Unable to write the Unicode library path into the target (Win32 error " + std::to_string(error) + ")",
                "Verify that the debugger can write target memory and retry."));
            return {};
        }
        operation.stage = RuntimeLibraryStage::loading;
        return start_runtime_remote_thread(*remote_load_library, operation.remote_path);
#endif
    }

    /// Suspends the thread stopped at the PE entry point so a short-lived program cannot exit during patch setup.
    /// @return Success after retaining the suspended thread handle, or a diagnostic describing why it could not be
    /// held.
    [[nodiscard]] core::Result<void> suspend_runtime_entrypoint_thread() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (!runtime_library_load_ || !event_thread_system_id_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "DbgEng did not identify the thread stopped at the executable entry point",
                "Retry runtime patch launch after confirming the target reaches its PE entry point."));
        auto& operation = *runtime_library_load_;
        detail::ScopedHandle thread{
            OpenThread(THREAD_SUSPEND_RESUME | THREAD_QUERY_LIMITED_INFORMATION, FALSE, *event_thread_system_id_)};
        if (!thread) {
            const DWORD error = GetLastError();
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Unable to open the executable entry-point thread for runtime patch setup (Win32 error " +
                    std::to_string(error) + ")",
                "Verify the debugger has permission to suspend and resume the launched process thread."));
        }
        if (GetProcessIdOfThread(thread.get()) != operation.process_id)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict,
                "The stopped entry-point thread belongs to a different process than the runtime patch target",
                "Retry with the debugger session bound to the launched executable."));
        if (SuspendThread(thread.get()) == static_cast<DWORD>(-1)) {
            const DWORD error = GetLastError();
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Unable to hold the executable entry-point thread during runtime patch setup (Win32 error " +
                    std::to_string(error) + ")",
                "Verify the debugger has permission to suspend and resume the launched process thread."));
        }
        operation.suspended_entrypoint_thread = thread.get();
        static_cast<void>(thread.release());
        return {};
#endif
    }

    /// Resolves the requested export RVA and starts the patch initializer in a remote thread.
    /// @return Success once scheduled; missing exports or address overflow complete the load as structured failures.
    [[nodiscard]] core::Result<void> start_runtime_initializer() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (!runtime_library_load_)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "Runtime library operation state is missing"));
        auto& operation = *runtime_library_load_;
        const auto initializer_rva =
            detail::resolve_library_export_rva(operation.library_path, operation.initializer_symbol);
        if (!initializer_rva) {
            finish_runtime_library(detail::library_failure(
                core::RuntimeLibraryLoadErrorCode::initializer_missing,
                "Runtime library does not export the requested initializer '" + operation.initializer_symbol + "'",
                "Export ReCodePatchInitialize or specify an existing C ABI initializer symbol."));
            return {};
        }
        if (operation.module_base > (std::numeric_limits<std::uint64_t>::max)() - *initializer_rva) {
            finish_runtime_library(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::initializer_missing,
                                        "The initializer address overflows the target module address range",
                                        "Rebuild the runtime library with a valid x64 export table."));
            return {};
        }
        operation.stage = RuntimeLibraryStage::initializing;
        return start_runtime_remote_thread(static_cast<std::uintptr_t>(operation.module_base + *initializer_rva),
                                           nullptr);
#endif
    }

    /// Starts a remote function call on a helper thread while DbgEng owns engine calls and stop-event processing.
    /// Expected start and wait state are armed first so callback matching cannot race the helper's create event.
    /// @param start Target-process function address using the supported x64 thread-start ABI.
    /// @param parameter Optional target-process argument; for `LoadLibraryW` it points to the remote path allocation.
    /// @return Success after helper scheduling, or a setup diagnostic; later thread failure is deferred to a safe stop.
    [[nodiscard]] core::Result<void> start_runtime_remote_thread(std::uintptr_t start, void* parameter) {
#ifndef _WIN32
        static_cast<void>(start);
        static_cast<void>(parameter);
        return std::unexpected(detail::unsupported_platform());
#else
        auto& operation = *runtime_library_load_;
        HANDLE creator_process{};
        if (!DuplicateHandle(GetCurrentProcess(), operation.process, GetCurrentProcess(), &creator_process, 0, FALSE,
                             DUPLICATE_SAME_ACCESS)) {
            const DWORD error = GetLastError();
            finish_runtime_library(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::access_denied,
                                        "Unable to retain the target process for remote thread creation (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Verify that the debugger can duplicate target process handles and retry."));
            return {};
        }
        auto creation = std::make_shared<RemoteThreadCreationResult>();
        operation.expected_thread_start = start;
        const HRESULT status = control_.get()->SetExecutionStatus(DEBUG_STATUS_GO);
        if (FAILED(status)) {
            static_cast<void>(CloseHandle(creator_process));
            finish_runtime_library(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                        "DbgEng could not resume the target for runtime library loading",
                                        "Retry after the target has returned to a stopped debugger state."));
            return {};
        }
        waiting_for_event_ = true;
        state_.store(model::SessionState::running, std::memory_order_release);
        operation.remote_thread_creation = creation;
        try {
            std::thread creator([creation, creator_process, start, parameter] {
                DWORD thread_id{};
                HANDLE thread =
                    CreateRemoteThread(creator_process, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(start),
                                       parameter, 0, &thread_id);
                const DWORD error = thread == nullptr ? GetLastError() : ERROR_SUCCESS;
                bool request_debugger_stop = false;
                {
                    const std::scoped_lock lock{creation->mutex};
                    if (creation->abandoned) {
                        if (thread != nullptr)
                            static_cast<void>(CloseHandle(thread));
                    } else {
                        creation->thread = thread;
                        creation->thread_id = thread_id;
                        creation->error = error;
                        request_debugger_stop = thread == nullptr;
                    }
                    creation->completed = true;
                }
                // Wake the engine when failure produced no thread-create event for WaitForEvent to consume.
                if (request_debugger_stop)
                    static_cast<void>(DebugBreakProcess(creator_process));
                static_cast<void>(CloseHandle(creator_process));
                creation->condition.notify_all();
            });
            creator.detach();
        } catch (...) {
            static_cast<void>(CloseHandle(creator_process));
            operation.remote_thread_creation.reset();
            defer_runtime_library_failure_until_stop(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                        "Unable to start the remote thread creation helper",
                                        "Retry the library load after restarting the debugger session."));
            return {};
        }
        arm_deadline();
        return {};
#endif
    }

    /// Stores engine-thread work with the completion path used if shutdown rejects it before execution.
    struct QueuedCommand {
        /// Work item run by the engine thread while the session accepts commands.
        Command execute;
        /// Work item that resolves the caller promise with a shutdown error if execution never starts.
        Command reject;
    };

    /// Stores one caller completion while DbgEng blocks waiting for the next translated stop.
    /// Only the engine thread consumes or clears a pending wait, preventing competing execution completions.
    struct PendingWait {
        /// Read-only runtime cancellation state checked before a stop result is published.
        api::CancellationQuery cancellation;
        /// Callback that turns a stop reason into the requested value and fulfills its promise.
        std::function<void(const model::StopReason&)> complete;
        /// Callback that fulfills the promise with an error when waiting cannot produce a normal stop.
        std::function<void(core::Error)> fail;
    };

    /// Builds stop/failure callbacks that adapt one typed promise to the common pending-wait representation.
    /// @tparam Value Result type ultimately delivered to the caller's promise.
    /// @tparam Finish Callable that converts a stop reason into `core::Result<Value>`.
    /// @param promise Shared result channel owned by the returned callbacks.
    /// @param cancellation Read-only runtime cancellation state checked as the stop is processed.
    /// @param finish Operation-specific projection from a generic stop reason to the requested result.
    /// @param context Captured trace context restored when the engine later resolves the wait.
    /// @return Move-ready callbacks that complete or fail the same promise exactly once.
    template <class Value, class Finish>
    [[nodiscard]] PendingWait make_pending_wait(std::shared_ptr<std::promise<core::Result<Value>>> promise,
                                                api::CancellationQuery cancellation, Finish finish,
                                                telemetry::ContextSnapshot context) {
        return PendingWait{
            cancellation,
            [promise, cancellation, finish = std::move(finish), context](const model::StopReason& reason) mutable {
                telemetry::ContextScope active_context{context};
                telemetry::Span span{"debugger.stop_completion", context.operation_id(), telemetry::SpanKind::internal,
                                     "debugger"};
                span.attribute("recode.debugger.stop_kind", static_cast<std::int64_t>(reason.kind));
                if (cancellation.stop_requested()) {
                    promise->set_value(std::unexpected(
                        core::Error::make(core::DiagnosticCode::cancelled, "Debugger operation was cancelled")));
                    span.result("cancelled");
                    return;
                }
                try {
                    auto result = finish(reason);
                    if (result)
                        span.result("ok");
                    else
                        span.fail("Debugger stop completion failed");
                    promise->set_value(std::move(result));
                } catch (...) {
                    span.fail("Debugger stop completion raised an exception");
                    promise->set_exception(std::current_exception());
                }
            },
            [promise, context](core::Error error) mutable {
                telemetry::ContextScope active_context{context};
                telemetry::Span span{"debugger.stop_failure", context.operation_id(), telemetry::SpanKind::internal,
                                     "debugger"};
                span.fail("Debugger wait ended with an error");
                promise->set_value(std::unexpected(std::move(error)));
            }};
    }

    /// Queues an execution command and blocks the runtime caller until a translated stop event arrives.
    /// @tparam Value Value produced after the target stops.
    /// @tparam Begin Callable that starts the operation on the engine thread and returns a structured result.
    /// @tparam Finish Callable that maps the observed stop reason to `Value`.
    /// @param begin Operation-specific DbgEng start action; never runs on the caller thread.
    /// @param finish Result conversion executed after `WaitForEvent` returns.
    /// @param context Read-only cancellation query and logical identity propagated through the wait.
    /// @return Result fulfilled at stop, cancellation, timeout, shutdown, or start failure.
    template <class Value, class Begin, class Finish>
    [[nodiscard]] core::Result<Value> enqueue_wait(Begin begin, Finish finish, api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto cancellation = std::move(context.cancellation);
        auto promise = std::make_shared<std::promise<core::Result<Value>>>();
        auto future = promise->get_future();
        Command command = [this, begin = std::move(begin), finish = std::move(finish), promise, cancellation,
                           context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.command", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (cancellation.stop_requested()) {
                span.result("cancelled");
                promise->set_value(std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                                     "Debugger operation was cancelled before start")));
                return;
            }
            if (pending_) {
                span.result("rejected");
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Another debugger execution operation is already waiting")));
                return;
            }
            auto started = begin();
            if (!started) {
                span.fail("DbgEng rejected the command start");
                promise->set_value(std::unexpected(started.error()));
                return;
            }
            pending_ = make_pending_wait<Value>(promise, cancellation, std::move(finish), context_snapshot);
            arm_deadline();
            span.result("waiting_for_stop");
        };
        enqueue(std::move(command), promise, context_snapshot);
        return future.get();
    }

    /// Reserves the single active execution slot before queueing work behind DbgEng's blocking event wait.
    /// @tparam Value Value produced after the target stops.
    /// @tparam Begin Callable that starts the operation on the engine thread and returns a structured result.
    /// @tparam Finish Callable that maps the observed stop reason to `Value`.
    /// @param begin Operation-specific DbgEng start action; never runs on the caller thread.
    /// @param finish Result conversion executed after `WaitForEvent` returns.
    /// @param context Read-only cancellation query and logical identity propagated through the wait.
    /// @return Result fulfilled at stop or a conflict when another execution wait already owns the slot.
    /// @post The admission slot is released for success, error, or exception so subsequent steps can proceed.
    template <class Value, class Begin, class Finish>
    [[nodiscard]] core::Result<Value> enqueue_execution_wait(Begin begin, Finish finish,
                                                             api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        telemetry::Span span{"debugger.execution.admission", current_operation_id, telemetry::SpanKind::internal,
                             "debugger"};
        bool expected = false;
        // DbgEng's engine thread may be blocked in WaitForEvent, so a queued duplicate cannot reach the older
        // `pending_` check until the first run ends; reject it on the caller thread before it enters that queue.
        if (!execution_wait_admitted_.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
            span.result("rejected_duplicate");
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::conflict, "Another debugger execution operation is already waiting"));
        }

        try {
            auto result = enqueue_wait<Value>(std::move(begin), std::move(finish), std::move(context));
            // Keep the slot held until the stop result has been observed, then make the next run/step admissible.
            execution_wait_admitted_.store(false, std::memory_order_release);
            span.result(result ? "completed" : "failed");
            return result;
        } catch (...) {
            // Allocation or promise setup may throw before a result exists; never strand the execution admission slot.
            execution_wait_admitted_.store(false, std::memory_order_release);
            span.fail("Debugger execution wait threw before returning a result");
            throw;
        }
    }

    /// Queues a pause request and attaches it to an existing DbgEng wait when the target is already running.
    /// @param context Read-only cancellation query and logical identity for this pause operation.
    /// @return Resulting stop reason, including an immediate pause result for an already-stopped target.
    [[nodiscard]] core::Result<model::StopReason> enqueue_pause(api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto cancellation = std::move(context.cancellation);
        auto promise = std::make_shared<std::promise<core::Result<model::StopReason>>>();
        auto future = promise->get_future();
        Command command = [this, promise, cancellation, context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.pause", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (cancellation.stop_requested()) {
                span.result("cancelled");
                promise->set_value(std::unexpected(
                    core::Error::make(core::DiagnosticCode::cancelled, "Debugger pause was cancelled before start")));
                return;
            }
            if (pending_) {
                if (state() != model::SessionState::running || !waiting_for_event_) {
                    span.result("rejected");
                    promise->set_value(std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict, "Debugger pause conflicts with another pending operation")));
                    return;
                }
#ifdef _WIN32
                // Microsoft documents SetInterrupt as the cross-thread
                // interrupt used to return a blocked WaitForEvent. All other
                // DbgEng calls remain owned by the engine thread.
                pause_requested_ = true;
                request_interrupt();
#else
                pause_requested_ = true;
#endif
                pause_pending_ = make_pending_wait<model::StopReason>(
                    promise, cancellation,
                    [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
                    context_snapshot);
                arm_deadline();
                span.result("waiting_for_stop");
                return;
            }
            if (state() == model::SessionState::stopped) {
                span.result("ok");
                promise->set_value(core::Result<model::StopReason>{model::StopReason{
                    model::StopReasonKind::pause, {}, {}, current_thread_id_, {}, "Target was already stopped"}});
                return;
            }
            auto started = begin_execution(detail::execution_break, model::StopReasonKind::pause);
            if (!started) {
                span.fail("DbgEng rejected the pause request");
                promise->set_value(std::unexpected(started.error()));
                return;
            }
            pending_ = make_pending_wait<model::StopReason>(
                promise, cancellation,
                [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
                context_snapshot);
            arm_deadline();
            span.result("waiting_for_stop");
        };
        enqueue(std::move(command), promise, context_snapshot);
        return future.get();
    }

    /// Runs a small query through the engine queue and blocks the caller until its task resolves.
    /// @tparam Value Result value returned by the callable.
    /// @tparam Callable Engine-thread operation returning `core::Result<Value>`.
    /// @param callable Operation to move into the queue; it must not call DbgEng from the caller thread.
    /// @return Callable result or queue/cancellation failure. This wrapper is synchronous by contract.
    template <class Value, class Callable> [[nodiscard]] core::Result<Value> invoke_sync(Callable callable) const {
        auto* self = const_cast<WinDbgEngSession*>(this);
        api::OperationContext context;
        return self->enqueue_immediate<Value>(std::move(callable), std::move(context));
    }

    /// Queues an engine-thread query and blocks the runtime caller until the command is resolved.
    /// @tparam Value Result value produced by the operation.
    /// @tparam Callable Engine-thread operation returning `core::Result<Value>`.
    /// @param callable Work item moved into the queue and invoked after cancellation checks.
    /// @param context Read-only cancellation and telemetry context associated with the caller.
    /// @return Operation result after it runs or is rejected/cancelled.
    template <class Value, class Callable>
    [[nodiscard]] core::Result<Value> enqueue_immediate(Callable callable, api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto cancellation = std::move(context.cancellation);
        auto promise = std::make_shared<std::promise<core::Result<Value>>>();
        auto future = promise->get_future();
        Command command = [callable = std::move(callable), promise, cancellation, context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.query", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (cancellation.stop_requested()) {
                span.result("cancelled");
                promise->set_value(std::unexpected(
                    core::Error::make(core::DiagnosticCode::cancelled, "Debugger query was cancelled before start")));
                return;
            }
            try {
                auto result = callable();
                if (result)
                    span.result("ok");
                else
                    span.fail("Debugger query returned an error");
                promise->set_value(std::move(result));
            } catch (...) {
                span.fail("Debugger query raised an exception");
                promise->set_exception(std::current_exception());
            }
        };
        enqueue(std::move(command), promise, context_snapshot);
        return future.get();
    }

    /// Places work on the serialized engine queue and installs a shutdown rejection that cannot strand its promise.
    /// @tparam ResultType Exact type stored in the caller's promise, normally `core::Result<T>`.
    /// @param command Engine-thread action to append after checking the session is still accepting commands.
    /// @param promise Caller completion channel resolved immediately if shutdown has already begun.
    /// @param context Captured telemetry context attached to the queued rejection path.
    template <class ResultType>
    void enqueue(Command command, const std::shared_ptr<std::promise<ResultType>>& promise,
                 telemetry::ContextSnapshot context = telemetry::capture_context()) {
        {
            std::scoped_lock lock(queue_mutex_);
            if (stopping_.load(std::memory_order_acquire)) {
                promise->set_value(std::unexpected(
                    core::Error::make(core::DiagnosticCode::project_closed, "Debugger session is shutting down")));
                return;
            }
            commands_.push_back(
                QueuedCommand{std::move(command), [promise, context] {
                                  telemetry::ContextScope active_context{context};
                                  telemetry::Span span{"debugger.command.rejected", context.operation_id(),
                                                       telemetry::SpanKind::internal, "debugger"};
                                  span.result("rejected");
                                  span.attribute("recode.result.reason", "session_shutting_down");
                                  promise->set_value(std::unexpected(core::Error::make(
                                      core::DiagnosticCode::project_closed, "Debugger session is shutting down")));
                              }});
        }
        queue_condition_.notify_one();
    }

    /// Completes active execution and pause waiters before native interfaces and callback state are released.
    /// Shutdown uses the same cancelled result category as an explicitly cancelled wait.
    void cancel_pending_waits() noexcept {
        clear_deadline();
        const model::StopReason shutdown_reason{model::StopReasonKind::unknown,     {}, {}, {}, {},
                                                "Debugger session is shutting down"};
        if (pending_) {
            auto pending = std::move(*pending_);
            pending_.reset();
            pending.fail(core::Error::make(core::DiagnosticCode::cancelled, shutdown_reason.description));
        }
        if (pause_pending_) {
            auto pause = std::move(*pause_pending_);
            pause_pending_.reset();
            pause.fail(core::Error::make(core::DiagnosticCode::cancelled, shutdown_reason.description));
        }
    }

    /// Atomically removes queued commands during shutdown and invokes each command's rejection completion outside the
    /// queue lock.
    void reject_queued_commands() noexcept {
        std::deque<QueuedCommand> queued;
        {
            std::scoped_lock lock(queue_mutex_);
            queued.swap(commands_);
        }
        for (auto& command : queued)
            command.reject();
    }

    /// Starts one operation deadline for a blocking wait; repeated stage updates preserve the original deadline.
    void arm_deadline() noexcept {
#ifdef _WIN32
        if (options_.operation_timeout.count() <= 0)
            return;
        std::scoped_lock lock(interrupt_mutex_);
        if (!deadline_)
            deadline_ = std::chrono::steady_clock::now() + options_.operation_timeout;
        interrupt_condition_.notify_one();
#endif
    }

    /// Removes the current wait deadline and clears its timeout latch after a stop or terminal transition.
    void clear_deadline() noexcept {
#ifdef _WIN32
        std::scoped_lock lock(interrupt_mutex_);
        deadline_.reset();
        timeout_requested_ = false;
        interrupt_condition_.notify_one();
#endif
    }

    /// Fails every active wait task with one timeout diagnostic and clears pause state after the DbgEng wait is
    /// interrupted.
    void fail_pending_timeout() noexcept {
        clear_deadline();
        const auto error = core::Error::make(
            core::DiagnosticCode::timeout, "Debugger execution operation exceeded its configured timeout",
            "Inspect the target state and retry with a larger operation timeout if appropriate.");
        if (pending_) {
            auto pending = std::move(*pending_);
            pending_.reset();
            pending.fail(error);
        }
        if (pause_pending_) {
            auto pause = std::move(*pause_pending_);
            pause_pending_.reset();
            pause.fail(error);
        }
        pause_requested_ = false;
    }

    /// Initializes native interfaces and serially owns DbgEng calls, event pumping, and queued commands for the session
    /// lifetime.
    /// @param stop Stop token requested by the session destructor; the interrupt worker releases any blocking native
    /// wait.
    /// @param ready Startup promise fulfilled once initialization succeeds or its failure is known.
    void engine_loop(std::stop_token stop, std::promise<core::Result<void>> ready) {
        try {
#ifdef _WIN32
            const auto initialized = initialize_native();
#else
            const auto initialized = core::Result<void>{std::unexpected(detail::unsupported_platform())};
#endif
            if (!initialized) {
#ifdef _WIN32
                shutdown_native();
#endif
                ready.set_value(initialized);
                return;
            }
            ready.set_value(initialized);
            while (!stop.stop_requested() && !stopping_.load(std::memory_order_acquire)) {
                QueuedCommand queued_command;
                bool has_command = false;
                {
                    std::unique_lock lock(queue_mutex_);
                    if (commands_.empty() && !waiting_for_event_)
                        queue_condition_.wait_for(lock, std::chrono::milliseconds(50), [&] {
                            return stop.stop_requested() || stopping_.load(std::memory_order_acquire) ||
                                   !commands_.empty() || waiting_for_event_;
                        });
                    if (!commands_.empty()) {
                        queued_command = std::move(commands_.front());
                        commands_.pop_front();
                        has_command = true;
                    }
                }
                if (has_command && queued_command.execute)
                    queued_command.execute();
#ifdef _WIN32
                if (waiting_for_event_) {
                    bool commands_pending;
                    {
                        std::scoped_lock lock(queue_mutex_);
                        commands_pending = !commands_.empty();
                    }
                    if (!commands_pending)
                        pump_event();
                }
#endif
            }
            cancel_pending_waits();
            reject_queued_commands();
#ifdef _WIN32
            shutdown_native();
#endif
        } catch (const std::exception& error) {
#ifdef _WIN32
            shutdown_native();
#endif
            cancel_pending_waits();
            reject_queued_commands();
            try {
                ready.set_value(std::unexpected(detail::native_error("engine initialization", error.what())));
            } catch (...) {
            }
            state_.store(model::SessionState::failed, std::memory_order_release);
        } catch (...) {
#ifdef _WIN32
            shutdown_native();
#endif
            cancel_pending_waits();
            reject_queued_commands();
            try {
                ready.set_value(std::unexpected(detail::native_error("engine initialization", "unknown exception")));
            } catch (...) {
            }
            state_.store(model::SessionState::failed, std::memory_order_release);
        }
    }

    /// Validates and starts a child process, arranging private stdin/stdout/stderr handles before asking DbgEng to
    /// create it.
    /// @param request Portable launch settings; strings are converted and validated before the native call.
    /// @return Success after process creation and output readers are scheduled, or an argument/resource/DbgEng error.
    [[nodiscard]] core::Result<void> begin_launch(const model::LaunchRequest& request) {
#ifndef _WIN32
        static_cast<void>(request);
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() != model::SessionState::created && state() != model::SessionState::detached)
            return std::unexpected(detail::invalid_state(state(), "launch"));
        if (request.program.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Debugger launch requires a program path"));
        state_.store(model::SessionState::launching, std::memory_order_release);
        detail::NativePtr<IDebugClient5> wide_client;
        const HRESULT query_result =
            client_.get()->QueryInterface(__uuidof(IDebugClient5), reinterpret_cast<void**>(wide_client.put()));
        if (FAILED(query_result)) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(detail::hresult_error("IDebugClient5::QueryInterface", query_result));
        }
        std::wstring command_line = quote_command_line(request.program.native());
        for (const auto& argument : request.arguments) {
            auto wide_argument = detail::utf8_to_wide(argument, "argument");
            if (!wide_argument) {
                state_.store(model::SessionState::failed, std::memory_order_release);
                return std::unexpected(wide_argument.error());
            }
            command_line.push_back(L' ');
            command_line += quote_command_line(*wide_argument);
        }
        std::optional<std::wstring> environment;
        if (!request.inherit_environment || !request.environment.empty()) {
            auto block = make_environment_block(request);
            if (!block) {
                state_.store(model::SessionState::failed, std::memory_order_release);
                return std::unexpected(block.error());
            }
            environment = std::move(*block);
        }
        auto stdout_pipe_result = detail::create_process_output_pipe("stdout");
        if (!stdout_pipe_result) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(stdout_pipe_result.error());
        }
        auto stderr_pipe_result = detail::create_process_output_pipe("stderr");
        if (!stderr_pipe_result) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(stderr_pipe_result.error());
        }
        auto stdout_pipe = std::move(*stdout_pipe_result);
        auto stderr_pipe = std::move(*stderr_pipe_result);
        SECURITY_ATTRIBUTES null_input_security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        detail::ScopedHandle null_input{CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                                    &null_input_security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                                    nullptr)};
        if (!null_input) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(detail::native_error("CreateFileW for debuggee standard input",
                                                        "Win32 error " + std::to_string(GetLastError())));
        }
        DEBUG_CREATE_PROCESS_OPTIONS create_options{};
        create_options.CreateFlags = DEBUG_PROCESS;
        create_options.EngCreateFlags = DEBUG_ECREATE_PROCESS_INHERIT_HANDLES;
        const auto working_directory =
            request.working_directory.empty() ? std::wstring{} : request.working_directory.native();
        launch_program_path_ = request.program;
        launch_entrypoint_pending_ = true;
        HRESULT result{};
        {
            detail::ScopedStandardHandleRedirect child_handles{null_input.get(), stdout_pipe.writer.get(),
                                                               stderr_pipe.writer.get()};
            if (!child_handles) {
                state_.store(model::SessionState::failed, std::memory_order_release);
                return std::unexpected(detail::native_error("redirect debuggee standard streams",
                                                            "Win32 error " + std::to_string(child_handles.error())));
            }
            result =
                wide_client.get()->CreateProcess2Wide(0, command_line.data(), &create_options, sizeof(create_options),
                                                      working_directory.empty() ? nullptr : working_directory.c_str(),
                                                      environment ? environment->c_str() : nullptr);
        }
        if (FAILED(result)) {
            restore_code_level_after_step();
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(detail::hresult_error("IDebugClient::CreateProcess", result));
        }
        // Release the debugger's copies so the readers see EOF as soon as the target closes each stream.
        stdout_pipe.writer.reset();
        stderr_pipe.writer.reset();
        const auto output_context = telemetry::capture_context();
        const auto stdout_reader = detail::start_process_output_reader(
            std::move(stdout_pipe.reader), event_delivery_, model::OutputStream::stdout_stream, output_context);
        if (!stdout_reader) {
            static_cast<void>(client_.get()->TerminateProcesses());
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(stdout_reader.error());
        }
        const auto stderr_reader = detail::start_process_output_reader(
            std::move(stderr_pipe.reader), event_delivery_, model::OutputStream::stderr_stream, output_context);
        if (!stderr_reader) {
            static_cast<void>(client_.get()->TerminateProcesses());
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(stderr_reader.error());
        }
        telemetry::log(telemetry::Severity::info, "debugger", "Redirected debuggee stdout and stderr",
                       std::array{telemetry::Field{"recode.debugger.output_capture", std::string{"enabled"}}});
        waiting_for_event_ = true;
        return {};
#endif
    }

    /// Attaches to one numeric local PID and leaves initial target-state discovery to `WaitForEvent`.
    /// @param request Portable process locator; this backend rejects opaque or empty identities.
    /// @return Success after DbgEng accepts attach and event pumping is armed, or an identity/native error.
    [[nodiscard]] core::Result<void> begin_attach(const model::AttachRequest& request) {
#ifndef _WIN32
        static_cast<void>(request);
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() != model::SessionState::created && state() != model::SessionState::detached)
            return std::unexpected(detail::invalid_state(state(), "attach"));
        if (request.process.value.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Debugger attach requires a non-zero process identity"));
        ULONG native_process_id{};
        const auto [end, error] =
            std::from_chars(request.process.value.data(), request.process.value.data() + request.process.value.size(),
                            native_process_id);
        if (error != std::errc{} || end != request.process.value.data() + request.process.value.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported, "WinDbgEng attach requires a numeric local process identity",
                "Use a remote-capable debugger backend for opaque target locators."));
        state_.store(model::SessionState::attaching, std::memory_order_release);
        const HRESULT result = client_.get()->AttachProcess(0, native_process_id, DEBUG_ATTACH_DEFAULT);
        if (FAILED(result)) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            return std::unexpected(detail::hresult_error("IDebugClient::AttachProcess", result));
        }
        waiting_for_event_ = true;
        return {};
#endif
    }

    /// Sets the requested native execution status and records the expected stop classification for the next wait.
    /// @param status DbgEng status such as GO, BREAK, step-into, or step-over.
    /// @param expected Portable stop category to use only when callbacks do not provide a more specific cause.
    /// @return Success after status is accepted, or a lifecycle/platform/DbgEng error.
    [[nodiscard]] core::Result<void> begin_execution(std::uint32_t status, model::StopReasonKind expected) {
#ifndef _WIN32
        static_cast<void>(status);
        static_cast<void>(expected);
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() != model::SessionState::stopped)
            return std::unexpected(detail::invalid_state(state(), "execute"));
        if (status == DEBUG_STATUS_GO && !runtime_library_load_)
            launch_entrypoint_pending_ = false;
        expected_stop_kind_ = expected;
        const HRESULT result = control_.get()->SetExecutionStatus(status);
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugControl::SetExecutionStatus", result));
        {
            std::scoped_lock lock(interrupt_mutex_);
            // Publish a new wait generation before exposing `running`, so a racing pause can target this wait even
            // when its first SetInterrupt arrives just before WaitForEvent begins.
            active_execution_wait_id_ = ++next_execution_wait_id_;
            if (active_execution_wait_id_ == 0U)
                active_execution_wait_id_ = ++next_execution_wait_id_;
        }
        state_.store(model::SessionState::running, std::memory_order_release);
        waiting_for_event_ = true;
        return {};
#endif
    }

    /// Uses the second stack frame's instruction address as a one-shot return breakpoint for generic step-out behavior.
    /// @return Success after the breakpoint and execution wait are armed, or an error when no caller frame exists.
    [[nodiscard]] core::Result<void> begin_step_out() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() != model::SessionState::stopped)
            return std::unexpected(detail::invalid_state(state(), "step out"));
        const auto frames = stack_trace_native(std::nullopt, 2);
        if (!frames || frames->size() < 2)
            return std::unexpected(frames ? core::Error::make(core::DiagnosticCode::unsupported,
                                                              "The current stack has no caller frame for step out")
                                          : frames.error());
        auto breakpoint = add_breakpoint_native(frames->at(1).instruction, model::BreakpointKind::temporary, true);
        if (!breakpoint)
            return std::unexpected(breakpoint.error());
        temporary_step_out_breakpoint_ = breakpoint->id;
        return begin_execution(DEBUG_STATUS_GO, model::StopReasonKind::step_complete);
#endif
    }

    /// Detaches all processes owned by the DbgEng client and resolves any loader task as abandoned.
    /// @return Success after native detach, or a lifecycle/DbgEng error; target state may already have changed if
    /// DbgEng failed late.
    [[nodiscard]] core::Result<void> detach_native() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() == model::SessionState::created || state() == model::SessionState::detached)
            return std::unexpected(detail::invalid_state(state(), "detach"));
        if (runtime_library_load_ && runtime_library_load_->entrypoint_breakpoint_id)
            static_cast<void>(remove_breakpoint_native(*runtime_library_load_->entrypoint_breakpoint_id));
        const HRESULT result = client_.get()->DetachProcesses();
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::DetachProcesses", result));
        waiting_for_event_ = false;
        state_.store(model::SessionState::detached, std::memory_order_release);
        if (runtime_library_load_)
            finish_runtime_library(
                detail::library_failure(
                    core::RuntimeLibraryLoadErrorCode::debugger_detached,
                    "The debugger detached while runtime library loading was in progress",
                    "The target was resumed; the in-flight loader thread may finish loading the library."),
                false);
        return {};
#endif
    }

    /// Terminates all processes owned by the client and fails any in-flight runtime-library request.
    /// @return Success after DbgEng accepts termination, or a lifecycle/native error.
    [[nodiscard]] core::Result<void> terminate_native() {
#ifndef _WIN32
        return std::unexpected(detail::unsupported_platform());
#else
        if (state() == model::SessionState::created || state() == model::SessionState::detached ||
            state() == model::SessionState::exited)
            return std::unexpected(detail::invalid_state(state(), "terminate"));
        state_.store(model::SessionState::exiting, std::memory_order_release);
        const HRESULT result = client_.get()->TerminateProcesses();
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::TerminateProcesses", result));
        waiting_for_event_ = false;
        state_.store(model::SessionState::exited, std::memory_order_release);
        if (runtime_library_load_)
            finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::process_terminated,
                                                           "The target was terminated during runtime library loading",
                                                           "Launch or attach to a live process and retry."));
        return {};
#endif
    }

#ifdef _WIN32
    /// Initializes COM and all DbgEng interfaces, configures symbol behavior, and registers session-owned callbacks.
    /// @return Success when every required interface and callback is ready, or the first native initialization failure.
    [[nodiscard]] core::Result<void> initialize_native() {
        const HRESULT com_result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        com_initialized_ = SUCCEEDED(com_result);
        HRESULT result = DebugCreate(__uuidof(IDebugClient), reinterpret_cast<void**>(client_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("DebugCreate", result));
        result = client_.get()->QueryInterface(__uuidof(IDebugControl2), reinterpret_cast<void**>(control_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugControl2)", result));
        result = client_.get()->QueryInterface(__uuidof(IDebugRegisters), reinterpret_cast<void**>(registers_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugRegisters)", result));
        result =
            client_.get()->QueryInterface(__uuidof(IDebugDataSpaces2), reinterpret_cast<void**>(data_spaces_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugDataSpaces2)", result));
        result = client_.get()->QueryInterface(__uuidof(IDebugSymbols3), reinterpret_cast<void**>(symbols_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugSymbols3)", result));
        pdb_symbols_.bind(symbols_.get(), process_space_);
        ULONG symbol_options{};
        result = symbols_.get()->GetSymbolOptions(&symbol_options);
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugSymbols3::GetSymbolOptions", result));
        result = symbols_.get()->SetSymbolOptions(symbol_options | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugSymbols3::SetSymbolOptions", result));
        result = client_.get()->QueryInterface(__uuidof(IDebugSystemObjects),
                                               reinterpret_cast<void**>(system_objects_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugSystemObjects)", result));
        result = client_.get()->QueryInterface(__uuidof(IDebugSystemObjects2),
                                               reinterpret_cast<void**>(system_objects2_.put()));
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::QueryInterface(IDebugSystemObjects2)", result));
        result = control_.get()->AddEngineOptions(DEBUG_ENGOPT_INITIAL_BREAK);
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugControl::AddEngineOptions", result));
        event_callbacks_ = std::make_unique<EventCallbacks>(this);
        output_callbacks_ = std::make_unique<OutputCallbacks>();
        result = client_.get()->SetEventCallbacks(event_callbacks_.get());
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::SetEventCallbacks", result));
        result = client_.get()->SetOutputCallbacks(output_callbacks_.get());
        if (FAILED(result))
            return std::unexpected(detail::hresult_error("IDebugClient::SetOutputCallbacks", result));
        state_.store(model::SessionState::created, std::memory_order_release);
        return {};
    }

    /// Records the currently active wait generation and wakes its helper; it performs no DbgEng call itself.
    void request_interrupt() noexcept {
        {
            std::scoped_lock lock(interrupt_mutex_);
            interrupt_requested_ = true;
            interrupt_requested_wait_id_ = active_execution_wait_id_;
        }
        interrupt_condition_.notify_one();
    }

    /// Waits for pause, timeout, or shutdown and retries `SetInterrupt` only while the targeted wait generation is
    /// active. This closes the race where a one-shot interrupt arrives just before DbgEng enters `WaitForEvent`.
    /// @param stop Stop token used to end the helper after the engine thread has joined.
    void interrupt_loop(std::stop_token stop) noexcept {
        std::unique_lock lock(interrupt_mutex_);
        while (!stop.stop_requested()) {
            bool timed_out = false;
            if (deadline_) {
                if (std::chrono::steady_clock::now() >= *deadline_) {
                    deadline_.reset();
                    timeout_requested_.store(true, std::memory_order_release);
                    timed_out = true;
                } else {
                    interrupt_condition_.wait_until(lock, *deadline_, [&] {
                        return stop.stop_requested() || interrupt_requested_ ||
                               stopping_.load(std::memory_order_acquire);
                    });
                }
            } else {
                interrupt_condition_.wait(lock, [&] {
                    return stop.stop_requested() || interrupt_requested_ || stopping_.load(std::memory_order_acquire) ||
                           deadline_.has_value();
                });
            }
            if (stop.stop_requested())
                break;
            if (stopping_.load(std::memory_order_acquire) && !interrupt_requested_ && !timed_out)
                interrupt_condition_.wait_for(lock, std::chrono::milliseconds(10), [&] {
                    return stop.stop_requested() || interrupt_requested_ || deadline_.has_value();
                });
            if (stop.stop_requested())
                break;
            const bool should_interrupt =
                interrupt_requested_ || timed_out || stopping_.load(std::memory_order_acquire);
            // Timeout and shutdown apply to the current wait. Ordinary queued interrupts keep the generation captured
            // by request_interrupt(), so a late request cannot spill into the next execution operation.
            const auto wait_id = timed_out || stopping_.load(std::memory_order_acquire)
                                     ? active_execution_wait_id_
                                     : interrupt_requested_ ? interrupt_requested_wait_id_ : active_execution_wait_id_;
            interrupt_requested_ = false;
            interrupt_requested_wait_id_ = 0U;
            if (!should_interrupt)
                continue;

            // DbgEng may accept an interrupt just before entering WaitForEvent and then block in that call anyway.
            // Repeat at a short cadence while the same engine-thread wait remains active; the generation check avoids
            // interrupting a later request after the original stop has been delivered.
            for (;;) {
                if (wait_id == 0U && active_execution_wait_id_ != 0U &&
                    !stopping_.load(std::memory_order_acquire))
                    break;
                if (wait_id != 0U && active_execution_wait_id_ != wait_id)
                    break;
                lock.unlock();
                if (control_) {
                    const HRESULT result = control_.get()->SetInterrupt(DEBUG_INTERRUPT_ACTIVE);
                    static_cast<void>(result);
                }
                lock.lock();
                if (wait_id == 0U || active_execution_wait_id_ != wait_id || stop.stop_requested())
                    break;
                interrupt_condition_.wait_for(lock, std::chrono::milliseconds(10), [&] {
                    return stop.stop_requested() || active_execution_wait_id_ != wait_id;
                });
                if (stop.stop_requested() || active_execution_wait_id_ != wait_id)
                    break;
            }
            // Coalesce repeated pause/timeout notifications for the same wait without consuming a newer generation's
            // interrupt request that may have arrived while the native call was in flight.
            if (interrupt_requested_ && interrupt_requested_wait_id_ == wait_id) {
                interrupt_requested_ = false;
                interrupt_requested_wait_id_ = 0U;
            }
        }
    }

    /// Ends owned targets when needed, unregisters callbacks, releases interfaces in dependency order, and balances COM
    /// initialization. Callback owners outlive client release because DbgEng may retain a reference while unwinding its
    /// final event.
    void shutdown_native() noexcept {
        if (client_) {
            const auto current = state();
            if (current != model::SessionState::created && current != model::SessionState::detached &&
                current != model::SessionState::exited && current != model::SessionState::failed) {
                static_cast<void>(client_.get()->TerminateProcesses());
                // EndSession releases DbgEng's process/event ownership after
                // an interrupted WaitForEvent. Without this final handshake,
                // a later session in the same test process can inherit a
                // stale engine event stream and miss its initial stop.
                static_cast<void>(client_.get()->EndSession(DEBUG_END_ACTIVE_TERMINATE));
            }
            static_cast<void>(client_.get()->SetEventCallbacks(nullptr));
            static_cast<void>(client_.get()->SetOutputCallbacks(nullptr));
        }
        system_objects_.reset();
        system_objects2_.reset();
        pdb_symbols_.bind(nullptr, process_space_);
        symbols_.reset();
        data_spaces_.reset();
        registers_.reset();
        control_.reset();
        // SetEventCallbacks can fail while DbgEng is unwinding a target. Keep
        // callback objects alive until the client itself releases any retained
        // callback reference, then destroy the member owners.
        client_.reset();
        event_callbacks_.reset();
        output_callbacks_.reset();
        if (com_initialized_)
            CoUninitialize();
        com_initialized_ = false;
    }

    /// Waits for one DbgEng event, translates its callback payload, resolves waiters, and dispatches user sinks after
    /// callbacks return. The interrupt/watchdog thread bounds this otherwise blocking call; callback paths only capture
    /// immutable data.
    void pump_event() {
        if (pending_ && pending_->cancellation.stop_requested())
            request_interrupt();
        std::uint64_t wait_id{};
        {
            std::scoped_lock lock(interrupt_mutex_);
            wait_id = active_execution_wait_id_;
        }
        const HRESULT result = control_.get()->WaitForEvent(DEBUG_WAIT_DEFAULT, INFINITE);
        {
            std::scoped_lock lock(interrupt_mutex_);
            if (active_execution_wait_id_ == wait_id)
                active_execution_wait_id_ = 0U;
        }
        interrupt_condition_.notify_all();
        if (result == S_FALSE)
            return;
        if (FAILED(result)) {
            state_.store(model::SessionState::failed, std::memory_order_release);
            if (runtime_library_load_)
                finish_runtime_library(
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                            "DbgEng stopped servicing the target during runtime library loading",
                                            "Verify that the target is alive and retry from a fresh stopped session."),
                    false);
            if (pending_) {
                auto pending = std::move(*pending_);
                pending_.reset();
                pending.complete(
                    model::StopReason{model::StopReasonKind::unknown, {}, {}, {}, {}, "DbgEng WaitForEvent failed"});
            }
            if (pause_pending_) {
                auto pause = std::move(*pause_pending_);
                pause_pending_.reset();
                pause.complete(
                    model::StopReason{model::StopReasonKind::unknown, {}, {}, {}, {}, "DbgEng WaitForEvent failed"});
            }
            pause_requested_ = false;
            waiting_for_event_ = false;
            clear_deadline();
            return;
        }
        waiting_for_event_ = false;
        restore_code_level_after_step();
#ifdef _WIN32
        refresh_event_thread_system_id();
        if (timeout_requested_.exchange(false, std::memory_order_acq_rel)) {
            const bool remote_exit_pending = runtime_library_load_ && thread_event_pending_ &&
                                             thread_event_kind_ == ThreadEventKind::exited &&
                                             runtime_library_load_->remote_thread_id != 0U &&
                                             event_thread_system_id_ == runtime_library_load_->remote_thread_id;
            if (!remote_exit_pending) {
                state_.store(model::SessionState::stopped, std::memory_order_release);
                if (runtime_library_load_) {
                    const auto stage = runtime_library_load_->stage == RuntimeLibraryStage::waiting_for_entrypoint
                                           ? "the executable entry point"
                                       : runtime_library_load_->stage == RuntimeLibraryStage::loading
                                           ? "LoadLibraryW"
                                           : "the patch initializer";
                    std::string progress;
                    if (runtime_library_load_->remote_thread_creation != nullptr) {
                        const auto creation = runtime_library_load_->remote_thread_creation;
                        const std::scoped_lock lock{creation->mutex};
                        progress = creation->completed ? creation->thread != nullptr
                                                             ? "; remote thread handle was created"
                                                             : "; remote thread creation failed with Win32 error " +
                                                                   std::to_string(creation->error)
                                                       : "; remote thread creation helper is still waiting on Win32";
                    } else if (runtime_library_load_->thread != nullptr) {
                        progress = "; remote thread ID is " + std::to_string(runtime_library_load_->remote_thread_id) +
                                   ", wait state " +
                                   std::to_string(WaitForSingleObject(runtime_library_load_->thread, 0)) +
                                   ", thread create/exit callbacks " +
                                   std::to_string(runtime_library_load_->remote_thread_create_events) + "/" +
                                   std::to_string(runtime_library_load_->remote_thread_exit_events) +
                                   ", last event thread ID " + runtime_library_load_->last_thread_event_id +
                                   ", current debugger thread ID " + current_thread_id_.value;
                    }
                    auto failure = detail::library_failure(
                        core::RuntimeLibraryLoadErrorCode::timed_out,
                        "Runtime library loading exceeded the debugger operation timeout during " + std::string{stage} +
                            progress,
                        "The target is stopped. Continue it to let the in-flight loader thread "
                        "finish, or terminate the target.");
                    const bool creation_has_no_thread = [&] {
                        auto& operation = *runtime_library_load_;
                        if (operation.remote_thread_creation == nullptr)
                            return operation.thread == nullptr;
                        const auto creation = operation.remote_thread_creation;
                        const std::scoped_lock lock{creation->mutex};
                        return creation->completed && creation->thread == nullptr && operation.thread == nullptr;
                    }();
                    if (runtime_library_load_->stage == RuntimeLibraryStage::waiting_for_entrypoint ||
                        creation_has_no_thread) {
                        if (runtime_library_load_->entrypoint_breakpoint_id)
                            static_cast<void>(
                                remove_breakpoint_native(*runtime_library_load_->entrypoint_breakpoint_id));
                        launch_entrypoint_pending_ = false;
                        finish_runtime_library(std::move(failure));
                    } else {
                        // Keep the remote path and thread handles until the target resumes and reports this loader
                        // thread's exit. Freeing either resource before then would race LoadLibraryW.
                        abandon_runtime_library(std::move(failure));
                    }
                }
                fail_pending_timeout();
                return;
            }
        }
#endif
        if (pause_requested_hint_.exchange(false, std::memory_order_acq_rel))
            pause_requested_ = true;
        refresh_context_ids();
        if (process_exited_ && runtime_library_load_) {
            finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::process_terminated,
                                                           "The target process exited during runtime library loading",
                                                           "Launch or attach to a live process and retry."));
        }
        if (runtime_library_load_)
            static_cast<void>(adopt_remote_thread_creation_result(std::chrono::milliseconds{0}));
        if (runtime_library_load_ && runtime_library_load_->deferred_failure) {
            auto failure = std::move(*runtime_library_load_->deferred_failure);
            state_.store(model::SessionState::stopped, std::memory_order_release);
            finish_runtime_library(std::move(failure));
            emit_runtime_library_stop("The target stopped after a runtime library setup failure");
            return;
        }
        if (consume_runtime_library_entrypoint_breakpoint())
            return;
        if (consume_runtime_library_thread_event())
            return;
        if (runtime_library_load_ && last_stop_reason_.kind != model::StopReasonKind::unknown) {
            const auto stage =
                runtime_library_load_->stage == RuntimeLibraryStage::loading ? "LoadLibraryW" : "the patch initializer";
            const auto code = runtime_library_load_->stage == RuntimeLibraryStage::loading
                                  ? core::RuntimeLibraryLoadErrorCode::load_failed
                                  : core::RuntimeLibraryLoadErrorCode::initializer_failed;
            std::string message = "The target stopped unexpectedly during " + std::string{stage};
            if (!last_stop_reason_.description.empty())
                message += ": " + last_stop_reason_.description;
            if (last_stop_reason_.exception)
                message += " (exception code " + std::format("0x{:08x}", last_stop_reason_.exception->code) + ")";
            finish_runtime_library(detail::library_failure(
                code, std::move(message),
                "Inspect the target stop and patch initializer, then retry from a valid stopped session."));
            emit_runtime_library_stop("Runtime library loading stopped after an unexpected target event");
            return;
        }
        if (process_created_pending_) {
            auto process = query_current_process();
            if (process)
                emit_event(model::DebugEvent{0U, model::EventKind::process_created, model::ProcessCreatedEvent {
                                                 *process
                                             }});
        }
        if (thread_event_pending_ && thread_event_kind_ == ThreadEventKind::created)
            emit_event(model::DebugEvent{0U, model::EventKind::thread_created, model::ThreadCreatedEvent {
                                             current_process_id_,
                                             model::Thread {
                                                 current_thread_id_,
                                                 {},
                                                 model::ThreadState::stopped,
                                                 true,
                                                 std::nullopt
                                             }
                                         }});
        else if (thread_event_pending_ && thread_event_kind_ == ThreadEventKind::exited)
            emit_thread_exit_event(thread_exit_code_);
        if (process_exited_) {
            state_.store(model::SessionState::exited, std::memory_order_release);
            expected_stop_kind_ = model::StopReasonKind::process_exit;
        } else {
            state_.store(model::SessionState::stopped, std::memory_order_release);
        }
        if (expected_stop_kind_ != model::StopReasonKind::unknown &&
            last_stop_reason_.kind == model::StopReasonKind::unknown)
            last_stop_reason_.kind = expected_stop_kind_;
        if (last_stop_reason_.kind == model::StopReasonKind::unknown)
            last_stop_reason_.kind =
                process_created_pending_ ? model::StopReasonKind::initial_stop : model::StopReasonKind::unknown;
        if (pause_requested_ && last_stop_reason_.kind == model::StopReasonKind::unknown)
            last_stop_reason_.kind = model::StopReasonKind::pause;
        emit_execution_stopped(last_stop_reason_);
        for (const auto id : temporary_breakpoints_to_remove_)
            static_cast<void>(remove_breakpoint_native(id));
        temporary_breakpoints_to_remove_.clear();
        temporary_step_out_breakpoint_.reset();
        process_created_pending_ = false;
        initial_system_breakpoint_seen_ = false;
        thread_event_pending_ = false;
        thread_event_kind_ = ThreadEventKind::none;
        thread_event_start_ = 0;
        thread_exit_code_ = 0;
        process_exited_ = false;
        if (pending_) {
            auto pending = std::move(*pending_);
            pending_.reset();
            pending.complete(last_stop_reason_);
        }
        if (pause_pending_) {
            auto pause = std::move(*pause_pending_);
            pause_pending_.reset();
            pause.complete(last_stop_reason_);
        }
        clear_deadline();
        pause_requested_ = false;
        last_stop_reason_ = model::StopReason{};
        expected_stop_kind_ = model::StopReasonKind::unknown;
        dispatch_sink_events();
    }

    /// Consumes the buffered thread callback and either advances the matching loader thread or resumes unrelated target
    /// activity.
    /// @return True when the event was consumed internally and normal stop publication should be skipped.
    [[nodiscard]] bool consume_runtime_library_thread_event() {
        if (!runtime_library_load_ || !thread_event_pending_)
            return false;
#ifndef _WIN32
        return false;
#else
        auto& operation = *runtime_library_load_;
        const auto event_kind = thread_event_kind_;
        const auto event_start = thread_event_start_;
        const auto event_exit_code = thread_exit_code_;
        thread_event_pending_ = false;
        thread_event_kind_ = ThreadEventKind::none;
        thread_event_start_ = 0;
        thread_exit_code_ = 0;
        operation.last_thread_event_start = event_start;
        operation.last_thread_event_id = event_thread_system_id_ ? std::to_string(*event_thread_system_id_) : "";
        if (event_kind == ThreadEventKind::created)
            ++operation.remote_thread_create_events;
        else if (event_kind == ThreadEventKind::exited)
            ++operation.remote_thread_exit_events;

        const bool created_remote_thread = event_thread_system_id_ == operation.remote_thread_id;
        if (event_kind == ThreadEventKind::created &&
            (event_start == operation.expected_thread_start || created_remote_thread)) {
            return resume_runtime_library_after_thread_event();
        }

        const bool remote_thread_exited =
            operation.thread != nullptr && event_thread_system_id_ == operation.remote_thread_id;
        if (event_kind == ThreadEventKind::exited && remote_thread_exited) {
            // Query the owned OS thread handle; DbgEng may report a different selected thread context here.
            DWORD observed_exit_code = event_exit_code;
            if (WaitForSingleObject(operation.thread, 0) == WAIT_OBJECT_0 &&
                !GetExitCodeThread(operation.thread, &observed_exit_code)) {
                const DWORD error = GetLastError();
                finish_runtime_library(detail::library_failure(
                    core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                    "Unable to read the remote loader thread's result (Win32 error " + std::to_string(error) + ")",
                    "Verify that the debugger retains access to target threads and retry the load."));
                emit_runtime_library_stop("The target stopped after a remote loader result could not be read");
                return true;
            }
            state_.store(model::SessionState::stopped, std::memory_order_release);
            waiting_for_event_ = false;
            if (operation.thread != nullptr) {
                static_cast<void>(CloseHandle(operation.thread));
                operation.thread = nullptr;
            }
            if (operation.caller_completed) {
                finish_runtime_library(
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                            "The caller abandoned the runtime library operation",
                                            "The target remains stopped; inspect it before continuing."));
                emit_runtime_library_stop("The target stopped after an abandoned runtime library operation");
                return true;
            }
            if (operation.stage == RuntimeLibraryStage::loading) {
                const auto loaded = detail::find_loaded_library(operation.process_id, operation.library_path);
                if (!loaded) {
                    finish_runtime_library(detail::library_failure(
                        core::RuntimeLibraryLoadErrorCode::load_failed,
                        "The target loader thread exited without loading the requested library",
                        "Check the DLL dependencies and target loader diagnostics, then retry."));
                    emit_runtime_library_stop("The target stopped after a failed runtime library load");
                    return true;
                }
                operation.module_base = loaded->base;
                if (operation.remote_path != nullptr) {
                    static_cast<void>(VirtualFreeEx(operation.process, operation.remote_path, 0, MEM_RELEASE));
                    operation.remote_path = nullptr;
                }
                if (operation.initializer_symbol.empty()) {
                    finish_runtime_library(
                        core::RuntimeLibraryLoadResult{id_, operation.request.process_id, operation.module_base,
                                                       operation.already_loaded, false, std::nullopt});
                    emit_runtime_library_stop("Runtime library loaded; target remains stopped");
                    return true;
                }
                const auto started = start_runtime_initializer();
                if (!started && runtime_library_load_) {
                    finish_runtime_library(
                        detail::library_failure(core::RuntimeLibraryLoadErrorCode::initializer_failed,
                                                started.error().message, started.error().remediation));
                }
                if (!runtime_library_load_)
                    emit_runtime_library_stop("Runtime library initialization did not complete");
                return true;
            }

            if (observed_exit_code == 1U || observed_exit_code == 2U) {
                finish_runtime_library(core::RuntimeLibraryLoadResult{
                    id_, operation.request.process_id, operation.module_base, operation.already_loaded, true,
                    static_cast<std::int32_t>(observed_exit_code)});
                emit_runtime_library_stop("Runtime library initialized; target remains stopped");
            } else {
                finish_runtime_library(detail::library_failure(
                    core::RuntimeLibraryLoadErrorCode::initializer_failed,
                    "Runtime library initializer returned failure status " + std::to_string(observed_exit_code),
                    "Review the patch initializer's status and its target-address/hook diagnostics."));
                emit_runtime_library_stop("Runtime library initializer failed; target remains stopped");
            }
            return true;
        }

        // Startup and module loading routinely create or retire helper threads. Let those threads run and keep
        // waiting for the remote loader thread identified by its exact start address and owned OS thread handle.
        return resume_runtime_library_after_thread_event();
#endif
    }

    /// Resumes execution after an unrelated thread callback while preserving the active remote-load state.
    /// @return True when DbgEng accepted GO and event pumping should continue; false when the operation must be
    /// abandoned.
    [[nodiscard]] bool resume_runtime_library_after_thread_event() {
        last_stop_reason_ = model::StopReason{};
        expected_stop_kind_ = model::StopReasonKind::unknown;
        const HRESULT status = control_.get()->SetExecutionStatus(DEBUG_STATUS_GO);
        if (FAILED(status)) {
            abandon_runtime_library(
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                        "DbgEng could not resume the target after a thread event",
                                        "Retry the load after reopening the stopped debugger session."));
            state_.store(model::SessionState::stopped, std::memory_order_release);
            return false;
        }
        state_.store(model::SessionState::running, std::memory_order_release);
        waiting_for_event_ = true;
        static_cast<void>(adopt_remote_thread_creation_result(std::chrono::milliseconds{250}));
        return true;
    }

    /// Waits briefly for, then atomically transfers, the helper's CreateRemoteThread result to the engine-owned
    /// operation.
    /// @param wait Maximum condition-variable wait; zero performs a nonblocking readiness check.
    /// @return True only when a thread handle was transferred successfully; failure is stored for later stop handling.
    [[nodiscard]] bool adopt_remote_thread_creation_result(std::chrono::milliseconds wait) {
        if (!runtime_library_load_ || runtime_library_load_->remote_thread_creation == nullptr)
            return false;
        auto& operation = *runtime_library_load_;
        const auto creation = operation.remote_thread_creation;
        HANDLE thread{};
        DWORD thread_id{};
        DWORD error{};
        {
            std::unique_lock lock{creation->mutex};
            if (!creation->completed && wait > std::chrono::milliseconds::zero())
                static_cast<void>(
                    creation->condition.wait_for(lock, wait, [&creation] { return creation->completed; }));
            if (!creation->completed)
                return false;
            thread = creation->thread;
            thread_id = creation->thread_id;
            error = creation->error;
            creation->thread = nullptr;
        }
        operation.remote_thread_creation.reset();
        if (thread != nullptr) {
            operation.thread = thread;
            operation.remote_thread_id = thread_id;
            return true;
        }
        operation.deferred_failure.emplace(detail::library_failure(
            core::RuntimeLibraryLoadErrorCode::access_denied,
            "CreateRemoteThread failed for target process " + std::to_string(operation.process_id) + " (Win32 error " +
                std::to_string(error) + ")",
            "Verify that the debugger has process creation, query, and virtual-memory access rights, then retry."));
        return false;
    }

    /// Stores a remote-call setup failure and asks DbgEng for a visible stop before reporting it to the caller.
    /// @param failure Structured failure retained until the target reaches the cleanup boundary.
    void defer_runtime_library_failure_until_stop(core::RuntimeLibraryLoadOutcome failure) {
        if (!runtime_library_load_)
            return;
        runtime_library_load_->deferred_failure.emplace(std::move(failure));
        static_cast<void>(control_.get()->SetExecutionStatus(DEBUG_STATUS_BREAK));
        state_.store(model::SessionState::running, std::memory_order_release);
        waiting_for_event_ = true;
        arm_deadline();
    }

    /// Handles the private launch-entry breakpoint, holds the application thread, and starts runtime-library work.
    /// @return True when this stop belonged to the internal entry-point wait and was consumed; false for ordinary
    /// stops.
    [[nodiscard]] bool consume_runtime_library_entrypoint_breakpoint() {
        if (!runtime_library_load_ || runtime_library_load_->stage != RuntimeLibraryStage::waiting_for_entrypoint ||
            !runtime_library_load_->entrypoint_breakpoint_id ||
            last_stop_reason_.breakpoint != runtime_library_load_->entrypoint_breakpoint_id)
            return false;
#ifndef _WIN32
        return false;
#else
        auto& operation = *runtime_library_load_;
        const auto breakpoint_id = *operation.entrypoint_breakpoint_id;
        operation.entrypoint_breakpoint_id.reset();
        launch_entrypoint_pending_ = false;
        static_cast<void>(remove_breakpoint_native(breakpoint_id));
        last_stop_reason_ = model::StopReason{};
        expected_stop_kind_ = model::StopReasonKind::unknown;
        state_.store(model::SessionState::stopped, std::memory_order_release);
        telemetry::ContextScope active_context{operation.context};
        telemetry::Span span{"debugger.library.entrypoint_hold", operation.context.operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
        const auto held = suspend_runtime_entrypoint_thread();
        if (!held) {
            span.fail("Could not hold the launched thread while the runtime patch initializes");
            finish_runtime_library(detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                           held.error().message, held.error().remediation));
            emit_runtime_library_stop("Runtime library setup failed at the executable entry point");
            return true;
        }
        span.attribute("recode.runtime_library.entrypoint_thread_held", true);
        span.result("ok");
        const auto started = operation.already_loaded ? start_runtime_initializer() : start_runtime_load_thread();
        if (!started && runtime_library_load_)
            finish_runtime_library(detail::library_failure(operation.already_loaded
                                                               ? core::RuntimeLibraryLoadErrorCode::initializer_failed
                                                               : core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                           started.error().message, started.error().remediation));
        if (!runtime_library_load_)
            emit_runtime_library_stop("Runtime library setup failed at the executable entry point");
        return true;
#endif
    }

    /// Publishes a synthetic stopped notification after an internal loader-thread event has been consumed.
    /// @param description User-facing reason attached to the stop; must not include target memory or native handles.
    void emit_runtime_library_stop(std::string description) {
        clear_deadline();
        const model::StopReason reason{
            model::StopReasonKind::initial_stop, {}, {}, current_thread_id_, {}, std::move(description)};
        emit_execution_stopped(reason);
        if (pending_) {
            auto pending = std::move(*pending_);
            pending_.reset();
            pending.complete(reason);
        }
        if (pause_pending_) {
            auto pause = std::move(*pause_pending_);
            pause_pending_.reset();
            pause.complete(reason);
        }
        dispatch_sink_events();
        last_stop_reason_ = model::StopReason{};
        expected_stop_kind_ = model::StopReasonKind::unknown;
    }

    /// Refreshes cached portable process and thread IDs after DbgEng has left its wait call; failed individual queries
    /// leave prior IDs intact.
    void refresh_context_ids() {
        ULONG process{};
        ULONG thread{};
        if (system_objects_.get()->GetCurrentProcessSystemId(&process) == S_OK)
            current_process_id_ = model::ProcessId{std::to_string(process)};
        if (system_objects_.get()->GetCurrentThreadSystemId(&thread) == S_OK)
            current_thread_id_ = model::ThreadId{std::to_string(thread)};
    }

    /// Maps DbgEng's event-thread engine index to a system thread ID without changing the selected thread context.
    void refresh_event_thread_system_id() {
#ifdef _WIN32
        event_thread_system_id_.reset();
        ULONG engine_thread_id{};
        if (system_objects2_.get()->GetEventThread(&engine_thread_id) != S_OK || engine_thread_id == DEBUG_ANY_ID)
            return;
        ULONG thread_count{};
        if (system_objects_.get()->GetNumberThreads(&thread_count) != S_OK || thread_count == 0U)
            return;
        std::vector<ULONG> engine_thread_ids(thread_count);
        std::vector<ULONG> system_thread_ids(thread_count);
        if (system_objects_.get()->GetThreadIdsByIndex(0, thread_count, engine_thread_ids.data(),
                                                       system_thread_ids.data()) != S_OK)
            return;
        for (ULONG index = 0; index < thread_count; ++index) {
            if (engine_thread_ids[index] == engine_thread_id) {
                event_thread_system_id_ = system_thread_ids[index];
                return;
            }
        }
#endif
    }

    /// Captures one native breakpoint hit, updates its generic hit count, and defers user event delivery.
    /// @param native_id DbgEng breakpoint ID used to resolve the private-to-portable code/watchpoint mapping.
    void on_breakpoint(ULONG native_id) {
        const auto code = native_to_breakpoint_.find(native_id);
        if (code != native_to_breakpoint_.end()) {
            auto& value = breakpoints_.at(code->second);
            ++value.hit_count;
            if (runtime_library_load_ && runtime_library_load_->stage == RuntimeLibraryStage::waiting_for_entrypoint &&
                runtime_library_load_->entrypoint_breakpoint_id == value.id) {
                last_stop_reason_ =
                    model::StopReason{model::StopReasonKind::breakpoint,  value.id, {}, current_thread_id_, {},
                                      "Runtime patch entry point reached"};
                return;
            }
            const bool step_out_return =
                temporary_step_out_breakpoint_.has_value() && temporary_step_out_breakpoint_.value() == value.id;
            last_stop_reason_ = model::StopReason{
                step_out_return ? model::StopReasonKind::step_complete : model::StopReasonKind::breakpoint,
                step_out_return ? std::optional<model::BreakpointId>{} : std::optional<model::BreakpointId>{value.id},
                {},
                current_thread_id_,
                {},
                step_out_return ? "Step-out return address reached" : "Code breakpoint hit"};
            emit_event(model::DebugEvent{0U, model::EventKind::breakpoint_hit, model::BreakpointHitEvent {
                                             value,
                                             current_thread_id_
                                         }});
            if (value.one_shot)
                temporary_breakpoints_to_remove_.push_back(value.id);
            return;
        }
        const auto watch = native_to_watchpoint_.find(native_id);
        if (watch != native_to_watchpoint_.end()) {
            auto& value = watchpoints_.at(watch->second);
            ++value.hit_count;
            last_stop_reason_ = model::StopReason{
                model::StopReasonKind::watchpoint, {}, value.id, current_thread_id_, {}, "Data breakpoint hit"};
            emit_event(model::DebugEvent{0U, model::EventKind::watchpoint_hit, model::WatchpointHitEvent {
                                             value,
                                             current_thread_id_
                                         }});
        }
    }

    /// Copies the native exception code and address into a portable event before DbgEng may invalidate the callback
    /// record.
    /// @param record Callback-owned exception structure; only scalar code/address values are retained.
    /// @param first_chance Nonzero when Windows is reporting the first-chance notification.
    void on_exception(const EXCEPTION_RECORD64& record, ULONG first_chance) {
        if (process_created_pending_ && !initial_system_breakpoint_seen_ && first_chance != 0 &&
            record.ExceptionCode == EXCEPTION_BREAKPOINT) {
            initial_system_breakpoint_seen_ = true;
            last_stop_reason_ = model::StopReason{model::StopReasonKind::initial_stop, {}, {}, current_thread_id_, {},
                                                  "DbgEng initial system breakpoint"};
            return;
        }
        model::DebugException exception{record.ExceptionCode, core::Address{process_space_, record.ExceptionAddress},
                                        first_chance != 0, "DbgEng exception event"};
        if ((first_chance == 0 || options_.stop_on_first_chance_exceptions) &&
            !(pause_requested_ || pause_requested_hint_.load(std::memory_order_acquire)) &&
            record.ExceptionCode == EXCEPTION_BREAKPOINT)
            last_stop_reason_ = model::StopReason{
                model::StopReasonKind::exception, {}, {}, current_thread_id_, exception, "Target breakpoint exception"};
        else if ((first_chance == 0 || options_.stop_on_first_chance_exceptions) &&
                 !(pause_requested_ || pause_requested_hint_.load(std::memory_order_acquire)))
            last_stop_reason_ = model::StopReason{
                model::StopReasonKind::exception, {}, {}, current_thread_id_, exception, "Target exception"};
        emit_event(model::DebugEvent{0U, model::EventKind::exception, model::ExceptionEvent {
                                         current_process_id_,
                                         current_thread_id_,
                                         exception
                                     }});
    }

    /// Marks process creation so the engine thread can query and publish a snapshot after `WaitForEvent` returns.
    void on_process_created() {
        process_created_pending_ = true;
    }

    /// Records the process exit code and emits an immutable exit event without re-entering DbgEng from the callback.
    /// @param code Native process exit status copied into the portable signed result field.
    void on_process_exited(ULONG code) {
        process_exited_ = true;
        last_stop_reason_ = model::StopReason{
            model::StopReasonKind::process_exit, {}, {}, current_thread_id_, {}, "Target process exited"};
        emit_event(model::DebugEvent{0U, model::EventKind::process_exited, model::ProcessExitedEvent {
                                         current_process_id_,
                                         static_cast<std::int64_t>(code)
                                     }});
    }

    /// Buffers a thread-create notification until event-thread identity can be refreshed outside the callback.
    /// @param start_offset Target start address supplied by DbgEng; used to recognize an expected remote loader thread.
    void on_thread_created(ULONG64 start_offset) {
        thread_event_pending_ = true;
        thread_event_kind_ = ThreadEventKind::created;
        thread_event_start_ = static_cast<std::uintptr_t>(start_offset);
        if (!runtime_library_load_ && options_.stop_on_thread_events)
            last_stop_reason_ = model::StopReason{
                model::StopReasonKind::thread_event, {}, {}, current_thread_id_, {}, "Thread created"};
    }

    /// Buffers a thread-exit notification until `WaitForEvent` returns and the event thread can be mapped to its system
    /// ID.
    /// @param code Native thread exit status, later replaced by the owned thread handle's result when available.
    void on_thread_exited(ULONG code) {
        thread_event_pending_ = true;
        thread_event_kind_ = ThreadEventKind::exited;
        thread_exit_code_ = code;
        if (!runtime_library_load_ && options_.stop_on_thread_events)
            last_stop_reason_ =
                model::StopReason{model::StopReasonKind::thread_event, {}, {}, current_thread_id_, {}, "Thread exited"};
    }

    /// Publishes a captured thread-exit event after the engine thread has refreshed the exiting system-thread identity.
    /// @param code Thread exit status copied from the callback payload.
    void emit_thread_exit_event(ULONG code) {
        emit_event(model::DebugEvent{0U, model::EventKind::thread_exited, model::ThreadExitedEvent {
                                         current_process_id_,
                                         current_thread_id_,
                                         static_cast<std::int64_t>(code)
                                     }});
    }

    /// Captures loaded-image identity and range from callback-owned strings without querying symbols reentrantly.
    /// @param base Target image base address supplied by DbgEng.
    /// @param size Loaded image extent in target bytes.
    /// @param name DbgEng module label; null is normalized to an empty string before retention.
    /// @param image Native image name/path; null falls back to the module label.
    void on_module_loaded(ULONG64 base, ULONG size, PCSTR name, PCSTR image) {
        const std::string module_name = name != nullptr ? name : "";
        const std::string module_path = image != nullptr ? image : module_name;
        emit_event(model::DebugEvent{0U, model::EventKind::module_loaded, model::ModuleLoadedEvent {
                                         current_process_id_,
                                         model::Module {
                                             module_name,
                                             module_path,
                                             core::Address{process_space_, base},
                                             size,
                                             false
                                         }
                                     }});
        if (!runtime_library_load_ && options_.stop_on_shared_library_events)
            last_stop_reason_ =
                model::StopReason{model::StopReasonKind::module_event, {}, {}, current_thread_id_, {}, "Module loaded"};
    }

    /// Converts a module-unload callback into an immutable generic event without symbol queries.
    /// @param base Target image base being unloaded.
    /// @param name Callback-owned base image name; null is normalized to empty text before retention.
    void on_module_unloaded(ULONG64 base, PCSTR name) {
        emit_event(
            model::DebugEvent{0U, model::EventKind::module_unloaded,
                              model::ModuleUnloadedEvent{current_process_id_, core::Address{process_space_, base},
                                                         name != nullptr ? name : ""}});
    }

    /// Assigns the shared cross-thread sequence and queues an event for post-callback sink delivery.
    /// @param event Generic payload whose sequence is replaced by `EventDelivery`; the owned sequenced copy is
    /// retained.
    void emit_event(model::DebugEvent event) {
        event = event_delivery_->record(std::move(event));
        sink_events_.push_back(event);
    }

    /// Drains callback events in sequence order and invokes a copied sink only after leaving native callback context.
    /// Sink exceptions are swallowed so user code cannot unwind through the engine loop.
    void dispatch_sink_events() {
        while (!sink_events_.empty()) {
            auto event = std::move(sink_events_.front());
            sink_events_.pop_front();
            const auto sink = event_delivery_->sink();
            if (!sink)
                continue;
            try {
                sink(event);
            } catch (...) {
                // A user sink must never unwind into DbgEng or terminate the engine thread.
            }
        }
    }

    /// Appends the stop notification after all callback payloads from the same wait, preserving event ordering.
    /// @param reason Translated stop classification and optional breakpoint, thread, or exception details.
    void emit_execution_stopped(const model::StopReason& reason) {
        emit_event(
            model::DebugEvent{0U, model::EventKind::execution_stopped, model::ExecutionStoppedEvent {
                                  reason,
                                  process_exited_ ? model::ExecutionState::exited : model::ExecutionState::stopped
                              }});
    }

    /// Quotes one UTF-16 argument token using Windows command-line backslash/quote rules, including trailing slashes.
    /// @param value Unquoted token; it is treated as one argument even when empty or containing spaces/quotes.
    /// @return A quoted token suitable for appending to the command line passed to DbgEng.
    [[nodiscard]] static std::wstring quote_command_line(std::wstring_view value) {
        std::wstring result{L"\""};
        std::size_t backslashes{};
        for (const wchar_t character : value) {
            if (character == L'\\') {
                ++backslashes;
                continue;
            }
            if (character == L'\"')
                result.append(backslashes * 2U + 1U, L'\\');
            else
                result.append(backslashes, L'\\');
            backslashes = 0U;
            result.push_back(character);
        }
        result.append(backslashes * 2U, L'\\');
        result.push_back(L'\"');
        return result;
    }

    /// Builds the double-NUL-terminated UTF-16 environment block, optionally inheriting and case-folding overrides.
    /// @param request Launch environment policy and UTF-8 name/value overrides to validate and convert.
    /// @return Sorted native block ready for `CreateProcess2Wide`, or a structured error for invalid text or OS lookup
    /// failure.
    [[nodiscard]] static core::Result<std::wstring> make_environment_block(const model::LaunchRequest& request) {
        using EnvironmentEntry = std::pair<std::wstring, std::wstring>;
        std::map<std::wstring, EnvironmentEntry, std::less<>> entries;
        const auto normalized_name = [](std::wstring_view name) {
            std::wstring normalized{name};
            std::ranges::transform(normalized, normalized.begin(),
                                   [](wchar_t character) { return static_cast<wchar_t>(std::towupper(character)); });
            return normalized;
        };

        if (request.inherit_environment) {
            LPWCH inherited = GetEnvironmentStringsW();
            if (inherited == nullptr)
                return std::unexpected(
                    detail::hresult_error("GetEnvironmentStringsW", HRESULT_FROM_WIN32(GetLastError())));
            std::unique_ptr<wchar_t, decltype(&FreeEnvironmentStringsW)> environment_owner{inherited,
                                                                                           &FreeEnvironmentStringsW};
            for (const wchar_t* entry = inherited; *entry != L'\0'; entry += std::wcslen(entry) + 1U) {
                const std::wstring_view text{entry};
                const auto separator = text.find(L'=', text.front() == L'=' ? 1U : 0U);
                if (separator == std::wstring_view::npos)
                    continue;
                std::wstring name{text.substr(0, separator)};
                std::wstring value{text.substr(separator + 1U)};
                entries.insert_or_assign(normalized_name(name), EnvironmentEntry{std::move(name), std::move(value)});
            }
        }

        for (const auto& [name, value] : request.environment) {
            if (name.empty() || name.find('=') != std::string::npos)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Debugger launch environment names must be non-empty and "
                                                         "cannot contain '='"));
            auto wide_name = detail::utf8_to_wide(name, "environment name");
            auto wide_value = detail::utf8_to_wide(value, "environment value");
            if (!wide_name)
                return std::unexpected(wide_name.error());
            if (!wide_value)
                return std::unexpected(wide_value.error());
            entries.insert_or_assign(normalized_name(*wide_name),
                                     EnvironmentEntry{std::move(*wide_name), std::move(*wide_value)});
        }

        std::wstring block;
        for (const auto& [key, entry] : entries) {
            static_cast<void>(key);
            block += entry.first;
            block.push_back(L'=');
            block += entry.second;
            block.push_back(L'\0');
        }
        block.push_back(L'\0');
        if (entries.empty())
            block.push_back(L'\0');
        return block;
    }

#endif

    /// Copies the active DbgEng scalar/vector union member into byte storage without numeric reinterpretation.
    /// @param value Native register value whose `Type` selects the valid union member.
    /// @return Bytes in the target's reported little-endian storage order, or empty bytes for an unsupported type.
#ifdef _WIN32
    [[nodiscard]] static core::Bytes register_bytes(const DEBUG_VALUE& value) {
        const auto copy = [](const void* source, std::size_t size) {
            const auto* bytes = static_cast<const core::Byte*>(source);
            return core::Bytes{std::vector<core::Byte>(bytes, bytes + size)};
        };
        switch (value.Type) {
            case DEBUG_VALUE_INT8:
                return copy(&value.I8, sizeof(value.I8));
            case DEBUG_VALUE_INT16:
                return copy(&value.I16, sizeof(value.I16));
            case DEBUG_VALUE_INT32:
                return copy(&value.I32, sizeof(value.I32));
            case DEBUG_VALUE_INT64:
                return copy(&value.I64, sizeof(value.I64));
            case DEBUG_VALUE_FLOAT32:
                return copy(&value.F32, sizeof(value.F32));
            case DEBUG_VALUE_FLOAT64:
                return copy(&value.F64, sizeof(value.F64));
            case DEBUG_VALUE_FLOAT80:
                return copy(value.F80Bytes, sizeof(value.F80Bytes));
            case DEBUG_VALUE_FLOAT128:
                return copy(value.F128Bytes, sizeof(value.F128Bytes));
            case DEBUG_VALUE_VECTOR128:
                return copy(value.VI8, sizeof(value.VI8));
            default:
                return {};
        }
    }

    /// Derives generic register roles from a DbgEng name while preserving the caller's spelling in the descriptor.
    /// @param name Register spelling supplied by DbgEng or the portable request.
    /// @param bits Width assigned by the caller from DbgEng's register description/value kind.
    /// @return Descriptor with instruction, stack, frame, flags, and vector roles inferred from normalized spelling.
    [[nodiscard]] static model::Register register_descriptor(std::string name, std::uint32_t bits) {
        const auto upper = [&] {
            std::string result = name;
            std::ranges::transform(result, result.begin(),
                                   [](unsigned char value) { return static_cast<char>(std::toupper(value)); });
            return result;
        }();
        model::Register descriptor{std::move(name),
                                   bits,
                                   upper.starts_with("R") || upper.starts_with("E"),
                                   upper == "RIP" || upper == "EIP",
                                   upper == "RSP" || upper == "ESP",
                                   upper == "RBP" || upper == "EBP"};
        descriptor.flags = upper == "RFLAGS" || upper == "EFLAGS" || upper == "EFL";
        descriptor.vector = upper.starts_with("XMM") || upper.starts_with("YMM") || upper.starts_with("ZMM");
        return descriptor;
    }

    /// Obtains a temporary COM owner for a native breakpoint referenced by its DbgEng ID.
    /// @param native_id DbgEng-local breakpoint ID from the private mapping table.
    /// @return Owned interface reference, or the native `GetBreakpointById` failure.
    [[nodiscard]] core::Result<detail::NativePtr<IDebugBreakpoint>> breakpoint_object(ULONG native_id) {
        detail::NativePtr<IDebugBreakpoint> result;
        const HRESULT status = control_.get()->GetBreakpointById(native_id, result.put());
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::GetBreakpointById", status));
        return result;
    }

    /// Returns the selected process snapshot through the engine-owned query path.
    /// @return Portable process metadata or an unsupported/native query error.
    [[nodiscard]] core::Result<model::Process> current_process_native() const {
        if (!system_objects_)
            return std::unexpected(detail::unsupported_platform());
        return const_cast<WinDbgEngSession*>(this)->query_current_process();
    }

    /// Reads the selected process identity, executable label, and execution state while updating the cached PID.
    /// @return Current process snapshot, or the first required system-object query failure.
    [[nodiscard]] core::Result<model::Process> query_current_process() {
        ULONG system_id{};
        if (const HRESULT status = system_objects_.get()->GetCurrentProcessSystemId(&system_id); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentProcessSystemId", status));
        char image[1024]{};
        ULONG size{};
        const HRESULT image_status =
            system_objects_.get()->GetCurrentProcessExecutableName(image, sizeof(image), &size);
        if (FAILED(image_status) && image_status != S_FALSE)
            return std::unexpected(
                detail::hresult_error("IDebugSystemObjects::GetCurrentProcessExecutableName", image_status));
        ULONG execution_status{DEBUG_STATUS_NO_DEBUGGEE};
        static_cast<void>(control_.get()->GetExecutionStatus(&execution_status));
        const auto process_state = execution_status == DEBUG_STATUS_NO_DEBUGGEE ? model::ProcessState::exited
                                   : state() == model::SessionState::running    ? model::ProcessState::running
                                                                                : model::ProcessState::stopped;
        current_process_id_ = model::ProcessId{std::to_string(system_id)};
        return model::Process{current_process_id_, image, {}, process_state, std::nullopt, options_.target_description};
    }

    /// Enumerates DbgEng system PIDs and enriches the selected one when a current-process query succeeds.
    /// @return All enumerated processes with unknown state for nonselected entries, or an enumeration error.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes_native() {
        ULONG count{};
        if (const HRESULT status = system_objects_.get()->GetNumberProcesses(&count); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetNumberProcesses", status));
        std::vector<ULONG> engine_ids(count);
        std::vector<ULONG> system_ids(count);
        if (count != 0) {
            const HRESULT status =
                system_objects_.get()->GetProcessIdsByIndex(0, count, engine_ids.data(), system_ids.data());
            if (FAILED(status))
                return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetProcessIdsByIndex", status));
        }
        std::vector<model::Process> result;
        result.reserve(count);
        for (const ULONG id : system_ids)
            result.push_back(model::Process{model::ProcessId{std::to_string(id)},
                                            {},
                                            {},
                                            model::ProcessState::unknown,
                                            std::nullopt,
                                            options_.target_description});
        if (!result.empty()) {
            auto current = query_current_process();
            if (current)
                for (auto& process : result)
                    if (process.id == current->id)
                        process = *current;
        }
        return result;
    }

    /// Resolves a decimal PID to its current DbgEng engine index, then selects that index without exposing it publicly.
    /// @param process Portable process identity; nonnumeric, partial, or absent identities are rejected.
    /// @return Success after selection and cache update, or unsupported/invalid/native error.
    [[nodiscard]] core::Result<void> select_process_native(model::ProcessId process) {
        ULONG native_process_id{};
        const auto [end, error] =
            std::from_chars(process.value.data(), process.value.data() + process.value.size(), native_process_id);
        if (error != std::errc{} || end != process.value.data() + process.value.size())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::unsupported,
                                  "WinDbgEng process selection requires a numeric local process identity",
                                  "Use a backend that supports opaque remote process locators."));
        ULONG count{};
        if (const HRESULT status = system_objects_.get()->GetNumberProcesses(&count); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetNumberProcesses", status));
        std::vector<ULONG> engine_ids(count);
        std::vector<ULONG> system_ids(count);
        if (count != 0) {
            const HRESULT status =
                system_objects_.get()->GetProcessIdsByIndex(0, count, engine_ids.data(), system_ids.data());
            if (FAILED(status))
                return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetProcessIdsByIndex", status));
        }
        const auto match = std::ranges::find(system_ids, native_process_id);
        if (match == system_ids.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Requested debugger process is not present"));
        const auto index = static_cast<std::size_t>(std::distance(system_ids.begin(), match));
        const HRESULT status = system_objects_.get()->SetCurrentProcessId(engine_ids[index]);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::SetCurrentProcessId", status));
        current_process_id_ = process;
        return {};
    }

    /// Reads and caches the selected local process PID from DbgEng's system-object interface.
    /// @return Decimal portable process identity, or the DbgEng query error.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id_native() {
        ULONG native_process_id{};
        if (const HRESULT status = system_objects_.get()->GetCurrentProcessSystemId(&native_process_id); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentProcessSystemId", status));
        current_process_id_ = model::ProcessId{std::to_string(native_process_id)};
        return current_process_id_;
    }

    /// Enumerates system thread IDs and marks the cached selection without changing DbgEng's thread context.
    /// @return Portable thread snapshots, or a native enumeration failure.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads_native() {
        ULONG count{};
        if (const HRESULT status = system_objects_.get()->GetNumberThreads(&count); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetNumberThreads", status));
        std::vector<ULONG> engine_ids(count);
        std::vector<ULONG> system_ids(count);
        if (count != 0) {
            const HRESULT status =
                system_objects_.get()->GetThreadIdsByIndex(0, count, engine_ids.data(), system_ids.data());
            if (FAILED(status))
                return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetThreadIdsByIndex", status));
        }
        std::vector<model::Thread> result;
        result.reserve(count);
        for (const ULONG id : system_ids)
            result.push_back(model::Thread{model::ThreadId{std::to_string(id)},
                                           {},
                                           model::ThreadState::unknown,
                                           current_thread_id_.value == std::to_string(id),
                                           std::nullopt});
        return result;
    }

    /// Resolves a decimal system TID to its current DbgEng engine index and selects that index.
    /// @param thread Portable thread identity; opaque locators and IDs outside the current process are rejected.
    /// @return Success after selection/cache update, or unsupported/invalid/native error.
    [[nodiscard]] core::Result<void> select_thread_native(model::ThreadId thread) {
        ULONG count{};
        if (const HRESULT status = system_objects_.get()->GetNumberThreads(&count); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetNumberThreads", status));
        std::vector<ULONG> engine_ids(count);
        std::vector<ULONG> system_ids(count);
        if (count != 0) {
            const HRESULT status =
                system_objects_.get()->GetThreadIdsByIndex(0, count, engine_ids.data(), system_ids.data());
            if (FAILED(status))
                return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetThreadIdsByIndex", status));
        }
        ULONG native_thread_id{};
        const auto [end, error] =
            std::from_chars(thread.value.data(), thread.value.data() + thread.value.size(), native_thread_id);
        if (error != std::errc{} || end != thread.value.data() + thread.value.size())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::unsupported,
                                  "WinDbgEng thread selection requires a numeric local thread identity"));
        const auto match = std::ranges::find(system_ids, native_thread_id);
        if (match == system_ids.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Requested debugger thread is not present"));
        const auto index = static_cast<std::size_t>(std::distance(system_ids.begin(), match));
        const HRESULT status = system_objects_.get()->SetCurrentThreadId(engine_ids[index]);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::SetCurrentThreadId", status));
        current_thread_id_ = thread;
        return {};
    }

    /// Reads and caches the selected system thread ID from DbgEng.
    /// @return Decimal portable thread identity, or the DbgEng query error.
    [[nodiscard]] core::Result<model::ThreadId> current_thread_native() {
        ULONG id{};
        if (const HRESULT status = system_objects_.get()->GetCurrentThreadSystemId(&id); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentThreadSystemId", status));
        current_thread_id_ = model::ThreadId{std::to_string(id)};
        return current_thread_id_;
    }

    /// Enumerates selected-context register descriptions and derives portable role flags from DbgEng names.
    /// @param thread Optional system TID to select before querying; absence preserves the current selected thread.
    /// @return Descriptors for native registers DbgEng can describe, or a selection/count-query error.
    [[nodiscard]] core::Result<std::vector<model::Register>> registers_native(std::optional<model::ThreadId> thread) {
        if (thread) {
            auto selected = select_thread_native(*thread);
            if (!selected)
                return std::unexpected(selected.error());
        }
        ULONG count{};
        if (const HRESULT status = registers_.get()->GetNumberRegisters(&count); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugRegisters::GetNumberRegisters", status));
        std::vector<model::Register> result;
        result.reserve(count);
        for (ULONG index = 0; index < count; ++index) {
            char name[128]{};
            ULONG name_size{};
            DEBUG_REGISTER_DESCRIPTION description{};
            const HRESULT status =
                registers_.get()->GetDescription(index, name, sizeof(name), &name_size, &description);
            if (FAILED(status))
                continue;
            result.push_back(register_descriptor(name, description.Type == DEBUG_REGISTER_SUB_REGISTER ? 32U : 64U));
        }
        return result;
    }

    /// Selects the requested context, resolves one native register name, and copies its active scalar/vector bytes.
    /// @param name Register spelling passed to DbgEng; the `RFLAGS` alias is retried as `efl` for compatibility.
    /// @param thread Optional system TID whose register context is selected first.
    /// @return Portable descriptor and little-endian bytes, or selection/name/value failure.
    [[nodiscard]] core::Result<model::RegisterValue> read_register_native(const std::string& name,
                                                                          std::optional<model::ThreadId> thread) {
        if (thread) {
            auto selected = select_thread_native(*thread);
            if (!selected)
                return std::unexpected(selected.error());
        }
        ULONG index{};
        std::string native_name = name;
        HRESULT status = registers_.get()->GetIndexByName(native_name.c_str(), &index);
        if (FAILED(status)) {
            std::ranges::transform(native_name, native_name.begin(),
                                   [](unsigned char value) { return static_cast<char>(std::toupper(value)); });
            if (native_name == "RFLAGS") {
                native_name = "efl";
                status = registers_.get()->GetIndexByName(native_name.c_str(), &index);
            }
        }
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugRegisters::GetIndexByName", status));
        DEBUG_VALUE value{};
        status = registers_.get()->GetValue(index, &value);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugRegisters::GetValue", status));
        auto descriptor = register_descriptor(name, value.Type == DEBUG_VALUE_INT32 ? 32U : 64U);
        return model::RegisterValue{std::move(descriptor), register_bytes(value), model::ByteOrder::little};
    }

    /// Reads every descriptor and keeps successful values even when an individual register read fails.
    /// @param thread Optional system TID selected once before descriptor enumeration.
    /// @return Best-effort values, or an error if context selection or initial enumeration fails.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers_native(std::optional<model::ThreadId> thread) {
        auto descriptions = registers_native(thread);
        if (!descriptions)
            return std::unexpected(descriptions.error());
        std::vector<model::RegisterValue> result;
        result.reserve(descriptions->size());
        for (const auto& description : *descriptions) {
            auto value = read_register_native(description.name, std::nullopt);
            if (value)
                result.push_back(std::move(*value));
        }
        return result;
    }

    /// Reads the selected thread's instruction offset from DbgEng's register context.
    /// @param thread Optional system TID selected before the instruction register is queried.
    /// @return Target-space instruction address, or thread-selection/register-query error.
    [[nodiscard]] core::Result<core::Address> instruction_pointer_native(std::optional<model::ThreadId> thread) {
        if (thread) {
            auto selected = select_thread_native(*thread);
            if (!selected)
                return std::unexpected(selected.error());
        }
        ULONG64 offset{};
        if (const HRESULT status = registers_.get()->GetInstructionOffset(&offset); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugRegisters::GetInstructionOffset", status));
        return core::Address{process_space_, offset};
    }

    /// Reads one bounded target virtual range and preserves short reads instead of claiming the request was complete.
    /// @param address Target address whose offset is passed to `ReadVirtual`.
    /// @param size Requested byte count, rejected if it cannot fit DbgEng's `ULONG` transfer argument.
    /// @return Requested size, actual bytes, and transferred count; a zero-byte native failure is returned as an error.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory_native(core::Address address, std::size_t size) {
        if (size > (std::numeric_limits<ULONG>::max)())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Debugger memory read exceeds the native transfer limit"));
        if (size == 0)
            return model::MemoryReadResult{address, 0, {}, 0};
        std::vector<core::Byte> result(size);
        ULONG transferred{};
        const HRESULT status =
            data_spaces_.get()->ReadVirtual(address.offset, result.data(), static_cast<ULONG>(size), &transferred);
        if (FAILED(status) && transferred == 0)
            return std::unexpected(detail::hresult_error("IDebugDataSpaces::ReadVirtual", status));
        result.resize(transferred);
        return model::MemoryReadResult{address, size, core::Bytes{std::move(result)}, transferred};
    }

    /// Writes one target virtual range and treats any short native transfer as a failed write.
    /// @param address Target address whose offset is passed to `WriteVirtual`.
    /// @param bytes Owned source bytes; the caller copied any borrowed view before this engine-thread call.
    /// @return Success only when every requested byte was written, otherwise an argument/native/I/O error.
    [[nodiscard]] core::Result<void> write_memory_native(core::Address address, const std::vector<core::Byte>& bytes) {
        if (bytes.size() > (std::numeric_limits<ULONG>::max)())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Debugger memory write exceeds the native transfer limit"));
        ULONG transferred{};
        const HRESULT status = data_spaces_.get()->WriteVirtual(address.offset, const_cast<core::Byte*>(bytes.data()),
                                                                static_cast<ULONG>(bytes.size()), &transferred);
        if (FAILED(status) || transferred != bytes.size())
            return std::unexpected(
                detail::hresult_error("IDebugDataSpaces::WriteVirtual", FAILED(status) ? status : E_FAIL));
        return {};
    }

    /// Walks target virtual mappings from address zero with a hard iteration cap and stops on invalid/unqueryable
    /// ranges.
    /// @return Committed regions and their coarse read/write/execute permissions; a query failure ends the best-effort
    /// scan.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions_native() {
        std::vector<model::MemoryRegion> result;
        ULONG64 address{};
        for (std::size_t count = 0; count < 1'000'000; ++count) {
            MEMORY_BASIC_INFORMATION64 info{};
            const HRESULT status = data_spaces_.get()->QueryVirtual(address, &info);
            if (FAILED(status))
                break;
            if (info.RegionSize == 0 || info.RegionSize > (std::numeric_limits<ULONG64>::max)() - address)
                break;
            if (info.State == MEM_COMMIT) {
                result.push_back(model::MemoryRegion{
                    core::Address{process_space_, info.BaseAddress}, info.RegionSize,
                    (info.Protect & PAGE_NOACCESS) == 0,
                    (info.Protect &
                     (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0,
                    (info.Protect &
                     (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0,
                    "virtual"});
            }
            address = info.BaseAddress + info.RegionSize;
            if (address == 0)
                break;
        }
        return result;
    }

    /// Delegates module identity lookup to the PDB reader while keeping the session's symbol pointer borrowed.
    /// @param offset Runtime address whose owning module is requested.
    /// @return Module metadata when the address belongs to a currently loaded module.
    [[nodiscard]] std::optional<model::Module> module_at_native(ULONG64 offset) {
        return pdb_symbols_.module_at(offset);
    }

    /// Resolves every runtime address associated with a native source line and optional module identity.
    /// @param path UTF-8 PDB source path requested by the DAP client.
    /// @param line One-based source line number.
    /// @param module_base Optional runtime module base used to disambiguate identical source files.
    /// @return Matching source entries, with an empty vector when symbols are absent or the line has no code.
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_native_source_line_native(const std::string& path, std::uint32_t line,
                                      std::optional<core::Address> module_base) {
        return pdb_symbols_.resolve_source_line(path, line, module_base);
    }

    /// Returns locals, arguments, or direct children from one native frame's current PDB scope.
    /// @param thread Thread identity that owns the requested stack frame.
    /// @param frame_level Zero-based frame depth returned by DbgEng.
    /// @param scope Selects local symbols, argument symbols, or child symbols.
    /// @param expression Parent expression required for child enumeration.
    /// @return Bounded portable variable records without retaining a native symbol-group handle.
    [[nodiscard]] core::Result<std::vector<model::NativeVariable>>
    native_frame_variables_native(const model::ThreadId& thread, std::uint32_t frame_level,
                                  model::NativeVariableScope scope, const std::optional<std::string>& expression) {
        auto selected = select_thread_native(thread);
        if (!selected)
            return std::unexpected(selected.error());
        return pdb_symbols_.frame_variables(frame_level, scope, expression);
    }

    /// Evaluates one C++ expression in the selected native frame using a short-lived DbgEng symbol group.
    /// @param thread Thread identity that owns the requested stack frame.
    /// @param frame_level Zero-based frame depth returned by DbgEng.
    /// @param expression C++ expression to evaluate in the selected scope.
    /// @return The expression's type, display value, expandable child count, and optional storage address.
    [[nodiscard]] core::Result<model::NativeVariable> evaluate_native_expression_native(const model::ThreadId& thread,
                                                                                        std::uint32_t frame_level,
                                                                                        const std::string& expression) {
        auto selected = select_thread_native(thread);
        if (!selected)
            return std::unexpected(selected.error());
        return pdb_symbols_.evaluate_expression(frame_level, expression);
    }

    /// Sets source interpretation for one step and restores it immediately if DbgEng rejects execution.
    /// @param step_into Whether DbgEng enters a called source function.
    /// @return Execution start result; the old code level is retained until the next DbgEng stop.
    [[nodiscard]] core::Result<void> begin_source_line_step(bool step_into) {
        ULONG previous{};
        HRESULT status = control_.get()->GetCodeLevel(&previous);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::GetCodeLevel", status));
        status = control_.get()->SetCodeLevel(DEBUG_LEVEL_SOURCE);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::SetCodeLevel", status));
        const ULONG execution = step_into ? DEBUG_STATUS_STEP_INTO : DEBUG_STATUS_STEP_OVER;
        auto started = begin_execution(execution, model::StopReasonKind::step_complete);
        if (!started) {
            static_cast<void>(control_.get()->SetCodeLevel(previous));
            return started;
        }
        previous_code_level_ = previous;
        return {};
    }

    /// Restores the saved DbgEng code level once the source-step wait ends; no-op for instruction-level operations.
    void restore_code_level_after_step() noexcept {
        if (!previous_code_level_)
            return;
        static_cast<void>(control_.get()->SetCodeLevel(*previous_code_level_));
        previous_code_level_.reset();
    }

    /// Walks at most the requested number of native frames and adds best-effort symbol, module, and PDB source data.
    /// @param thread Optional system TID selected before walking; absent preserves the current context.
    /// @param maximum_frames Requested frame count, clamped to 256 before allocating native frame storage.
    /// @return Portable frames in native stack order, or a thread-selection/DbgEng stack-walk error.
    [[nodiscard]] core::Result<std::vector<model::StackFrame>> stack_trace_native(std::optional<model::ThreadId> thread,
                                                                                  std::size_t maximum_frames) {
        if (thread) {
            auto selected = select_thread_native(*thread);
            if (!selected)
                return std::unexpected(selected.error());
        }
        const ULONG count = static_cast<ULONG>(std::min<std::size_t>(maximum_frames, 256));
        std::vector<DEBUG_STACK_FRAME> native_frames(count);
        ULONG filled{};
        const HRESULT status = control_.get()->GetStackTrace(0, 0, 0, native_frames.data(), count, &filled);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::GetStackTrace", status));
        std::vector<model::StackFrame> result;
        result.reserve(filled);
        for (ULONG index = 0; index < filled; ++index) {
            auto& frame = native_frames[index];
            std::array<wchar_t, 2'048U> wide_name{};
            ULONG name_size{};
            ULONG64 displacement{};
            const HRESULT symbol_status =
                symbols_.get()->GetNameByOffsetWide(frame.InstructionOffset, wide_name.data(),
                                                    static_cast<ULONG>(wide_name.size()), &name_size, &displacement);
            model::StackFrame portable_frame{index,
                                             core::Address{process_space_, frame.InstructionOffset},
                                             core::Address{process_space_, frame.StackOffset},
                                             core::Address{process_space_, frame.FrameOffset},
                                             SUCCEEDED(symbol_status)
                                                 ? detail::wide_to_utf8(wide_name.data()).value_or(std::string{})
                                                 : std::string{},
                                             {},
                                             {}};
            if (auto module = module_at_native(frame.InstructionOffset)) {
                portable_frame.module = module->name;
                portable_frame.module_base = module->base;
                portable_frame.module_path = module->path;
            }
            if (auto source = pdb_symbols_.source_at(frame.InstructionOffset)) {
                portable_frame.native_source = std::move(*source);
                portable_frame.source =
                    portable_frame.native_source->path + ":" + std::to_string(portable_frame.native_source->line);
            }
            result.push_back(std::move(portable_frame));
        }
        return result;
    }

    /// Enumerates loaded module names, paths, ranges, and symbol readiness, repairing executable aliases when DbgEng
    /// reports only a basename.
    /// @return Portable loaded-module records, or an error from the required module-count query.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules_native() {
        ULONG loaded{};
        ULONG unloaded{};
        if (const HRESULT status = symbols_.get()->GetNumberModules(&loaded, &unloaded); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSymbols::GetNumberModules", status));
        std::vector<model::Module> result;
        result.reserve(loaded);
        const auto executable_path = current_process_image_path_native();
        const auto executable_path_utf8 = executable_path ? detail::wide_to_utf8(*executable_path) : std::nullopt;
        const auto executable_filename_utf8 =
            executable_path ? detail::wide_to_utf8(std::filesystem::path{*executable_path}.filename().wstring())
                            : std::nullopt;
        const auto executable_stem_utf8 =
            executable_path ? detail::wide_to_utf8(std::filesystem::path{*executable_path}.stem().wstring())
                            : std::nullopt;
        /// Compares DbgEng's ASCII module identifiers without changing bytes outside ASCII case-folding.
        /// @param left First DbgEng identifier or executable name.
        /// @param right Second identifier; byte length and ASCII-insensitive spelling must match.
        /// @return True when both identifiers are equal under ASCII case-insensitive comparison.
        const auto equal_ignoring_ascii_case = [](std::string_view left, std::string_view right) {
            return left.size() == right.size() &&
                   std::ranges::equal(left, right, [](unsigned char left_character, unsigned char right_character) {
                       return std::tolower(left_character) == std::tolower(right_character);
                   });
        };
        for (ULONG index = 0; index < loaded; ++index) {
            ULONG64 base{};
            if (const HRESULT status = symbols_.get()->GetModuleByIndex(index, &base); FAILED(status))
                continue;
            DEBUG_MODULE_PARAMETERS parameters{};
            ULONG64 base_array = base;
            if (const HRESULT status = symbols_.get()->GetModuleParameters(1, &base_array, 0, &parameters);
                FAILED(status))
                continue;
            char image[512]{};
            char module_name[512]{};
            char loaded_image[512]{};
            ULONG image_size{};
            ULONG module_size{};
            ULONG loaded_size{};
            static_cast<void>(symbols_.get()->GetModuleNames(index, base, image, sizeof(image), &image_size,
                                                             module_name, sizeof(module_name), &module_size,
                                                             loaded_image, sizeof(loaded_image), &loaded_size));
            std::string module_path = loaded_image[0] != '\0' ? loaded_image : image;
            if (executable_path_utf8 && executable_filename_utf8 && executable_stem_utf8 &&
                module_path.find_first_of("/\\") == std::string::npos &&
                equal_ignoring_ascii_case(module_path, *executable_filename_utf8) &&
                equal_ignoring_ascii_case(module_name, *executable_stem_utf8))
                module_path = *executable_path_utf8;
            result.push_back(model::Module{module_name[0] != '\0' ? module_name : image, std::move(module_path),
                                           core::Address{process_space_, base}, parameters.Size,
                                           parameters.SymbolType != DEBUG_SYMTYPE_NONE &&
                                               parameters.SymbolType != DEBUG_SYMTYPE_DEFERRED});
        }
        return result;
    }

    /// Queries Windows for the selected local process's absolute image path using a temporary query-only handle.
    /// @return Full UTF-16 path when the PID, access check, and path query succeed; otherwise no value.
    [[nodiscard]] std::optional<std::wstring> current_process_image_path_native() {
        ULONG process_id{};
        if (!system_objects_ || FAILED(system_objects_.get()->GetCurrentProcessSystemId(&process_id)))
            return std::nullopt;
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process_id);
        if (process == nullptr)
            return std::nullopt;
        std::wstring image_path(32'768U, L'\0');
        DWORD path_length = static_cast<DWORD>(image_path.size());
        const BOOL queried = QueryFullProcessImageNameW(process, 0, image_path.data(), &path_length);
        CloseHandle(process);
        if (!queried || path_length == 0U)
            return std::nullopt;
        image_path.resize(path_length);
        return image_path;
    }

    /// Resolves a symbol through DbgEng's current module/symbol search context.
    /// @param name NUL-terminated symbol spelling copied from the portable request.
    /// @return Target process-space address, or the native symbol lookup failure.
    [[nodiscard]] core::Result<core::Address> resolve_symbol_native(const std::string& name) {
        ULONG64 offset{};
        const HRESULT status = symbols_.get()->GetOffsetByName(name.c_str(), &offset);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSymbols::GetOffsetByName", status));
        return core::Address{process_space_, offset};
    }

    /// Installs one enabled native code breakpoint and records both directions of its private ID mapping.
    /// @param address Target instruction address; only the offset is passed to DbgEng.
    /// @param kind Portable classification retained in the model even where native kinds map to code breakpoints.
    /// @param one_shot Whether event processing should remove this record after its first hit.
    /// @return Portable breakpoint record, or a native creation/configuration error; partial native setup is released
    /// by RAII.
    [[nodiscard]] core::Result<model::Breakpoint> add_breakpoint_native(core::Address address,
                                                                        model::BreakpointKind kind, bool one_shot) {
        ULONG native_type = DEBUG_BREAKPOINT_CODE;
        if (kind == model::BreakpointKind::hardware)
            native_type = DEBUG_BREAKPOINT_CODE;
        detail::NativePtr<IDebugBreakpoint> native;
        const HRESULT status = control_.get()->AddBreakpoint(native_type, DEBUG_ANY_ID, native.put());
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::AddBreakpoint", status));
        if (const HRESULT offset_status = native.get()->SetOffset(address.offset); FAILED(offset_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetOffset", offset_status));
        if (const HRESULT flags_status = native.get()->SetFlags(DEBUG_BREAKPOINT_ENABLED); FAILED(flags_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetFlags", flags_status));
        ULONG native_id{};
        if (const HRESULT id_status = native.get()->GetId(&native_id); FAILED(id_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::GetId", id_status));
        const model::BreakpointId id{next_breakpoint_id_++};
        model::Breakpoint value{id, kind, address, true, one_shot, 0, {}};
        breakpoints_.emplace(id, value);
        breakpoint_native_.emplace(id, native_id);
        native_to_breakpoint_.emplace(native_id, id);
        return value;
    }

    /// Updates the DbgEng enable bit and then mirrors the committed state in the portable breakpoint record.
    /// @param id Backend-owned breakpoint identity that must still have a native mapping.
    /// @param enabled Desired armed/disarmed state; unrelated native flag bits are preserved.
    /// @return Success after both native and cached updates, or unknown-ID/interface/DbgEng error.
    [[nodiscard]] core::Result<void> set_breakpoint_enabled_native(model::BreakpointId id, bool enabled) {
        const auto iterator = breakpoint_native_.find(id);
        if (iterator == breakpoint_native_.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Unknown debugger code breakpoint identity"));
        auto native = breakpoint_object(iterator->second);
        if (!native)
            return std::unexpected(native.error());
        ULONG flags{};
        if (const HRESULT status = native->get()->GetFlags(&flags); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::GetFlags", status));
        if (enabled)
            flags |= DEBUG_BREAKPOINT_ENABLED;
        else
            flags &= ~DEBUG_BREAKPOINT_ENABLED;
        if (const HRESULT status = native->get()->SetFlags(flags); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetFlags", status));
        breakpoints_.at(id).enabled = enabled;
        return {};
    }

    /// Removes one DbgEng breakpoint and erases its portable record plus both identity mappings.
    /// @param id Backend-owned breakpoint identity; unknown or already removed IDs are rejected.
    /// @return Success after native removal and mapping cleanup, or an ID/native removal error.
    [[nodiscard]] core::Result<void> remove_breakpoint_native(model::BreakpointId id) {
        const auto iterator = breakpoint_native_.find(id);
        if (iterator == breakpoint_native_.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Unknown debugger code breakpoint identity"));
        auto native = breakpoint_object(iterator->second);
        if (!native)
            return std::unexpected(native.error());
        if (const HRESULT status = control_.get()->RemoveBreakpoint(native->get()); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::RemoveBreakpoint", status));
        native_to_breakpoint_.erase(iterator->second);
        breakpoint_native_.erase(iterator);
        breakpoints_.erase(id);
        return {};
    }

    /// Installs a data breakpoint with DbgEng read/write access flags and records its portable identity mappings.
    /// @param address First watched target byte; the address space is represented by this session's process context.
    /// @param size Watched width passed to DbgEng; hardware/provider limits are reported by native setup failure.
    /// @param access Requested read/write mode; execute-only cannot be represented by a data breakpoint.
    /// @return Portable watchpoint record, or unsupported/native setup error.
    [[nodiscard]] core::Result<model::Watchpoint> add_watchpoint_native(core::Address address, std::size_t size,
                                                                        model::WatchpointAccess access) {
        if (access == model::WatchpointAccess::execute)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::unsupported,
                                  "DbgEng data breakpoints cannot represent execute-only watchpoint access",
                                  "Use add_breakpoint for instruction execution stops."));
        detail::NativePtr<IDebugBreakpoint> native;
        const HRESULT status = control_.get()->AddBreakpoint(DEBUG_BREAKPOINT_DATA, DEBUG_ANY_ID, native.put());
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::AddBreakpoint(data)", status));
        if (const HRESULT offset_status = native.get()->SetOffset(address.offset); FAILED(offset_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetOffset(data)", offset_status));
        ULONG flags = access == model::WatchpointAccess::read    ? DEBUG_BREAK_READ
                      : access == model::WatchpointAccess::write ? DEBUG_BREAK_WRITE
                                                                 : DEBUG_BREAK_READ | DEBUG_BREAK_WRITE;
        if (const HRESULT data_status = native.get()->SetDataParameters(static_cast<ULONG>(size), flags);
            FAILED(data_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetDataParameters", data_status));
        if (const HRESULT flags_status = native.get()->SetFlags(DEBUG_BREAKPOINT_ENABLED); FAILED(flags_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetFlags(data)", flags_status));
        ULONG native_id{};
        if (const HRESULT id_status = native.get()->GetId(&native_id); FAILED(id_status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::GetId(data)", id_status));
        const model::WatchpointId id{next_watchpoint_id_++};
        model::Watchpoint value{id, address, size, access, true, 0};
        watchpoints_.emplace(id, value);
        watchpoint_native_.emplace(id, native_id);
        native_to_watchpoint_.emplace(native_id, id);
        return value;
    }

    /// Changes the native enable bit for one data breakpoint while preserving unrelated DbgEng flags.
    /// @param id Backend-owned watchpoint identity that must still have a native mapping.
    /// @param enabled Desired armed/disarmed state.
    /// @return Success after the cached record is updated, or an unknown-ID/interface/DbgEng error.
    [[nodiscard]] core::Result<void> set_watchpoint_enabled_native(model::WatchpointId id, bool enabled) {
        const auto iterator = watchpoint_native_.find(id);
        if (iterator == watchpoint_native_.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Unknown debugger watchpoint identity"));
        auto native = breakpoint_object(iterator->second);
        if (!native)
            return std::unexpected(native.error());
        ULONG flags{};
        if (const HRESULT status = native->get()->GetFlags(&flags); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::GetFlags(data)", status));
        if (enabled)
            flags |= DEBUG_BREAKPOINT_ENABLED;
        else
            flags &= ~DEBUG_BREAKPOINT_ENABLED;
        if (const HRESULT status = native->get()->SetFlags(flags); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugBreakpoint::SetFlags(data)", status));
        watchpoints_.at(id).enabled = enabled;
        return {};
    }

    /// Removes one DbgEng data breakpoint and erases its portable record and identity mappings.
    /// @param id Backend-owned watchpoint identity; unknown or already removed IDs are rejected.
    /// @return Success after native removal and mapping cleanup, or an ID/native removal error.
    [[nodiscard]] core::Result<void> remove_watchpoint_native(model::WatchpointId id) {
        const auto iterator = watchpoint_native_.find(id);
        if (iterator == watchpoint_native_.end())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Unknown debugger watchpoint identity"));
        auto native = breakpoint_object(iterator->second);
        if (!native)
            return std::unexpected(native.error());
        if (const HRESULT status = control_.get()->RemoveBreakpoint(native->get()); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::RemoveBreakpoint(data)", status));
        native_to_watchpoint_.erase(iterator->second);
        watchpoint_native_.erase(iterator);
        watchpoints_.erase(id);
        return {};
    }

    /// Receives DbgEng event callbacks and captures only immutable values before returning.
    class EventCallbacks final : public IDebugEventCallbacks, public detail::CallbackBase {
    public:
        /// Binds callbacks to the session whose mutable state is owned by the engine thread.
        /// @param owner Non-owning session pointer; the session retains this object until after the client releases it.
        explicit EventCallbacks(WinDbgEngSession* owner) : owner_(owner) {}

        /// Implements the COM identity query used by DbgEng callback registration.
        /// @param identifier Requested interface IID.
        /// @param object Receives the supported interface pointer or null on failure; must be non-null.
        /// @return `S_OK` with an added reference for supported IIDs, `E_INVALIDARG` for a null slot, or
        /// `E_NOINTERFACE`.
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID identifier, PVOID* object) override {
            if (object == nullptr)
                return E_INVALIDARG;
            if (identifier == __uuidof(IUnknown) || identifier == __uuidof(IDebugEventCallbacks)) {
                *object = static_cast<IDebugEventCallbacks*>(this);
                AddRef();
                return S_OK;
            }
            *object = nullptr;
            return E_NOINTERFACE;
        }

        /// Adds one COM reference when DbgEng retains this callback object.
        /// @return Updated reference count; object deletion remains owned by the session.
        ULONG STDMETHODCALLTYPE AddRef() override {
            return CallbackBase::AddRef();
        }

        /// Drops one DbgEng-held COM reference without deleting the session-owned callback object.
        /// @return Remaining reference count, clamped to zero by the shared callback base.
        ULONG STDMETHODCALLTYPE Release() override {
            return CallbackBase::Release();
        }

        /// Supplies the event mask for lifecycle, breakpoint, exception, and state notifications translated by this
        /// adapter.
        /// @param mask Required output slot for the event-category bitmask; null is rejected.
        /// @return `S_OK` after writing the mask, or `E_INVALIDARG` for a null output pointer.
        HRESULT STDMETHODCALLTYPE GetInterestMask(PULONG mask) override {
            if (mask == nullptr)
                return E_INVALIDARG;
            *mask = DEBUG_EVENT_BREAKPOINT | DEBUG_EVENT_EXCEPTION | DEBUG_EVENT_CREATE_THREAD |
                    DEBUG_EVENT_EXIT_THREAD | DEBUG_EVENT_CREATE_PROCESS | DEBUG_EVENT_EXIT_PROCESS |
                    DEBUG_EVENT_LOAD_MODULE | DEBUG_EVENT_UNLOAD_MODULE | DEBUG_EVENT_SESSION_STATUS |
                    DEBUG_EVENT_CHANGE_DEBUGGEE_STATE | DEBUG_EVENT_CHANGE_ENGINE_STATE |
                    DEBUG_EVENT_CHANGE_SYMBOL_STATE;
            return S_OK;
        }

        /// Captures the native breakpoint ID for portable lookup and asks DbgEng to stop at the hit.
        /// @param breakpoint Callback-scoped breakpoint interface; null still produces a break status.
        /// @return `DEBUG_STATUS_BREAK` so the engine returns to wait-loop processing.
        HRESULT STDMETHODCALLTYPE Breakpoint(PDEBUG_BREAKPOINT breakpoint) override {
            if (breakpoint != nullptr) {
                ULONG id{};
                if (SUCCEEDED(breakpoint->GetId(&id)))
                    owner_->on_breakpoint(id);
            }
            return DEBUG_STATUS_BREAK;
        }

        /// Ignores fine-grained debuggee-state changes because the completed wait publishes one coherent stop.
        /// @param flags Native state-change bitmask, intentionally not translated into separate public events.
        /// @param argument Native change-specific value, not retained beyond this callback.
        /// @return `DEBUG_STATUS_NO_CHANGE`; this callback does not alter target execution.
        HRESULT STDMETHODCALLTYPE ChangeDebuggeeState([[maybe_unused]] ULONG flags,
                                                      [[maybe_unused]] ULONG64 argument) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores engine configuration changes that do not represent a target stop or lifecycle event.
        /// @param flags Native engine-state bitmask, intentionally not exposed by the portable contract.
        /// @param argument Native change-specific value, not retained beyond this callback.
        /// @return `DEBUG_STATUS_NO_CHANGE`; event completion remains owned by the wait loop.
        HRESULT STDMETHODCALLTYPE ChangeEngineState([[maybe_unused]] ULONG flags,
                                                    [[maybe_unused]] ULONG64 argument) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores symbol-cache changes because portable module and source metadata are refreshed on demand.
        /// @param flags Native symbol-state bitmask, intentionally not retained.
        /// @param argument Native change-specific value, intentionally not retained.
        /// @return `DEBUG_STATUS_NO_CHANGE`; no target stop is requested.
        HRESULT STDMETHODCALLTYPE ChangeSymbolState([[maybe_unused]] ULONG flags,
                                                    [[maybe_unused]] ULONG64 argument) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Marks process creation for a safe process snapshot query after the current wait returns.
        /// @param image_file_handle Native image-file handle value, not retained by this adapter.
        /// @param process_handle Native process handle value, not retained because the client owns target lifetime.
        /// @param base_offset Target image base captured later by process/module queries.
        /// @param module_size Image extent; module details are emitted through the dedicated module callback.
        /// @param module_name DbgEng module label, not copied by this lifecycle callback.
        /// @param image_name Native image name, not copied by this lifecycle callback.
        /// @param checksum PE checksum metadata not exposed by the generic process-created event.
        /// @param time_date_stamp PE timestamp metadata not exposed by the generic process-created event.
        /// @param initial_thread_handle Native initial-thread handle value left under DbgEng ownership.
        /// @param thread_data_offset Target thread-data address not needed for the generic snapshot.
        /// @param start_offset Target initial-thread start address not needed for process identity publication.
        /// @return `DEBUG_STATUS_NO_CHANGE`; snapshot work is deferred until after callback return.
        HRESULT STDMETHODCALLTYPE CreateProcess(
            [[maybe_unused]] ULONG64 image_file_handle, [[maybe_unused]] ULONG64 process_handle,
            [[maybe_unused]] ULONG64 base_offset, [[maybe_unused]] ULONG module_size,
            [[maybe_unused]] PCSTR module_name, [[maybe_unused]] PCSTR image_name, [[maybe_unused]] ULONG checksum,
            [[maybe_unused]] ULONG time_date_stamp, [[maybe_unused]] ULONG64 initial_thread_handle,
            [[maybe_unused]] ULONG64 thread_data_offset, [[maybe_unused]] ULONG64 start_offset) override {
            owner_->on_process_created();
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Buffers thread creation so its identity can be refreshed after `WaitForEvent` returns.
        /// @param handle Native thread handle value owned by DbgEng, not retained by the session.
        /// @param data_offset Target thread data address not needed for portable thread identity.
        /// @param start_offset Thread start address used to recognize the expected remote loader call.
        /// @return Break during internal loading or when configured to stop on thread events; otherwise no change.
        HRESULT STDMETHODCALLTYPE CreateThread([[maybe_unused]] ULONG64 handle, [[maybe_unused]] ULONG64 data_offset,
                                               ULONG64 start_offset) override {
            owner_->on_thread_created(start_offset);
            return (owner_->runtime_library_load_ || owner_->options_.stop_on_thread_events) ? DEBUG_STATUS_BREAK
                                                                                             : DEBUG_STATUS_NO_CHANGE;
        }

        /// Copies exception code/address before DbgEng invalidates the callback record and applies stop policy.
        /// @param exception Callback-owned exception record; null is tolerated and creates no copied payload.
        /// @param first_chance Nonzero for first-chance delivery; policy may continue ordinary first-chance exceptions.
        /// @return Break for the initial system breakpoint, a second-chance exception, or configured first-chance
        /// stops.
        HRESULT STDMETHODCALLTYPE Exception(PEXCEPTION_RECORD64 exception, ULONG first_chance) override {
            if (exception != nullptr)
                owner_->on_exception(*exception, first_chance);
            return owner_->initial_system_breakpoint_seen_ || first_chance == 0 ||
                           owner_->options_.stop_on_first_chance_exceptions
                       ? DEBUG_STATUS_BREAK
                       : DEBUG_STATUS_NO_CHANGE;
        }

        /// Captures process exit status without querying DbgEng reentrantly.
        /// @param exit_code Native process exit code copied into the pending exit event.
        /// @return `DEBUG_STATUS_BREAK` so the engine loop can publish the terminal state.
        HRESULT STDMETHODCALLTYPE ExitProcess(ULONG exit_code) override {
            owner_->on_process_exited(exit_code);
            return DEBUG_STATUS_BREAK;
        }

        /// Captures thread exit status until post-wait event-thread mapping is available.
        /// @param exit_code Native thread exit code retained for the portable exit event.
        /// @return Break during remote loading or when configured to stop on thread events; otherwise no change.
        HRESULT STDMETHODCALLTYPE ExitThread(ULONG exit_code) override {
            owner_->on_thread_exited(exit_code);
            return (owner_->runtime_library_load_ || owner_->options_.stop_on_thread_events) ? DEBUG_STATUS_BREAK
                                                                                             : DEBUG_STATUS_NO_CHANGE;
        }

        /// Copies module identity and range into the generic queue without symbol queries in callback context.
        /// @param image_file_handle Native file handle value, ignored because path metadata is sufficient here.
        /// @param base_offset Target image base copied into the module event.
        /// @param module_size Target image extent copied into the module event.
        /// @param module_name DbgEng module name; null handling occurs in the owner callback.
        /// @param image_name DbgEng image name/path; null handling occurs in the owner callback.
        /// @param checksum PE checksum not represented by the portable module contract.
        /// @param time_date_stamp PE timestamp not represented by the portable module contract.
        /// @return Break only when shared-library events are configured to stop outside an internal load.
        HRESULT STDMETHODCALLTYPE LoadModule(ULONG64 image_file_handle, ULONG64 base_offset, ULONG module_size,
                                             PCSTR module_name, PCSTR image_name, ULONG checksum,
                                             ULONG time_date_stamp) override {
            static_cast<void>(image_file_handle);
            static_cast<void>(checksum);
            static_cast<void>(time_date_stamp);
            owner_->on_module_loaded(base_offset, module_size, module_name, image_name);
            return (owner_->options_.stop_on_shared_library_events && !owner_->runtime_library_load_)
                       ? DEBUG_STATUS_BREAK
                       : DEBUG_STATUS_NO_CHANGE;
        }

        /// Captures an unload event using callback values only; it does not query symbols after unload.
        /// @param image_base_name Callback-owned module label copied by the session before return.
        /// @param base_offset Target base address of the image that has just unloaded.
        /// @return `DEBUG_STATUS_NO_CHANGE`; module unload alone does not force a stop.
        HRESULT STDMETHODCALLTYPE UnloadModule(PCSTR image_base_name, ULONG64 base_offset) override {
            owner_->on_module_unloaded(base_offset, image_base_name);
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores session bookkeeping statuses that do not identify a portable target stop.
        /// @param status Native DbgEng session status, intentionally not surfaced as a target lifecycle event.
        /// @return `DEBUG_STATUS_NO_CHANGE`; the wait loop owns stop completion.
        HRESULT STDMETHODCALLTYPE SessionStatus([[maybe_unused]] ULONG status) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Converts a DbgEng system error into a generic exception event using scalar callback data only.
        /// @param error Native system error recorded as the portable exception code.
        /// @param level Native severity level, not represented in the portable exception model.
        /// @return `DEBUG_STATUS_BREAK` so the caller can inspect the reported system error.
        HRESULT STDMETHODCALLTYPE SystemError(ULONG error, ULONG level) override {
            model::DebugException exception{error, core::Address{owner_->process_space_, 0}, false,
                                            "DbgEng system error"};
            owner_->emit_event(model::DebugEvent{0U, model::EventKind::exception, model::ExceptionEvent {
                                                     owner_->current_process_id_,
                                                     owner_->current_thread_id_,
                                                     exception
                                                 }});
            static_cast<void>(level);
            return DEBUG_STATUS_BREAK;
        }

    private:
        /// Non-owning callback target; session teardown releases the client before destroying this adapter.
        WinDbgEngSession* owner_;
    };

    /// Suppresses DbgEng diagnostic output so native text cannot leak into the generic debugger API.
    class OutputCallbacks final : public IDebugOutputCallbacks, public detail::CallbackBase {
    public:
        /// Constructs a sink that intentionally discards engine output so only target stdout/stderr reach clients.
        OutputCallbacks() = default;

        /// Implements the COM identity query used by DbgEng output-callback registration.
        /// @param identifier Requested interface IID.
        /// @param object Receives the supported interface pointer or null on failure; must be non-null.
        /// @return `S_OK` with an added reference for supported IIDs, `E_INVALIDARG` for a null slot, or
        /// `E_NOINTERFACE`.
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID identifier, PVOID* object) override {
            if (object == nullptr)
                return E_INVALIDARG;
            if (identifier == __uuidof(IUnknown) || identifier == __uuidof(IDebugOutputCallbacks)) {
                *object = static_cast<IDebugOutputCallbacks*>(this);
                AddRef();
                return S_OK;
            }
            *object = nullptr;
            return E_NOINTERFACE;
        }

        /// Adds one COM reference when DbgEng retains this output callback object.
        /// @return Updated reference count; object deletion remains owned by the session.
        ULONG STDMETHODCALLTYPE AddRef() override {
            return CallbackBase::AddRef();
        }

        /// Drops one DbgEng-held COM reference without deleting the session-owned callback object.
        /// @return Remaining reference count, clamped to zero by the shared callback base.
        ULONG STDMETHODCALLTYPE Release() override {
            return CallbackBase::Release();
        }

        /// Discards native engine output because target stdout/stderr use private pipes at the portable boundary.
        /// @param mask DbgEng output-category flags, ignored because native engine text is not forwarded.
        /// @param text Callback-scoped diagnostic text; intentionally neither retained nor logged.
        /// @return `S_OK` to allow DbgEng output processing to continue.
        HRESULT STDMETHODCALLTYPE Output([[maybe_unused]] ULONG mask, [[maybe_unused]] PCSTR text) override {
            return S_OK;
        }
    };
#else
    /// Reports that process queries are unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error; no target data is available.
    [[nodiscard]] core::Result<model::Process> current_process_native() const {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that process enumeration is unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that thread enumeration is unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that thread selection is unavailable on non-Windows builds.
    /// @param thread Requested portable thread identity; ignored because this build has no native DbgEng provider.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> select_thread_native([[maybe_unused]] model::ThreadId thread) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that current-thread queries are unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::ThreadId> current_thread_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that register enumeration is unavailable on non-Windows builds.
    /// @param thread Optional context selector; ignored because this build has no target register provider.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::Register>>
    registers_native([[maybe_unused]] std::optional<model::ThreadId> thread) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that single-register reads are unavailable on non-Windows builds.
    /// @param name Requested register spelling; ignored because no native register interface exists here.
    /// @param thread Optional target thread context; ignored on this unsupported platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::RegisterValue>
    read_register_native([[maybe_unused]] const std::string& name,
                         [[maybe_unused]] std::optional<model::ThreadId> thread) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that bulk register reads are unavailable on non-Windows builds.
    /// @param thread Optional target thread context; ignored because no native register interface exists here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers_native([[maybe_unused]] std::optional<model::ThreadId> thread) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that instruction-pointer queries are unavailable on non-Windows builds.
    /// @param thread Optional target thread context; ignored because no native register interface exists here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer_native([[maybe_unused]] std::optional<model::ThreadId> thread) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that target-memory reads are unavailable on non-Windows builds.
    /// @param address Target address requested by the caller; it cannot be inspected on this platform.
    /// @param size Requested transfer length, ignored because the provider is unavailable.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory_native([[maybe_unused]] core::Address address,
                                                                           [[maybe_unused]] std::size_t size) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that target-memory writes are unavailable on non-Windows builds.
    /// @param address Target address requested by the caller; no memory is modified.
    /// @param bytes Requested immutable payload; it is not read or copied on this platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> write_memory_native([[maybe_unused]] core::Address address,
                                                         [[maybe_unused]] const std::vector<core::Byte>& bytes) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that target memory-region enumeration is unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that target stack walking is unavailable on non-Windows builds.
    /// @param thread Optional target thread selector, ignored on this platform.
    /// @param maximum_frames Requested frame cap, ignored because no stack provider is available.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::StackFrame>>
    stack_trace_native([[maybe_unused]] std::optional<model::ThreadId> thread,
                       [[maybe_unused]] std::size_t maximum_frames) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native source lookup is unavailable without the Windows DbgEng provider.
    /// @param path Requested source path; no symbol search occurs in this stub.
    /// @param line One-based source line requested by the caller.
    /// @param module_base Optional disambiguating module address, ignored on this platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_native_source_line_native([[maybe_unused]] const std::string& path, [[maybe_unused]] std::uint32_t line,
                                      [[maybe_unused]] std::optional<core::Address> module_base) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native frame variables are unavailable without Windows PDB scope services.
    /// @param thread Thread owning the requested frame; no context selection occurs in this stub.
    /// @param frame_level Zero-based stack depth requested by the caller.
    /// @param scope Requested locals/arguments/children view, unsupported without a PDB scope.
    /// @param expression Optional parent expression for child enumeration; it is not evaluated here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::NativeVariable>>
    native_frame_variables_native([[maybe_unused]] const model::ThreadId& thread,
                                  [[maybe_unused]] std::uint32_t frame_level,
                                  [[maybe_unused]] model::NativeVariableScope scope,
                                  [[maybe_unused]] const std::optional<std::string>& expression) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native expression evaluation is unavailable without Windows PDB scope services.
    /// @param thread Thread owning the requested frame; no context selection occurs in this stub.
    /// @param frame_level Zero-based stack depth requested by the caller.
    /// @param expression C++ expression that is not evaluated on this platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::NativeVariable>
    evaluate_native_expression_native([[maybe_unused]] const model::ThreadId& thread,
                                      [[maybe_unused]] std::uint32_t frame_level,
                                      [[maybe_unused]] const std::string& expression) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native source stepping is unavailable without the Windows DbgEng provider.
    /// @param step_into Requested source-level call behavior; no target execution is started here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> begin_source_line_step([[maybe_unused]] bool step_into) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that module enumeration is unavailable on non-Windows builds.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that symbol resolution is unavailable on non-Windows builds.
    /// @param name Requested symbol spelling; no symbol provider is available in this stub.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<core::Address> resolve_symbol_native([[maybe_unused]] const std::string& name) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoints are unavailable on non-Windows builds.
    /// @param address Requested target instruction address; no breakpoint is installed.
    /// @param kind Portable code-breakpoint category that cannot be mapped without DbgEng.
    /// @param one_shot Requested removal policy, ignored on this unsupported platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::Breakpoint> add_breakpoint_native([[maybe_unused]] core::Address address,
                                                                        [[maybe_unused]] model::BreakpointKind kind,
                                                                        [[maybe_unused]] bool one_shot) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoint updates are unavailable on non-Windows builds.
    /// @param id Portable breakpoint identity requested for update.
    /// @param enabled Desired armed state; no native or cached state changes here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> set_breakpoint_enabled_native([[maybe_unused]] model::BreakpointId id,
                                                                   [[maybe_unused]] bool enabled) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoint removal is unavailable on non-Windows builds.
    /// @param id Portable breakpoint identity requested for removal; no mapping is changed here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> remove_breakpoint_native([[maybe_unused]] model::BreakpointId id) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that data watchpoints are unavailable on non-Windows builds.
    /// @param address First requested target byte; no data breakpoint is installed.
    /// @param size Requested watched width, ignored without a provider.
    /// @param access Requested read/write access mode, unsupported on this platform.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<model::Watchpoint>
    add_watchpoint_native([[maybe_unused]] core::Address address, [[maybe_unused]] std::size_t size,
                          [[maybe_unused]] model::WatchpointAccess access) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that watchpoint updates are unavailable on non-Windows builds.
    /// @param id Portable watchpoint identity requested for update.
    /// @param enabled Desired armed state; no native or cached state changes here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> set_watchpoint_enabled_native([[maybe_unused]] model::WatchpointId id,
                                                                   [[maybe_unused]] bool enabled) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that watchpoint removal is unavailable on non-Windows builds.
    /// @param id Portable watchpoint identity requested for removal; no mapping is changed here.
    /// @return The shared unsupported-platform error.
    [[nodiscard]] core::Result<void> remove_watchpoint_native([[maybe_unused]] model::WatchpointId id) {
        return std::unexpected(detail::unsupported_platform());
    }
#endif

    /// Immutable identity used to reject runtime-library requests aimed at another session.
    model::SessionId id_;
    /// Launch and stop behavior retained for the lifetime of this target session.
    model::SessionOptions options_;
    /// Lock-free lifecycle snapshot published to API callers without entering DbgEng.
    std::atomic<model::SessionState> state_{model::SessionState::created};
    /// Rejects duplicate run/step waits before they queue behind DbgEng's blocking event wait.
    std::atomic_bool execution_wait_admitted_{};
    /// Stops queue admission and both worker loops during destruction.
    std::atomic_bool stopping_{};
    /// Sole owner of DbgEng interfaces and serialized native target operations.
    std::jthread engine_;
#ifdef _WIN32
    /// Worker allowed to interrupt a blocking DbgEng wait from outside the engine thread.
    std::jthread interrupt_;
    /// Protects interrupt requests and the optional wait deadline shared with the interrupt worker.
    std::mutex interrupt_mutex_;
    /// Wakes the interrupt worker for pause, timeout changes, or shutdown.
    std::condition_variable interrupt_condition_;
    /// Coalesced cross-thread request consumed by the interrupt worker.
    bool interrupt_requested_{};
    /// Monotonic identity assigned to each new DbgEng event wait; protected by `interrupt_mutex_`.
    std::uint64_t next_execution_wait_id_{};
    /// Identity of the active `WaitForEvent` generation, or zero when the engine is outside that wait.
    std::uint64_t active_execution_wait_id_{};
    /// Generation captured by the most recent queued interrupt, preventing stale requests from reaching later waits.
    std::uint64_t interrupt_requested_wait_id_{};
    /// Deadline for the current execution wait; absent means no watchdog is armed.
    std::optional<std::chrono::steady_clock::time_point> deadline_;
    /// Cross-thread timeout latch consumed after `WaitForEvent` returns to its owner thread.
    std::atomic_bool timeout_requested_{};
#endif
    /// Protects queue admission and command transfer between API callers and the engine thread.
    mutable std::mutex queue_mutex_;
    /// Wakes the engine thread when a command arrives or shutdown begins.
    std::condition_variable queue_condition_;
    /// FIFO commands whose native work must remain serialized on `engine_`.
    std::deque<QueuedCommand> commands_;
    /// Events captured by native callbacks and awaiting safe, post-callback sink dispatch.
    std::deque<model::DebugEvent> sink_events_;
    /// Shared event sequence/history/sink state; output readers may keep it alive after session teardown.
    std::shared_ptr<detail::EventDelivery> event_delivery_{std::make_shared<detail::EventDelivery>()};
    /// Sole pending run/step task completed by the next translated target stop.
    std::optional<PendingWait> pending_;
    /// Separate pause waiter that may join an already active DbgEng wait.
    std::optional<PendingWait> pause_pending_;
    /// Engine-thread flag indicating that `pump_event` must consume the next native event.
    bool waiting_for_event_{};
    /// Engine-thread pause state applied when the next wait returns.
    bool pause_requested_{};
    /// Atomic hint set by API callers so callback handling can classify an interrupt as a user pause.
    std::atomic_bool pause_requested_hint_{};
    /// Fallback stop kind used when the native callback supplied no more specific reason.
    model::StopReasonKind expected_stop_kind_{model::StopReasonKind::unknown};
    /// Last callback-derived stop payload accumulated before event pumping finalizes the stop.
    model::StopReason last_stop_reason_;
    /// Reserved snapshot for target-context lifecycle restoration; no current transition writes this field.
    model::SessionState state_before_target_{};
    /// Defers the process-created snapshot query until callbacks have returned from DbgEng.
    bool process_created_pending_{};
    /// Distinguishes the launch-time system breakpoint from an application breakpoint.
    bool initial_system_breakpoint_seen_{};
    /// Buffered process-exit signal used to classify the final execution state and stop reason.
    bool process_exited_{};
    /// Indicates that one create/exit thread callback is buffered for post-wait processing.
    bool thread_event_pending_{};
    /// Kind of the currently buffered thread lifecycle callback.
    ThreadEventKind thread_event_kind_{ThreadEventKind::none};
    /// Start offset attached to a buffered thread-create callback for remote-loader matching.
    std::uintptr_t thread_event_start_{};
    /// Exit status attached to a buffered thread-exit callback.
    std::uint32_t thread_exit_code_{};
#ifdef _WIN32
    /// System thread ID mapped from DbgEng's most recent event-thread engine index.
    std::optional<DWORD> event_thread_system_id_;
#endif
    /// Active asynchronous injection state and the native resources retained through safe completion.
    std::optional<RuntimeLibraryOperation> runtime_library_load_;
    /// Executable path used to locate the launched image's on-disk PE entry-point RVA.
    std::filesystem::path launch_program_path_;
    /// Marks a new launch whose loader initialization must finish before runtime injection.
    bool launch_entrypoint_pending_{};
    /// Temporary caller-return breakpoint identity used to implement step-out.
    std::optional<model::BreakpointId> temporary_step_out_breakpoint_;
    /// One-shot breakpoint IDs removed after the corresponding stop has been published.
    std::vector<model::BreakpointId> temporary_breakpoints_to_remove_;
    /// Next backend-owned portable breakpoint identity; zero is never assigned.
    std::uint64_t next_breakpoint_id_{1};
    /// Next backend-owned portable watchpoint identity; zero is never assigned.
    std::uint64_t next_watchpoint_id_{1};
    /// Cached selected process identity used by events that cannot safely query DbgEng in callbacks.
    model::ProcessId current_process_id_;
    /// Cached selected thread identity used by stop reasons and callback translation.
    model::ThreadId current_thread_id_;
    /// Address-space label attached to all target virtual addresses emitted by this session.
    core::AddressSpaceId process_space_{"process"};
    /// Portable code-breakpoint records keyed by backend-owned IDs.
    std::unordered_map<model::BreakpointId, model::Breakpoint> breakpoints_;
    /// Mapping from portable code-breakpoint IDs to DbgEng's session-local IDs.
    std::unordered_map<model::BreakpointId, ULONG> breakpoint_native_;
    /// Reverse mapping used by native breakpoint callbacks to find portable records.
    std::unordered_map<ULONG, model::BreakpointId> native_to_breakpoint_;
    /// Portable data-breakpoint records keyed by backend-owned IDs.
    std::unordered_map<model::WatchpointId, model::Watchpoint> watchpoints_;
    /// Mapping from portable watchpoint IDs to DbgEng's session-local IDs.
    std::unordered_map<model::WatchpointId, ULONG> watchpoint_native_;
    /// Reverse mapping used by native data-breakpoint callbacks to find portable records.
    std::unordered_map<ULONG, model::WatchpointId> native_to_watchpoint_;

#ifdef _WIN32
    /// True only when this thread successfully entered the COM multithreaded apartment.
    bool com_initialized_{};
    /// Previous DbgEng code level restored after one source-line stepping operation.
    std::optional<ULONG> previous_code_level_;
    /// Resolves source, module, and frame values through the session-owned symbol interface on this engine thread.
    PdbSymbolReader pdb_symbols_;
    /// Base client interface owning the session's native DbgEng connection.
    detail::NativePtr<IDebugClient> client_;
    /// Execution-control interface used for waits, stepping, status, and breakpoint management.
    detail::NativePtr<IDebugControl2> control_;
    /// Register interface used to enumerate and read target register values.
    detail::NativePtr<IDebugRegisters> registers_;
    /// Data-space interface used to read/write target memory and query virtual mappings.
    detail::NativePtr<IDebugDataSpaces2> data_spaces_;
    /// Symbol interface borrowed by `pdb_symbols_` and used for modules, names, and source metadata.
    detail::NativePtr<IDebugSymbols3> symbols_;
    /// System-object interface for process/thread enumeration and selection.
    detail::NativePtr<IDebugSystemObjects> system_objects_;
    /// Extended system-object interface for event-thread identification.
    detail::NativePtr<IDebugSystemObjects2> system_objects2_;
    /// Event callback owner retained until the DbgEng client has released all callback references.
    std::unique_ptr<EventCallbacks> event_callbacks_;
    /// Output callback owner that suppresses native diagnostic text from the portable API.
    std::unique_ptr<OutputCallbacks> output_callbacks_;
#endif
};

/// Factory for portable debugger sessions backed by the Windows DbgEng engine.
/// Each created session owns its own client, callback set, engine thread, and process/thread identity mappings.
class WinDbgEngDebugger final : public api::IDebugger {
public:
    /// Creates an empty backend factory; DbgEng is initialized per session.
    WinDbgEngDebugger() = default;

    /// Allocates a unique session and starts its isolated engine thread.
    /// @param options Target description and behavior options moved into the new session.
    /// @return Shared portable session interface, or a structured diagnostic when initialization fails.
    [[nodiscard]] core::Result<std::shared_ptr<api::IDebugSession>>
    create_session(model::SessionOptions options) override {
        try {
            static std::atomic<std::uint64_t> next_session{1};
            return std::shared_ptr<api::IDebugSession>(
                std::make_shared<WinDbgEngSession>(model::SessionId{next_session.fetch_add(1)}, std::move(options)));
        } catch (const std::exception& error) {
            return std::unexpected(detail::native_error("create session", error.what()));
        } catch (...) {
            return std::unexpected(detail::native_error("create session", "unknown exception"));
        }
    }
};

/// Constructs the Windows DbgEng service behind the backend-independent debugger interface.
/// @return A debugger factory on Windows, or the shared unsupported-platform diagnostic elsewhere.
[[nodiscard]] inline core::Result<std::shared_ptr<api::IDebugger>> create_win_dbg_eng() {
#ifndef _WIN32
    return std::unexpected(detail::unsupported_platform());
#else
    return std::shared_ptr<api::IDebugger>(std::make_shared<WinDbgEngDebugger>());
#endif
}

} // namespace recode::services::debugger::win_dbg_eng
