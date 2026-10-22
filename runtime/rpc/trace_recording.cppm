// Module Purpose: Coordinates provider-neutral trace validation, output reservation, session lifecycle, and limits.
// Provider processes perform capture while this module owns stable RPC-visible state and shutdown cleanup.
export module recode.runtime.rpc.trace_recording;

import std;
import recode.core;
import recode.observability.telemetry;

export namespace recode::runtime::rpc {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace model = recode::core::trace_recording;
namespace telemetry = recode::observability::telemetry;

/// Coordinates provider-independent validation, naming, lifecycle, limits, and progress sampling.
class TraceRecordingCoordinator final {
public:
    /// Takes ownership of one provider while retaining a stable coordinator lifetime across webviews.
    explicit TraceRecordingCoordinator(std::shared_ptr<contracts::ITraceRecorder> recorder)
        : recorder_(std::move(recorder)) {}

    /// Requests a non-destructive stop and waits for normal backend-owned cleanup.
    ~TraceRecordingCoordinator() {
        shutdown();
    }

    /// Prevents copying the provider and its active session state.
    TraceRecordingCoordinator(const TraceRecordingCoordinator&) = delete;

    /// Prevents copying the provider and its active session state.
    TraceRecordingCoordinator& operator=(const TraceRecordingCoordinator&) = delete;

    /// Returns the provider's health and capabilities for the supplied opaque settings.
    [[nodiscard]] model::ProviderMetadata metadata(const model::ProviderConfiguration& configuration) const {
        return recorder_->metadata(configuration);
    }

    /// Lists attachable processes through the selected provider's generic process contract.
    [[nodiscard]] core::Result<std::vector<model::ProcessDescriptor>> processes() const {
        return recorder_->processes();
    }

    /// Applies portable validation and asks the provider to validate its translated request.
    /// @param request Candidate target, destination, retention, and provider options; output_trace is recomputed.
    /// @return The fully validated request with a collision-free primary artifact path.
    /// @throws No exception for ordinary validation failures; those are returned as core::Error values.
    [[nodiscard]] core::Result<model::RecordingRequest> validate(model::RecordingRequest request) const {
        if (request.output_directory.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Choose a folder for the trace output."));
        std::error_code filesystem_error;
        if (!std::filesystem::is_directory(request.output_directory, filesystem_error))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The trace output folder does not exist or is not accessible."));
        if (!valid_trace_name(request.trace_name))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Trace name must be a simple file name without path separators or reserved characters."));
        if (request.maximum_duration && request.maximum_duration->count() <= 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Maximum duration must be greater than zero."));
        if (request.maximum_file_size_bytes && *request.maximum_file_size_bytes == 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Maximum trace size must be greater than zero."));
        if (std::holds_alternative<model::AttachTarget>(request.target) &&
            std::get<model::AttachTarget>(request.target).process_id == 0)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Choose a process with a valid process ID."));
        if (const auto* launch = std::get_if<model::LaunchTarget>(&request.target);
            launch != nullptr && launch->executable.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Choose an executable to record."));

        const auto provider = recorder_->metadata(request.provider_configuration);
        // Reject stale or hand-crafted requests that ask to retain a file this provider never creates.
        if (request.keep_diagnostic_log && provider.diagnostic_log_extension.empty())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::unsupported,
                                  "The selected recorder does not provide a companion diagnostic log."));
        if (provider.health != model::ProviderHealth::ready)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     provider.health_message.empty()
                                                         ? "The selected trace recorder is not ready."
                                                         : provider.health_message));
        const auto output = choose_output_path(request, provider.artifact_extension, provider.diagnostic_log_extension);
        if (!output)
            return std::unexpected(output.error());
        request.output_trace = *output;
        if (auto provider_validation = recorder_->validate(request); !provider_validation)
            return std::unexpected(provider_validation.error());
        return request;
    }

    /// Reserves one in-memory session and starts provider execution on a coordinator-owned worker.
    [[nodiscard]] core::Result<model::RecordingSnapshot> start(model::RecordingRequest request,
                                                               contracts::OperationContext context = {}) {
        std::scoped_lock start_lock(start_mutex_);
        {
            std::scoped_lock lock(mutex_);
            if (is_active(snapshot_.state))
                return std::unexpected(
                    core::Error::make(core::DiagnosticCode::conflict, "A trace recording is already active.",
                                      "Stop the current recording or wait for it to finish before starting another."));
        }
        if (worker_.joinable())
            worker_.join();
        auto prepared = validate(std::move(request));
        if (!prepared)
            return std::unexpected(prepared.error());

        telemetry::Span span{"trace_recording.coordinator.start", context.operation_id, telemetry::SpanKind::internal,
                             "trace_recorder"};
        const auto captured_context = telemetry::capture_context(context.operation_id);
        const std::string session_id = "trace_" + std::to_string(next_session_id_.fetch_add(1));
        {
            std::scoped_lock lock(mutex_);
            request_ = *prepared;
            stop_sent_ = false;
            has_recording_start_ = false;
            recording_started_ = {};
            snapshot_ = model::RecordingSnapshot{
                .session_id = session_id,
                .provider_id = recorder_->metadata(request_.provider_configuration).id,
                .target = request_.target,
                .state = model::RecordingState::preparing,
                .output_trace = request_.output_trace,
                .maximum_duration = request_.maximum_duration,
                .maximum_file_size_bytes = request_.maximum_file_size_bytes,
                .retention_mode = request_.retention_mode,
            };
        }
        telemetry::log(telemetry::Severity::info, "trace_recorder", "Trace recording session started");
        worker_ = std::jthread{[this, request = std::move(*prepared), context = std::move(context), captured_context,
                                session_id](std::stop_token) mutable {
            run(std::move(request), std::move(context), captured_context, session_id);
        }};
        span.attribute("recode.trace_recording.session_id", session_id);
        span.result("started");
        return snapshot();
    }

    /// Requests a manual or coordinator-enforced stop for the matching live session.
    [[nodiscard]] core::Result<model::RecordingSnapshot>
    stop(std::string_view session_id, model::CompletionReason reason = model::CompletionReason::manual_stop) {
        telemetry::Span span{"trace_recording.coordinator.stop", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "trace_recorder"};
        model::RecordingState previous_state = model::RecordingState::recording;
        {
            std::scoped_lock lock(mutex_);
            if (session_id != snapshot_.session_id)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "The trace recording session is no longer active."));
            if (!is_active(snapshot_.state))
                return snapshot_;
            previous_state = snapshot_.state;
            if (snapshot_.completion_reason == model::CompletionReason::unspecified)
                snapshot_.completion_reason = reason;
            snapshot_.state = model::RecordingState::stopping;
            if (stop_sent_)
                return snapshot_;
            stop_sent_ = true;
        }
        auto stopped = recorder_->stop();
        if (!stopped) {
            std::scoped_lock lock(mutex_);
            stop_sent_ = false;
            if (snapshot_.state == model::RecordingState::stopping)
                snapshot_.state = previous_state;
            snapshot_.diagnostic = stopped.error().message;
            span.fail("Trace recorder rejected a stop request");
            return std::unexpected(stopped.error());
        }
        telemetry::log(telemetry::Severity::info, "trace_recorder", "Trace recording stop requested");
        span.result("requested");
        return snapshot();
    }

    /// Returns a copy of the current or most recently completed session without waiting for the provider.
    [[nodiscard]] model::RecordingSnapshot snapshot() const {
        std::scoped_lock lock(mutex_);
        auto result = snapshot_;
        if (has_recording_start_ && is_active(result.state))
            result.elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                                   recording_started_);
        if (!result.output_trace.empty()) {
            std::error_code filesystem_error;
            if (std::filesystem::is_regular_file(result.output_trace, filesystem_error)) {
                const auto size = std::filesystem::file_size(result.output_trace, filesystem_error);
                if (!filesystem_error)
                    result.size_bytes = size;
            }
        }
        return result;
    }

    /// Stops active capture with a backend-shutdown reason and joins the coordinator worker.
    void shutdown() noexcept {
        std::string active_session;
        {
            std::scoped_lock lock(mutex_);
            if (is_active(snapshot_.state))
                active_session = snapshot_.session_id;
        }
        if (!active_session.empty()) {
            auto result = stop(active_session, model::CompletionReason::backend_shutdown);
            if (!result)
                telemetry::log(telemetry::Severity::error, "trace_recorder",
                               "Backend shutdown could not request a trace recording stop");
        }
        std::scoped_lock start_lock(start_mutex_);
        if (worker_.joinable())
            worker_.join();
    }

private:
    /// Accepts a short alphanumeric extension before it participates in output path construction.
    /// @param extension Provider-declared extension, including its leading dot.
    /// @return True when the extension is safe to append or substitute in a file name.
    [[nodiscard]] static bool valid_extension(std::string_view extension) {
        if (extension.size() < 2 || extension.size() > 12 || extension.front() != '.')
            return false;
        return std::ranges::all_of(extension.substr(1),
                                   [](unsigned char character) { return std::isalnum(character) != 0; });
    }

    /// Rejects unsafe, reserved, empty, and path-qualified trace base names.
    [[nodiscard]] static bool valid_trace_name(std::string_view name) {
        if (name.empty() || name == "." || name == ".." || name.size() > 120)
            return false;
        if (name.find_first_of("/\\:*?\"<>|\r\n") != std::string_view::npos ||
            std::ranges::any_of(name, [](unsigned char character) { return character < 32; }))
            return false;
        if (name.back() == '.' || name.back() == ' ')
            return false;
        std::string device{name};
        if (const auto dot = device.find('.'); dot != std::string::npos)
            device.resize(dot);
        std::ranges::transform(device, device.begin(),
                               [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
        if (device == "CON" || device == "PRN" || device == "AUX" || device == "NUL")
            return false;
        if (device.size() == 4 && (device.starts_with("COM") || device.starts_with("LPT")) && device[3] >= '1' &&
            device[3] <= '9')
            return false;
        return true;
    }

    /// Chooses a free primary artifact path without overwriting a provider-declared diagnostic companion.
    /// @param request Validated destination, name, and naming strategy.
    /// @param extension Provider extension for the replayable artifact.
    /// @param diagnostic_extension Optional companion-log extension reserved with the artifact.
    /// @return A path whose primary artifact and companion sidecar are both unused.
    /// @throws No exception for filesystem or naming conflicts; they are returned as core::Error values.
    [[nodiscard]] static core::Result<std::filesystem::path> choose_output_path(const model::RecordingRequest& request,
                                                                                std::string_view extension,
                                                                                std::string_view diagnostic_extension) {
        if (!valid_extension(extension) || (!diagnostic_extension.empty() && !valid_extension(diagnostic_extension)) ||
            diagnostic_extension == extension)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::unsupported,
                                  "The selected recorder provider returned invalid output extensions."));
        std::string base_name = request.trace_name;
        if (base_name.size() > extension.size() && base_name.substr(base_name.size() - extension.size()) == extension)
            base_name.resize(base_name.size() - extension.size());
        if (!valid_trace_name(base_name))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Trace name must be a simple file name."));
        const auto make_path = [&](std::string name) {
            return request.output_directory / (name + std::string(extension));
        };
        const auto path_is_available = [&](const std::filesystem::path& candidate) -> core::Result<bool> {
            std::error_code filesystem_error;
            if (std::filesystem::exists(candidate, filesystem_error))
                return false;
            if (filesystem_error)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Could not check whether the trace output name is available."));
            if (!diagnostic_extension.empty()) {
                auto diagnostic_path = candidate;
                diagnostic_path.replace_extension(diagnostic_extension);
                if (std::filesystem::exists(diagnostic_path, filesystem_error))
                    return false;
                if (filesystem_error)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                             "Could not check the diagnostic output path."));
            }
            return true;
        };
        if (request.naming_strategy == model::OutputNamingStrategy::explicit_name) {
            const auto path = make_path(base_name);
            const auto available = path_is_available(path);
            if (!available)
                return std::unexpected(available.error());
            if (!*available)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict, "The selected trace or diagnostic output file already exists."));
            return path;
        }
        if (request.naming_strategy == model::OutputNamingStrategy::timestamp) {
            const auto timestamp = utc_timestamp();
            auto path = make_path(base_name + "_" + timestamp);
            for (std::uint32_t suffix = 1; suffix != std::numeric_limits<std::uint32_t>::max(); ++suffix) {
                const auto available = path_is_available(path);
                if (!available)
                    return std::unexpected(available.error());
                if (*available)
                    return path;
                path = make_path(base_name + "_" + timestamp + "_" + sequence(suffix));
            }
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "No unused timestamped trace output name is available."));
        }
        for (std::uint32_t suffix = 1; suffix != std::numeric_limits<std::uint32_t>::max(); ++suffix) {
            auto path = make_path(base_name + "_" + sequence(suffix));
            const auto available = path_is_available(path);
            if (!available)
                return std::unexpected(available.error());
            if (*available)
                return path;
        }
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::conflict, "No unused trace output name is available."));
    }

    /// Formats a numeric sequence using at least three digits for predictable sorting.
    /// @param value One-based numeric suffix selected for a free output path.
    /// @return A zero-padded decimal suffix with at least three digits.
    [[nodiscard]] static std::string sequence(std::uint32_t value) {
        std::ostringstream text;
        text << std::setw(3) << std::setfill('0') << value;
        return text.str();
    }

    /// Formats a filesystem-safe UTC timestamp for generated trace names.
    /// @return A UTC date and time value with no path-reserved punctuation.
    [[nodiscard]] static std::string utc_timestamp() {
        const auto now = std::chrono::system_clock::now();
        const auto day = std::chrono::floor<std::chrono::days>(now);
        const std::chrono::year_month_day date{day};
        const auto time_of_day = now - day;
        const auto hours = std::chrono::duration_cast<std::chrono::hours>(time_of_day);
        const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(time_of_day - hours);
        const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(time_of_day - hours - minutes);
        std::ostringstream text;
        text << std::setw(4) << std::setfill('0') << static_cast<int>(date.year()) << std::setw(2)
             << static_cast<unsigned>(date.month()) << std::setw(2) << static_cast<unsigned>(date.day()) << '_'
             << std::setw(2) << hours.count() << std::setw(2) << minutes.count() << std::setw(2) << seconds.count();
        return text.str();
    }

    /// Returns whether the current snapshot still has a provider operation in progress.
    [[nodiscard]] static bool is_active(model::RecordingState state) noexcept {
        return state == model::RecordingState::preparing || state == model::RecordingState::launching ||
               state == model::RecordingState::attaching || state == model::RecordingState::initializing ||
               state == model::RecordingState::recording || state == model::RecordingState::stopping ||
               state == model::RecordingState::finalizing;
    }

    /// Applies provider lifecycle events and captures the wall-clock start only after initialization completes.
    void update_event(std::string_view session_id, model::RecorderEvent event) {
        std::scoped_lock lock(mutex_);
        if (snapshot_.session_id != session_id || !is_active(snapshot_.state))
            return;
        const bool stop_already_requested = snapshot_.state == model::RecordingState::stopping;
        if (event.state != model::RecordingState::recording || !stop_already_requested)
            snapshot_.state = event.state;
        if (event.target_process_id)
            snapshot_.target_process_id = event.target_process_id;
        if (!event.diagnostic.empty())
            snapshot_.diagnostic = std::move(event.diagnostic);
        if (event.state == model::RecordingState::recording && !has_recording_start_) {
            has_recording_start_ = true;
            recording_started_ = std::chrono::steady_clock::now();
            snapshot_.started_at = std::chrono::system_clock::now();
            telemetry::log(telemetry::Severity::info, "trace_recorder", "Recorder initialization completed");
        }
    }

    /// Runs one synchronous provider service on a runtime-owned thread, enforces duration, samples size, and publishes
    /// a terminal session state.
    void run(model::RecordingRequest request, contracts::OperationContext context,
             const telemetry::ContextSnapshot& parent, const std::string& session_id) {
        telemetry::ContextScope active_context{parent};
        telemetry::Span span{"trace_recording.coordinator.run", context.operation_id, telemetry::SpanKind::internal,
                             "trace_recorder", &parent};
        const auto maximum_duration = request.maximum_duration;
        {
            std::scoped_lock lock(mutex_);
            if (snapshot_.session_id == session_id && snapshot_.state != model::RecordingState::stopping)
                snapshot_.state = std::holds_alternative<model::LaunchTarget>(request.target)
                                      ? model::RecordingState::launching
                                      : model::RecordingState::attaching;
        }
        auto completion = std::make_shared<std::promise<core::Result<model::RecordingResult>>>();
        auto future = completion->get_future();
        auto recorder = recorder_;
        std::jthread provider_worker{
            [recorder = std::move(recorder), request = std::move(request), context = std::move(context),
             event_sink = [this, session_id](model::RecorderEvent event) {
                 update_event(session_id, std::move(event));
             },
             completion](std::stop_token) mutable {
                try {
                    completion->set_value(recorder->record(std::move(request), std::move(context),
                                                           std::move(event_sink)));
                } catch (const std::exception& exception) {
                    completion->set_value(std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure,
                        "The trace recorder service raised an exception: " + std::string(exception.what()))));
                } catch (...) {
                    completion->set_value(std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure, "The trace recorder service failed unexpectedly.")));
                }
            }};
        while (future.wait_for(std::chrono::milliseconds(250)) != std::future_status::ready) {
            bool duration_expired = false;
            bool stop_retry_required = false;
            model::CompletionReason pending_reason = model::CompletionReason::manual_stop;
            {
                std::scoped_lock lock(mutex_);
                if (snapshot_.session_id != session_id)
                    return;
                if (has_recording_start_) {
                    snapshot_.elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - recording_started_);
                    if (maximum_duration && snapshot_.completion_reason == model::CompletionReason::unspecified &&
                        snapshot_.elapsed >= *maximum_duration)
                        duration_expired = true;
                }
                if (!duration_expired && !stop_sent_ &&
                    snapshot_.completion_reason != model::CompletionReason::unspecified) {
                    stop_retry_required = true;
                    pending_reason = snapshot_.completion_reason;
                }
                std::error_code filesystem_error;
                if (!snapshot_.output_trace.empty() &&
                    std::filesystem::is_regular_file(snapshot_.output_trace, filesystem_error)) {
                    const auto size = std::filesystem::file_size(snapshot_.output_trace, filesystem_error);
                    if (!filesystem_error)
                        snapshot_.size_bytes = size;
                }
            }
            if (duration_expired) {
                auto stopped = stop(session_id, model::CompletionReason::duration_limit_reached);
                if (!stopped)
                    telemetry::log(telemetry::Severity::error, "trace_recorder",
                                   "Duration limit could not stop the recorder");
            } else if (stop_retry_required) {
                auto stopped = stop(session_id, pending_reason);
                if (!stopped)
                    telemetry::log(telemetry::Severity::error, "trace_recorder",
                                   "Trace recorder stop request is still pending");
            }
        }
        auto result = future.get();
        provider_worker.join();
        const auto completed_at = std::chrono::steady_clock::now();
        model::RecordingState terminal_state = model::RecordingState::failed;
        {
            std::scoped_lock lock(mutex_);
            if (snapshot_.session_id != session_id)
                return;
            snapshot_.state = model::RecordingState::finalizing;
            if (has_recording_start_)
                snapshot_.elapsed =
                    std::chrono::duration_cast<std::chrono::milliseconds>(completed_at - recording_started_);
            if (result) {
                snapshot_.target_process_id = result->target_process_id == 0
                                                  ? snapshot_.target_process_id
                                                  : std::optional<std::uint32_t>{result->target_process_id};
                snapshot_.size_bytes = result->size_bytes;
                snapshot_.child_traces = result->child_traces;
                if (!result->diagnostic.empty())
                    snapshot_.diagnostic = result->diagnostic;
                if (snapshot_.completion_reason == model::CompletionReason::unspecified)
                    snapshot_.completion_reason = result->completion_reason == model::CompletionReason::unspecified
                                                      ? model::CompletionReason::target_exited
                                                      : result->completion_reason;
                snapshot_.state = result->cancelled   ? model::RecordingState::cancelled
                                  : result->completed ? model::RecordingState::completed
                                                      : model::RecordingState::failed;
            } else {
                snapshot_.state = model::RecordingState::failed;
                snapshot_.completion_reason = model::CompletionReason::recorder_failed;
                snapshot_.diagnostic = result.error().message;
            }
            terminal_state = snapshot_.state;
        }
        if (terminal_state == model::RecordingState::failed) {
            span.fail("Trace recording failed");
            telemetry::log(telemetry::Severity::error, "trace_recorder", "Trace recording failed");
        } else {
            span.result(terminal_state == model::RecordingState::cancelled ? "cancelled" : "completed");
            telemetry::log(telemetry::Severity::info, "trace_recorder", "Trace recording finalized");
        }
    }

    std::shared_ptr<contracts::ITraceRecorder> recorder_;
    mutable std::mutex mutex_;
    std::mutex start_mutex_;
    std::jthread worker_;
    model::RecordingRequest request_;
    model::RecordingSnapshot snapshot_;
    std::chrono::steady_clock::time_point recording_started_{};
    bool has_recording_start_{};
    bool stop_sent_{};
    inline static std::atomic_uint64_t next_session_id_{1};
};

} // namespace recode::runtime::rpc
