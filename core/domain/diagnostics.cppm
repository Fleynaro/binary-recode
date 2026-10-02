// Module purpose: This module defines structured errors and diagnostics that cross core service boundaries. Keeping this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project lifecycle or native implementations.
export module recode.core.diagnostics;

import std;
import recode.core.identifiers;

export namespace recode::core {

/// Classifies the user-visible seriousness of a diagnostic.
enum class Severity : std::uint8_t { info, warning, error, fatal };

/// Provides stable machine-readable categories for recoverable operations.
enum class DiagnosticCode : std::uint16_t {
    unknown,
    invalid_argument,
    io_failure,
    parse_failure,
    resource_unavailable,
    resource_mismatch,
    conflict,
    cancelled,
    timeout,
    project_closed,
    queue_full,
    event_corrupt,
    projection_failure,
    unsupported,
};

/// Identifies a source location when a diagnostic can point into an artifact.
struct SourceLocation {
    /// Resource name or locator associated with the source location.
    std::optional<std::string> resource;
    /// Byte offset within the associated address space or buffer.
    std::optional<std::uint64_t> offset;

    /// Compares source locations as value data.
    friend bool operator==(const SourceLocation&, const SourceLocation&) = default;
};

/// Carries a non-fatal observation emitted by a service or runtime component.
struct Diagnostic {
    /// User-visible seriousness assigned to this diagnostic.
    Severity severity{Severity::info};
    /// Stable category identifying the diagnostic condition.
    DiagnosticCode code{DiagnosticCode::unknown};
    /// Human-readable diagnostic or status text.
    std::string message;
    /// Address or storage location represented by this value.
    std::optional<SourceLocation> location;
    /// Suggested action for resolving the diagnostic.
    std::string remediation;
};

/// Carries stable error information returned through every service contract.
struct Error {
    /// Stable category identifying the operation failure.
    DiagnosticCode code{DiagnosticCode::unknown};
    /// Human-readable diagnostic or status text.
    std::string message;
    /// Suggested action for resolving the diagnostic.
    std::string remediation;
    /// Address or storage location represented by this value.
    std::optional<SourceLocation> location;

    /// Creates a concise error value for a failed operation.
    /// @param error_code Diagnostic code to record with the error.
    /// @param text Text value to parse, encode, or attach to the diagnostic.
    /// @param hint Remediation hint included with the diagnostic.
    static Error make(DiagnosticCode error_code, std::string text, std::string hint = {}) {
        return Error{error_code, std::move(text), std::move(hint), std::nullopt};
    }
};

/// Defines the expected result type used by core and service APIs.
template <class T> using Result = std::expected<T, Error>;

} // namespace recode::core
