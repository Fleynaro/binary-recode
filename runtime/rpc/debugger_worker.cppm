// Module purpose: This module supervises isolated debugger worker processes and correlates framed responses and
// notifications, containing process-global debugger state per live session.
module;

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#endif

export module recode.runtime.rpc.debugger_worker;

import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.observability.telemetry;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


export namespace recode::runtime::rpc {

/// Owns one isolated local RPC worker so each live DbgEng session has an independent engine process.
class DebuggerWorker final {
public:
    using NotificationHandler = std::function<void(const JsonValue&)>;

    /// Starts the sibling debugger worker and routes its asynchronous JSON-RPC notifications to the owner.
    /// @param notification_handler Callback that receives worker notifications.
    explicit DebuggerWorker(NotificationHandler notification_handler)
        : notification_handler_(std::move(notification_handler)) {
#if defined(_WIN32)
        start_process();
        reader_ = std::jthread([this](std::stop_token) { read_responses(); });
#else
        throw RpcError{-32002, "Isolated live debugger workers are available only on Windows"};
#endif
    }

    /// Closes the request pipe, waits for graceful debugger cleanup, then terminates a stuck worker if necessary.
    ~DebuggerWorker() {
        shutdown();
    }

    /// Prevents copying native process and pipe handles.
    DebuggerWorker(const DebuggerWorker& /* Source worker whose process and pipe handles cannot be copied. */) = delete;

    /// Prevents assigning native process and pipe handles.
    DebuggerWorker&
    operator=(const DebuggerWorker& /* Source worker whose process and pipe handles cannot be reassigned. */) = delete;

    /// Returns whether the helper executable is present beside the current process image.
    [[nodiscard]] static bool is_available() noexcept {
#if defined(_WIN32)
        try {
            return std::filesystem::is_regular_file(worker_executable_path());
        } catch (...) {
            return false;
        }
#else
        return false;
#endif
    }

    /// Sends one request and waits for its matching response while the reader continues forwarding notifications.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    /// @param timeout Maximum time allowed for the operation.
    [[nodiscard]] JsonValue request(std::string_view method, const JsonValue& params,
                                    std::chrono::milliseconds timeout = std::chrono::seconds{35}) {
#if !defined(_WIN32)
        static_cast<void>(method);
        static_cast<void>(params);
        static_cast<void>(timeout);
        throw RpcError{-32002, "Isolated live debugger workers are available only on Windows"};
#else
        if (method.empty() || method.size() > 128U)
            throw RpcError{-32601, "Debugger worker method name is invalid"};
        if (!params.is_object())
            throw RpcError{-32602, "Debugger worker parameters must be an object"};
        if (timeout <= std::chrono::milliseconds::zero() || timeout > std::chrono::minutes{6})
            throw RpcError{-32602, "Debugger worker response timeout is outside the supported range"};
        telemetry::Span span{"debugger.worker.request", telemetry::current_operation_id(), telemetry::SpanKind::client,
                             "debugger"};
        span.attribute("recode.debugger.worker_method", method);

        const auto request_id = next_request_id();
        auto promise = std::make_shared<std::promise<JsonValue>>();
        auto future = promise->get_future();
        {
            const std::scoped_lock lock(pending_mutex_);
            if (closing_.load(std::memory_order_acquire) || process_ == nullptr)
                throw RpcError{-32001, "Debugger worker is no longer available"};
            pending_.emplace(request_id, promise);
        }

        try {
            write_request(request_id, method, params);
        } catch (const std::exception& error) {
            fail_pending(request_id, std::string{"Unable to write to debugger worker: "} + error.what());
        }

        if (future.wait_for(timeout) != std::future_status::ready) {
            fail_pending(request_id, "Debugger worker did not respond before its operation timeout");
        }
        JsonValue response;
        try {
            response = future.get();
        } catch (...) {
            span.fail("Debugger worker request failed");
            throw;
        }
        if (const auto* error = response.find("error")) {
            const auto code = error->find("code");
            const auto message = error->find("message");
            const auto data = error->find("data");
            if (code == nullptr || !code->is_number() || message == nullptr || !message->is_string()) {
                span.fail("Debugger worker returned a malformed JSON-RPC error");
                throw RpcError{-32001, "Debugger worker returned a malformed JSON-RPC error"};
            }
            span.attribute("recode.debugger.worker_error_code", code->integer());
            span.fail("Debugger worker request returned an error");
            throw RpcError{code->integer(), message->string(),
                           data == nullptr ? std::nullopt : std::optional<JsonValue>{*data}};
        }
        const auto* result = response.find("result");
        if (result == nullptr) {
            span.fail("Debugger worker response has no result");
            throw RpcError{-32001, "Debugger worker response has no result"};
        }
        span.result("ok");
        return *result;
#endif
    }

    /// Reports whether the isolated helper process is still alive.
    [[nodiscard]] bool is_running() const noexcept {
#if defined(_WIN32)
        return process_ != nullptr && WaitForSingleObject(process_, 0U) == WAIT_TIMEOUT;
#else
        return false;
#endif
    }

    /// Closes this worker's request stream so its server performs normal session cleanup and exits.
    void request_shutdown() noexcept {
#if defined(_WIN32)
        if (closing_.exchange(true, std::memory_order_acq_rel))
            return;
        if (stdin_write_ != nullptr) {
            CloseHandle(stdin_write_);
            stdin_write_ = nullptr;
        }
#endif
    }

    /// Waits for a requested child shutdown, then reaps an unresponsive worker and releases its handles.
    void wait_for_shutdown() noexcept {
#if defined(_WIN32)
        if (finalized_.exchange(true, std::memory_order_acq_rel))
            return;
        if (process_ != nullptr) {
            const DWORD wait_result = WaitForSingleObject(process_, 10'000U);
            if (wait_result == WAIT_TIMEOUT) {
                telemetry::log(telemetry::Severity::warning, "debugger", "Debugger worker required forced shutdown");
                static_cast<void>(TerminateProcess(process_, 1U));
                static_cast<void>(WaitForSingleObject(process_, 5'000U));
            }
        }
        if (reader_.joinable()) {
            reader_.request_stop();
            reader_.join();
        }
        if (stdout_read_ != nullptr) {
            CloseHandle(stdout_read_);
            stdout_read_ = nullptr;
        }
        if (process_ != nullptr) {
            CloseHandle(process_);
            process_ = nullptr;
        }
#endif
    }

    /// Requests graceful child cleanup once and waits until its response reader and handles are released.
    void shutdown() noexcept {
        request_shutdown();
        wait_for_shutdown();
    }

private:
#if defined(_WIN32)
    /// Finds the worker executable adjacent to this backend or integration-test executable.
    [[nodiscard]] static std::filesystem::path worker_executable_path() {
        std::wstring module_path(32'768U, L'\0');
        const DWORD length = GetModuleFileNameW(nullptr, module_path.data(), static_cast<DWORD>(module_path.size()));
        if (length == 0U || length >= module_path.size())
            throw std::system_error(static_cast<int>(GetLastError()), std::system_category(),
                                    "Unable to identify the current backend executable");
        module_path.resize(length);
        auto executable = std::filesystem::path{module_path};
        executable.replace_filename(L"recode-debugger-worker.exe");
        return executable;
    }

    /// Creates the child process with private framed-stdio pipes and closes all child-side parent handles.
    void start_process() {
        const auto executable = worker_executable_path();
        if (!std::filesystem::is_regular_file(executable))
            throw RpcError{-32002, "The isolated debugger worker executable is missing beside the backend"};

        SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
        HANDLE child_stdin_read{};
        HANDLE child_stdout_write{};
        if (!CreatePipe(&child_stdin_read, &stdin_write_, &security, 0U))
            throw win32_error("CreatePipe for debugger worker input");
        if (!SetHandleInformation(stdin_write_, HANDLE_FLAG_INHERIT, 0U)) {
            CloseHandle(child_stdin_read);
            CloseHandle(stdin_write_);
            stdin_write_ = nullptr;
            throw win32_error("SetHandleInformation for debugger worker input");
        }
        if (!CreatePipe(&stdout_read_, &child_stdout_write, &security, 0U)) {
            CloseHandle(child_stdin_read);
            CloseHandle(stdin_write_);
            stdin_write_ = nullptr;
            throw win32_error("CreatePipe for debugger worker output");
        }
        if (!SetHandleInformation(stdout_read_, HANDLE_FLAG_INHERIT, 0U)) {
            CloseHandle(child_stdin_read);
            CloseHandle(child_stdout_write);
            CloseHandle(stdin_write_);
            CloseHandle(stdout_read_);
            stdin_write_ = nullptr;
            stdout_read_ = nullptr;
            throw win32_error("SetHandleInformation for debugger worker output");
        }

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdInput = child_stdin_read;
        startup.hStdOutput = child_stdout_write;
        startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        PROCESS_INFORMATION process_info{};
        auto command = quote_path(executable.wstring()) + L" --stdio-debugger-worker";
        command.push_back(L'\0');
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                            nullptr, &startup, &process_info)) {
            const auto error = win32_error("CreateProcessW for debugger worker");
            CloseHandle(child_stdin_read);
            CloseHandle(child_stdout_write);
            CloseHandle(stdin_write_);
            CloseHandle(stdout_read_);
            stdin_write_ = nullptr;
            stdout_read_ = nullptr;
            throw error;
        }
        CloseHandle(child_stdin_read);
        CloseHandle(child_stdout_write);
        CloseHandle(process_info.hThread);
        process_ = process_info.hProcess;
    }

    /// Quotes the helper path for CreateProcessW without interpreting shell metacharacters.
    /// @param value Text value to normalize, encode, or store.
    [[nodiscard]] static std::wstring quote_path(std::wstring value) {
        std::wstring quoted{L"\""};
        std::size_t slashes{};
        for (const wchar_t character : value) {
            if (character == L'\\') {
                ++slashes;
                continue;
            }
            if (character == L'\"')
                quoted.append(slashes * 2U + 1U, L'\\');
            else
                quoted.append(slashes, L'\\');
            slashes = 0U;
            quoted.push_back(character);
        }
        quoted.append(slashes * 2U, L'\\');
        quoted.push_back(L'\"');
        return quoted;
    }

    /// Returns a bounded Win32 diagnostic for one native worker operation.
    /// @param operation P-code operation or JSON operation value to inspect.
    [[nodiscard]] static std::system_error win32_error(std::string_view operation) {
        return std::system_error(static_cast<int>(GetLastError()), std::system_category(), std::string{operation});
    }

    /// Allocates a monotonically increasing request identifier unique within this worker process.
    [[nodiscard]] std::string next_request_id() {
        return "worker-" + std::to_string(next_request_.fetch_add(1U, std::memory_order_relaxed));
    }

    /// Writes one JSON-RPC request using the same Content-Length framing as the backend stdio transport.
    /// @param request_id Pending JSON-RPC request identity to complete with an error.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    void write_request(std::string_view request_id, std::string_view method, const JsonValue& params) {
        auto body = object({{"jsonrpc", "2.0"},
                            {"id", std::string{request_id}},
                            {"method", std::string{method}},
                            {"params", params}})
                        .stringify();
        auto frame = "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
        const std::scoped_lock lock(write_mutex_);
        std::size_t offset{};
        while (offset < frame.size()) {
            const auto remaining = frame.size() - offset;
            const DWORD requested = static_cast<DWORD>(std::min<std::size_t>(remaining, MAXDWORD));
            DWORD written{};
            if (!WriteFile(stdin_write_, frame.data() + offset, requested, &written, nullptr) || written == 0U)
                throw win32_error("WriteFile to debugger worker");
            offset += written;
        }
    }

    /// Reads the exact requested number of bytes from the worker pipe, returning false only on clean EOF.
    /// @param destination The destination input used to identify or retrieve the requested value.
    /// @param size Number of bytes to read, write, or validate.
    [[nodiscard]] bool read_exact(char* destination, std::size_t size) {
        std::size_t offset{};
        while (offset < size) {
            const DWORD requested = static_cast<DWORD>(std::min<std::size_t>(size - offset, MAXDWORD));
            DWORD read{};
            if (!ReadFile(stdout_read_, destination + offset, requested, &read, nullptr)) {
                if (GetLastError() == ERROR_BROKEN_PIPE && offset == 0U)
                    return false;
                throw win32_error("ReadFile from debugger worker");
            }
            if (read == 0U) {
                if (offset == 0U)
                    return false;
                throw std::runtime_error("Debugger worker closed a truncated JSON-RPC frame");
            }
            offset += read;
        }
        return true;
    }

    /// Reads and validates one Content-Length frame from the worker's standard output.
    [[nodiscard]] std::optional<std::string> read_frame() {
        std::string headers;
        char character{};
        while (headers.size() <= 8'192U) {
            if (!read_exact(&character, 1U)) {
                if (headers.empty())
                    return std::nullopt;
                throw std::runtime_error("Debugger worker closed a truncated JSON-RPC header");
            }
            headers.push_back(character);
            if (headers.ends_with("\r\n\r\n"))
                break;
        }
        if (!headers.ends_with("\r\n\r\n"))
            throw std::runtime_error("Debugger worker JSON-RPC header is too large");

        constexpr std::string_view header_name{"Content-Length:"};
        const auto header_start = headers.find(header_name);
        if (header_start == std::string::npos)
            throw std::runtime_error("Debugger worker omitted Content-Length");
        const auto number_start = header_start + header_name.size();
        const auto line_end = headers.find("\r\n", number_start);
        auto number = std::string_view{headers}.substr(number_start, line_end - number_start);
        while (!number.empty() && std::isspace(static_cast<unsigned char>(number.front())))
            number.remove_prefix(1U);
        while (!number.empty() && std::isspace(static_cast<unsigned char>(number.back())))
            number.remove_suffix(1U);
        std::size_t length{};
        const auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), length);
        if (error != std::errc{} || end != number.data() + number.size() || length > 64U * 1024U * 1024U)
            throw std::runtime_error("Debugger worker Content-Length is invalid");
        std::string body(length, '\0');
        if (length > 0U && !read_exact(body.data(), length))
            throw std::runtime_error("Debugger worker closed a truncated JSON-RPC body");
        return body;
    }

    /// Continuously correlates worker responses and dispatches asynchronous notifications.
    void read_responses() noexcept {
        try {
            while (const auto body = read_frame()) {
                auto message = JsonValue::parse(*body);
                if (const auto* id = message.find("id"); id != nullptr && id->is_string()) {
                    std::shared_ptr<std::promise<JsonValue>> promise;
                    {
                        const std::scoped_lock lock(pending_mutex_);
                        const auto found = pending_.find(id->string());
                        if (found != pending_.end()) {
                            promise = std::move(found->second);
                            pending_.erase(found);
                        }
                    }
                    if (promise)
                        promise->set_value(std::move(message));
                    continue;
                }
                const auto* method = message.find("method");
                const auto* params = message.find("params");
                if (method != nullptr && method->is_string() && method->string() == "debug/event" &&
                    params != nullptr && notification_handler_)
                    notification_handler_(*params);
            }
            fail_all_pending("Debugger worker closed its response pipe");
        } catch (const std::exception& error) {
            fail_all_pending(std::string{"Debugger worker response reader failed: "} + error.what());
        } catch (...) {
            fail_all_pending("Debugger worker response reader failed unexpectedly");
        }
    }

    /// Completes one timed-out request exceptionally after removing it from the correlation table.
    /// @param request_id Pending JSON-RPC request identity to complete with an error.
    /// @param message Message text to include in the diagnostic or log record.
    void fail_pending(std::string_view request_id, std::string message) noexcept {
        std::shared_ptr<std::promise<JsonValue>> promise;
        {
            const std::scoped_lock lock(pending_mutex_);
            const auto found = pending_.find(request_id);
            if (found == pending_.end())
                return;
            promise = std::move(found->second);
            pending_.erase(found);
        }
        try {
            promise->set_exception(std::make_exception_ptr(RpcError{-32001, std::move(message)}));
        } catch (...) {
        }
    }

    /// Fails all pending calls once the worker pipe reaches EOF or becomes malformed.
    /// @param message Message text to include in the diagnostic or log record.
    void fail_all_pending(std::string message) noexcept {
        std::map<std::string, std::shared_ptr<std::promise<JsonValue>>, std::less<>> pending;
        {
            const std::scoped_lock lock(pending_mutex_);
            pending.swap(pending_);
        }
        for (auto& [id, promise] : pending) {
            static_cast<void>(id);
            try {
                promise->set_exception(std::make_exception_ptr(RpcError{-32001, message}));
            } catch (...) {
            }
        }
    }

    /// Handle to the spawned debugger worker process on Windows.
    HANDLE process_{};
    /// Parent-owned pipe handle used to send framed requests to the worker.
    HANDLE stdin_write_{};
    /// Parent-owned pipe handle used to read framed worker responses.
    HANDLE stdout_read_{};
    /// Thread that reads worker responses and dispatches notifications.
    std::jthread reader_;
#endif
    /// Callback that forwards asynchronous worker notifications to the owner.
    NotificationHandler notification_handler_;
    /// Sequence value used to assign each outgoing RPC request a unique identity.
    std::atomic<std::uint64_t> next_request_{1U};
    /// Indicates that graceful worker shutdown has started.
    std::atomic_bool closing_{};
    /// Indicates that worker process and pipe cleanup has completed.
    std::atomic_bool finalized_{};
    /// Serializes writes to the worker request pipe.
    std::mutex write_mutex_;
    /// Protects the table of requests waiting for worker responses.
    std::mutex pending_mutex_;
    /// Response promises indexed by their worker request identities.
    std::map<std::string, std::shared_ptr<std::promise<JsonValue>>, std::less<>> pending_;
};

} // namespace recode::runtime::rpc
