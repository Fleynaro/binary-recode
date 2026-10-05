// Module purpose: This module defines owning span and log value types shared by runtime telemetry APIs, avoiding
// vendor-specific SDK types in callers.
export module recode.runtime.telemetry.types;

import std;

export namespace recode::runtime::telemetry {

/// Selects the span kind used to describe a distributed operation boundary.
enum class SpanKind : std::uint8_t { internal, client, server };

/// Selects the minimum structured log severity accepted by the runtime.
enum class Severity : std::uint8_t { trace, debug, info, warning, error };

/// Owns one typed log key/value until export and keeps service APIs independent of OpenTelemetry headers.
struct Field final {
    /// Bounded, low-cardinality attribute name emitted with the log record.
    std::string key;
    /// Structured scalar value supported by the runtime logging facade.
    std::variant<std::string, bool, std::int64_t, double> value;
};

} // namespace recode::runtime::telemetry
