// Module purpose: This module defines backend-independent requests and results for recording program execution. Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or native implementations.
export module recode.core.trace_recording;

import std;

// This vocabulary is deliberately independent of TTD, operating systems, and
// recorder command lines. Implementations may map it to any replayable format.

export namespace recode::core::trace_recording {

/// Describes one target execution that should be captured as a replay trace.
struct RecordingRequest {
    /// Program identity or state represented by this value.
    std::filesystem::path program;
    /// Command-line arguments supplied to the debuggee.
    std::vector<std::string> arguments;
    /// Trace output produced by the recording operation.
    std::filesystem::path output_trace;
    /// Working directory used when launching the debuggee.
    std::filesystem::path working_directory;
    /// Environment variables supplied to the debuggee.
    std::map<std::string, std::string> environment;
    /// Whether the recorded process inherits the current environment.
    bool inherit_environment{true};
    /// Whether child processes are included in the recording.
    bool record_children{};
    /// Configuration choices that control this operation.
    std::map<std::string, std::string> options;
};

/// Reports the completed recorder process and generated artifact.
struct RecordingResult {
    /// Trace file or replay data associated with the session.
    std::filesystem::path trace;
    /// Exit code recorded for this recording result.
    std::int64_t exit_code{};
    /// Whether recording reached its normal completion point.
    bool completed{};
    /// Whether recording stopped after a cancellation request.
    bool cancelled{};
    /// Diagnostic associated with the result or failure.
    std::string diagnostic;
};

} // namespace recode::core::trace_recording
