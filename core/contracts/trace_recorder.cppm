// Module purpose: Declares the provider-neutral contract that lets the trace-recording coordinator query recorder
// capabilities, validate requests, enumerate attachable processes, and control capture without depending on a specific
// recorder implementation.
export module recode.core.contracts.trace_recorder;

import std;
import recode.core.trace_recording;
import recode.core.contracts.operation;
import recode.core.diagnostics;

export namespace recode::core::contracts {

namespace trace_recording = recode::core::trace_recording;

/// Receives provider lifecycle transitions that the generic coordinator can expose to clients.
using RecorderEventSink = std::function<void(trace_recording::RecorderEvent)>;

/// Defines a provider-neutral boundary for validating and recording process execution.
class ITraceRecorder {
public:
    /// Releases provider resources and stops any owned recording session safely.
    virtual ~ITraceRecorder() = default;

    /// Returns provider identity, health, and data-driven capability metadata.
    [[nodiscard]] virtual trace_recording::ProviderMetadata
    metadata(const trace_recording::ProviderConfiguration& configuration = {}) const = 0;

    /// Validates one generic request and its provider-defined settings before launch.
    [[nodiscard]] virtual Result<void> validate(const trace_recording::RecordingRequest& request) const = 0;

    /// Lists attachable operating-system processes when the provider supports discovery.
    [[nodiscard]] virtual Result<std::vector<trace_recording::ProcessDescriptor>> processes() const = 0;

    /// Starts one recording and reports initialization, recording, and finalization events.
    [[nodiscard]] virtual Task<Result<trace_recording::RecordingResult>>
    record(trace_recording::RecordingRequest request, OperationContext context, RecorderEventSink event_sink) = 0;

    /// Stops active capture while allowing the target process to continue when supported.
    [[nodiscard]] virtual Result<void> stop() = 0;

    /// Requests cancellation of active capture and releases provider-owned resources.
    [[nodiscard]] virtual Result<void> cancel() = 0;
};

} // namespace recode::core::contracts
