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
import recode.runtime.telemetry;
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
namespace telemetry = recode::runtime::telemetry;

namespace detail {

/// Builds a diagnostic that retains native information without exposing it in a contract type.
[[nodiscard]] inline core::Error native_error(std::string_view operation, std::string detail) {
    return core::Error::make(
        core::DiagnosticCode::resource_unavailable,
        "WinDbgEng " + std::string(operation) + " failed: " + std::move(detail),
        "Verify that the Windows debugging tools are installed and that the target is accessible.");
}

/// Returns a stable error for a backend unavailable on the current platform.
[[nodiscard]] inline core::Error unsupported_platform() {
    return core::Error::make(core::DiagnosticCode::unsupported,
                             "WinDbgEng is available only on Windows builds with DbgEng installed.",
                             "Use a debugger backend appropriate for the current platform.");
}

/// Returns an error for a lifecycle operation that cannot run in the current state.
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

    /// Drains retained events while excluding asynchronous process-output readers.
    /// @return Events in sequence order, leaving the bounded history empty.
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

    /// Copies the current subscriber so user callbacks run without holding event-history state.
    /// @return A callable snapshot, or an empty callback when no subscriber is installed.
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

/// Converts an HRESULT to an English diagnostic while preserving its numeric value.
[[nodiscard]] inline core::Error hresult_error(std::string_view operation, HRESULT result) {
    std::ostringstream text;
    text << "HRESULT 0x" << std::hex << static_cast<unsigned long>(result);
    return native_error(operation, text.str());
}

/// Converts validated UTF-8 launch arguments to UTF-16 for DbgEng's wide process-creation API.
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

/// Converts a Windows executable path to UTF-8 for the portable debugger contract.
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

/// Owns one COM-like DbgEng interface and releases it exactly once.
template <class Interface> class NativePtr final {
public:
    /// Constructs an empty native interface owner.
    NativePtr() = default;

    /// Releases the owned interface at scope exit.
    ~NativePtr() {
        reset();
    }

    /// Prevents accidental interface copying.
    NativePtr(const NativePtr&) = delete;

    /// Prevents accidental interface copying.
    NativePtr& operator=(const NativePtr&) = delete;

    /// Transfers interface ownership from another owner.
    NativePtr(NativePtr&& other) noexcept : pointer_(std::exchange(other.pointer_, nullptr)) {}

    /// Releases the current interface and takes ownership from another owner.
    NativePtr& operator=(NativePtr&& other) noexcept {
        if (this != &other) {
            reset();
            pointer_ = std::exchange(other.pointer_, nullptr);
        }
        return *this;
    }

    /// Returns the raw interface pointer for an engine-thread-only call.
    [[nodiscard]] Interface* get() const noexcept {
        return pointer_;
    }

    /// Provides a pointer slot for native factory/query calls.
    [[nodiscard]] Interface** put() noexcept {
        reset();
        return &pointer_;
    }

    /// Releases the interface and clears this owner.
    void reset() noexcept {
        if (pointer_ != nullptr) {
            pointer_->Release();
            pointer_ = nullptr;
        }
    }

    /// Reports whether an interface is currently owned.
    [[nodiscard]] explicit operator bool() const noexcept {
        return pointer_ != nullptr;
    }

private:
    Interface* pointer_{};
};

/// Owns a Windows kernel handle used only inside the debugger service boundary.
class ScopedHandle final {
public:
    /// Takes exclusive ownership of the supplied kernel handle.
    explicit ScopedHandle(HANDLE handle = nullptr) noexcept : handle_(handle) {}

    /// Closes the owned handle once when the scope ends.
    ~ScopedHandle() {
        reset();
    }

    /// Prevents two objects from closing the same native handle.
    ScopedHandle(const ScopedHandle&) = delete;

    /// Prevents copying native handle ownership.
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    /// Transfers ownership without closing the handle.
    ScopedHandle(ScopedHandle&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}

    /// Closes the current handle and transfers ownership from another object.
    ScopedHandle& operator=(ScopedHandle&& other) noexcept {
        if (this != &other) {
            reset();
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    /// Returns the native handle without transferring ownership.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

    /// Releases ownership and returns the raw handle.
    [[nodiscard]] HANDLE release() noexcept {
        return std::exchange(handle_, nullptr);
    }

    /// Closes the current handle and clears ownership.
    void reset(HANDLE handle = nullptr) noexcept {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            static_cast<void>(CloseHandle(handle_));
        handle_ = handle;
    }

    /// Reports whether the handle is valid for Windows API calls.
    [[nodiscard]] explicit operator bool() const noexcept {
        return handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE;
    }

private:
    HANDLE handle_{};
};

/// Serializes process-global standard-handle changes made around DbgEng process creation.
[[nodiscard]] inline std::mutex& process_standard_handle_mutex() noexcept {
    static std::mutex mutex;
    return mutex;
}

/// Temporarily gives DbgEng private child standard handles without inheriting backend RPC pipe handles.
class ScopedStandardHandleRedirect final {
public:
    /// Redirects standard input/output/error while retaining each original handle's inheritance flag.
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

    /// Restores the backend's original standard handles before the next RPC write.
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
    /// Checks whether a standard handle's inheritance metadata has already been saved.
    /// @param handle Handle whose identity is compared against previously saved originals.
    /// @return True when the handle is already represented in the restoration arrays.
    [[nodiscard]] bool contains(HANDLE handle) const noexcept {
        for (std::size_t index = 0U; index < inherited_count_; ++index) {
            if (inherited_handles_[index] == handle)
                return true;
        }
        return false;
    }

    /// Restores process handles once, including partially prepared constructor failures.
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
    /// Number of original handle flags saved for restoration.
    std::size_t inherited_count_{};
    /// Win32 error captured before restoration can change last-error state.
    DWORD error_{};
    /// True only after all three child standard handles were installed.
    bool redirected_{};
    /// Guards against restoring handle state more than once.
    bool restored_{};
};

/// Owns both ends of one anonymous pipe used for a child standard stream.
/// The read end is private to the backend; the write end is inherited temporarily by the debuggee.
struct ProcessOutputPipe final {
    /// Non-inheritable parent read end consumed by the asynchronous stream reader.
    ScopedHandle reader;
    /// Inheritable child write end assigned through the standard-handle table.
    ScopedHandle writer;
};

/// Creates an anonymous stream pipe while keeping its read end private to the debugger process.
/// @param stream Standard stream name used to produce an actionable creation diagnostic.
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
/// Invalid byte sequences are replaced so DAP consumers always receive valid UTF-8 text.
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

/// Reads a standard-stream pipe, repairs invalid UTF-8, and publishes chunks without logging target text.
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

/// Starts one reader whose shared event channel can outlive a detached target process.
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

/// Carries the base and image size of a process module discovered from Toolhelp.
struct RemoteModule final {
    std::uintptr_t base{};
    std::size_t size{};
};

/// Canonicalizes a Windows path for case-insensitive module identity checks.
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

/// Compares canonical Windows paths without treating case as significant.
[[nodiscard]] inline bool same_path(std::wstring_view left, std::wstring_view right) noexcept {
    return left.size() <= static_cast<std::size_t>((std::numeric_limits<int>::max)()) &&
           right.size() <= static_cast<std::size_t>((std::numeric_limits<int>::max)()) &&
           CompareStringOrdinal(left.data(), static_cast<int>(left.size()), right.data(),
                                static_cast<int>(right.size()), TRUE) == CSTR_EQUAL;
}

/// Finds one target-process module by canonical image path without assuming matching virtual addresses.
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

/// Resolves a local Windows function in the matching target-process module using its export RVA.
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

/// Resolves one patch export RVA without running the DLL's DllMain or static initializers in the backend.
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

/// Detects a loaded module by exact normalized path for idempotent patch requests.
[[nodiscard]] inline std::optional<RemoteModule> find_loaded_library(DWORD process_id, const std::wstring& image_path) {
    return find_remote_module(process_id, image_path);
}

/// Converts a checked numeric process identity to a Win32 process ID.
[[nodiscard]] inline std::optional<DWORD> parse_process_id(std::string_view value) noexcept {
    DWORD process_id{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), process_id);
    if (error != std::errc{} || end != value.data() + value.size() || process_id == 0)
        return std::nullopt;
    return process_id;
}

/// Reads the PE machine field without mapping or executing the candidate runtime library.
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

/// Reports whether a target process uses the x64 ABI supported by this loader implementation.
[[nodiscard]] inline bool is_x64_process(HANDLE process) noexcept {
    USHORT process_machine{};
    USHORT native_machine{};
    if (!IsWow64Process2(process, &process_machine, &native_machine))
        return false;
    const USHORT effective_machine = process_machine == IMAGE_FILE_MACHINE_UNKNOWN ? native_machine : process_machine;
    return effective_machine == IMAGE_FILE_MACHINE_AMD64;
}

/// Returns a structured runtime-library failure that never exposes native handles or binary contents.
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

    /// Increments the COM-style callback reference count.
    ULONG AddRef() noexcept {
        return ++references_;
    }

    /// Decrements the COM-style callback reference count without deleting the member object.
    ULONG Release() noexcept {
        return references_ > 0 ? --references_ : 0;
    }

private:
    std::atomic<ULONG> references_{1};
};

#endif

} // namespace detail

/// Implements one backend-independent debugger session on a dedicated DbgEng thread.
class WinDbgEngSession final : public api::IDebugSession {
public:
    /// Starts DbgEng on its dedicated engine thread and validates initialization before returning.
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

    /// Requests the engine thread to stop and releases DbgEng after all callbacks are unregistered.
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

    /// Returns the stable session identity.
    [[nodiscard]] model::SessionId identity() const noexcept override {
        return id_;
    }

    /// Returns the cached lifecycle state without entering DbgEng from the caller thread.
    [[nodiscard]] model::SessionState state() const noexcept override {
        return state_.load(std::memory_order_acquire);
    }

    /// Queues launch and completes only after DbgEng has delivered its initial stop event.
    [[nodiscard]] api::Task<core::Result<model::Process>> launch(model::LaunchRequest request,
                                                                 api::OperationContext context) override {
        return enqueue_wait<model::Process>([this, request = std::move(request)] { return begin_launch(request); },
                                            [this](const model::StopReason&) { return current_process_native(); },
                                            std::move(context));
    }

    /// Queues attach and completes only after WaitForEvent has returned the attach stop.
    [[nodiscard]] api::Task<core::Result<model::Process>> attach(model::AttachRequest request,
                                                                 api::OperationContext context) override {
        return enqueue_wait<model::Process>([this, request] { return begin_attach(request); },
                                            [this](const model::StopReason&) { return current_process_native(); },
                                            std::move(context));
    }

    /// Requests GO and completes after the engine reports a real stop event.
    [[nodiscard]] api::Task<core::Result<model::StopReason>>
    continue_execution(api::OperationContext context) override {
        return enqueue_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_go, model::StopReasonKind::unknown); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests a break and completes after the target has actually stopped.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> pause(api::OperationContext context) override {
#ifdef _WIN32
        if (state() == model::SessionState::running) {
            pause_requested_hint_.store(true, std::memory_order_release);
            request_interrupt();
        }
#endif
        return enqueue_pause(std::move(context));
    }

    /// Requests a single instruction step into operation.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> step_into(api::OperationContext context) override {
        return enqueue_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_step_into, model::StopReasonKind::step_complete); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests a single step-over operation.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> step_over(api::OperationContext context) override {
        return enqueue_wait<model::StopReason>(
            [this] { return begin_execution(detail::execution_step_over, model::StopReasonKind::step_complete); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Requests one PDB source-line step while retaining the engine's prior code interpretation level.
    /// @param step_into Whether DbgEng enters called source functions during this step.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> step_source_line(bool step_into,
                                                                              api::OperationContext context) override {
        return enqueue_wait<model::StopReason>(
            [this, step_into] { return begin_source_line_step(step_into); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Implements step-out with a temporary return-address breakpoint because DbgEng has no generic step-out status.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> step_out(api::OperationContext context) override {
        return enqueue_wait<model::StopReason>(
            [this] { return begin_step_out(); },
            [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
            std::move(context));
    }

    /// Reads scoped native PDB variables or one expression's direct children on the DbgEng engine thread.
    /// @param thread Thread whose stack contains the requested frame.
    /// @param frame_level Zero-based frame depth returned by stack_trace for that thread.
    /// @param scope Selects locals, arguments, or direct children of an expression.
    /// @param expression Parent expression required when scope selects children.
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
    /// @param frame_level Zero-based frame depth returned by stack_trace for that thread.
    /// @param expression C++ expression to evaluate.
    [[nodiscard]] core::Result<model::NativeVariable>
    evaluate_native_expression(model::ThreadId thread, std::uint32_t frame_level,
                               std::string_view expression) const override {
        const std::string requested{expression};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::NativeVariable>([self, thread = std::move(thread), frame_level, requested] {
            return self->evaluate_native_expression_native(thread, frame_level, requested);
        });
    }

    /// Detaches synchronously through the engine thread and resumes the target as required by DbgEng.
    [[nodiscard]] core::Result<void> detach() override {
        return invoke_sync<void>([this] { return detach_native(); });
    }

    /// Terminates synchronously through the engine thread and waits for the client to end its target.
    [[nodiscard]] core::Result<void> terminate() override {
        return invoke_sync<void>([this] { return terminate_native(); });
    }

    /// Returns the current process snapshot through the engine thread.
    [[nodiscard]] core::Result<model::Process> process() const override {
        return invoke_sync<model::Process>([this] { return current_process_native(); });
    }

    /// Enumerates all processes represented by the DbgEng client.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Process>>([self] { return self->processes_native(); });
    }

    /// Selects a process context through IDebugSystemObjects without exposing engine indexes.
    [[nodiscard]] core::Result<void> select_process(model::ProcessId process) override {
        return invoke_sync<void>([this, process] { return select_process_native(process); });
    }

    /// Returns the selected process identity.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::ProcessId>([self] { return self->current_process_id_native(); });
    }

    /// Enumerates all target threads without exposing DbgEng thread indexes.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Thread>>([self] { return self->threads_native(); });
    }

    /// Selects a target thread through the dedicated engine thread.
    [[nodiscard]] core::Result<void> select_thread(model::ThreadId thread) override {
        return invoke_sync<void>([this, thread] { return select_thread_native(thread); });
    }

    /// Returns the selected operating-system thread identity.
    [[nodiscard]] core::Result<model::ThreadId> current_thread() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::ThreadId>([self] { return self->current_thread_native(); });
    }

    /// Enumerates the register descriptors reported by the target architecture.
    [[nodiscard]] core::Result<std::vector<model::Register>>
    registers(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Register>>([self, thread] { return self->registers_native(thread); });
    }

    /// Reads one register through IDebugRegisters on the engine thread.
    [[nodiscard]] core::Result<model::RegisterValue>
    read_register(std::string_view name, std::optional<model::ThreadId> thread) const override {
        const std::string requested{name};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::RegisterValue>(
            [self, requested, thread] { return self->read_register_native(requested, thread); });
    }

    /// Reads all available register values through IDebugRegisters.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::RegisterValue>>(
            [self, thread] { return self->read_registers_native(thread); });
    }

    /// Reads the instruction pointer from the selected target context.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer(std::optional<model::ThreadId> thread) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<core::Address>([self, thread] { return self->instruction_pointer_native(thread); });
    }

    /// Reads target virtual memory through IDebugDataSpaces.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory(core::Address address,
                                                                    std::size_t size) const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<model::MemoryReadResult>(
            [self, address, size] { return self->read_memory_native(address, size); });
    }

    /// Writes target virtual memory through IDebugDataSpaces.
    [[nodiscard]] core::Result<void> write_memory(core::Address address, core::BytesView bytes) override {
        std::vector<core::Byte> copy(bytes.span().begin(), bytes.span().end());
        return invoke_sync<void>(
            [this, address, copy = std::move(copy)] { return write_memory_native(address, copy); });
    }

    /// Enumerates virtual memory regions where the backend exposes mappings.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::MemoryRegion>>([self] { return self->memory_regions_native(); });
    }

    /// Walks a target stack and resolves best-effort symbol names.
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
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_native_source_line(std::string_view path, std::uint32_t line,
                               std::optional<core::Address> module_base) const override {
        const std::string source_path{path};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::NativeSourceAddress>>([self, source_path, line, module_base] {
            return self->resolve_native_source_line_native(source_path, line, module_base);
        });
    }

    /// Enumerates loaded modules and their base/size metadata.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules() const override {
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<std::vector<model::Module>>([self] { return self->modules_native(); });
    }

    /// Resolves a symbol using the backend's symbol provider without exposing its naming rules.
    [[nodiscard]] core::Result<core::Address> resolve_symbol(std::string_view name) const override {
        const std::string requested{name};
        auto* self = const_cast<WinDbgEngSession*>(this);
        return invoke_sync<core::Address>([self, requested] { return self->resolve_symbol_native(requested); });
    }

    /// Installs a code breakpoint through IDebugControl::AddBreakpoint.
    [[nodiscard]] core::Result<model::Breakpoint> add_breakpoint(core::Address address, model::BreakpointKind kind,
                                                                 bool one_shot) override {
        return invoke_sync<model::Breakpoint>(
            [this, address, kind, one_shot] { return add_breakpoint_native(address, kind, one_shot); });
    }

    /// Enables or disables one installed code breakpoint.
    [[nodiscard]] core::Result<void> enable_breakpoint(model::BreakpointId id, bool enabled) override {
        return invoke_sync<void>([this, id, enabled] { return set_breakpoint_enabled_native(id, enabled); });
    }

    /// Removes one installed code breakpoint.
    [[nodiscard]] core::Result<void> remove_breakpoint(model::BreakpointId id) override {
        return invoke_sync<void>([this, id] { return remove_breakpoint_native(id); });
    }

    /// Installs a data breakpoint/watchpoint with DbgEng access flags.
    [[nodiscard]] core::Result<model::Watchpoint> add_watchpoint(core::Address address, std::size_t size,
                                                                 model::WatchpointAccess access) override {
        return invoke_sync<model::Watchpoint>(
            [this, address, size, access] { return add_watchpoint_native(address, size, access); });
    }

    /// Enables or disables one installed data breakpoint/watchpoint.
    [[nodiscard]] core::Result<void> enable_watchpoint(model::WatchpointId id, bool enabled) override {
        return invoke_sync<void>([this, id, enabled] { return set_watchpoint_enabled_native(id, enabled); });
    }

    /// Removes one installed data breakpoint/watchpoint.
    [[nodiscard]] core::Result<void> remove_watchpoint(model::WatchpointId id) override {
        return invoke_sync<void>([this, id] { return remove_watchpoint_native(id); });
    }

    /// Drains translated events without exposing callback implementation details.
    [[nodiscard]] core::Result<std::vector<model::DebugEvent>> poll_events() override {
        return invoke_sync<std::vector<model::DebugEvent>>(
            [this] { return core::Result<std::vector<model::DebugEvent>>{event_delivery_->drain()}; });
    }

    /// Installs a callback that receives already-captured generic events.
    [[nodiscard]] core::Result<void> set_event_sink(api::DebugEventSink sink) override {
        return invoke_sync<void>([this, sink = std::move(sink)]() mutable {
            event_delivery_->set_sink(std::move(sink));
            return core::Result<void>{};
        });
    }

    /// Loads a library into the selected stopped process and waits for its requested initializer to finish.
    [[nodiscard]] api::Task<core::Result<core::RuntimeLibraryLoadOutcome>>
    load_runtime_library(core::RuntimeLibraryLoadRequest request, api::OperationContext context) override {
        using Outcome = core::RuntimeLibraryLoadOutcome;
        const auto operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(operation_id);
        auto control = context.operation ? context.operation : std::make_shared<api::OperationControl>();
        auto promise = std::make_shared<std::promise<core::Result<Outcome>>>();
        auto future = promise->get_future().share();
        Command command = [this, request = std::move(request), promise, control, context_snapshot]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.library.load", context_snapshot.operation_id(),
                                 telemetry::SpanKind::internal, "debugger"};
            if (control->cancellation().stop_requested()) {
                control->set_status(api::OperationStatus::cancelled);
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::cancelled, "Runtime library load was cancelled before it started")));
                span.result("cancelled");
                return;
            }
            if (runtime_library_load_) {
                complete_library_task(promise, control,
                                      detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                              "Another runtime library operation is active",
                                                              "Wait for the active load to finish before retrying."));
                span.result("rejected");
                return;
            }
            if (request.session_id != id_) {
                complete_library_task(
                    promise, control,
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::invalid_request,
                                            "The runtime library request names a different debugger session",
                                            "Use the session identity returned by this debugger session."));
                span.result("invalid_request");
                return;
            }
            if (state() != model::SessionState::stopped) {
                complete_library_task(
                    promise, control,
                    detail::library_failure(core::RuntimeLibraryLoadErrorCode::process_unavailable,
                                            "The target must be stopped before a runtime library can be loaded",
                                            "Pause the target and retry the load."));
                span.result("invalid_state");
                return;
            }
            if (control->cancellation().stop_requested()) {
                control->set_status(api::OperationStatus::cancelled);
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::cancelled, "Runtime library load was cancelled before it started")));
                span.result("cancelled");
                return;
            }
            auto started = begin_runtime_library_load(std::move(request), promise, control, context_snapshot);
            if (!started) {
                complete_library_task(promise, control,
                                      detail::library_failure(core::RuntimeLibraryLoadErrorCode::loader_unavailable,
                                                              started.error().message, started.error().remediation));
                span.fail("WinDbgEng could not start the runtime library operation");
                return;
            }
            if (control->status() == api::OperationStatus::queued) {
                control->set_status(api::OperationStatus::running);
                span.result("waiting_for_loader_events");
            } else {
                span.result(control->status() == api::OperationStatus::completed ? "completed" : "failed");
            }
        };
        enqueue(std::move(command), promise, context_snapshot);
        return api::Task<core::Result<Outcome>>{std::move(future), std::move(control)};
    }

private:
    using Command = std::function<void()>;

    /// Identifies the remote thread lifecycle callback currently expected by the loader state machine.
    enum class RuntimeLibraryStage : std::uint8_t { waiting_for_entrypoint, loading, initializing };

    /// Captures a thread callback payload until WaitForEvent returns to the engine thread.
    enum class ThreadEventKind : std::uint8_t { none, created, exited };

    /// Transfers a remote-thread handle or Win32 failure from the helper thread to the DbgEng owner thread.
    struct RemoteThreadCreationResult final {
        std::mutex mutex;
        std::condition_variable condition;
        HANDLE thread{};
        DWORD thread_id{};
        DWORD error{};
        bool completed{};
        bool abandoned{};
    };

    /// Owns the resources and portable completion state for one in-flight remote load.
    struct RuntimeLibraryOperation final {
        core::RuntimeLibraryLoadRequest request;
        std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>> promise;
        std::shared_ptr<api::OperationControl> control;
        telemetry::ContextSnapshot context;
        RuntimeLibraryStage stage{RuntimeLibraryStage::loading};
        std::wstring library_path;
        std::string initializer_symbol;
#ifdef _WIN32
        DWORD process_id{};
        HANDLE process{};
        HANDLE thread{};
        /// Keeps the launched entry-point thread paused until the patch initializer completes.
        HANDLE suspended_entrypoint_thread{};
        DWORD remote_thread_id{};
        std::uint32_t remote_thread_create_events{};
        std::uint32_t remote_thread_exit_events{};
        std::uintptr_t last_thread_event_start{};
        std::string last_thread_event_id;
        std::shared_ptr<RemoteThreadCreationResult> remote_thread_creation;
        void* remote_path{};
        std::uintptr_t expected_thread_start{};
#else
        std::string process_id;
#endif
        std::optional<model::BreakpointId> entrypoint_breakpoint_id;
        std::optional<core::RuntimeLibraryLoadOutcome> deferred_failure;
        std::uint64_t module_base{};
        bool already_loaded{};
        bool caller_completed{};
    };

    /// Keeps a captured runtime-library result separate from ordinary debugger stop completions.
    struct RuntimeLibraryCompletion final {
        std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>> promise;
        std::shared_ptr<api::OperationControl> control;
    };

    /// Resolves one immediate runtime-library result and updates its operation status.
    static void
    complete_library_task(const std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>>& promise,
                          const std::shared_ptr<api::OperationControl>& control,
                          core::RuntimeLibraryLoadOutcome outcome) {
        const bool succeeded = outcome.has_value();
        control->set_status(succeeded ? api::OperationStatus::completed : api::OperationStatus::failed);
        promise->set_value(core::Result<core::RuntimeLibraryLoadOutcome>{std::move(outcome)});
    }

    /// Releases operation resources and resumes a held launch thread after the loader has reached a safe boundary.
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

    /// Completes and removes an active loader state after its remote thread reached a safe exit.
    /// @param outcome Load result or the primary failure that should be reported to the caller.
    /// @param release_remote_path Whether the remote loader path can be freed after thread completion.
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
            complete_library_task(operation.promise, operation.control, std::move(outcome));
        }
    }

    /// Reports failure but retains an in-flight remote thread until it reaches a safe cleanup event.
    void abandon_runtime_library(core::RuntimeLibraryLoadOutcome outcome) {
        if (!runtime_library_load_ || runtime_library_load_->caller_completed)
            return;
        auto& operation = *runtime_library_load_;
        operation.caller_completed = true;
        operation.control->set_status(api::OperationStatus::failed);
        operation.promise->set_value(core::Result<core::RuntimeLibraryLoadOutcome>{std::move(outcome)});
    }

    /// Validates a portable request, detects an existing image, and prepares its first remote operation stage.
    [[nodiscard]] core::Result<void> begin_runtime_library_load(
        core::RuntimeLibraryLoadRequest request,
        const std::shared_ptr<std::promise<core::Result<core::RuntimeLibraryLoadOutcome>>>& promise,
        const std::shared_ptr<api::OperationControl>& control, telemetry::ContextSnapshot context) {
#ifndef _WIN32
        static_cast<void>(request);
        static_cast<void>(promise);
        static_cast<void>(control);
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
            complete_library_task(
                promise, control,
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::library_not_found,
                                        "Runtime library file was not found or is not a file (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Build the patch DLL and verify its configured output path."));
            return {};
        }
        if (detail::read_image_machine(*canonical) != IMAGE_FILE_MACHINE_AMD64) {
            complete_library_task(
                promise, control,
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
            complete_library_task(
                promise, control,
                detail::library_failure(core::RuntimeLibraryLoadErrorCode::access_denied,
                                        "Unable to open the target process for runtime library loading (Win32 error " +
                                            std::to_string(error) + ")",
                                        "Run the backend with rights to create threads and write target memory."));
            return {};
        }
        if (!detail::is_x64_process(process.get())) {
            complete_library_task(
                promise, control,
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
        operation.control = control;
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

    /// Runs a launched program to its PE entry point before injecting, after static loader initialization ends.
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

    /// Starts a suspended remote LoadLibraryW thread using the matching system-module RVA.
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

    /// Resolves and starts the patch initializer after the target has loaded the library.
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

    /// Starts a remote function call and arms DbgEng to process only its expected thread events internally.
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

    /// Couples a queued command with a rejection action used during shutdown.
    struct QueuedCommand {
        Command execute;
        Command reject;
    };

    /// Stores a pending wait operation until DbgEng returns from WaitForEvent.
    struct PendingWait {
        std::shared_ptr<api::OperationControl> control;
        std::function<void(const model::StopReason&)> complete;
        std::function<void(core::Error)> fail;
    };

    /// Creates the type-erased completion callback shared by execution and pause waiters.
    template <class Value, class Finish>
    [[nodiscard]] PendingWait make_pending_wait(std::shared_ptr<std::promise<core::Result<Value>>> promise,
                                                std::shared_ptr<api::OperationControl> control, Finish finish,
                                                telemetry::ContextSnapshot context) {
        return PendingWait{
            control,
            [promise, control, finish = std::move(finish), context](const model::StopReason& reason) mutable {
                telemetry::ContextScope active_context{context};
                telemetry::Span span{"debugger.stop_completion", context.operation_id(), telemetry::SpanKind::internal,
                                     "debugger"};
                span.attribute("recode.debugger.stop_kind", static_cast<std::int64_t>(reason.kind));
                if (control->cancellation().stop_requested()) {
                    control->set_status(api::OperationStatus::cancelled);
                    promise->set_value(std::unexpected(
                        core::Error::make(core::DiagnosticCode::cancelled, "Debugger operation was cancelled")));
                    span.result("cancelled");
                    return;
                }
                try {
                    auto result = finish(reason);
                    control->set_status(result ? api::OperationStatus::completed : api::OperationStatus::failed);
                    if (result)
                        span.result("ok");
                    else
                        span.fail("Debugger stop completion failed");
                    promise->set_value(std::move(result));
                } catch (...) {
                    control->set_status(api::OperationStatus::failed);
                    span.fail("Debugger stop completion raised an exception");
                    promise->set_exception(std::current_exception());
                }
            },
            [promise, control, context](core::Error error) mutable {
                telemetry::ContextScope active_context{context};
                telemetry::Span span{"debugger.stop_failure", context.operation_id(), telemetry::SpanKind::internal,
                                     "debugger"};
                control->set_status(api::OperationStatus::failed);
                span.fail("Debugger wait ended with an error");
                promise->set_value(std::unexpected(std::move(error)));
            }};
    }

    /// Enqueues a command that resolves only after a translated stop event.
    template <class Value, class Begin, class Finish>
    [[nodiscard]] api::Task<core::Result<Value>> enqueue_wait(Begin begin, Finish finish,
                                                              api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto control = context.operation ? context.operation : std::make_shared<api::OperationControl>();
        auto promise = std::make_shared<std::promise<core::Result<Value>>>();
        auto future = promise->get_future().share();
        Command command = [this, begin = std::move(begin), finish = std::move(finish), promise, control,
                           context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.command", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (control->cancellation().stop_requested()) {
                control->set_status(api::OperationStatus::cancelled);
                span.result("cancelled");
                promise->set_value(std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                                     "Debugger operation was cancelled before start")));
                return;
            }
            if (pending_) {
                control->set_status(api::OperationStatus::rejected);
                span.result("rejected");
                promise->set_value(std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "Another debugger execution operation is already waiting")));
                return;
            }
            control->set_status(api::OperationStatus::running);
            auto started = begin();
            if (!started) {
                control->set_status(api::OperationStatus::failed);
                span.fail("DbgEng rejected the command start");
                promise->set_value(std::unexpected(started.error()));
                return;
            }
            pending_ = make_pending_wait<Value>(promise, control, std::move(finish), context_snapshot);
            arm_deadline();
            span.result("waiting_for_stop");
        };
        enqueue(std::move(command), promise, context_snapshot);
        return api::Task<core::Result<Value>>{std::move(future), std::move(control)};
    }

    /// Enqueues pause as an interrupt that can target an already-running wait.
    [[nodiscard]] api::Task<core::Result<model::StopReason>> enqueue_pause(api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto control = context.operation ? context.operation : std::make_shared<api::OperationControl>();
        auto promise = std::make_shared<std::promise<core::Result<model::StopReason>>>();
        auto future = promise->get_future().share();
        Command command = [this, promise, control, context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.pause", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (control->cancellation().stop_requested()) {
                control->set_status(api::OperationStatus::cancelled);
                span.result("cancelled");
                promise->set_value(std::unexpected(
                    core::Error::make(core::DiagnosticCode::cancelled, "Debugger pause was cancelled before start")));
                return;
            }
            if (pending_) {
                if (state() != model::SessionState::running || !waiting_for_event_) {
                    control->set_status(api::OperationStatus::rejected);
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
                control->set_status(api::OperationStatus::running);
                pause_pending_ = make_pending_wait<model::StopReason>(
                    promise, control,
                    [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
                    context_snapshot);
                arm_deadline();
                span.result("waiting_for_stop");
                return;
            }
            if (state() == model::SessionState::stopped) {
                control->set_status(api::OperationStatus::completed);
                span.result("ok");
                promise->set_value(core::Result<model::StopReason>{model::StopReason{
                    model::StopReasonKind::pause, {}, {}, current_thread_id_, {}, "Target was already stopped"}});
                return;
            }
            control->set_status(api::OperationStatus::running);
            auto started = begin_execution(detail::execution_break, model::StopReasonKind::pause);
            if (!started) {
                control->set_status(api::OperationStatus::failed);
                span.fail("DbgEng rejected the pause request");
                promise->set_value(std::unexpected(started.error()));
                return;
            }
            pending_ = make_pending_wait<model::StopReason>(
                promise, control,
                [](const model::StopReason& reason) -> core::Result<model::StopReason> { return reason; },
                context_snapshot);
            arm_deadline();
            span.result("waiting_for_stop");
        };
        enqueue(std::move(command), promise, context_snapshot);
        return api::Task<core::Result<model::StopReason>>{std::move(future), std::move(control)};
    }

    /// Enqueues an immediate command and waits synchronously for its result.
    template <class Value, class Callable> [[nodiscard]] core::Result<Value> invoke_sync(Callable callable) const {
        auto* self = const_cast<WinDbgEngSession*>(this);
        api::OperationContext context;
        auto task = self->enqueue_immediate<Value>(std::move(callable), std::move(context));
        return task.get();
    }

    /// Wraps an immediate command in the repository Task result type.
    template <class Value, class Callable>
    [[nodiscard]] api::Task<core::Result<Value>> enqueue_immediate(Callable callable, api::OperationContext context) {
        const auto current_operation_id =
            context.operation_id.empty() ? telemetry::current_operation_id() : context.operation_id;
        const auto context_snapshot = telemetry::capture_context(current_operation_id);
        const auto enqueued_at = std::chrono::steady_clock::now();
        auto control = context.operation ? context.operation : std::make_shared<api::OperationControl>();
        auto promise = std::make_shared<std::promise<core::Result<Value>>>();
        auto future = promise->get_future().share();
        Command command = [callable = std::move(callable), promise, control, context_snapshot, enqueued_at]() mutable {
            telemetry::ContextScope active_context{context_snapshot};
            telemetry::Span span{"debugger.query", context_snapshot.operation_id(), telemetry::SpanKind::internal,
                                 "debugger"};
            const auto queue_wait =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - enqueued_at);
            span.attribute("recode.debugger.queue_wait_ms", static_cast<std::int64_t>(queue_wait.count()));
            if (control->cancellation().stop_requested()) {
                control->set_status(api::OperationStatus::cancelled);
                span.result("cancelled");
                promise->set_value(std::unexpected(
                    core::Error::make(core::DiagnosticCode::cancelled, "Debugger query was cancelled before start")));
                return;
            }
            control->set_status(api::OperationStatus::running);
            try {
                auto result = callable();
                control->set_status(result ? api::OperationStatus::completed : api::OperationStatus::failed);
                if (result)
                    span.result("ok");
                else
                    span.fail("Debugger query returned an error");
                promise->set_value(std::move(result));
            } catch (...) {
                control->set_status(api::OperationStatus::failed);
                span.fail("Debugger query raised an exception");
                promise->set_exception(std::current_exception());
            }
        };
        enqueue(std::move(command), promise, context_snapshot);
        return api::Task<core::Result<Value>>{std::move(future), std::move(control)};
    }

    /// Places a command on the engine queue or resolves its promise with a queue error.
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

    /// Resolves active waiters with cancellation before native interfaces are released.
    void cancel_pending_waits() noexcept {
        clear_deadline();
        const model::StopReason shutdown_reason{model::StopReasonKind::unknown,     {}, {}, {}, {},
                                                "Debugger session is shutting down"};
        if (pending_) {
            pending_->control->request_cancel();
            auto pending = std::move(*pending_);
            pending_.reset();
            pending.complete(shutdown_reason);
        }
        if (pause_pending_) {
            pause_pending_->control->request_cancel();
            auto pause = std::move(*pause_pending_);
            pause_pending_.reset();
            pause.complete(shutdown_reason);
        }
    }

    /// Rejects commands that were queued but never reached the engine thread.
    void reject_queued_commands() noexcept {
        std::deque<QueuedCommand> queued;
        {
            std::scoped_lock lock(queue_mutex_);
            queued.swap(commands_);
        }
        for (auto& command : queued)
            command.reject();
    }

    /// Arms the watchdog that prevents a DbgEng wait from hanging forever.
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

    /// Clears the active execution watchdog after a stop or terminal operation.
    void clear_deadline() noexcept {
#ifdef _WIN32
        std::scoped_lock lock(interrupt_mutex_);
        deadline_.reset();
        timeout_requested_ = false;
        interrupt_condition_.notify_one();
#endif
    }

    /// Fails active waiters with an explicit timeout diagnostic.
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

    /// Runs the engine thread, initializes native interfaces, and owns every DbgEng call.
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

    /// Starts a process on Windows or returns an explicit unsupported result elsewhere.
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

    /// Attaches to a process and relies on WaitForEvent for the initial attach event.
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

    /// Sets DbgEng execution status; actual execution begins only in pump_event's WaitForEvent call.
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
        state_.store(model::SessionState::running, std::memory_order_release);
        waiting_for_event_ = true;
        return {};
#endif
    }

    /// Creates a temporary breakpoint at the caller's return address for generic step-out behavior.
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

    /// Detaches through IDebugClient and updates the cached lifecycle state.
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

    /// Terminates all target processes through DbgEng's client-level operation.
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
    /// Initializes DbgEng interfaces and registers callbacks on this engine thread only.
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

    /// Signals the documented cross-thread DbgEng interrupt path.
    void request_interrupt() noexcept {
        {
            std::scoped_lock lock(interrupt_mutex_);
            interrupt_requested_ = true;
        }
        interrupt_condition_.notify_one();
    }

    /// Waits for an interrupt request and calls only the DbgEng method documented as cross-thread safe.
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
            // Keep the interrupt worker alive while the engine thread is
            // shutting down. The first SetInterrupt can race with the
            // engine entering WaitForEvent, so repeated calls are required
            // until the engine has left that call and joined successfully.
            const bool should_interrupt =
                interrupt_requested_ || timed_out || stopping_.load(std::memory_order_acquire);
            interrupt_requested_ = false;
            if (!should_interrupt)
                continue;
            lock.unlock();
            if (control_) {
                const HRESULT result = control_.get()->SetInterrupt(DEBUG_INTERRUPT_ACTIVE);
                static_cast<void>(result);
            }
            lock.lock();
        }
    }

    /// Unregisters callbacks before releasing native interfaces and COM state.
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

    /// Waits for one stop while the interrupt/watchdog thread bounds the otherwise blocking DbgEng call.
    void pump_event() {
        if (pending_ && pending_->control->cancellation().stop_requested())
            request_interrupt();
        const HRESULT result = control_.get()->WaitForEvent(DEBUG_WAIT_DEFAULT, INFINITE);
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

    /// Consumes thread events while allowing unrelated target threads to run during remote library loading.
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

    /// Continues unrelated target thread events while keeping the remote library operation pending.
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

    /// Transfers the helper's completed CreateRemoteThread result to the DbgEng-owned operation state.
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

    /// Requests a visible debuggee stop before reporting a remote-call setup failure.
    void defer_runtime_library_failure_until_stop(core::RuntimeLibraryLoadOutcome failure) {
        if (!runtime_library_load_)
            return;
        runtime_library_load_->deferred_failure.emplace(std::move(failure));
        static_cast<void>(control_.get()->SetExecutionStatus(DEBUG_STATUS_BREAK));
        state_.store(model::SessionState::running, std::memory_order_release);
        waiting_for_event_ = true;
        arm_deadline();
    }

    /// Consumes the private entry-point breakpoint used to wait out launch-time Windows loader initialization.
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

    /// Emits the final stopped notification after an internal loader thread event is consumed.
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

    /// Updates portable process/thread identities after a DbgEng wait returns.
    void refresh_context_ids() {
        ULONG process{};
        ULONG thread{};
        if (system_objects_.get()->GetCurrentProcessSystemId(&process) == S_OK)
            current_process_id_ = model::ProcessId{std::to_string(process)};
        if (system_objects_.get()->GetCurrentThreadSystemId(&thread) == S_OK)
            current_thread_id_ = model::ThreadId{std::to_string(thread)};
    }

    /// Captures the operating-system thread that generated the last DbgEng event, independently of selection state.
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

    /// Captures a callback breakpoint without calling application code or waiting from the callback.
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

    /// Captures an exception record into a portable value before DbgEng may invalidate it.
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

    /// Captures a process callback and defers snapshot queries until WaitForEvent has returned.
    void on_process_created() {
        process_created_pending_ = true;
    }

    /// Captures process termination without re-entering DbgEng from the callback.
    void on_process_exited(ULONG code) {
        process_exited_ = true;
        last_stop_reason_ = model::StopReason{
            model::StopReasonKind::process_exit, {}, {}, current_thread_id_, {}, "Target process exited"};
        emit_event(model::DebugEvent{0U, model::EventKind::process_exited, model::ProcessExitedEvent {
                                         current_process_id_,
                                         static_cast<std::int64_t>(code)
                                     }});
    }

    /// Captures a thread callback for later enumeration refresh.
    void on_thread_created(ULONG64 start_offset) {
        thread_event_pending_ = true;
        thread_event_kind_ = ThreadEventKind::created;
        thread_event_start_ = static_cast<std::uintptr_t>(start_offset);
        if (!runtime_library_load_ && options_.stop_on_thread_events)
            last_stop_reason_ = model::StopReason{
                model::StopReasonKind::thread_event, {}, {}, current_thread_id_, {}, "Thread created"};
    }

    /// Captures a thread exit callback until WaitForEvent refreshes the event thread identity.
    void on_thread_exited(ULONG code) {
        thread_event_pending_ = true;
        thread_event_kind_ = ThreadEventKind::exited;
        thread_exit_code_ = code;
        if (!runtime_library_load_ && options_.stop_on_thread_events)
            last_stop_reason_ =
                model::StopReason{model::StopReasonKind::thread_event, {}, {}, current_thread_id_, {}, "Thread exited"};
    }

    /// Emits one captured thread-exit event after the event thread identity has been refreshed.
    void emit_thread_exit_event(ULONG code) {
        emit_event(model::DebugEvent{0U, model::EventKind::thread_exited, model::ThreadExitedEvent {
                                         current_process_id_,
                                         current_thread_id_,
                                         static_cast<std::int64_t>(code)
                                     }});
    }

    /// Captures a loaded module from callback parameters without performing symbol work in the callback.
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

    /// Captures a module unload callback as an immutable generic event.
    void on_module_unloaded(ULONG64 base, PCSTR name) {
        emit_event(
            model::DebugEvent{0U, model::EventKind::module_unloaded,
                              model::ModuleUnloadedEvent{current_process_id_, core::Address{process_space_, base},
                                                         name != nullptr ? name : ""}});
    }

    /// Appends an event and defers sink delivery until after native callback return.
    void emit_event(model::DebugEvent event) {
        event = event_delivery_->record(std::move(event));
        sink_events_.push_back(event);
    }

    /// Delivers captured events after WaitForEvent has returned to the engine loop.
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

    /// Emits the final stop event after WaitForEvent returns, preserving callback-before-stop ordering.
    void emit_execution_stopped(const model::StopReason& reason) {
        emit_event(
            model::DebugEvent{0U, model::EventKind::execution_stopped, model::ExecutionStoppedEvent {
                                  reason,
                                  process_exited_ ? model::ExecutionState::exited : model::ExecutionState::stopped
                              }});
    }

    /// Quotes one UTF-16 command-line token using the Windows backslash-and-quote parsing rules.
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

    /// Builds a sorted UTF-16 environment block while applying validated per-launch overrides.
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

    /// Converts a native register value into endian-preserving portable bytes.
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

    /// Maps a register name to the generic descriptor roles used by consumers.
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

    /// Resolves a native breakpoint object by its DbgEng identifier.
    [[nodiscard]] core::Result<detail::NativePtr<IDebugBreakpoint>> breakpoint_object(ULONG native_id) {
        detail::NativePtr<IDebugBreakpoint> result;
        const HRESULT status = control_.get()->GetBreakpointById(native_id, result.put());
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugControl::GetBreakpointById", status));
        return result;
    }

    /// Refreshes one portable process snapshot from the current DbgEng target.
    [[nodiscard]] core::Result<model::Process> current_process_native() const {
        if (!system_objects_)
            return std::unexpected(detail::unsupported_platform());
        return const_cast<WinDbgEngSession*>(this)->query_current_process();
    }

    /// Queries the current process on the engine thread.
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

    /// Enumerates process IDs and returns portable process snapshots.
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

    /// Converts an opaque local process identity to a DbgEng process index and selects it.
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

    /// Reads the selected process's opaque identity from DbgEng system objects.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id_native() {
        ULONG native_process_id{};
        if (const HRESULT status = system_objects_.get()->GetCurrentProcessSystemId(&native_process_id); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentProcessSystemId", status));
        current_process_id_ = model::ProcessId{std::to_string(native_process_id)};
        return current_process_id_;
    }

    /// Enumerates system thread IDs and identifies the selected thread without changing other contexts.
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

    /// Converts a system thread identity to an engine thread index and selects it.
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

    /// Reads the currently selected system thread identity.
    [[nodiscard]] core::Result<model::ThreadId> current_thread_native() {
        ULONG id{};
        if (const HRESULT status = system_objects_.get()->GetCurrentThreadSystemId(&id); FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSystemObjects::GetCurrentThreadSystemId", status));
        current_thread_id_ = model::ThreadId{std::to_string(id)};
        return current_thread_id_;
    }

    /// Enumerates register descriptions and derives portable role flags from names.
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

    /// Reads one native register and converts its scalar/vector bytes.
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

    /// Reads every available register, preserving partial descriptions as a best-effort query.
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

    /// Reads the instruction offset reported by IDebugControl.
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

    /// Reads a bounded virtual range while preserving requested and transferred sizes.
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

    /// Writes a bounded virtual range and rejects partial writes as a generic I/O failure.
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

    /// Queries virtual memory mappings page by page through IDebugDataSpaces.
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

    /// Restores DbgEng's previous instruction/source interpretation after a source-level step stops.
    void restore_code_level_after_step() noexcept {
        if (!previous_code_level_)
            return;
        static_cast<void>(control_.get()->SetCodeLevel(*previous_code_level_));
        previous_code_level_.reset();
    }

    /// Walks native stack frames and resolves symbols by offset where available.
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

    /// Enumerates DbgEng module metadata and symbol availability.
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
        /// Compares DbgEng's ASCII module identifiers without changing non-ASCII path bytes.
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

    /// Gets the selected local target's absolute executable path when Windows permits process queries.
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

    /// Resolves one symbol through IDebugSymbols::GetOffsetByName.
    [[nodiscard]] core::Result<core::Address> resolve_symbol_native(const std::string& name) {
        ULONG64 offset{};
        const HRESULT status = symbols_.get()->GetOffsetByName(name.c_str(), &offset);
        if (FAILED(status))
            return std::unexpected(detail::hresult_error("IDebugSymbols::GetOffsetByName", status));
        return core::Address{process_space_, offset};
    }

    /// Installs and records one code breakpoint while keeping its native ID private.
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

    /// Converts a generic breakpoint ID to a native enabled flag update.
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

    /// Removes a native breakpoint and all generic lookup mappings.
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

    /// Installs a DbgEng data breakpoint and maps the generic access semantics.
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

    /// Updates a data breakpoint enabled flag using the same native mechanism as code breakpoints.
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

    /// Removes a native data breakpoint and its generic mappings.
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
        /// Associates callbacks with one engine-thread-owned session.
        explicit EventCallbacks(WinDbgEngSession* owner) : owner_(owner) {}

        /// Supports the COM identity query required by DbgEng callback registration.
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

        /// Adds one DbgEng callback reference.
        ULONG STDMETHODCALLTYPE AddRef() override {
            return CallbackBase::AddRef();
        }

        /// Releases one DbgEng callback reference.
        ULONG STDMETHODCALLTYPE Release() override {
            return CallbackBase::Release();
        }

        /// Requests all target and engine events needed for generic translation.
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

        /// Captures a code or data breakpoint ID and returns a stop status.
        HRESULT STDMETHODCALLTYPE Breakpoint(PDEBUG_BREAKPOINT breakpoint) override {
            if (breakpoint != nullptr) {
                ULONG id{};
                if (SUCCEEDED(breakpoint->GetId(&id)))
                    owner_->on_breakpoint(id);
            }
            return DEBUG_STATUS_BREAK;
        }

        /// Ignores debuggee-state notifications because the explicit wait result owns stop completion.
        HRESULT STDMETHODCALLTYPE ChangeDebuggeeState(ULONG, ULONG64) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores engine-state notifications that do not represent a target event.
        HRESULT STDMETHODCALLTYPE ChangeEngineState(ULONG, ULONG64) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores symbol-state notifications; module snapshots are refreshed on demand.
        HRESULT STDMETHODCALLTYPE ChangeSymbolState(ULONG, ULONG64) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Marks process creation for snapshot emission after WaitForEvent returns.
        HRESULT STDMETHODCALLTYPE CreateProcess(ULONG64, ULONG64, ULONG64, ULONG, PCSTR, PCSTR, ULONG, ULONG, ULONG64,
                                                ULONG64, ULONG64) override {
            owner_->on_process_created();
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Marks thread creation for later enumeration refresh.
        HRESULT STDMETHODCALLTYPE CreateThread(ULONG64, ULONG64, ULONG64 start_offset) override {
            owner_->on_thread_created(start_offset);
            return (owner_->runtime_library_load_ || owner_->options_.stop_on_thread_events) ? DEBUG_STATUS_BREAK
                                                                                             : DEBUG_STATUS_NO_CHANGE;
        }

        /// Captures exception code/address before DbgEng invalidates the record.
        HRESULT STDMETHODCALLTYPE Exception(PEXCEPTION_RECORD64 exception, ULONG first_chance) override {
            if (exception != nullptr)
                owner_->on_exception(*exception, first_chance);
            return owner_->initial_system_breakpoint_seen_ || first_chance == 0 ||
                           owner_->options_.stop_on_first_chance_exceptions
                       ? DEBUG_STATUS_BREAK
                       : DEBUG_STATUS_NO_CHANGE;
        }

        /// Captures process exit code without querying DbgEng reentrantly.
        HRESULT STDMETHODCALLTYPE ExitProcess(ULONG exit_code) override {
            owner_->on_process_exited(exit_code);
            return DEBUG_STATUS_BREAK;
        }

        /// Captures thread exit code and selected thread identity.
        HRESULT STDMETHODCALLTYPE ExitThread(ULONG exit_code) override {
            owner_->on_thread_exited(exit_code);
            return (owner_->runtime_library_load_ || owner_->options_.stop_on_thread_events) ? DEBUG_STATUS_BREAK
                                                                                             : DEBUG_STATUS_NO_CHANGE;
        }

        /// Captures loaded module metadata for the generic event queue.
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

        /// Captures unloaded module identity without symbol queries.
        HRESULT STDMETHODCALLTYPE UnloadModule(PCSTR image_base_name, ULONG64 base_offset) override {
            owner_->on_module_unloaded(base_offset, image_base_name);
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Ignores session notifications that do not carry a target stop reason.
        HRESULT STDMETHODCALLTYPE SessionStatus(ULONG) override {
            return DEBUG_STATUS_NO_CHANGE;
        }

        /// Converts system errors into a diagnostic event without throwing from the callback.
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
        WinDbgEngSession* owner_;
    };

    /// Suppresses DbgEng diagnostic output so native text cannot leak into the generic API.
    class OutputCallbacks final : public IDebugOutputCallbacks, public detail::CallbackBase {
    public:
        /// Constructs a sink that intentionally discards engine output.
        OutputCallbacks() = default;

        /// Supports the COM identity query required by DbgEng callback registration.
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

        /// Adds one output callback reference.
        ULONG STDMETHODCALLTYPE AddRef() override {
            return CallbackBase::AddRef();
        }

        /// Releases one output callback reference.
        ULONG STDMETHODCALLTYPE Release() override {
            return CallbackBase::Release();
        }

        /// Discards output while keeping callback execution lightweight.
        HRESULT STDMETHODCALLTYPE Output(ULONG, PCSTR) override {
            return S_OK;
        }
    };
#else
    /// Reports that process queries are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::Process> current_process_native() const {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that process enumeration is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that thread enumeration is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that thread selection is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> select_thread_native(model::ThreadId) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that current-thread queries are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::ThreadId> current_thread_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that register enumeration is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::Register>> registers_native(std::optional<model::ThreadId>) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that register reads are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::RegisterValue> read_register_native(const std::string&,
                                                                          std::optional<model::ThreadId>) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that register reads are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers_native(std::optional<model::ThreadId>) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that instruction-pointer queries are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<core::Address> instruction_pointer_native(std::optional<model::ThreadId>) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that memory reads are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory_native(core::Address, std::size_t) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that memory writes are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> write_memory_native(core::Address, const std::vector<core::Byte>&) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that memory-region enumeration is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that stack walking is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::StackFrame>> stack_trace_native(std::optional<model::ThreadId>,
                                                                                  std::size_t) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native source lookup is unavailable without the Windows DbgEng provider.
    [[nodiscard]] core::Result<std::vector<model::NativeSourceAddress>>
    resolve_native_source_line_native(const std::string&, std::uint32_t, std::optional<core::Address>) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native frame variables are unavailable without Windows PDB scope services.
    [[nodiscard]] core::Result<std::vector<model::NativeVariable>>
    native_frame_variables_native(const model::ThreadId&, std::uint32_t, model::NativeVariableScope,
                                  const std::optional<std::string>&) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native expression evaluation is unavailable without Windows PDB scope services.
    [[nodiscard]] core::Result<model::NativeVariable>
    evaluate_native_expression_native(const model::ThreadId&, std::uint32_t, const std::string&) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that native source stepping is unavailable without the Windows DbgEng provider.
    [[nodiscard]] core::Result<void> begin_source_line_step(bool) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that module enumeration is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules_native() {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that symbol resolution is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<core::Address> resolve_symbol_native(const std::string&) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoints are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::Breakpoint> add_breakpoint_native(core::Address, model::BreakpointKind, bool) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoint updates are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> set_breakpoint_enabled_native(model::BreakpointId, bool) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that code breakpoint removal is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> remove_breakpoint_native(model::BreakpointId) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that watchpoints are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<model::Watchpoint> add_watchpoint_native(core::Address, std::size_t,
                                                                        model::WatchpointAccess) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that watchpoint updates are unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> set_watchpoint_enabled_native(model::WatchpointId, bool) {
        return std::unexpected(detail::unsupported_platform());
    }

    /// Reports that watchpoint removal is unavailable on non-Windows builds.
    [[nodiscard]] core::Result<void> remove_watchpoint_native(model::WatchpointId) {
        return std::unexpected(detail::unsupported_platform());
    }
#endif

    model::SessionId id_;
    model::SessionOptions options_;
    std::atomic<model::SessionState> state_{model::SessionState::created};
    std::atomic_bool stopping_{};
    std::jthread engine_;
#ifdef _WIN32
    std::jthread interrupt_;
    std::mutex interrupt_mutex_;
    std::condition_variable interrupt_condition_;
    bool interrupt_requested_{};
    std::optional<std::chrono::steady_clock::time_point> deadline_;
    std::atomic_bool timeout_requested_{};
#endif
    mutable std::mutex queue_mutex_;
    std::condition_variable queue_condition_;
    std::deque<QueuedCommand> commands_;
    std::deque<model::DebugEvent> sink_events_;
    std::shared_ptr<detail::EventDelivery> event_delivery_{std::make_shared<detail::EventDelivery>()};
    std::optional<PendingWait> pending_;
    std::optional<PendingWait> pause_pending_;
    bool waiting_for_event_{};
    bool pause_requested_{};
    std::atomic_bool pause_requested_hint_{};
    model::StopReasonKind expected_stop_kind_{model::StopReasonKind::unknown};
    model::StopReason last_stop_reason_;
    model::SessionState state_before_target_{};
    bool process_created_pending_{};
    bool initial_system_breakpoint_seen_{};
    bool process_exited_{};
    bool thread_event_pending_{};
    ThreadEventKind thread_event_kind_{ThreadEventKind::none};
    std::uintptr_t thread_event_start_{};
    std::uint32_t thread_exit_code_{};
#ifdef _WIN32
    std::optional<DWORD> event_thread_system_id_;
#endif
    std::optional<RuntimeLibraryOperation> runtime_library_load_;
    std::filesystem::path launch_program_path_;
    bool launch_entrypoint_pending_{};
    std::optional<model::BreakpointId> temporary_step_out_breakpoint_;
    std::vector<model::BreakpointId> temporary_breakpoints_to_remove_;
    std::uint64_t next_breakpoint_id_{1};
    std::uint64_t next_watchpoint_id_{1};
    model::ProcessId current_process_id_;
    model::ThreadId current_thread_id_;
    core::AddressSpaceId process_space_{"process"};
    std::unordered_map<model::BreakpointId, model::Breakpoint> breakpoints_;
    std::unordered_map<model::BreakpointId, ULONG> breakpoint_native_;
    std::unordered_map<ULONG, model::BreakpointId> native_to_breakpoint_;
    std::unordered_map<model::WatchpointId, model::Watchpoint> watchpoints_;
    std::unordered_map<model::WatchpointId, ULONG> watchpoint_native_;
    std::unordered_map<ULONG, model::WatchpointId> native_to_watchpoint_;

#ifdef _WIN32
    bool com_initialized_{};
    /// Previous DbgEng code level restored after one source-line stepping operation.
    std::optional<ULONG> previous_code_level_;
    /// Resolves source, module, and frame values through the session-owned symbol interface on this engine thread.
    PdbSymbolReader pdb_symbols_;
    detail::NativePtr<IDebugClient> client_;
    detail::NativePtr<IDebugControl2> control_;
    detail::NativePtr<IDebugRegisters> registers_;
    detail::NativePtr<IDebugDataSpaces2> data_spaces_;
    detail::NativePtr<IDebugSymbols3> symbols_;
    detail::NativePtr<IDebugSystemObjects> system_objects_;
    detail::NativePtr<IDebugSystemObjects2> system_objects2_;
    std::unique_ptr<EventCallbacks> event_callbacks_;
    std::unique_ptr<OutputCallbacks> output_callbacks_;
#endif
};

/// Provides the first concrete implementation of the generic debugger service.
class WinDbgEngDebugger final : public api::IDebugger {
public:
    /// Creates an empty backend factory; DbgEng is initialized per session.
    WinDbgEngDebugger() = default;

    /// Creates a session with an isolated dedicated engine thread.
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

/// Constructs the concrete DbgEng service without exposing native initialization details.
[[nodiscard]] inline core::Result<std::shared_ptr<api::IDebugger>> create_win_dbg_eng() {
#ifndef _WIN32
    return std::unexpected(detail::unsupported_platform());
#else
    return std::shared_ptr<api::IDebugger>(std::make_shared<WinDbgEngDebugger>());
#endif
}

} // namespace recode::services::debugger::win_dbg_eng
