// Module Purpose: Defines the provider-neutral request, process, capability, and lifecycle values used by trace
// capture. These types keep operating-system APIs and recorder command-line syntax behind the ITraceRecorder boundary.
export module recode.core.trace_recording;

import std;

// This vocabulary is independent of recorder implementations, operating systems,
// and command-line syntax. Providers translate it into their native behavior.

export namespace recode::core::trace_recording {

/// Describes a process that the coordinator should launch and record.
struct LaunchTarget final {
    std::filesystem::path executable;
    std::vector<std::string> arguments;
    std::filesystem::path working_directory;
    std::map<std::string, std::string> environment;
    bool inherit_environment{true};
};

/// Identifies an already-running process using a portable numeric process ID.
struct AttachTarget final {
    std::uint32_t process_id{};
};

/// Selects whether the target is launched or attached to by the recorder.
using RecordingTarget = std::variant<LaunchTarget, AttachTarget>;

/// Selects whether a trace retains its full history or a bounded recent window.
enum class RetentionMode : std::uint8_t { full, rolling };

/// Selects a safe ReCode-level strategy for choosing the final artifact name.
enum class OutputNamingStrategy : std::uint8_t { explicit_name, numeric_sequence, timestamp };

/// Describes why the coordinator or provider ended a recording session.
enum class CompletionReason : std::uint8_t {
    unspecified,
    manual_stop,
    duration_limit_reached,
    trace_size_limit_reached,
    target_exited,
    recorder_failed,
    cancelled,
    backend_shutdown
};

/// Describes a lifecycle phase exposed to the UI without exposing provider internals.
enum class RecordingState : std::uint8_t {
    idle,
    preparing,
    launching,
    attaching,
    initializing,
    recording,
    stopping,
    finalizing,
    completed,
    failed,
    cancelled
};

/// Describes whether a provider supports a generic capability natively or emulates it.
enum class CapabilitySupport : std::uint8_t { native, emulated, unsupported };

/// Selects a generic control that clients can render for a provider capability.
enum class CapabilityInputKind : std::uint8_t { none, toggle, number, choice, path, token_list };

/// Describes the current provider health using portable user-facing categories.
enum class ProviderHealth : std::uint8_t { ready, not_found, requires_elevation, invalid_configuration, unsupported };

/// Provides one choice exposed by a capability-driven provider setting.
struct CapabilityChoice final {
    std::string value;
    std::string label;
    std::string description;
};

/// Describes one provider capability or provider-defined setting to clients.
struct ProviderCapability final {
    std::string id;
    std::string group;
    std::string label;
    std::string description;
    CapabilitySupport support{CapabilitySupport::unsupported};
    bool advanced{};
    std::optional<std::int64_t> minimum;
    std::optional<std::int64_t> maximum;
    std::vector<CapabilityChoice> choices;
    CapabilityInputKind input_kind{CapabilityInputKind::none};
};

/// Describes a recorder provider and the generic settings it can accept.
struct ProviderMetadata final {
    /// Stable identifier used to select and correlate this recorder provider.
    std::string id;
    /// Short provider name shown in the Trace Recorder editor.
    std::string label;
    /// Describes the provider behavior without exposing its command-line syntax.
    std::string description;
    /// Extension used for the primary replayable artifact.
    std::string artifact_extension;
    /// Optional companion diagnostic-log extension used for safe output-name reservation.
    std::string diagnostic_log_extension;
    /// Current availability category reported by the provider.
    ProviderHealth health{ProviderHealth::unsupported};
    /// Actionable explanation for the reported provider health.
    std::string health_message;
    /// Generic and provider-specific controls available to clients.
    std::vector<ProviderCapability> capabilities;
};

/// Carries provider-defined settings without adding provider vocabulary to core.
using ProviderConfiguration = std::map<std::string, std::string>;

/// Describes one operating-system process that can be selected for attachment.
struct ProcessDescriptor final {
    std::uint32_t process_id{};
    std::string name;
    std::filesystem::path executable;
    std::string architecture;
    std::optional<bool> elevated;
};

/// Describes an accepted recording request before a provider process is started.
struct RecordingRequest final {
    /// Process to launch or attach after provider validation succeeds.
    RecordingTarget target;
    /// Existing directory that receives the trace and optional diagnostic sidecar.
    std::filesystem::path output_directory;
    /// Safe base name used with the selected naming strategy.
    std::string trace_name;
    /// Policy for selecting a distinct output name in the destination directory.
    OutputNamingStrategy naming_strategy{OutputNamingStrategy::numeric_sequence};
    /// Coordinator-reserved path for the primary replayable artifact.
    std::filesystem::path output_trace;
    /// Whether a provider-generated companion diagnostic log should remain after capture.
    bool keep_diagnostic_log{};
    /// Optional coordinator-enforced duration limit.
    std::optional<std::chrono::milliseconds> maximum_duration;
    /// Optional provider-enforced maximum trace size in bytes.
    std::optional<std::uint64_t> maximum_file_size_bytes;
    /// Selects full-history or bounded recent-history retention.
    RetentionMode retention_mode{RetentionMode::full};
    /// Whether supported providers should capture child processes as separate artifacts.
    bool record_children{};
    /// Provider-neutral module names used by providers that advertise module filtering.
    std::vector<std::string> module_filters;
    /// Opaque settings passed to the selected provider without core interpreting their keys.
    ProviderConfiguration provider_configuration;
};

/// Reports provider completion while keeping child artifacts and reasons explicit.
struct RecordingResult final {
    std::filesystem::path trace;
    std::vector<std::filesystem::path> child_traces;
    std::uint32_t target_process_id{};
    std::int64_t exit_code{};
    std::uint64_t size_bytes{};
    std::chrono::milliseconds elapsed{};
    CompletionReason completion_reason{CompletionReason::unspecified};
    bool completed{};
    bool cancelled{};
    std::string diagnostic;
};

/// Reports a provider lifecycle transition back to the generic coordinator.
struct RecorderEvent final {
    RecordingState state{RecordingState::initializing};
    std::optional<std::uint32_t> target_process_id;
    std::string diagnostic;
};

/// Describes a stable view of the coordinator-owned active or most recent session.
struct RecordingSnapshot final {
    std::string session_id;
    std::string provider_id;
    RecordingTarget target;
    RecordingState state{RecordingState::idle};
    std::filesystem::path output_trace;
    std::chrono::system_clock::time_point started_at{};
    std::optional<std::uint32_t> target_process_id;
    std::chrono::milliseconds elapsed{};
    std::uint64_t size_bytes{};
    std::optional<std::chrono::milliseconds> maximum_duration;
    std::optional<std::uint64_t> maximum_file_size_bytes;
    RetentionMode retention_mode{RetentionMode::full};
    CompletionReason completion_reason{CompletionReason::unspecified};
    std::vector<std::filesystem::path> child_traces;
    std::string diagnostic;
};

} // namespace recode::core::trace_recording
