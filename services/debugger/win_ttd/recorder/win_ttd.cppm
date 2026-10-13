// Module Purpose: Adapts the generic trace-recorder contract to Microsoft TTD.exe on Windows.
// This module owns native process discovery, safe command construction, capture lifecycle, and TTD diagnostic sidecars.
module;

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <tlhelp32.h>
#endif

export module recode.service.debugger.win_ttd.recorder;

import std;
import recode.core;
import recode.observability.telemetry;

export namespace recode::services::debugger::win_ttd::recorder {

namespace core = recode::core;
namespace api = recode::core::contracts;
namespace model = recode::core::trace_recording;
namespace telemetry = recode::observability::telemetry;

namespace detail {

/// Identifies whether an operating-system process can be represented by the positive-PID attach contract.
/// @param process_id Native process identifier reported by Windows process enumeration.
/// @return True for attachable positive identifiers; PID zero is the non-attachable System Idle Process.
[[nodiscard]] inline constexpr bool is_attachable_process_id(std::uint32_t process_id) noexcept {
    return process_id > 0;
}

/// Maps the primary trace path to its provider-generated diagnostic log sidecar.
/// @param trace_path Path ending in the provider's primary trace extension.
/// @return A sibling path with the TTD diagnostic `.out` extension.
[[nodiscard]] inline std::filesystem::path diagnostic_log_path(const std::filesystem::path& trace_path) {
    auto result = trace_path;
    result.replace_extension(".out");
    return result;
}

/// Removes a TTD-created diagnostic sidecar when the request does not ask to retain it.
/// Capture output is written by TTD itself, so cleanup keeps the generic request policy provider-neutral.
class DiagnosticLogCleanup final {
public:
    /// Binds cleanup to the trace and retention choice for one launched recorder process.
    /// @param trace_path Primary trace path whose sibling TTD log is managed.
    /// @param keep_log True preserves the sidecar after recording; false removes it at scope exit.
    DiagnosticLogCleanup(std::filesystem::path trace_path, bool keep_log)
        : output_path_(diagnostic_log_path(trace_path)), keep_log_(keep_log) {}

    /// Removes an unrequested sidecar without allowing cleanup failure to escape stack unwinding.
    ~DiagnosticLogCleanup() noexcept {
        if (!active_ || keep_log_)
            return;
        std::error_code filesystem_error;
        static_cast<void>(std::filesystem::remove(output_path_, filesystem_error));
        if (filesystem_error) {
            try {
                telemetry::log(telemetry::Severity::warning, "debugger",
                               "Could not remove an unrequested TTD diagnostic log");
            } catch (...) {
                // A best-effort destructor cannot turn telemetry failure into process termination.
            }
        }
    }

    /// Removes the sidecar on a successful capture and reports failures to the coordinator.
    /// @return Success when retention is enabled or removal completed; otherwise a filesystem diagnostic.
    [[nodiscard]] core::Result<void> cleanup() {
        if (!active_)
            return {};
        if (keep_log_) {
            active_ = false;
            return {};
        }
        std::error_code filesystem_error;
        static_cast<void>(std::filesystem::remove(output_path_, filesystem_error));
        if (filesystem_error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure,
                                  "The trace completed, but its disabled TTD diagnostic log could not be removed.",
                                  "Close applications using the .out file and delete it manually."));
        active_ = false;
        return {};
    }

    /// Prevents two cleanup guards from owning the same file removal responsibility.
    /// @param other Guard whose path and retention policy must not be copied.
    DiagnosticLogCleanup(const DiagnosticLogCleanup& other) = delete;

    /// Prevents two cleanup guards from owning the same file removal responsibility.
    /// @param other Guard whose cleanup state must not be assigned.
    /// @return No value; assignment is deleted to preserve single ownership.
    DiagnosticLogCleanup& operator=(const DiagnosticLogCleanup& other) = delete;

private:
    /// Sibling `.out` path whose lifetime is controlled by the user output option.
    std::filesystem::path output_path_;
    /// Retention preference captured before the recorder worker starts.
    bool keep_log_{};
    /// Tracks whether this guard still owns cleanup for the output path.
    bool active_{true};
};

/// Quotes one argument using the Windows C runtime command-line parsing rules.
[[nodiscard]] inline std::wstring quote_argument(std::wstring_view value) {
    std::wstring result = L"\"";
    std::size_t backslashes = 0;
    for (const wchar_t character : value) {
        if (character == L'\\') {
            ++backslashes;
        } else if (character == L'\"') {
            result.append(backslashes * 2 + 1, L'\\');
            result.push_back(character);
            backslashes = 0;
        } else {
            result.append(backslashes, L'\\');
            result.push_back(character);
            backslashes = 0;
        }
    }
    result.append(backslashes * 2, L'\\');
    result.push_back(L'\"');
    return result;
}

/// Converts one UTF-8 argument to UTF-16 without interpreting it as shell syntax.
[[nodiscard]] inline std::wstring wide(std::string_view value) {
#ifdef _WIN32
    if (value.empty())
        return {};
    const int required =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (required <= 0)
        throw std::invalid_argument("A recorder argument is not valid UTF-8.");
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(),
                            required) != required)
        throw std::invalid_argument("A recorder argument could not be converted to UTF-16.");
    return result;
#else
    return std::wstring(value.begin(), value.end());
#endif
}

/// Converts a filesystem path supplied as a UTF-8 RPC string to the native path type.
[[nodiscard]] inline std::filesystem::path path_from_utf8(std::string_view value) {
    return std::filesystem::u8path(value.begin(), value.end());
}

/// Converts a UTF-16 process diagnostic to UTF-8 for RPC and editor display.
[[nodiscard]] inline std::string utf8(std::wstring_view value) {
#ifdef _WIN32
    if (value.empty())
        return {};
    const int required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
                                             static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (required <= 0)
        return "Recorder output contains text that could not be decoded.";
    std::string result(static_cast<std::size_t>(required), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), result.data(),
                            required, nullptr, nullptr) != required)
        return "Recorder output contains text that could not be decoded.";
    return result;
#else
    return std::string(value.begin(), value.end());
#endif
}

/// Accepts Windows' case-insensitive spelling of a finalized `.run` trace.
[[nodiscard]] inline bool is_run_path(const std::filesystem::path& value) {
    auto extension = value.extension().string();
    std::ranges::transform(extension, extension.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return extension == ".run";
}

/// Returns one clear generic error for unsupported Windows process operations.
[[nodiscard]] inline core::Error unsupported() {
    return core::Error::make(core::DiagnosticCode::unsupported,
                             "Windows TTD recording is unavailable on this platform.",
                             "Run the Windows TTD provider on a supported Windows installation.");
}

/// Creates an immediately fulfilled task for validation failures before process startup.
template <class T> [[nodiscard]] inline api::Task<core::Result<T>> ready_task(core::Result<T> result) {
    auto control = std::make_shared<api::OperationControl>();
    control->set_status(result ? api::OperationStatus::completed : api::OperationStatus::failed);
    auto promise = std::make_shared<std::promise<core::Result<T>>>();
    promise->set_value(std::move(result));
    return api::Task<core::Result<T>>{promise->get_future().share(), std::move(control)};
}

#ifdef _WIN32
/// Owns one Win32 handle and closes it when its scope ends.
class ScopedHandle final {
public:
    /// Takes ownership of a valid or null Win32 handle.
    explicit ScopedHandle(HANDLE value = nullptr) noexcept : value_(value) {}

    /// Closes the owned handle exactly once.
    ~ScopedHandle() {
        if (value_ != nullptr && value_ != INVALID_HANDLE_VALUE)
            CloseHandle(value_);
    }

    /// Prevents two scoped owners from closing the same handle.
    ScopedHandle(const ScopedHandle&) = delete;

    /// Prevents two scoped owners from closing the same handle.
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    /// Transfers ownership from another scoped handle.
    ScopedHandle(ScopedHandle&& other) noexcept : value_(std::exchange(other.value_, nullptr)) {}

    /// Transfers ownership from another scoped handle.
    ScopedHandle& operator=(ScopedHandle&& other) noexcept {
        if (this != &other) {
            if (value_ != nullptr && value_ != INVALID_HANDLE_VALUE)
                CloseHandle(value_);
            value_ = std::exchange(other.value_, nullptr);
        }
        return *this;
    }

    /// Returns the owned native handle without transferring ownership.
    [[nodiscard]] HANDLE get() const noexcept {
        return value_;
    }

    /// Reports whether the handle is valid for a Win32 operation.
    [[nodiscard]] explicit operator bool() const noexcept {
        return value_ != nullptr && value_ != INVALID_HANDLE_VALUE;
    }

private:
    HANDLE value_{};
};

/// Resolves one executable through the normal Windows executable search path.
[[nodiscard]] inline std::optional<std::wstring> resolve_search_path(std::wstring_view requested) {
    const std::wstring name{requested};
    const DWORD required = SearchPathW(nullptr, name.c_str(), nullptr, 0, nullptr, nullptr);
    if (required == 0)
        return std::nullopt;
    std::vector<wchar_t> resolved(static_cast<std::size_t>(required) + 1U);
    const DWORD length =
        SearchPathW(nullptr, name.c_str(), nullptr, static_cast<DWORD>(resolved.size()), resolved.data(), nullptr);
    if (length == 0 || length >= resolved.size())
        return std::nullopt;
    return std::wstring(resolved.data(), length);
}
#endif

} // namespace detail

/// Implements the portable recorder boundary using Microsoft's Windows TTD.exe utility.
class WinTtdRecorder final : public api::ITraceRecorder {
public:
    /// Creates an idle provider that resolves the selected executable at use time.
    /// @return A recorder with no active process or owned capture resources.
    WinTtdRecorder() = default;

    /// Requests a non-destructive stop and waits for the provider worker to finish.
    ~WinTtdRecorder() override {
        (void)cancel();
        std::scoped_lock start_lock(start_mutex_);
        if (worker_.joinable())
            worker_.join();
    }

    /// Prevents copying a recorder that owns native process state.
    WinTtdRecorder(const WinTtdRecorder&) = delete;

    /// Prevents copying a recorder that owns native process state.
    WinTtdRecorder& operator=(const WinTtdRecorder&) = delete;

    /// Returns TTD health and declarative settings for the frontend capability renderer.
    /// @param configuration Opaque provider values such as a custom TTD executable path.
    /// @return Provider health, replay artifact extension, diagnostic sidecar extension, and capabilities.
    [[nodiscard]] model::ProviderMetadata
    metadata(const model::ProviderConfiguration& configuration = {}) const override {
        model::ProviderMetadata result{
            .id = "windows-ttd",
            .label = "Windows TTD",
            .description = "Record process execution for reverse and forward replay in WinDbg.",
            .artifact_extension = ".run",
            .diagnostic_log_extension = ".out",
            .health = model::ProviderHealth::unsupported,
            .health_message = "Windows TTD is available only on Windows.",
        };
        result.capabilities = capabilities();
#ifdef _WIN32
        const auto executable = resolve_executable(configuration);
        if (!executable) {
            const auto custom = configuration.find("executablePath");
            result.health = custom != configuration.end() && !custom->second.empty()
                                ? model::ProviderHealth::invalid_configuration
                                : model::ProviderHealth::not_found;
            result.health_message = executable.error().message;
            return result;
        }
        result.health = model::ProviderHealth::ready;
        result.health_message = configuration.contains("executablePath") && !configuration.at("executablePath").empty()
                                    ? "Using the configured recorder executable."
                                    : "Using TTD.exe from the system PATH.";
#endif
        return result;
    }

    /// Validates generic launch/attach, output, limits, and provider-defined settings.
    /// @param request Candidate recording values after coordinator output-name reservation.
    /// @return Success when TTD can accept the request, otherwise an actionable validation error.
    [[nodiscard]] core::Result<void> validate(const model::RecordingRequest& request) const override {
#ifndef _WIN32
        static_cast<void>(request);
        return std::unexpected(detail::unsupported());
#else
        if (const auto executable = resolve_executable(request.provider_configuration); !executable)
            return std::unexpected(executable.error());
        if (const auto* launch = std::get_if<model::LaunchTarget>(&request.target)) {
            std::error_code filesystem_error;
            if (launch->executable.empty() || !std::filesystem::is_regular_file(launch->executable, filesystem_error))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The selected executable does not exist or is not a file."));
            if (!launch->working_directory.empty() &&
                !std::filesystem::is_directory(launch->working_directory, filesystem_error))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The selected working directory does not exist."));
        } else if (std::get<model::AttachTarget>(request.target).process_id == 0) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A positive process ID is required for attachment."));
        }
        if (request.output_trace.empty() || !detail::is_run_path(request.output_trace))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Windows TTD requires an output path ending in .run."));
        std::error_code filesystem_error;
        const auto parent = request.output_trace.parent_path();
        if (parent.empty() || !std::filesystem::is_directory(parent, filesystem_error))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The selected trace directory does not exist."));
        if (std::filesystem::exists(request.output_trace, filesystem_error))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::conflict, "The selected output trace already exists."));
        if (filesystem_error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure, "Could not check the selected trace output path."));
        // TTD writes `.out` beside `.run` even when ReCode will discard the log afterward.
        const auto diagnostic_path = detail::diagnostic_log_path(request.output_trace);
        if (std::filesystem::exists(diagnostic_path, filesystem_error))
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "The selected diagnostic output path already exists."));
        if (filesystem_error)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::io_failure, "Could not check the diagnostic output path."));
        if (request.maximum_file_size_bytes) {
            constexpr std::uint64_t megabyte = 1024U * 1024U;
            const auto size_mb = *request.maximum_file_size_bytes / megabyte;
            if (*request.maximum_file_size_bytes < megabyte || *request.maximum_file_size_bytes % megabyte != 0 ||
                size_mb > static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "TTD trace size must be a whole number of megabytes and at least 1 MB."));
            if (request.retention_mode == model::RetentionMode::rolling && size_mb > 32768U)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::invalid_argument,
                                      "TTD rolling-buffer size must be between 1 MB and 32,768 MB."));
        } else if (request.retention_mode == model::RetentionMode::rolling) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Rolling Buffer requires a maximum buffer size."));
        }
        if (request.maximum_duration && request.maximum_duration->count() <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Maximum recording duration must be greater than zero."));
        for (const auto& module : request.module_filters)
            if (module.empty() || module.find_first_of("\r\n\0") != std::string::npos)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Module filters must contain non-empty single-line names."));
        if (const auto selected = request.provider_configuration.find("replayCpuSupport");
            selected != request.provider_configuration.end() && !valid_replay_cpu(selected->second))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The selected replay CPU compatibility value is unsupported."));
        if (const auto count = request.provider_configuration.find("numVCpu");
            count != request.provider_configuration.end() && !valid_virtual_cpu_count(count->second))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Virtual CPU count must be a positive whole number."));
        return {};
#endif
    }

    /// Lists attachable processes with best-effort path, architecture, and elevation metadata.
    /// @return Positive-PID process descriptors sorted by executable name and ID, or a Win32 discovery error.
    [[nodiscard]] core::Result<std::vector<model::ProcessDescriptor>> processes() const override {
        telemetry::Span span{"debugger.trace_recorder.processes", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "debugger"};
#ifndef _WIN32
        span.fail("TTD process discovery is unavailable on this platform");
        return std::unexpected(detail::unsupported());
#else
        detail::ScopedHandle snapshot{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)};
        if (!snapshot) {
            span.fail("Windows could not create a process snapshot");
            telemetry::log(telemetry::Severity::warning, "debugger", "TTD process discovery could not start");
            return std::unexpected(native_error("process discovery", "Could not enumerate Windows processes."));
        }
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (!Process32FirstW(snapshot.get(), &entry)) {
            span.fail("Windows returned no process entries");
            telemetry::log(telemetry::Severity::warning, "debugger", "TTD process discovery returned no entries");
            return std::unexpected(native_error("process discovery", "Could not read the process list."));
        }
        std::vector<model::ProcessDescriptor> result;
        do {
            // PID zero is Windows System Idle Process, which cannot be attached to and invalidates the RPC DTO.
            if (!detail::is_attachable_process_id(entry.th32ProcessID))
                continue;
            model::ProcessDescriptor process{
                .process_id = entry.th32ProcessID,
                .name = detail::utf8(entry.szExeFile),
            };
            detail::ScopedHandle target{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID)};
            if (target) {
                std::vector<wchar_t> path(32768U);
                DWORD length = static_cast<DWORD>(path.size());
                if (QueryFullProcessImageNameW(target.get(), 0, path.data(), &length))
                    process.executable = std::filesystem::path(std::wstring(path.data(), length));
                TOKEN_ELEVATION elevation{};
                DWORD returned = 0;
                detail::ScopedHandle token;
                HANDLE raw_token = nullptr;
                if (OpenProcessToken(target.get(), TOKEN_QUERY, &raw_token)) {
                    token = detail::ScopedHandle{raw_token};
                    if (GetTokenInformation(token.get(), TokenElevation, &elevation, sizeof(elevation), &returned))
                        process.elevated = elevation.TokenIsElevated != 0;
                }
                BOOL wow64 = FALSE;
                if (IsWow64Process(target.get(), &wow64)) {
                    if (wow64)
                        process.architecture = "x86";
                    else {
                        SYSTEM_INFO system{};
                        GetNativeSystemInfo(&system);
                        switch (system.wProcessorArchitecture) {
                            case PROCESSOR_ARCHITECTURE_AMD64:
                                process.architecture = "x64";
                                break;
                            case PROCESSOR_ARCHITECTURE_ARM64:
                                process.architecture = "ARM64";
                                break;
                            case PROCESSOR_ARCHITECTURE_INTEL:
                                process.architecture = "x86";
                                break;
                            default:
                                process.architecture = "Unknown";
                                break;
                        }
                    }
                }
            }
            result.push_back(std::move(process));
        } while (Process32NextW(snapshot.get(), &entry));
        std::ranges::sort(result, [](const auto& left, const auto& right) {
            if (left.name != right.name)
                return left.name < right.name;
            return left.process_id < right.process_id;
        });
        span.attribute("recode.trace_recorder.process_count", static_cast<std::int64_t>(result.size()));
        span.result("listed");
        return result;
#endif
    }

    /// Starts the provider worker and reports the real TTD initialization boundary.
    /// @param request Validated capture target, output policy, retention, and provider settings.
    /// @param context Operation identity and cancellation context propagated to the worker.
    /// @param event_sink Receives provider lifecycle transitions; an empty sink is allowed.
    /// @return A shared asynchronous capture result whose cancellation stops recording without killing the target.
    [[nodiscard]] api::Task<core::Result<model::RecordingResult>>
    record(model::RecordingRequest request, api::OperationContext context, api::RecorderEventSink event_sink) override {
        telemetry::Span span{"debugger.trace_recorder.start", context.operation_id, telemetry::SpanKind::internal,
                             "debugger"};
        const auto captured_context = telemetry::capture_context(context.operation_id);
        if (auto validation = validate(request); !validation) {
            span.fail("TTD recording request failed validation");
            return detail::ready_task<model::RecordingResult>(std::unexpected(validation.error()));
        }
#ifndef _WIN32
        static_cast<void>(event_sink);
        span.fail("TTD recording is unavailable on this platform");
        return detail::ready_task<model::RecordingResult>(std::unexpected(detail::unsupported()));
#else
        std::scoped_lock start_lock(start_mutex_);
        {
            std::scoped_lock lock(mutex_);
            if (active_)
                return detail::ready_task<model::RecordingResult>(std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict, "A Windows TTD recording is already active.")));
        }
        if (worker_.joinable())
            worker_.join();
        auto control = std::make_shared<api::OperationControl>();
        auto promise = std::make_shared<std::promise<core::Result<model::RecordingResult>>>();
        auto future = promise->get_future().share();
        std::wstring executable;
        if (auto resolved = resolve_executable(request.provider_configuration); resolved)
            executable = std::move(*resolved);
        else
            return detail::ready_task<model::RecordingResult>(std::unexpected(resolved.error()));
        {
            std::scoped_lock lock(mutex_);
            if (active_)
                return detail::ready_task<model::RecordingResult>(std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict, "A Windows TTD recording is already active.")));
            active_ = true;
            stop_requested_ = false;
            stop_sent_ = false;
            stop_in_progress_ = false;
            recording_initialized_ = false;
            active_executable_ = executable;
            active_process_id_ = std::holds_alternative<model::AttachTarget>(request.target)
                                     ? std::get<model::AttachTarget>(request.target).process_id
                                     : 0U;
        }
        control->set_status(api::OperationStatus::running);
        const auto task_cancellation = control->cancellation();
        worker_ = std::jthread{[this, request = std::move(request), context = std::move(context), event_sink,
                                captured_context, task_cancellation, control, promise](std::stop_token) mutable {
            telemetry::ContextScope active_context{captured_context};
            telemetry::Span worker_span{"debugger.trace_recorder.record", captured_context.operation_id(),
                                        telemetry::SpanKind::internal, "debugger"};
            worker_span.attribute("recode.trace_recorder.keep_diagnostic_log", request.keep_diagnostic_log);
            core::Result<model::RecordingResult> result;
            try {
                result = run(std::move(request), context, task_cancellation, event_sink);
            } catch (const std::exception& exception) {
                result = std::unexpected(
                    core::Error::make(core::DiagnosticCode::io_failure,
                                      "The Windows TTD recorder failed: " + std::string(exception.what())));
            } catch (...) {
                result = std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                           "The Windows TTD recorder failed unexpectedly."));
            }
            control->set_status(result ? api::OperationStatus::completed : api::OperationStatus::failed);
            if (!result)
                worker_span.fail("TTD recording failed");
            else
                worker_span.result("completed");
            promise->set_value(std::move(result));
            std::scoped_lock lock(mutex_);
            active_ = false;
            active_process_id_ = 0;
            active_executable_.clear();
            stop_requested_ = false;
            stop_sent_ = false;
            stop_in_progress_ = false;
            recording_initialized_ = false;
        }};
        span.result("started");
        return api::Task<core::Result<model::RecordingResult>>{std::move(future), std::move(control)};
#endif
    }

    /// Stops TTD through its supported PID control switch without terminating the target.
    [[nodiscard]] core::Result<void> stop() override {
#ifndef _WIN32
        return std::unexpected(detail::unsupported());
#else
        std::wstring executable;
        std::uint32_t process_id = 0;
        {
            std::scoped_lock lock(mutex_);
            if (!active_)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict, "No Windows TTD recording is active."));
            stop_requested_ = true;
            if (active_process_id_ == 0 || !recording_initialized_)
                return {};
            if (stop_sent_ || stop_in_progress_)
                return {};
            stop_in_progress_ = true;
            executable = active_executable_;
            process_id = active_process_id_;
        }
        auto result = invoke_stop(executable, process_id);
        {
            std::scoped_lock lock(mutex_);
            stop_in_progress_ = false;
            stop_sent_ = result.has_value();
        }
        return result;
#endif
    }

    /// Uses the same safe provider stop path for cancellation and preserves target processes.
    [[nodiscard]] core::Result<void> cancel() override {
        return stop();
    }

    /// Builds the exact TTD argument list for deterministic provider translation checks.
    /// @param request Validated generic capture configuration to translate.
    /// @param init_event_name Unique local event signaled after TTD initializes recording.
    /// @return Individual UTF-16 command-line arguments before Windows quoting is applied.
    [[nodiscard]] static std::vector<std::wstring> build_arguments(const model::RecordingRequest& request,
                                                                   std::wstring_view init_event_name) {
        std::vector<std::wstring> arguments{L"-noUI", L"-out", request.output_trace.wstring()};
        if (request.retention_mode == model::RetentionMode::rolling)
            arguments.emplace_back(L"-ring");
        if (request.maximum_file_size_bytes) {
            constexpr std::uint64_t megabyte = 1024U * 1024U;
            arguments.emplace_back(L"-maxFile");
            arguments.push_back(std::to_wstring(*request.maximum_file_size_bytes / megabyte));
        }
        if (request.record_children)
            arguments.emplace_back(L"-children");
        for (const auto& module : request.module_filters) {
            arguments.emplace_back(L"-module");
            arguments.push_back(detail::wide(module));
        }
        if (const auto replay_cpu = request.provider_configuration.find("replayCpuSupport");
            replay_cpu != request.provider_configuration.end()) {
            arguments.emplace_back(L"-replayCpuSupport");
            arguments.push_back(detail::wide(replay_cpu->second));
        }
        if (const auto vcpu = request.provider_configuration.find("numVCpu");
            vcpu != request.provider_configuration.end()) {
            arguments.emplace_back(L"-numVCpu");
            arguments.push_back(detail::wide(vcpu->second));
        }
        arguments.emplace_back(L"-onInitCompleteEvent");
        arguments.emplace_back(init_event_name);
        if (const auto* launch = std::get_if<model::LaunchTarget>(&request.target)) {
            arguments.emplace_back(L"-launch");
            arguments.push_back(launch->executable.wstring());
            for (const auto& argument : launch->arguments)
                arguments.push_back(detail::wide(argument));
        } else {
            arguments.emplace_back(L"-attach");
            arguments.push_back(std::to_wstring(std::get<model::AttachTarget>(request.target).process_id));
        }
        return arguments;
    }

    /// Builds a quoted command line from the explicit executable and TTD arguments.
    [[nodiscard]] static std::wstring
    build_command_line(const model::RecordingRequest& request, std::wstring_view executable,
                       std::wstring_view init_event_name = L"Local\\ReCodeTraceInit") {
        std::wstring command = detail::quote_argument(executable);
        for (const auto& argument : build_arguments(request, init_event_name))
            command += L" " + detail::quote_argument(argument);
        return command;
    }

    /// Snapshots existing `.run` files so child outputs are not confused with unrelated project traces.
    [[nodiscard]] static core::Result<std::set<std::filesystem::path>>
    existing_trace_paths(const std::filesystem::path& directory) {
        std::set<std::filesystem::path> result;
        std::error_code filesystem_error;
        std::filesystem::directory_iterator entry(directory, filesystem_error), end;
        if (filesystem_error)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Could not inspect the trace output directory before recording."));
        for (; entry != end; entry.increment(filesystem_error)) {
            if (filesystem_error)
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::io_failure,
                                      "Could not inspect the trace output directory before recording."));
            if (entry->is_regular_file(filesystem_error) && detail::is_run_path(entry->path()))
                result.insert(entry->path().lexically_normal());
            if (filesystem_error)
                return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                         "Could not inspect existing trace files before recording."));
        }
        return result;
    }

    /// Returns only newly created sibling traces when the caller requested child-process capture.
    [[nodiscard]] static std::vector<std::filesystem::path>
    new_child_traces(const std::filesystem::path& parent_trace,
                     const std::set<std::filesystem::path>& preexisting_paths) {
        std::vector<std::filesystem::path> children;
        std::error_code filesystem_error;
        for (std::filesystem::directory_iterator entry(parent_trace.parent_path(), filesystem_error), end;
             !filesystem_error && entry != end; entry.increment(filesystem_error)) {
            if (!entry->is_regular_file(filesystem_error) || filesystem_error || !detail::is_run_path(entry->path()) ||
                entry->path().lexically_normal() == parent_trace.lexically_normal() ||
                preexisting_paths.contains(entry->path().lexically_normal()))
                continue;
            children.push_back(entry->path());
        }
        std::ranges::sort(children);
        return children;
    }

    /// Resolves a configured executable or a PATH lookup through an injected resolver for focused tests.
    /// @param configuration Opaque provider settings; a non-empty `executablePath` takes precedence.
    /// @param search_path Resolver for the default or legacy executable name, injected by tests.
    /// @return A native executable path or a validation/resource error.
    [[nodiscard]] static core::Result<std::wstring>
    resolve_executable_for(const model::ProviderConfiguration& configuration,
                           const std::function<std::optional<std::wstring>(std::wstring_view)>& search_path) {
        if (const auto custom = configuration.find("executablePath");
            custom != configuration.end() && !custom->second.empty()) {
            const auto path = detail::path_from_utf8(custom->second);
            std::error_code filesystem_error;
            auto extension = path.extension().string();
            std::ranges::transform(extension, extension.begin(),
                                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            if (extension != ".exe" || !std::filesystem::is_regular_file(path, filesystem_error))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "The configured TTD executable is invalid."));
            return path.wstring();
        }
        if (const char* legacy_override = std::getenv("TTD_EXE");
            legacy_override != nullptr && *legacy_override != '\0') {
            if (const auto resolved = search_path(detail::wide(legacy_override)))
                return *resolved;
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD_EXE does not resolve to an executable."));
        }
        if (const auto resolved = search_path(L"TTD.exe"))
            return *resolved;
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "TTD.exe was not found in PATH.",
                                                 "Choose TTD.exe or install Microsoft's TTD command-line utility."));
    }

    /// Builds a sorted UTF-16 environment block for a launched target.
    /// @param request Launch target and environment inheritance policy.
    /// @return A double-null-terminated native block, or an empty vector to inherit the current environment.
    [[nodiscard]] static std::vector<wchar_t> build_environment_block(const model::RecordingRequest& request) {
#ifdef _WIN32
        const auto* launch = std::get_if<model::LaunchTarget>(&request.target);
        if (launch == nullptr || (launch->inherit_environment && launch->environment.empty()))
            return {};
        std::map<std::wstring, std::wstring> values;
        if (launch->inherit_environment) {
            if (LPWCH inherited = GetEnvironmentStringsW(); inherited != nullptr) {
                for (const wchar_t* entry = inherited; *entry != L'\0';) {
                    const std::wstring value(entry);
                    const auto separator = value.find(L'=', 1);
                    if (separator != std::wstring::npos)
                        values[value.substr(0, separator)] = value.substr(separator + 1);
                    entry += value.size() + 1;
                }
                FreeEnvironmentStringsW(inherited);
            }
        }
        for (const auto& [key, value] : launch->environment)
            values[detail::wide(key)] = detail::wide(value);
        std::vector<wchar_t> block;
        for (const auto& [key, value] : values) {
            const auto entry = key + L"=" + value;
            block.insert(block.end(), entry.begin(), entry.end());
            block.push_back(L'\0');
        }
        block.push_back(L'\0');
        return block;
#else
        static_cast<void>(request);
        return {};
#endif
    }

private:
    /// Returns the data-driven capabilities available from the Windows TTD provider.
    [[nodiscard]] static std::vector<model::ProviderCapability> capabilities() {
        using model::CapabilityInputKind;
        using model::CapabilitySupport;
        std::vector<model::ProviderCapability> result{
            {"launch", "Target", "Launch Process", "Start and record a new process.", CapabilitySupport::native},
            {"attach", "Target", "Attach to Process", "Record an existing process by process ID.",
             CapabilitySupport::native},
            {"maximumDuration", "Capture Limits", "Maximum duration", "ReCode stops capture at this elapsed time.",
             CapabilitySupport::emulated},
            {"maximumFileSize", "Capture Limits", "Maximum trace size",
             "Limit the trace or rolling buffer size in whole megabytes.", CapabilitySupport::native, false, 1},
            {"rollingBuffer", "Capture Strategy", "Rolling Buffer",
             "Retain only the most recent execution history within the configured size.", CapabilitySupport::native},
            {"recordChildren", "Process", "Record child processes", "Capture children as separate trace artifacts.",
             CapabilitySupport::native, true},
            {"moduleFilters",
             "Module Filtering",
             "Modules",
             "Record while execution is within selected modules and code called from them.",
             CapabilitySupport::native,
             true,
             std::nullopt,
             std::nullopt,
             {},
             CapabilityInputKind::token_list},
            {"executablePath",
             "Provider",
             "TTD executable",
             "Use an explicitly selected TTD.exe path; an empty value resolves TTD.exe through PATH.",
             CapabilitySupport::native,
             true,
             std::nullopt,
             std::nullopt,
             {},
             CapabilityInputKind::path},
            {"replayCpuSupport",
             "Replay CPU",
             "Replay CPU compatibility",
             "Choose the CPU features required when replaying this trace. Default is recommended.",
             CapabilitySupport::native,
             true,
             std::nullopt,
             std::nullopt,
             {{"Default", "Default", "Requires common CPU support and offers good portability."},
              {"MostConservative", "Most Conservative",
               "Avoids special CPU requirements for cross-architecture replay."},
              {"MostAggressive", "Most Aggressive",
               "Assumes replay uses a CPU at least as capable as the recording CPU."},
              {"IntelAvxRequired", "Intel/AMD AVX Required", "Requires a 64-bit Intel or AMD CPU with AVX."},
              {"IntelAvx2Required", "Intel/AMD AVX2 Required", "Requires a 64-bit Intel or AMD CPU with AVX2."}},
             CapabilityInputKind::choice},
            {"numVCpu",
             "Virtual CPUs",
             "Virtual CPU count",
             "Advanced memory setting. Lower values can severely reduce tracing performance.",
             CapabilitySupport::native,
             true,
             1,
             std::nullopt,
             {},
             CapabilityInputKind::number},
        };
        return result;
    }

    /// Resolves the configured recorder executable exactly or applies the documented PATH default.
    [[nodiscard]] static core::Result<std::wstring>
    resolve_executable(const model::ProviderConfiguration& configuration) {
#ifndef _WIN32
        static_cast<void>(configuration);
        return std::unexpected(detail::unsupported());
#else
        return resolve_executable_for(configuration, detail::resolve_search_path);
#endif
    }

    /// Rejects replay CPU values that are not part of Microsoft's documented enumeration.
    [[nodiscard]] static bool valid_replay_cpu(std::string_view value) {
        static constexpr std::array values{"Default", "MostConservative", "MostAggressive", "IntelAvxRequired",
                                           "IntelAvx2Required"};
        return std::ranges::find(values, value) != values.end();
    }

    /// Accepts only positive decimal virtual CPU counts representable by TTD's integer argument.
    [[nodiscard]] static bool valid_virtual_cpu_count(std::string_view value) {
        std::uint32_t count{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), count);
        return !value.empty() && error == std::errc{} && end == value.data() + value.size() && count > 0;
    }

#ifdef _WIN32
    /// Executes one validated TTD request and translates native process state to a generic result.
    /// @param request Capture target, output path, diagnostic-log retention, and TTD settings.
    /// @param context Operation context propagated from the recording RPC.
    /// @param task_cancellation Cancellation signal owned by the provider task.
    /// @param event_sink Lifecycle callback used to publish initialization and finalization transitions.
    /// @return Completed trace metadata, or a bounded provider/filesystem diagnostic.
    [[nodiscard]] core::Result<model::RecordingResult> run(model::RecordingRequest request,
                                                           const api::OperationContext& context,
                                                           const api::CancellationToken& task_cancellation,
                                                           const api::RecorderEventSink& event_sink) {
        if (context.cancellation.stop_requested() || task_cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "The trace recording was cancelled before TTD started."));
        std::uint64_t event_suffix = next_event_id_.fetch_add(1, std::memory_order_relaxed);
        const std::wstring event_name =
            L"Local\\ReCodeTtdInit-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(event_suffix);
        detail::ScopedHandle initialized{CreateEventW(nullptr, TRUE, FALSE, event_name.c_str())};
        if (!initialized)
            return std::unexpected(
                native_error("initialization event", "Could not create the TTD initialization event."));
        SECURITY_ATTRIBUTES security{.nLength = sizeof(SECURITY_ATTRIBUTES), .bInheritHandle = TRUE};
        detail::ScopedHandle read_pipe;
        detail::ScopedHandle write_pipe;
        HANDLE raw_read = nullptr;
        HANDLE raw_write = nullptr;
        if (!CreatePipe(&raw_read, &raw_write, &security, 0))
            return std::unexpected(native_error("output capture", "Could not create a recorder diagnostic pipe."));
        read_pipe = detail::ScopedHandle{raw_read};
        write_pipe = detail::ScopedHandle{raw_write};
        (void)SetHandleInformation(read_pipe.get(), HANDLE_FLAG_INHERIT, 0);
        detail::ScopedHandle input{CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security,
                                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
        if (!input)
            return std::unexpected(native_error("standard input", "Could not open the non-interactive input device."));
        std::set<std::filesystem::path> existing_traces;
        if (request.record_children) {
            auto captured_paths = existing_trace_paths(request.output_trace.parent_path());
            if (!captured_paths)
                return std::unexpected(captured_paths.error());
            existing_traces = std::move(*captured_paths);
        }

        SIZE_T attribute_bytes = 0;
        (void)InitializeProcThreadAttributeList(nullptr, 1, 0, &attribute_bytes);
        std::vector<std::byte> attribute_storage(attribute_bytes);
        auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attribute_storage.data());
        if (attribute_bytes == 0 || !InitializeProcThreadAttributeList(attributes, 1, 0, &attribute_bytes))
            return std::unexpected(native_error("process startup", "Could not prepare safe inherited handles."));
        const std::array inherited_handles{write_pipe.get(), input.get()};
        const BOOL attributes_ready = UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                                                const_cast<HANDLE*>(inherited_handles.data()),
                                                                sizeof(inherited_handles), nullptr, nullptr);
        if (!attributes_ready) {
            DeleteProcThreadAttributeList(attributes);
            return std::unexpected(native_error("process startup", "Could not restrict inherited handles."));
        }

        std::wstring executable;
        {
            std::scoped_lock lock(mutex_);
            executable = active_executable_;
        }
        const std::wstring command = build_command_line(request, executable, event_name);
        std::vector<wchar_t> mutable_command(command.begin(), command.end());
        mutable_command.push_back(L'\0');
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof(startup);
        startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        startup.StartupInfo.hStdInput = input.get();
        startup.StartupInfo.hStdOutput = write_pipe.get();
        startup.StartupInfo.hStdError = write_pipe.get();
        startup.lpAttributeList = attributes;
        PROCESS_INFORMATION process_info{};
        const auto* launch = std::get_if<model::LaunchTarget>(&request.target);
        const std::wstring directory = launch == nullptr ? L"" : launch->working_directory.wstring();
        auto environment = build_environment_block(request);
        const BOOL created =
            CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, TRUE,
                           CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT,
                           environment.empty() ? nullptr : environment.data(),
                           directory.empty() ? nullptr : directory.c_str(), &startup.StartupInfo, &process_info);
        DeleteProcThreadAttributeList(attributes);
        if (!created)
            return std::unexpected(native_error("process launch", "Windows could not start the configured TTD.exe."));
        // Install cleanup only after process creation so unrelated pre-existing files are never removed.
        detail::DiagnosticLogCleanup diagnostic_log_cleanup{request.output_trace, request.keep_diagnostic_log};
        detail::ScopedHandle recorder_process{process_info.hProcess};
        detail::ScopedHandle recorder_thread{process_info.hThread};
        write_pipe = detail::ScopedHandle{};
        (void)SetThreadPriority(recorder_thread.get(), THREAD_PRIORITY_NORMAL);
        emit(event_sink, {model::RecordingState::initializing});

        std::string output;
        const auto read_output = [&]() {
            DWORD available = 0;
            while (PeekNamedPipe(read_pipe.get(), nullptr, 0, nullptr, &available, nullptr) && available > 0) {
                std::array<char, 4096> buffer{};
                DWORD read = 0;
                if (!ReadFile(read_pipe.get(), buffer.data(),
                              std::min<DWORD>(available, static_cast<DWORD>(buffer.size())), &read, nullptr) ||
                    read == 0)
                    break;
                output.append(buffer.data(), read);
                if (output.size() > 65536U)
                    output.erase(0, output.size() - 65536U);
                if (const auto process_id = parse_process_id(output)) {
                    std::scoped_lock lock(mutex_);
                    if (active_process_id_ == 0)
                        active_process_id_ = *process_id;
                }
            }
        };
        const auto current_process_id = [&]() -> std::uint32_t {
            std::scoped_lock lock(mutex_);
            return active_process_id_;
        };
        bool initialization_signaled = false;
        const auto initialization_deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (std::chrono::steady_clock::now() < initialization_deadline) {
            read_output();
            if (WaitForSingleObject(initialized.get(), 0) == WAIT_OBJECT_0) {
                initialization_signaled = true;
                break;
            }
            if (WaitForSingleObject(recorder_process.get(), 0) == WAIT_OBJECT_0)
                break;
            if (context.cancellation.stop_requested() || task_cancellation.stop_requested())
                (void)stop();
            if (current_process_id() != 0) {
                const auto event = model::RecorderEvent{model::RecordingState::initializing, current_process_id(), {}};
                emit(event_sink, event);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        read_output();
        if (!initialization_signaled) {
            DWORD exit_code = 1;
            (void)GetExitCodeProcess(recorder_process.get(), &exit_code);
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                initialization_diagnostic(output, request.output_trace, exit_code,
                                          "TTD did not signal that recording initialization completed.")));
        }
        const auto target_pid = current_process_id();
        if (target_pid == 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                initialization_diagnostic(
                    output, request.output_trace, 1,
                    "TTD initialized but did not report the target process ID; ReCode cannot stop capture safely.")));
        {
            std::scoped_lock lock(mutex_);
            recording_initialized_ = true;
        }
        emit(event_sink, {model::RecordingState::recording, target_pid, {}});
        if (context.cancellation.stop_requested() || task_cancellation.stop_requested())
            (void)stop();

        for (;;) {
            read_output();
            if (context.cancellation.stop_requested() || task_cancellation.stop_requested())
                (void)stop();
            bool stop_waiting = false;
            {
                std::scoped_lock lock(mutex_);
                stop_waiting = stop_requested_ && !stop_sent_ && !stop_in_progress_ && active_process_id_ != 0;
            }
            if (stop_waiting)
                (void)stop();
            const DWORD status = WaitForSingleObject(recorder_process.get(), 100);
            if (status == WAIT_OBJECT_0)
                break;
            if (status == WAIT_FAILED)
                return std::unexpected(native_error("process wait", "Could not observe the TTD process."));
        }
        read_output();
        emit(event_sink, {model::RecordingState::finalizing, target_pid, {}});
        DWORD exit_code = 1;
        if (!GetExitCodeProcess(recorder_process.get(), &exit_code))
            return std::unexpected(native_error("process result", "Could not read the TTD exit code."));
        if (exit_code != 0)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure, initialization_diagnostic(output, request.output_trace, exit_code,
                                                                            "TTD.exe exited with a non-zero status.")));
        std::error_code filesystem_error;
        if (!std::filesystem::is_regular_file(request.output_trace, filesystem_error))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::io_failure,
                initialization_diagnostic(output, request.output_trace, exit_code,
                                          "TTD.exe exited successfully without producing the requested trace.")));
        model::RecordingResult result{
            .trace = request.output_trace,
            .target_process_id = target_pid,
            .exit_code = static_cast<std::int64_t>(exit_code),
            .size_bytes = std::filesystem::file_size(request.output_trace, filesystem_error),
            .completion_reason = model::CompletionReason::unspecified,
            .completed = true,
        };
        if (request.record_children) {
            result.child_traces = new_child_traces(request.output_trace, existing_traces);
            // TTD writes one diagnostic sidecar per child trace, so apply the same retention choice to each child.
            for (const auto& child_trace : result.child_traces) {
                detail::DiagnosticLogCleanup child_log_cleanup{child_trace, request.keep_diagnostic_log};
                const auto cleaned = child_log_cleanup.cleanup();
                if (!cleaned)
                    return std::unexpected(cleaned.error());
            }
        }
        const auto cleaned = diagnostic_log_cleanup.cleanup();
        if (!cleaned)
            return std::unexpected(cleaned.error());
        return result;
    }

    /// Sends the documented TTD stop request without terminating the target process.
    [[nodiscard]] core::Result<void> invoke_stop(std::wstring_view executable, std::uint32_t process_id) const {
        const std::wstring command = detail::quote_argument(executable) + L" -stop " + std::to_wstring(process_id);
        std::vector<wchar_t> mutable_command(command.begin(), command.end());
        mutable_command.push_back(L'\0');
        STARTUPINFOW startup{.cb = sizeof(STARTUPINFOW)};
        PROCESS_INFORMATION process_info{};
        std::wstring native_executable{executable};
        if (!CreateProcessW(native_executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, nullptr, nullptr, &startup, &process_info))
            return std::unexpected(
                native_error("stop request", "TTD.exe could not stop tracing the selected process."));
        detail::ScopedHandle process{process_info.hProcess};
        detail::ScopedHandle thread{process_info.hThread};
        const DWORD wait = WaitForSingleObject(process.get(), 10000);
        if (wait != WAIT_OBJECT_0) {
            (void)TerminateProcess(process.get(), 1);
            return std::unexpected(core::Error::make(core::DiagnosticCode::timeout,
                                                     "TTD.exe did not complete the stop request within 10 seconds."));
        }
        DWORD exit_code = 1;
        if (!GetExitCodeProcess(process.get(), &exit_code) || exit_code != 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "TTD.exe rejected the stop request for the selected process."));
        return {};
    }

    /// Reports an initialization failure with bounded provider output and sidecar diagnostics.
    [[nodiscard]] static std::string initialization_diagnostic(std::string output, const std::filesystem::path& trace,
                                                               DWORD exit_code, std::string_view summary) {
        std::string result{summary};
        if (output.find("EULA") != std::string::npos || output.find("license") != std::string::npos ||
            output.find("License") != std::string::npos)
            result = "TTD.exe needs its license accepted interactively. Start TTD.exe once, review and accept the "
                     "license, then retry.";
        result += " (exit code " + std::to_string(exit_code) + ").";
        const auto sidecar = trace.parent_path() / (trace.stem().string() + ".out");
        std::ifstream diagnostics(sidecar, std::ios::binary);
        if (diagnostics) {
            diagnostics.seekg(0, std::ios::end);
            const auto length = diagnostics.tellg();
            if (length > 0) {
                constexpr std::streamoff limit = 16384;
                diagnostics.seekg(std::max<std::streamoff>(0, length - limit), std::ios::beg);
                std::string excerpt(static_cast<std::size_t>(std::min<std::streamoff>(length, limit)), '\0');
                diagnostics.read(excerpt.data(), static_cast<std::streamsize>(excerpt.size()));
                output += "\n" + excerpt;
            }
        }
        if (!output.empty()) {
            result += "\nRecording diagnostics:\n";
            result += output.substr(output.size() > 16384U ? output.size() - 16384U : 0U);
        }
        return result;
    }

    /// Extracts the target PID from TTD's documented recording progress output.
    [[nodiscard]] static std::optional<std::uint32_t> parse_process_id(std::string_view output) {
        for (const std::string_view marker : {"(PID:", "PID:"}) {
            auto position = output.find(marker);
            if (position == std::string_view::npos)
                continue;
            position += marker.size();
            while (position < output.size() && output[position] == ' ')
                ++position;
            std::uint32_t process_id{};
            const auto [end, error] =
                std::from_chars(output.data() + position, output.data() + output.size(), process_id);
            if (error == std::errc{} && process_id != 0 && end != output.data() + position)
                return process_id;
        }
        return std::nullopt;
    }

    /// Converts a Win32 error to a bounded actionable provider diagnostic.
    [[nodiscard]] static core::Error native_error(std::string_view operation, std::string_view detail_text) {
        const DWORD code = GetLastError();
        if (code == ERROR_ELEVATION_REQUIRED || code == ERROR_ACCESS_DENIED)
            return core::Error::make(core::DiagnosticCode::resource_unavailable,
                                     "Recording requires elevated privileges for this target.",
                                     "Run VS Code with administrator privileges, or select a process you can access.");
        return core::Error::make(core::DiagnosticCode::resource_unavailable,
                                 "Windows TTD " + std::string(operation) + " failed: " + std::string(detail_text) +
                                     " (Windows error " + std::to_string(code) + ").",
                                 "Verify the TTD executable, process permissions, and writable output directory.");
    }
#endif

    /// Delivers one provider event while containing exceptions thrown by a client callback.
    static void emit(const api::RecorderEventSink& sink, model::RecorderEvent event) noexcept {
        if (!sink)
            return;
        try {
            sink(std::move(event));
        } catch (...) {
        }
    }

    mutable std::mutex mutex_;
    std::mutex start_mutex_;
    std::jthread worker_;
    bool active_{};
    bool stop_requested_{};
    bool stop_sent_{};
    bool stop_in_progress_{};
    bool recording_initialized_{};
    std::uint32_t active_process_id_{};
#ifdef _WIN32
    std::wstring active_executable_;
    inline static std::atomic_uint64_t next_event_id_{1};
#endif
};

/// Creates the Windows implementation behind the provider-neutral recorder contract.
[[nodiscard]] inline core::Result<std::shared_ptr<api::ITraceRecorder>> create_win_ttd_recorder() {
    return std::shared_ptr<api::ITraceRecorder>{std::make_shared<WinTtdRecorder>()};
}

} // namespace recode::services::debugger::win_ttd::recorder
