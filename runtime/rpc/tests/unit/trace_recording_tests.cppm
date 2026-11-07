// Module Purpose: Verifies provider-neutral trace validation, name reservation, lifecycle, and stop behavior.
// Controlled recorder doubles isolate coordinator contracts from Windows TTD and process timing.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.trace_recording.tests;

import recode.core;
import recode.runtime.rpc.trace_recording;
import std;

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace model = recode::core::trace_recording;
namespace rpc = recode::runtime::rpc;

/// Owns a process-unique output directory and removes only that directory at test teardown.
class TraceTestDirectory final {
public:
    /// Creates an isolated temporary output location for coordinator naming and validation.
    TraceTestDirectory() : path_{create_unique_directory()} {}

    /// Removes the test-owned output directory without throwing during stack unwinding.
    ~TraceTestDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Returns the path used by one coordinator test request.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Reserves a unique path atomically so parallel CTest shards cannot share trace artifacts.
    [[nodiscard]] static std::filesystem::path create_unique_directory() {
        for (std::size_t attempt = 0U; attempt < 32U; ++attempt) {
            const auto sequence = next_directory_id_.fetch_add(1U, std::memory_order_relaxed);
            const auto clock_ticks = std::chrono::steady_clock::now().time_since_epoch().count();
            const auto path = std::filesystem::temp_directory_path() /
                              ("recode-trace-recorder-tests-" + std::to_string(clock_ticks) + "-" +
                               std::to_string(sequence));
            std::error_code error;
            if (std::filesystem::create_directory(path, error))
                return path;
            if (error && error != std::errc::file_exists)
                throw std::filesystem::filesystem_error("Unable to create trace test directory", path, error);
        }
        throw std::runtime_error("Unable to reserve a unique trace test directory");
    }

    inline static std::atomic_uint64_t next_directory_id_{1};
    std::filesystem::path path_;
};

/// Provides a controllable asynchronous recorder so coordinator timing and races need no TTD executable.
class ControlledTraceRecorder final : public contracts::ITraceRecorder {
public:
    /// Selects startup failure, a delayed provider start, and a stop held for race coverage.
    explicit ControlledTraceRecorder(bool fail_start = false, bool hold_stop = false, bool hold_record_start = false)
        : fail_start_(fail_start), hold_stop_(hold_stop), hold_record_start_(hold_record_start) {}

    /// Returns ready portable metadata and capabilities for launch, attach, and duration tests.
    /// @param configuration Opaque provider settings, intentionally ignored by this deterministic fixture.
    /// @return Fixed metadata advertising the `.run` and `.out` collision pair used in coordinator tests.
    [[nodiscard]] model::ProviderMetadata
    metadata(const model::ProviderConfiguration& configuration = {}) const override {
        static_cast<void>(configuration);
        return {.id = "controlled",
                .label = "Controlled recorder",
                .description = "A deterministic provider used by coordinator tests.",
                .artifact_extension = ".run",
                .diagnostic_log_extension = ".out",
                .health = model::ProviderHealth::ready,
                .health_message = "Ready",
                .capabilities = {{"maximumDuration", "Capture Limits", "Maximum duration",
                                  "The coordinator enforces this limit.", model::CapabilitySupport::emulated}}};
    }

    /// Accepts requests so each test can isolate generic coordinator behavior from provider validation.
    [[nodiscard]] core::Result<void> validate(const model::RecordingRequest&) const override {
        return {};
    }

    /// Returns an empty deterministic process list because these tests target coordinator lifecycle only.
    [[nodiscard]] core::Result<std::vector<model::ProcessDescriptor>> processes() const override {
        return std::vector<model::ProcessDescriptor>{};
    }

    /// Blocks its runtime-owned caller until stop completes the provider result and emits lifecycle transitions.
    [[nodiscard]] core::Result<model::RecordingResult>
    record(model::RecordingRequest request, contracts::OperationContext,
           contracts::RecorderEventSink event_sink) override {
        {
            std::unique_lock lock(mutex_);
            record_entered_ = true;
            started_changed_.notify_all();
            if (hold_record_start_)
                started_changed_.wait(lock, [this] { return release_record_start_; });
        }
        auto promise = std::make_shared<std::promise<core::Result<model::RecordingResult>>>();
        auto future = promise->get_future();
        {
            std::scoped_lock lock(mutex_);
            request_ = std::move(request);
            promise_ = promise;
            event_sink_ = event_sink;
            recording_started_ = true;
            started_changed_.notify_all();
        }
        event_sink({model::RecordingState::initializing});
        if (fail_start_) {
            {
                std::scoped_lock lock(mutex_);
                completed_ = true;
            }
            promise->set_value(std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                 "The controlled recorder failed during startup.")));
        } else {
            event_sink({model::RecordingState::recording, 4242U, {}});
        }
        return future.get();
    }

    /// Counts and completes the provider stop once while optionally holding it for a race test.
    [[nodiscard]] core::Result<void> stop() override {
        stop_attempts_.fetch_add(1, std::memory_order_release);
        stop_changed_.notify_all();
        std::shared_ptr<std::promise<core::Result<model::RecordingResult>>> promise;
        contracts::RecorderEventSink event_sink;
        model::RecordingRequest request;
        {
            std::unique_lock lock(mutex_);
            if (completed_)
                return {};
            if (!promise_) {
                // Signal the rejected pre-start stop before the test releases record(), removing scheduler timing.
                stop_rejected_before_start_ = true;
                stop_changed_.notify_all();
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "The controlled recorder has not accepted a recording yet."));
            }
            ++stop_calls_;
            stop_entered_ = true;
            stop_changed_.notify_all();
            if (hold_stop_)
                stop_changed_.wait(lock, [this] { return release_stop_; });
            completed_ = true;
            promise = promise_;
            event_sink = event_sink_;
            request = request_;
        }
        if (event_sink)
            event_sink({model::RecordingState::finalizing, 4242U, {}});
        if (promise)
            promise->set_value(success_result(request));
        stop_changed_.notify_all();
        return {};
    }

    /// Uses the same cooperative completion path for cancellation coverage.
    [[nodiscard]] core::Result<void> cancel() override {
        return stop();
    }

    /// Waits for the provider worker to enter its recording state without polling or a fixed startup delay.
    [[nodiscard]] bool wait_for_recording(std::chrono::milliseconds timeout) const {
        std::unique_lock lock(mutex_);
        return started_changed_.wait_for(lock, timeout, [this] { return recording_started_; });
    }

    /// Waits until provider startup is blocked before its asynchronous task has been installed.
    [[nodiscard]] bool wait_for_record_entry(std::chrono::milliseconds timeout) const {
        std::unique_lock lock(mutex_);
        return started_changed_.wait_for(lock, timeout, [this] { return record_entered_; });
    }

    /// Releases an intentionally delayed provider start so shutdown retry behavior can complete.
    void release_record_start() {
        {
            std::scoped_lock lock(mutex_);
            release_record_start_ = true;
        }
        started_changed_.notify_all();
    }

    /// Waits until a coordinator stop request reaches the provider.
    [[nodiscard]] bool wait_for_stop(std::chrono::milliseconds timeout) const {
        std::unique_lock lock(mutex_);
        return stop_changed_.wait_for(lock, timeout, [this] { return stop_entered_; });
    }

    /// Waits until a stop has definitely observed provider startup still pending.
    /// @param timeout Maximum duration to await the explicit pre-start rejection signal.
    /// @return True only after stop() rejected because record() had not installed its task.
    [[nodiscard]] bool wait_for_stop_rejection(std::chrono::milliseconds timeout) const {
        std::unique_lock lock(mutex_);
        return stop_changed_.wait_for(lock, timeout, [this] { return stop_rejected_before_start_; });
    }

    /// Keeps a pending stop open long enough for the coordinator's duration timer to contend with it.
    void wait_for_duration_window(std::chrono::milliseconds timeout) const {
        std::unique_lock lock(mutex_);
        stop_changed_.wait_for(lock, timeout, [this] { return release_stop_; });
    }

    /// Releases a provider stop held by a manual-versus-duration race scenario.
    void release_pending_stop() {
        {
            std::scoped_lock lock(mutex_);
            release_stop_ = true;
        }
        stop_changed_.notify_all();
    }

    /// Returns the number of physical provider stop calls for idempotence assertions.
    [[nodiscard]] std::uint32_t stop_calls() const noexcept {
        return stop_calls_.load(std::memory_order_acquire);
    }

    /// Returns the total coordinator/provider stop attempts, including pre-start rejection.
    [[nodiscard]] std::uint32_t stop_attempts() const noexcept {
        return stop_attempts_.load(std::memory_order_acquire);
    }

private:
    /// Creates a completed result for the output path accepted by the provider.
    [[nodiscard]] static core::Result<model::RecordingResult> success_result(const model::RecordingRequest& request) {
        return model::RecordingResult{
            .trace = request.output_trace, .target_process_id = 4242U, .size_bytes = 1024U, .completed = true};
    }

    bool fail_start_{};
    bool hold_stop_{};
    bool hold_record_start_{};
    mutable std::mutex mutex_;
    mutable std::condition_variable started_changed_;
    mutable std::condition_variable stop_changed_;
    std::shared_ptr<std::promise<core::Result<model::RecordingResult>>> promise_;
    contracts::RecorderEventSink event_sink_;
    model::RecordingRequest request_;
    std::atomic_uint32_t stop_calls_{};
    std::atomic_uint32_t stop_attempts_{};
    bool recording_started_{};
    bool record_entered_{};
    bool release_record_start_{};
    /// Records that shutdown's first stop ran before record() installed its asynchronous result.
    bool stop_rejected_before_start_{};
    bool stop_entered_{};
    bool release_stop_{};
    bool completed_{};
};

/// Creates a valid generic launch request with numeric naming inside the test-owned folder.
[[nodiscard]] model::RecordingRequest valid_request(const std::filesystem::path& output_directory) {
    model::RecordingRequest request;
    request.target = model::LaunchTarget{.executable = "sample.exe"};
    request.output_directory = output_directory;
    request.trace_name = "capture";
    request.naming_strategy = model::OutputNamingStrategy::numeric_sequence;
    return request;
}

/// Waits for a terminal coordinator snapshot using a bounded, low-frequency test observation loop.
[[nodiscard]] std::optional<model::RecordingSnapshot>
wait_for_terminal(const rpc::TraceRecordingCoordinator& coordinator, std::string_view session_id,
                  std::chrono::milliseconds timeout = std::chrono::seconds(3)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto snapshot = coordinator.snapshot();
        if (snapshot.session_id == session_id &&
            (snapshot.state == model::RecordingState::completed || snapshot.state == model::RecordingState::failed ||
             snapshot.state == model::RecordingState::cancelled))
            return snapshot;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return std::nullopt;
}

/// Waits for the coordinator to publish a stop-rejection diagnostic before a race test releases provider startup.
/// @param coordinator Coordinator snapshot source whose stop retry state is being observed.
/// @param expected_diagnostic Exact provider diagnostic proving the failed stop was fully processed.
/// @param timeout Maximum wait before returning false so a broken lifecycle cannot hang the test.
/// @return True once the coordinator snapshot contains the expected diagnostic; otherwise false at the deadline.
[[nodiscard]] bool wait_for_diagnostic(const rpc::TraceRecordingCoordinator& coordinator,
                                       std::string_view expected_diagnostic, std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        if (coordinator.snapshot().diagnostic == expected_diagnostic)
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return coordinator.snapshot().diagnostic == expected_diagnostic;
}

namespace recode::runtime::rpc::tests {

/// Verifies the generic duration limit requests provider stop and retains its completion reason.
TEST(TraceRecordingCoordinator, StopsAtMaximumDuration) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>();
    rpc::TraceRecordingCoordinator coordinator{recorder};
    auto request = valid_request(output.path());
    request.maximum_duration = std::chrono::milliseconds(20);

    const auto started = coordinator.start(std::move(request));
    ASSERT_TRUE(started);
    ASSERT_TRUE(recorder->wait_for_recording(std::chrono::seconds(1)));
    const auto completed = wait_for_terminal(coordinator, started->session_id);
    ASSERT_TRUE(completed.has_value());
    EXPECT_EQ(completed->state, model::RecordingState::completed);
    EXPECT_EQ(completed->completion_reason, model::CompletionReason::duration_limit_reached);
    EXPECT_EQ(recorder->stop_calls(), 1U);
}

/// Verifies a user stop completes one session and records a manual-stop completion reason.
TEST(TraceRecordingCoordinator, StopsManuallyWithoutCancellingTheTarget) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>();
    rpc::TraceRecordingCoordinator coordinator{recorder};
    const auto started = coordinator.start(valid_request(output.path()));
    ASSERT_TRUE(started);
    ASSERT_TRUE(recorder->wait_for_recording(std::chrono::seconds(1)));

    const auto stop_requested = coordinator.stop(started->session_id);
    ASSERT_TRUE(stop_requested);
    const auto completed = wait_for_terminal(coordinator, started->session_id);
    ASSERT_TRUE(completed.has_value());
    EXPECT_EQ(completed->completion_reason, model::CompletionReason::manual_stop);
    EXPECT_EQ(completed->target_process_id, 4242U);
    EXPECT_EQ(recorder->stop_calls(), 1U);
}

/// Verifies a manual stop racing the backend duration timer invokes provider stop only once.
TEST(TraceRecordingCoordinator, KeepsManualAndDurationStopRaceIdempotent) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>(false, true);
    rpc::TraceRecordingCoordinator coordinator{recorder};
    auto request = valid_request(output.path());
    request.maximum_duration = std::chrono::milliseconds(20);
    const auto started = coordinator.start(std::move(request));
    ASSERT_TRUE(started);
    ASSERT_TRUE(recorder->wait_for_recording(std::chrono::seconds(1)));
    std::optional<core::Result<model::RecordingSnapshot>> manual_result;
    std::jthread manual_stop([&] { manual_result = coordinator.stop(started->session_id); });
    ASSERT_TRUE(recorder->wait_for_stop(std::chrono::seconds(1)));
    recorder->wait_for_duration_window(std::chrono::milliseconds(350));
    recorder->release_pending_stop();
    manual_stop.join();

    ASSERT_TRUE(manual_result.has_value());
    ASSERT_TRUE(*manual_result);
    const auto completed = wait_for_terminal(coordinator, started->session_id);
    ASSERT_TRUE(completed.has_value());
    EXPECT_EQ(completed->completion_reason, model::CompletionReason::manual_stop);
    EXPECT_EQ(recorder->stop_calls(), 1U);
}

/// Verifies an existing numeric destination is never overwritten or passed to the provider.
TEST(TraceRecordingCoordinator, SkipsExistingNumericTraceNames) {
    TraceTestDirectory output;
    std::ofstream{output.path() / "capture_001.run"} << "existing";
    auto recorder = std::make_shared<ControlledTraceRecorder>();
    rpc::TraceRecordingCoordinator coordinator{recorder};

    const auto started = coordinator.start(valid_request(output.path()));
    ASSERT_TRUE(started);
    EXPECT_EQ(started->output_trace, output.path() / "capture_002.run");
}

/// Verifies sidecar-only collisions also reserve the matching trace stem for numeric naming.
/// The selected `.out` file can be created by TTD even when the UI will remove it after capture.
TEST(TraceRecordingCoordinator, SkipsNumericNamesWithExistingDiagnosticSidecars) {
    TraceTestDirectory output;
    std::ofstream{output.path() / "capture_001.out"} << "existing diagnostic";
    auto recorder = std::make_shared<ControlledTraceRecorder>();
    rpc::TraceRecordingCoordinator coordinator{recorder};

    const auto started = coordinator.start(valid_request(output.path()));
    ASSERT_TRUE(started);
    EXPECT_EQ(started->output_trace, output.path() / "capture_002.run");
}

/// Verifies a provider initialization failure reaches the terminal snapshot with actionable diagnostics.
TEST(TraceRecordingCoordinator, PublishesProviderStartupFailure) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>(true);
    rpc::TraceRecordingCoordinator coordinator{recorder};
    const auto started = coordinator.start(valid_request(output.path()));
    ASSERT_TRUE(started);
    const auto failed = wait_for_terminal(coordinator, started->session_id);
    ASSERT_TRUE(failed.has_value());
    EXPECT_EQ(failed->state, model::RecordingState::failed);
    EXPECT_EQ(failed->completion_reason, model::CompletionReason::recorder_failed);
    EXPECT_EQ(failed->diagnostic, "The controlled recorder failed during startup.");
}

/// Verifies shutdown retries a stop rejected before the provider installs its asynchronous recording task.
TEST(TraceRecordingCoordinator, StopsAndJoinsWhenShutdownRacesProviderStartup) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>(false, false, true);
    rpc::TraceRecordingCoordinator coordinator{recorder};
    const auto started = coordinator.start(valid_request(output.path()));
    ASSERT_TRUE(started);
    const bool entered_record = recorder->wait_for_record_entry(std::chrono::seconds(1));
    std::jthread shutdown([&] { coordinator.shutdown(); });
    // A visible attempt counter increments before the provider inspects its pending task; wait for the returned
    // diagnostic so releasing startup cannot race the first stop's rejection and accidentally skip the retry.
    const bool provider_rejected_before_start = recorder->wait_for_stop_rejection(std::chrono::seconds(1));
    const bool first_stop_rejected = wait_for_diagnostic(
        coordinator, "The controlled recorder has not accepted a recording yet.", std::chrono::seconds(1));
    recorder->release_record_start();
    shutdown.join();

    ASSERT_TRUE(entered_record);
    ASSERT_TRUE(provider_rejected_before_start);
    ASSERT_TRUE(first_stop_rejected);
    EXPECT_GE(recorder->stop_attempts(), 2U);
    EXPECT_EQ(recorder->stop_calls(), 1U);
    const auto completed = coordinator.snapshot();
    EXPECT_EQ(completed.state, model::RecordingState::completed);
    EXPECT_EQ(completed.completion_reason, model::CompletionReason::backend_shutdown);
}

/// Verifies invalid generic names fail validation before any provider recording begins.
TEST(TraceRecordingCoordinator, RejectsUnsafeTraceNamesBeforeProviderStart) {
    TraceTestDirectory output;
    auto recorder = std::make_shared<ControlledTraceRecorder>();
    rpc::TraceRecordingCoordinator coordinator{recorder};
    auto request = valid_request(output.path());
    request.trace_name = "../outside";

    const auto started = coordinator.start(std::move(request));
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(recorder->wait_for_recording(std::chrono::milliseconds(1)));
}

} // namespace recode::runtime::rpc::tests
