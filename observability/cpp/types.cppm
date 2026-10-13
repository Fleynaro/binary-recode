// Module purpose: This module defines owning span and log value types shared by observability APIs, avoiding
// vendor-specific SDK types in callers.
export module recode.observability.telemetry.types;

import std;

export namespace recode::observability::telemetry {

/// Selects the span kind used to describe a distributed operation boundary.
enum class SpanKind : std::uint8_t {
    /// Describes an operation internal to the backend process.
    internal,
    /// Describes an outbound request to another service.
    client,
    /// Describes an inbound request handled by this service.
    server
};

/// Selects the minimum structured log severity accepted by the backend observability API.
enum class Severity : std::uint8_t {
    /// Fine-grained algorithm details enabled only for focused diagnosis.
    trace,
    /// Bounded internal decisions useful during diagnosis.
    debug,
    /// Normal lifecycle and aggregate success records.
    info,
    /// Recoverable anomalies and selected fallbacks.
    warning,
    /// Failed operations and unexpected exceptions.
    error
};

/// Owns one typed log key/value until export and keeps service APIs independent of OpenTelemetry headers.
struct Field final {
    /// Bounded, low-cardinality attribute name emitted with the log record.
    std::string key;
    /// Structured scalar value supported by the backend logging facade.
    std::variant<std::string, bool, std::int64_t, double> value;
};

} // namespace recode::observability::telemetry
