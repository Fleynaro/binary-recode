// Module purpose: This module defines structured errors and diagnostics that cross core service boundaries. Keeping
// this vocabulary in core lets services and persistence exchange the same meaning without coupling values to project
// lifecycle or native implementations.
export module recode.core.diagnostics;

import std;
import recode.core.identifiers;

export namespace recode::core {

/// Classifies the user-visible seriousness of a diagnostic.
enum class Severity : std::uint8_t {
    /// Reports useful progress or a non-problem observation.
    info,
    /// Reports a recoverable condition that merits attention.
    warning,
    /// Reports an operation that failed without ending the process.
    error,
    /// Reports a condition that makes continued operation unsafe.
    fatal
};

/// Provides stable machine-readable categories for recoverable operations.
enum class DiagnosticCode : std::uint16_t {
    /// Fallback for diagnostics without a more precise category.
    unknown,
    /// Caller input violates a documented value or request constraint.
    invalid_argument,
    /// A required filesystem or other I/O operation failed.
    io_failure,
    /// An input document could not be parsed or decoded.
    parse_failure,
    /// A required runtime resource is missing or unavailable.
    resource_unavailable,
    /// A required resource does not match the operation's identity or format.
    resource_mismatch,
    /// A concurrent or duplicate operation conflicts with current state.
    conflict,
    /// The caller or owning operation cancelled work before completion.
    cancelled,
    /// A bounded operation exceeded its configured time limit.
    timeout,
    /// The requested project or owning session is already closed.
    project_closed,
    /// A bounded work queue cannot accept the requested operation.
    queue_full,
    /// Durable event or projection data failed an integrity check.
    event_corrupt,
    /// A replaceable query projection could not apply or persist state.
    projection_failure,
    /// The runtime does not implement the requested capability.
    unsupported,
    /// The event history committed, but the live projection has not published it yet.
    committed_projection_pending,
    /// The event history and live projection committed, but subscriber delivery is incomplete.
    committed_notification_pending,
    /// Required generated project artifacts could not be produced after their bounded child-task retries.
    generation_failed,
};

/// Returns the stable readable spelling for a diagnostic code without changing its wire value.
/// @param code Machine-readable error category used by a Result or RPC response.
/// @return The append-only snake-case category associated with the existing numeric code.
[[nodiscard]] constexpr std::string_view diagnostic_code_name(DiagnosticCode code) noexcept {
    switch (code) {
        case DiagnosticCode::unknown:
            return "unknown";
        case DiagnosticCode::invalid_argument:
            return "invalid_argument";
        case DiagnosticCode::io_failure:
            return "io_failure";
        case DiagnosticCode::parse_failure:
            return "parse_failure";
        case DiagnosticCode::resource_unavailable:
            return "resource_unavailable";
        case DiagnosticCode::resource_mismatch:
            return "resource_mismatch";
        case DiagnosticCode::conflict:
            return "conflict";
        case DiagnosticCode::cancelled:
            return "cancelled";
        case DiagnosticCode::timeout:
            return "timeout";
        case DiagnosticCode::project_closed:
            return "project_closed";
        case DiagnosticCode::queue_full:
            return "queue_full";
        case DiagnosticCode::event_corrupt:
            return "event_corrupt";
        case DiagnosticCode::projection_failure:
            return "projection_failure";
        case DiagnosticCode::unsupported:
            return "unsupported";
        case DiagnosticCode::committed_projection_pending:
            return "committed_projection_pending";
        case DiagnosticCode::committed_notification_pending:
            return "committed_notification_pending";
        case DiagnosticCode::generation_failed:
            return "generation_failed";
    }
    return "unknown";
}

// RPC error responses serialize these categories as their underlying integer, so additions stay append-only.
static_assert(static_cast<std::uint16_t>(DiagnosticCode::unsupported) == 13U);
static_assert(static_cast<std::uint16_t>(DiagnosticCode::committed_projection_pending) == 14U);
static_assert(static_cast<std::uint16_t>(DiagnosticCode::committed_notification_pending) == 15U);
static_assert(static_cast<std::uint16_t>(DiagnosticCode::generation_failed) == 16U);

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
