// Module purpose: This module configures and exposes telemetry providers, W3C context handling, operation identity,
// structured logs, and async context snapshots through one public facade.
module;

#include <opentelemetry/common/attribute_value.h>
#include <opentelemetry/context/context.h>
#include <opentelemetry/context/propagation/text_map_propagator.h>
#include <opentelemetry/context/runtime_context.h>
#include <opentelemetry/exporters/otlp/otlp_http_exporter.h>
#include <opentelemetry/exporters/otlp/otlp_http_exporter_factory.h>
#include <opentelemetry/exporters/otlp/otlp_http_log_record_exporter.h>
#include <opentelemetry/exporters/otlp/otlp_http_log_record_exporter_factory.h>
#include <opentelemetry/exporters/otlp/otlp_http_metric_exporter_factory.h>
#include <opentelemetry/logs/logger.h>
#include <opentelemetry/logs/provider.h>
#include <opentelemetry/metrics/meter.h>
#include <opentelemetry/metrics/provider.h>
#include <opentelemetry/nostd/shared_ptr.h>
#include <opentelemetry/nostd/string_view.h>
#include <opentelemetry/nostd/unique_ptr.h>
#include <opentelemetry/sdk/logs/batch_log_record_processor.h>
#include <opentelemetry/sdk/logs/logger_provider.h>
#include <opentelemetry/sdk/common/global_log_handler.h>
#include <opentelemetry/sdk/metrics/export/periodic_exporting_metric_reader.h>
#include <opentelemetry/sdk/metrics/meter_provider.h>
#include <opentelemetry/metrics/sync_instruments.h>
#include <opentelemetry/sdk/resource/resource.h>
#include <opentelemetry/sdk/trace/batch_span_processor.h>
#include <opentelemetry/sdk/trace/tracer_provider.h>
#include <opentelemetry/trace/context.h>
#include <opentelemetry/trace/propagation/http_trace_context.h>
#include <opentelemetry/trace/provider.h>
#include <opentelemetry/trace/scope.h>
#include <opentelemetry/trace/tracer.h>

#ifndef RECODE_BUILD_VERSION
#define RECODE_BUILD_VERSION "0.0.0"
#endif
#ifndef RECODE_BUILD_REVISION
#define RECODE_BUILD_REVISION "unknown"
#endif
#ifndef RECODE_BUILD_CONFIGURATION
#define RECODE_BUILD_CONFIGURATION "unknown"
#endif

export module recode.runtime.telemetry;

import recode.core.identifiers;
import recode.core.diagnostics;
export import recode.runtime.telemetry.types;
import std;

export namespace recode::runtime::telemetry {

/// Pairs a propagated context with bounded diagnostics about incoming identity metadata.
struct ContextExtraction;

/// Owns an immutable snapshot of active OpenTelemetry context and its logical operation identity.
class ContextSnapshot final {
public:
    /// Creates an empty context snapshot for operations without an active trace.
    ContextSnapshot() = default;

    /// Reports whether this snapshot contains a valid active trace span.
    [[nodiscard]] bool valid() const noexcept;

    /// Returns the operation ID captured with the tracing context.
    [[nodiscard]] const core::OperationId& operation_id() const noexcept;

    /// Returns the W3C trace ID in lowercase hexadecimal, or an empty string when invalid.
    [[nodiscard]] std::string trace_id() const;

private:
    /// Captures the active trace context and logical operation identity.
    friend ContextSnapshot
        capture_context(core::OperationId /* Logical operation identity to propagate with the trace context. */);
    /// Extracts W3C trace context and logical operation identity from request metadata.
    friend ContextSnapshot
        extract_context(std::string_view /* Traceparent header containing the remote trace and parent span identity. */,
                        std::string_view /* Tracestate header carrying vendor-specific trace propagation values. */,
                        core::OperationId /* Logical operation identity associated with the extracted context. */);
    /// Retains validated trace-context disposition for ingress diagnostics.
    friend struct ContextExtraction;
    /// Extracts trace context and records whether remote metadata was accepted or discarded.
    friend ContextExtraction extract_context_diagnostic(
        std::string_view, std::string_view,
        core::OperationId /* Logical operation identity associated with the extracted context. */);
    friend class ContextScope;
    friend class Span;

    /// Retains a copied OpenTelemetry Context behind an ABI-independent boundary.
    /// @param context Opaque OpenTelemetry context handle to retain with the snapshot.
    /// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
    ContextSnapshot(std::shared_ptr<void> context, core::OperationId operation_id);

    /// Context captured or propagated by this operation.
    std::shared_ptr<void> context_;
    /// Logical operation identity propagated across runtime boundaries.
    core::OperationId operation_id_;
};

/// Explains how inbound W3C trace metadata was handled without retaining header values.
enum class TraceContextDisposition : std::uint8_t { absent, extracted, invalid, oversized };

/// Describes the handling of an inbound W3C traceparent without retaining its value.
enum class TraceparentDisposition : std::uint8_t { absent, accepted, rejected, oversized };

/// Describes whether tracestate was passed to the SDK after traceparent validation.
enum class TracestateDisposition : std::uint8_t { absent, forwarded_to_sdk, ignored_without_parent, oversized };

/// Identifies whether the logical operation identity came from the caller or this backend.
enum class OperationIdSource : std::uint8_t { caller, generated_missing, generated_invalid };

/// Pairs a propagated context with bounded diagnostics about incoming identity metadata.
struct ContextExtraction final {
    /// Validated context that downstream spans should attach.
    ContextSnapshot context;
    /// Outcome category for W3C traceparent/tracestate extraction.
    TraceContextDisposition trace_context{TraceContextDisposition::absent};
    /// Independent outcome for the W3C parent identity header.
    TraceparentDisposition traceparent{TraceparentDisposition::absent};
    /// Independent handling outcome for vendor state metadata.
    TracestateDisposition tracestate{TracestateDisposition::absent};
    /// Origin of the operation identifier attached to the resulting context.
    OperationIdSource operation_id_source{OperationIdSource::generated_missing};
    /// Whether the caller's operation ID was replaced with a generated safe ID.
    bool operation_id_regenerated{};
};

/// Restores a captured tracing context and operation ID for a bounded scope.
class ContextScope final {
public:
    /// Attaches the supplied context to the current thread until this scope is destroyed.
    /// @param snapshot Immutable project snapshot at the revision being analyzed.
    explicit ContextScope(const ContextSnapshot& snapshot);

    /// Detaches the captured context and restores the operation ID that was previously active.
    ~ContextScope();

    /// Prevents two scopes from restoring one thread-local context token.
    ContextScope(const ContextScope& /* Source scope whose context-restoration lifetime cannot be duplicated. */) =
        delete;

    /// Prevents two scopes from restoring one thread-local context token.
    ContextScope&
    operator=(const ContextScope& /* Source scope whose active context ownership cannot be reassigned. */) = delete;

    /// Transfers sole ownership of the attached context token.
    /// @param other Existing object whose state is transferred into the new value.
    ContextScope(ContextScope&& other) noexcept;

    /// Prevents reassignment from detaching a live scope out of order.
    ContextScope&
    operator=(ContextScope&& /* Source scope whose context token cannot be reordered by assignment. */) = delete;

private:
    /// Opaque state retaining the attached context and previous operation ID until scope exit.
    std::shared_ptr<void> state_;
};

/// Owns one active OpenTelemetry span and restores its parent context on destruction.
class Span final {
public:
    /// Starts a span under the current context or the supplied captured parent.
    /// @param name Name to resolve, look up, or assign.
    /// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
    /// @param kind Telemetry span kind assigned when the span is created.
    /// @param component Telemetry component name used for filtering and attribution.
    /// @param parent Captured parent telemetry context for the new span.
    explicit Span(std::string name, core::OperationId operation_id = {}, SpanKind kind = SpanKind::internal,
                  std::string component = {}, const ContextSnapshot* parent = nullptr);

    /// Ends the span after restoring its parent context.
    ~Span();

    /// Prevents copied owners from ending one span more than once.
    Span(const Span& /* Source span whose completion ownership cannot be duplicated. */) = delete;

    /// Prevents copied owners from ending one span more than once.
    Span& operator=(const Span& /* Source span whose completion ownership cannot be reassigned. */) = delete;

    /// Transfers sole span ownership while retaining its active lifetime.
    /// @param other Existing object whose state is transferred into the new value.
    Span(Span&& other) noexcept;

    /// Prevents move assignment from ending an active span out of stack order.
    Span& operator=(Span&& /* Source span whose active lifetime cannot be reordered by assignment. */) = delete;

    /// Reports whether the OpenTelemetry SDK produced an active span handle.
    [[nodiscard]] bool valid() const noexcept;

    /// Sets a string span attribute.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param value Text value to attach to this span attribute.
    void attribute(std::string_view key, std::string_view value) noexcept;

    /// Keeps string literals on the string overload and maps null pointers to empty strings.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param value Text value to attach to this span attribute.
    void attribute(std::string_view key, const char* value) noexcept;

    /// Sets a boolean span attribute.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param value Boolean value to record or apply.
    void attribute(std::string_view key, bool value) noexcept;

    /// Sets an integer span attribute.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param value Integer value to attach to this span attribute.
    void attribute(std::string_view key, std::int64_t value) noexcept;

    /// Sets a floating-point span attribute.
    /// @param key Key identifying the attribute, header, or map entry to access.
    /// @param value Floating-point value to attach to this span attribute.
    void attribute(std::string_view key, double value) noexcept;

    /// Adds a low-volume event to the span.
    /// @param name Name to resolve, look up, or assign.
    void event(std::string_view name) noexcept;

    /// Adds a low-volume event with typed, bounded attributes to the active span.
    /// @param name Event category describing the decision or transition.
    /// @param attributes Structured scalar details that explain this event.
    void event(std::string_view name, std::span<const Field> attributes) noexcept;

    /// Marks a failed operation and attaches its sanitized diagnostic.
    /// @param message Message text to include in the diagnostic or log record.
    void fail(std::string_view message) noexcept;

    /// Marks a failed operation with its stable diagnostic code and remediation.
    /// @param error Typed diagnostic returned by the failed domain or infrastructure operation.
    /// @param stage Bounded algorithm or storage stage that returned the diagnostic.
    void fail(const core::Error& error, std::string_view stage = {}) noexcept;

    /// Marks a thrown exception and records an exception event only for an actual catch boundary.
    /// @param type Stable exception category such as `std.exception` or `unknown`.
    /// @param message Bounded exception message safe to attach to this span.
    void exception(std::string_view type, std::string_view message) noexcept;

    /// Records a bounded result category on the span.
    /// @param outcome Result category recorded when the span completes.
    void result(std::string_view outcome) noexcept;

    /// Returns the trace ID associated with this span, or an empty string when invalid.
    [[nodiscard]] std::string trace_id() const;

private:
    /// Opaque span lifecycle state and active context token held for the span lifetime.
    std::shared_ptr<void> state_;
};

/// Initializes the process-wide OTLP providers and logging filters without making startup depend on export.
/// @param default_service_name Service name used when no telemetry override is configured.
/// @param environment_file Preferred `.env` path beside the backend executable; an empty path uses the current
/// working directory. Explicit process environment variables take precedence over this file.
void initialize(std::string_view default_service_name, const std::filesystem::path& environment_file = {}) noexcept;

/// Flushes and shuts down configured exporters before process exit.
void shutdown() noexcept;

/// Creates a fresh opaque operation ID suitable for correlation across processes.
[[nodiscard]] core::OperationId make_operation_id();

/// Captures the current OpenTelemetry context and logical operation identity by value.
/// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
[[nodiscard]] ContextSnapshot capture_context(core::OperationId operation_id = {});

/// Extracts a validated W3C trace context and operation ID from RPC metadata.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
[[nodiscard]] ContextSnapshot extract_context(std::string_view traceparent, std::string_view tracestate,
                                              core::OperationId operation_id);

/// Extracts trace context and returns safe, bounded ingress disposition metadata.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity associated with the extracted context.
[[nodiscard]] ContextExtraction extract_context_diagnostic(std::string_view traceparent, std::string_view tracestate,
                                                           core::OperationId operation_id);

/// Returns the stable diagnostic spelling for a W3C trace-context disposition.
/// @param disposition Extraction result category returned for inbound trace metadata.
[[nodiscard]] std::string_view trace_context_disposition_name(TraceContextDisposition disposition) noexcept;

/// Returns a stable spelling for an inbound traceparent disposition.
/// @param disposition Validation outcome for the traceparent header.
[[nodiscard]] std::string_view traceparent_disposition_name(TraceparentDisposition disposition) noexcept;

/// Returns a stable spelling for an inbound tracestate handling disposition.
/// @param disposition Handling outcome for the tracestate header.
[[nodiscard]] std::string_view tracestate_disposition_name(TracestateDisposition disposition) noexcept;

/// Returns a stable spelling for the source of the operation identifier.
/// @param source Validation and provenance outcome for the logical operation ID.
[[nodiscard]] std::string_view operation_id_source_name(OperationIdSource source) noexcept;

/// Returns the operation ID currently active on this thread.
[[nodiscard]] core::OperationId current_operation_id();

/// Emits a structured OTel log record with current operation and span correlation.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
/// @param message Message text to include in the diagnostic or log record.
/// @param fields Structured fields to serialize or attach to the record.
void log(Severity severity, std::string_view component, std::string_view message,
         std::span<const Field> fields = {}) noexcept;

/// Emits a structured domain/infrastructure diagnostic without presenting it as a thrown exception.
/// @param severity Severity appropriate for the operation result category.
/// @param component Telemetry component name used for filtering and attribution.
/// @param stage Bounded algorithm or storage stage that returned the diagnostic.
/// @param error Typed diagnostic returned by the failed operation.
void log_diagnostic(Severity severity, std::string_view component, std::string_view stage,
                   const core::Error& error) noexcept;

/// Reports whether a component will emit the requested severity without creating a log record.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
[[nodiscard]] bool enabled(Severity severity, std::string_view component) noexcept;

} // namespace recode::runtime::telemetry

namespace recode::runtime::telemetry {
namespace {

namespace otel = opentelemetry;

/// Returns the standard OTel string-view adapter for a stable local string buffer.
/// @param value Stable local text buffer to adapt to the OpenTelemetry string-view type.
[[nodiscard]] otel::nostd::string_view otel_view(std::string_view value) noexcept {
    return {value.data(), value.size()};
}

/// Returns the active logical operation identity for this thread.
core::OperationId& active_operation_id() {
    static thread_local core::OperationId value;
    return value;
}

/// Converts a fixed-width OTel trace ID into its lowercase W3C representation.
/// @param trace_id Trace identifier to validate or format as lowercase hexadecimal.
[[nodiscard]] std::string format_trace_id(const otel::trace::TraceId& trace_id) {
    std::array<char, otel::trace::TraceId::kSize * 2> bytes{};
    trace_id.ToLowerBase16(otel::nostd::span<char, otel::trace::TraceId::kSize * 2>{bytes.data(), bytes.size()});
    return {bytes.data(), bytes.size()};
}

/// Parses one configured severity case-insensitively and records whether INFO was a real selection or fallback.
/// @param value Configured severity name to parse.
/// @param recognized Optional output that receives whether the spelling names a supported severity.
/// @return The normalized severity, falling back to INFO for invalid configuration.
[[nodiscard]] Severity parse_severity(std::string_view value, bool* recognized = nullptr) noexcept {
    const auto equals = [value](std::string_view expected) {
        return value.size() == expected.size() &&
               std::equal(value.begin(), value.end(), expected.begin(), [](unsigned char left, unsigned char right) {
                   return std::toupper(left) == std::toupper(right);
               });
    };
    if (recognized != nullptr)
        *recognized = true;
    if (equals("TRACE"))
        return Severity::trace;
    if (equals("DEBUG"))
        return Severity::debug;
    if (equals("INFO"))
        return Severity::info;
    if (equals("WARN") || equals("WARNING"))
        return Severity::warning;
    if (equals("ERROR"))
        return Severity::error;
    if (recognized != nullptr)
        *recognized = false;
    return Severity::info;
}

/// Counts and summarizes OpenTelemetry SDK/exporter warnings without forwarding unbounded SDK messages.
class SdkInternalLogHandler final : public otel::sdk::common::internal_log::LogHandler {
public:
    /// Records a bounded SDK diagnostic summary for exporter and processor failures.
    /// @param level Severity assigned by the OpenTelemetry SDK internal logger.
    /// @param file SDK source file that emitted the internal diagnostic; omitted from telemetry.
    /// @param line SDK source line that emitted the internal diagnostic; omitted from telemetry.
    /// @param message Free-form SDK message that may contain machine-specific details; never retained.
    /// @param attributes SDK detail fields; never retained because their contents are provider-defined.
    void Handle(otel::sdk::common::internal_log::LogLevel level, const char* file, int line, const char* message,
                const otel::sdk::common::AttributeMap& attributes) noexcept override {
        static_cast<void>(file);
        static_cast<void>(line);
        static_cast<void>(message);
        static_cast<void>(attributes);
        if (level != otel::sdk::common::internal_log::LogLevel::Error &&
            level != otel::sdk::common::internal_log::LogLevel::Warning)
            return;
        const auto occurrence = diagnostic_count_.fetch_add(1U, std::memory_order_relaxed) + 1U;
        // Print the first event and each hundredth repeat so background export retries remain visible but bounded.
        if (occurrence == 1U || occurrence % 100U == 0U)
            std::cerr << "OpenTelemetry SDK warning/error observed; level="
                      << otel::sdk::common::internal_log::LevelToString(level) << " occurrences=" << occurrence
                      << ".\n";
    }

    /// Returns the number of captured SDK warnings and errors for shutdown accounting.
    [[nodiscard]] std::uint64_t diagnostic_count() const noexcept {
        return diagnostic_count_.load(std::memory_order_relaxed);
    }

private:
    /// Total SDK warnings and errors captured since telemetry initialization.
    std::atomic_uint64_t diagnostic_count_{};
};

/// Holds only the two dotenv settings consumed by the backend logging filter.
struct DotEnvLoggingConfiguration {
    /// Optional global minimum severity parsed from the local dotenv file.
    std::optional<std::string> global_level;
    /// Optional per-component severity overrides parsed from the local dotenv file.
    std::optional<std::string> component_levels;
};

/// Removes surrounding ASCII whitespace without modifying the source buffer.
/// @param value Text value to trim while parsing a dotenv key or value.
/// @return A view containing the non-whitespace portion of the input.
[[nodiscard]] std::string_view trim_ascii(std::string_view value) noexcept {
    constexpr std::string_view whitespace{" \t\r\n"};
    const auto first = value.find_first_not_of(whitespace);
    if (first == std::string_view::npos)
        return {};
    const auto last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1U);
}

/// Loads bounded logging keys from a local dotenv file without importing unrelated or secret settings.
/// @param preferred_file Executable-adjacent dotenv path, or empty to start from the current working directory.
/// @return The last valid values for RECODE_LOG_LEVEL and RECODE_LOG_LEVELS, if present.
[[nodiscard]] DotEnvLoggingConfiguration
read_dotenv_logging_configuration(const std::filesystem::path& preferred_file) {
    std::vector<std::filesystem::path> candidates;
    if (!preferred_file.empty())
        candidates.push_back(preferred_file);
    std::error_code current_path_error;
    const auto working_directory = std::filesystem::current_path(current_path_error);
    if (!current_path_error) {
        const auto working_file = working_directory / ".env";
        if (std::find(candidates.begin(), candidates.end(), working_file) == candidates.end())
            candidates.push_back(working_file);
    }

    DotEnvLoggingConfiguration configuration;
    for (std::size_t candidate_index = 0; candidate_index < candidates.size(); ++candidate_index) {
        const auto& candidate = candidates[candidate_index];
        std::error_code existence_error;
        if (!std::filesystem::exists(candidate, existence_error) || existence_error)
            continue;
        std::ifstream input(candidate, std::ios::binary);
        if (!input) {
            std::cerr
                << "ReCode telemetry could not read a local .env file; process environment settings remain active.\n";
            continue;
        }

        std::string line;
        while (std::getline(input, line)) {
            auto entry = trim_ascii(line);
            if (entry.starts_with("\xEF\xBB\xBF"))
                entry.remove_prefix(3U);
            if (entry.empty() || entry.starts_with('#'))
                continue;
            if (entry.starts_with("export "))
                entry = trim_ascii(entry.substr(7U));
            const auto separator = entry.find('=');
            if (separator == std::string_view::npos)
                continue;

            const auto key = trim_ascii(entry.substr(0, separator));
            auto value = trim_ascii(entry.substr(separator + 1U));
            if (value.size() >= 2U &&
                ((value.front() == '"' && value.back() == '"') || (value.front() == '\'' && value.back() == '\'')))
                value = value.substr(1U, value.size() - 2U);
            if (value.size() > 4096U) {
                if (key == "RECODE_LOG_LEVEL" || key == "RECODE_LOG_LEVELS")
                    std::cerr << "ReCode telemetry ignored an oversized logging setting in .env.\n";
                continue;
            }

            // The executable-adjacent file wins when it defines a key; the working-directory file fills gaps only.
            if (key == "RECODE_LOG_LEVEL" && (candidate_index == 0U || !configuration.global_level))
                configuration.global_level = std::string(value);
            else if (key == "RECODE_LOG_LEVELS" && (candidate_index == 0U || !configuration.component_levels))
                configuration.component_levels = std::string(value);
        }
    }
    return configuration;
}

/// Formats a severity using the accepted dotenv spelling for startup diagnostics.
/// @param severity Minimum severity selected for records without a component override.
/// @return The normalized uppercase severity name.
[[nodiscard]] std::string_view severity_name(Severity severity) noexcept {
    switch (severity) {
        case Severity::trace:
            return "TRACE";
        case Severity::debug:
            return "DEBUG";
        case Severity::info:
            return "INFO";
        case Severity::warning:
            return "WARN";
        case Severity::error:
            return "ERROR";
    }
    return "INFO";
}

/// Owns providers, log filtering and the named runtime instrumentation scopes.
struct State {
    /// Guards one-time initialization of telemetry providers and log filtering.
    std::once_flag initialize_once;
    /// Mutex that protects the associated mutable state from concurrent access.
    std::mutex mutex;
    /// OpenTelemetry SDK provider that creates tracing resources and spans.
    std::shared_ptr<otel::sdk::trace::TracerProvider> tracer_provider;
    /// OpenTelemetry SDK provider that creates structured loggers.
    std::shared_ptr<otel::sdk::logs::LoggerProvider> logger_provider;
    /// OpenTelemetry SDK provider that exports low-cardinality runtime measurements.
    std::shared_ptr<otel::sdk::metrics::MeterProvider> meter_provider;
    /// Retained handler that bounds SDK-level exporter failure reporting to stderr.
    std::shared_ptr<SdkInternalLogHandler> sdk_internal_log_handler;
    /// Tracer used to create spans for runtime operations.
    otel::nostd::shared_ptr<otel::trace::Tracer> tracer;
    /// Logger used to emit structured runtime records.
    otel::nostd::shared_ptr<otel::logs::Logger> logger;
    /// Meter used to construct stable operation counters and duration histograms.
    otel::nostd::shared_ptr<otel::metrics::Meter> meter;
    /// Counts completed runtime spans by normalized bounded result category.
    otel::nostd::unique_ptr<otel::metrics::Counter<std::uint64_t>> operations_completed;
    /// Measures instrumented runtime span duration in milliseconds.
    otel::nostd::unique_ptr<otel::metrics::Histogram<double>> operation_duration;
    /// Per-component minimum log-severity overrides.
    std::unordered_map<std::string, Severity> component_levels;
    /// Service identity attached to exported telemetry resources.
    std::string service_name;
    /// Minimum log severity used when no component-specific override exists.
    Severity global_level{Severity::info};
};

/// Returns the one process-wide telemetry state shared by all instrumented services.
State& state() {
    static State instance;
    return instance;
}

/// Tracks whether a field could be emitted intact without retaining rejected values.
struct FieldWriteSummary final {
    /// At least one value exceeded its local byte budget and was clipped or omitted.
    bool truncated{};
    /// Number of non-identity strings that were clipped at a bounded byte budget.
    std::size_t truncated_value_count{};
    /// Original byte count across clipped strings, before UTF-8 boundary adjustment.
    std::size_t truncated_original_bytes{};
    /// Number of overlong identity strings omitted to avoid producing a misleading identifier.
    std::size_t oversized_identity_count{};
    /// Original byte count across overlong identity strings omitted from telemetry.
    std::size_t oversized_identity_bytes{};
    /// At least one invalid, sensitive, or unsafe identity field was omitted.
    bool redacted{};
    /// Number of values deliberately omitted by a containing-record limit.
    std::size_t omitted_count{};
};

/// Rejects attribute names that could expose secrets or create malformed telemetry keys.
/// @param key Candidate structured field name supplied by a code-owned call site.
/// @return Whether the key is safe to forward to the telemetry SDK.
[[nodiscard]] bool safe_attribute_key(std::string_view key) noexcept {
    if (key.empty() || key.size() > 128U)
        return false;
    for (const unsigned char character : key) {
        if (!((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
              (character >= '0' && character <= '9') || character == '.' || character == '_' || character == '-'))
            return false;
    }
    return true;
}

/// Detects common credential-bearing field names before any value is exported.
/// @param key Structured field name to inspect.
/// @return Whether the field name indicates credential or raw payload material.
[[nodiscard]] bool sensitive_attribute_key(std::string_view key) noexcept {
    std::string normalized;
    normalized.reserve(key.size());
    for (const unsigned char character : key)
        normalized.push_back(static_cast<char>(std::tolower(character)));
    return normalized.find("password") != std::string::npos || normalized.find("token") != std::string::npos ||
           normalized.find("secret") != std::string::npos || normalized.find("authorization") != std::string::npos ||
           normalized.find("api_key") != std::string::npos || normalized.find("api-key") != std::string::npos ||
           normalized.find("payload") != std::string::npos || normalized.find("binary_content") != std::string::npos;
}

/// Treats identity material as all-or-nothing so truncation cannot invent a different identifier.
/// @param key Structured field name to inspect.
/// @return Whether the value must be omitted rather than clipped when it exceeds its budget.
[[nodiscard]] bool identity_attribute_key(std::string_view key) noexcept {
    return key.ends_with(".id") || key.ends_with("_id") || key.ends_with(".digest") || key.ends_with(".hash") ||
           key.ends_with(".fingerprint");
}

/// Returns the byte budget appropriate for a field's diagnostic role.
/// @param key Structured field name used to select a value bound.
/// @return A modest default bound or the larger cap reserved for source snapshots.
[[nodiscard]] std::size_t attribute_text_limit(std::string_view key) noexcept {
    return key.find("snapshot") == std::string_view::npos ? 4096U : 65536U;
}

/// Copies bounded printable text while preserving valid UTF-8 at the truncation boundary.
/// @param value Text value to sanitize for an OTel attribute or log body.
/// @param maximum_bytes Maximum output size in bytes.
/// @return Sanitized text with control bytes flattened and the UTF-8 suffix removed if necessary.
[[nodiscard]] std::string sanitize_text(std::string_view value, std::size_t maximum_bytes) {
    const bool truncated = value.size() > maximum_bytes;
    std::size_t size = value.size() < maximum_bytes ? value.size() : maximum_bytes;
    if (truncated) {
        while (size > 0U && size < value.size() &&
               (static_cast<unsigned char>(value[size]) & 0xc0U) == 0x80U)
            --size;
    }
    std::string output(value.substr(0, size));
    for (auto& character : output) {
        const auto byte = static_cast<unsigned char>(character);
        if (byte < 0x20U || byte == 0x7fU)
            character = ' ';
    }
    return output;
}

/// Writes one typed field after applying the common key, secret, and text bounds.
/// @tparam Target OpenTelemetry span or log-record type that owns the attribute.
/// @param target Record or span to annotate.
/// @param field Structured field to attach to the telemetry record.
/// @return Summary flags that let the containing record report omitted or clipped fields.
template <typename Target>
[[nodiscard]] FieldWriteSummary set_attribute(Target& target, const Field& field,
                                              bool add_project_identity_alias = true) noexcept {
    FieldWriteSummary summary;
    if (!safe_attribute_key(field.key) || sensitive_attribute_key(field.key)) {
        summary.redacted = true;
        return summary;
    }
    const auto key = otel_view(field.key);
    try {
        std::visit(
            [&target, key, &field, &summary](const auto& value) {
                using ValueType = std::remove_cvref_t<decltype(value)>;
                if constexpr (std::is_same_v<ValueType, std::string>) {
                    const auto maximum_bytes = attribute_text_limit(field.key);
                    if (value.size() > maximum_bytes && identity_attribute_key(field.key)) {
                        summary.redacted = true;
                        ++summary.oversized_identity_count;
                        summary.oversized_identity_bytes += value.size();
                        return;
                    }
                    auto safe_value = sanitize_text(value, maximum_bytes);
                    summary.truncated = safe_value.size() < value.size();
                    if (summary.truncated) {
                        ++summary.truncated_value_count;
                        summary.truncated_original_bytes += value.size();
                    }
                    target.SetAttribute(key, otel::common::AttributeValue{otel_view(safe_value)});
                } else {
                    target.SetAttribute(key, otel::common::AttributeValue{value});
                }
            },
            field.value);
    } catch (...) {
        summary.redacted = true;
    }
    try {
        if (add_project_identity_alias &&
            (field.key == "recode.project.id" || field.key == "recode.program.id")) {
            if (const auto* value = std::get_if<std::string>(&field.value)) {
                const auto alias_key = field.key == "recode.project.id" ? std::string_view{"recode.program.id"}
                                                                          : std::string_view{"recode.project.id"};
                const auto alias_summary = set_attribute(target, Field{std::string{alias_key}, *value}, false);
                summary.truncated = summary.truncated || alias_summary.truncated;
                summary.truncated_value_count += alias_summary.truncated_value_count;
                summary.truncated_original_bytes += alias_summary.truncated_original_bytes;
                summary.oversized_identity_count += alias_summary.oversized_identity_count;
                summary.oversized_identity_bytes += alias_summary.oversized_identity_bytes;
                summary.redacted = summary.redacted || alias_summary.redacted;
            }
        }
    } catch (...) {
        summary.redacted = true;
    }
    return summary;
}

/// Returns the configured lower severity bound for one component.
/// @param component Telemetry component name used for filtering and attribution.
[[nodiscard]] Severity minimum_severity(std::string_view component) {
    auto& current = state();
    const std::scoped_lock lock(current.mutex);
    const auto found = current.component_levels.find(std::string(component));
    return found == current.component_levels.end() ? current.global_level : found->second;
}

/// Maps arbitrary result text to a finite metric dimension vocabulary.
/// @param outcome Result category recorded when the span completes.
/// @return A stable low-cardinality outcome label.
[[nodiscard]] std::string_view metric_outcome(std::string_view outcome) noexcept {
    if (outcome == "ok" || outcome == "success" || outcome == "completed")
        return "ok";
    if (outcome == "error" || outcome == "failed")
        return "error";
    if (outcome == "rejected" || outcome == "queue_full")
        return "rejected";
    if (outcome == "domain_error")
        return "domain_error";
    if (outcome == "cancelled" || outcome == "canceled")
        return "cancelled";
    if (outcome == "queued")
        return "queued";
    if (outcome == "partial")
        return "partial";
    if (outcome == "fallback")
        return "partial";
    if (outcome == "stale")
        return "stale";
    if (outcome == "skipped")
        return "skipped";
    if (outcome == "unset")
        return "unset";
    return "other";
}

/// Maps a code-owned component name to the finite metric component vocabulary.
/// @param component Telemetry component name used for filtering and attribution.
/// @return The original recognized component or the shared fallback dimension.
[[nodiscard]] std::string_view metric_component(std::string_view component) noexcept {
    constexpr std::array known_components{
        std::string_view{"analysis"},   std::string_view{"analyzer"},    std::string_view{"bsim"},
        std::string_view{"debugger"},   std::string_view{"decompiler"},  std::string_view{"event_bus"},
        std::string_view{"event_store"}, std::string_view{"function_id"}, std::string_view{"hypothesis"},
        std::string_view{"pe_loader"},  std::string_view{"project"},     std::string_view{"rpc"},
        std::string_view{"rpc.http"},   std::string_view{"sleigh"},     std::string_view{"storage"},
        std::string_view{"telemetry"},  std::string_view{"worker_pool"}};
    const auto found = std::find(known_components.begin(), known_components.end(), component);
    return found == known_components.end() ? std::string_view{"other"} : *found;
}

/// Retains the OTel parent context token while a span is active.
struct SpanState {
    /// Active OpenTelemetry span owned by this instrumentation scope.
    otel::nostd::shared_ptr<otel::trace::Span> span;
    /// Context token used to restore the span's parent when this scope ends.
    otel::nostd::unique_ptr<otel::context::Token> parent_token;
    /// Analysis or project scope covered by this value.
    std::unique_ptr<otel::trace::Scope> scope;
    /// Logical operation identity that was active before this scope.
    core::OperationId previous_operation_id;
    /// Whether this scope installed a different logical operation ID.
    bool operation_id_changed{};
    /// Monotonic start time used for duration metrics.
    std::chrono::steady_clock::time_point started_at{std::chrono::steady_clock::now()};
    /// Bounded telemetry component used for metric dimensions.
    std::string component;
    /// Normalized operation result, updated by result() and fail().
    std::string outcome{"unset"};
    /// Sticky error state that prevents later result annotations from erasing a failure.
    bool failed{};

    /// Restores parent context before ending the span and restoring the operation identity.
    ~SpanState() {
        scope.reset();
        auto& telemetry_state = state();
        if (telemetry_state.operations_completed && telemetry_state.operation_duration) {
            const auto elapsed =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started_at);
            const std::array dimensions{
                std::pair<otel::nostd::string_view, otel::common::AttributeValue>{"recode.component",
                                                                                  otel::common::AttributeValue{otel_view(component)}},
                std::pair<otel::nostd::string_view, otel::common::AttributeValue>{"recode.result",
                                                                                  otel::common::AttributeValue{otel_view(outcome)}}};
            const otel::context::Context metric_context;
            telemetry_state.operations_completed->Add(1, dimensions, metric_context);
            telemetry_state.operation_duration->Record(elapsed.count(), dimensions, metric_context);
        }
        if (span)
            span->End();
        // OpenTelemetry Token detaches itself on destruction; an explicit Detach here can pop an equal parent frame.
        parent_token.reset();
        if (operation_id_changed)
            active_operation_id() = std::move(previous_operation_id);
    }
};

/// Owns the attached OpenTelemetry context and operation ID restoration token.
struct ContextState {
    /// The token associated with this context state.
    otel::nostd::unique_ptr<otel::context::Token> token;
    /// Logical operation identity that was active before this scope.
    core::OperationId previous_operation_id;

    /// Restores the prior operation identity after the OTel context token is detached.
    ~ContextState() {
        // OpenTelemetry Token detaches itself on destruction; do not detach the same stack frame twice.
        token.reset();
        active_operation_id() = std::move(previous_operation_id);
    }
};

/// Adapts traceparent and tracestate values to the official W3C propagator carrier interface.
class MapCarrier final : public otel::context::propagation::TextMapCarrier {
public:
    /// Initializes the carrier with the inbound W3C fields without retaining caller buffers.
    /// @param traceparent W3C traceparent header value received with the request.
    /// @param tracestate W3C tracestate header value received with the request.
    MapCarrier(std::string_view traceparent, std::string_view tracestate) {
        values_.emplace("traceparent", traceparent);
        if (!tracestate.empty())
            values_.emplace("tracestate", tracestate);
    }

    /// Returns one case-insensitive W3C header value for the propagator.
    /// @param key OpenTelemetry attribute key to set on the span or record.
    [[nodiscard]] otel::nostd::string_view Get(otel::nostd::string_view key) const noexcept override {
        const auto found = values_.find(std::string(key.data(), key.size()));
        if (found == values_.end())
            return {};
        return otel_view(found->second);
    }

    /// Stores one propagated header value without throwing through the OTel interface.
    /// @param key OpenTelemetry attribute key to set on the span or record.
    /// @param value Trace-context header value to retain in the carrier.
    void Set(otel::nostd::string_view key, otel::nostd::string_view value) noexcept override {
        try {
            values_.insert_or_assign(std::string(key.data(), key.size()), std::string(value.data(), value.size()));
        } catch (...) {
        }
    }

private:
    /// Normalized HTTP header values used to inject or extract trace context.
    std::unordered_map<std::string, std::string> values_;
};

/// Maps the application severity to the OpenTelemetry Logs API severity enum.
/// @param severity Minimum log severity or severity assigned to this record.
[[nodiscard]] otel::logs::Severity to_otel_severity(Severity severity) noexcept {
    switch (severity) {
        case Severity::trace:
            return otel::logs::Severity::kTrace;
        case Severity::debug:
            return otel::logs::Severity::kDebug;
        case Severity::info:
            return otel::logs::Severity::kInfo;
        case Severity::warning:
            return otel::logs::Severity::kWarn;
        case Severity::error:
            return otel::logs::Severity::kError;
    }
    return otel::logs::Severity::kInfo;
}

/// Summarizes configuration entries that could not be applied while retaining extension component names.
struct ComponentLevelParseSummary final {
    /// Number of malformed, empty, or oversized component assignments ignored.
    std::size_t malformed_count{};
    /// Number of assignments whose level used the INFO fallback.
    std::size_t invalid_severity_count{};
    /// Number of accepted assignments for components outside the documented runtime catalogue.
    std::size_t unknown_component_count{};
};

/// Checks whether a component is part of the runtime's published default severity catalogue.
/// @param component Component identifier supplied in a per-component log override.
/// @return True when the component is documented as a built-in override target.
[[nodiscard]] bool known_component(std::string_view component) noexcept {
    constexpr std::array<std::string_view, 17> components{
        "analysis", "analyzer", "bsim", "debugger", "decompiler", "event_bus", "event_store", "function_id",
        "hypothesis", "pe_loader", "project", "rpc", "rpc.http", "sleigh", "storage", "telemetry",
        "worker_pool"};
    return std::ranges::find(components, component) != components.end();
}

/// Parses component log overrides from the comma-separated component=LEVEL environment value.
/// @param configured Configured text value to parse into structured settings.
/// @return Counts for ignored entries, fallback levels, and accepted extension components.
[[nodiscard]] ComponentLevelParseSummary parse_component_levels(std::string_view configured) {
    auto& current = state();
    ComponentLevelParseSummary summary;
    std::size_t start = 0;
    while (start < configured.size()) {
        const auto end = configured.find(',', start);
        const auto part = trim_ascii(
            configured.substr(start, end == std::string_view::npos ? configured.size() - start : end - start));
        const auto separator = part.find('=');
        if (separator != std::string_view::npos && separator != 0 && separator + 1 < part.size()) {
            const auto component = trim_ascii(part.substr(0, separator));
            const bool component_name_valid =
                !component.empty() && component.size() <= 64U &&
                std::ranges::all_of(component, [](unsigned char character) {
                    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                           (character >= '0' && character <= '9') || character == '.' || character == '_' ||
                           character == '-';
                });
            if (component_name_valid) {
                bool valid_severity{};
                const auto severity = parse_severity(trim_ascii(part.substr(separator + 1)), &valid_severity);
                const std::scoped_lock lock(current.mutex);
                current.component_levels.insert_or_assign(std::string(component), severity);
                if (!valid_severity)
                    ++summary.invalid_severity_count;
                if (!known_component(component))
                    ++summary.unknown_component_count;
            } else {
                ++summary.malformed_count;
            }
        } else if (!part.empty()) {
            ++summary.malformed_count;
        }
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
    return summary;
}

/// Adds bounded standard resource attributes while preserving explicit SDK identity fields.
/// @param configured Configured text value to parse into structured settings.
/// @param attributes Resource attributes to parse from configuration.
void parse_resource_attributes(std::string_view configured, otel::sdk::resource::ResourceAttributes& attributes) {
    std::size_t start = 0;
    while (start < configured.size()) {
        const auto end = configured.find(',', start);
        const auto entry =
            configured.substr(start, end == std::string_view::npos ? configured.size() - start : end - start);
        const auto separator = entry.find('=');
        if (separator != std::string_view::npos && separator != 0 && separator + 1 < entry.size()) {
            const auto key = entry.substr(0, separator);
            const auto value = entry.substr(separator + 1);
            if (key.size() <= 128U && value.size() <= 512U && key != "service.name" && key != "service.version" &&
                key != "recode.build.version" && key != "recode.build.revision" &&
                key != "recode.build.configuration")
                attributes.insert_or_assign(std::string(key), std::string(value));
        }
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
}

} // namespace

ContextSnapshot::ContextSnapshot(std::shared_ptr<void> context, core::OperationId operation_id)
    : context_(std::move(context)), operation_id_(std::move(operation_id)) {}

/// Reports whether the telemetry handle is backed by an active SDK object.
bool ContextSnapshot::valid() const noexcept {
    if (!context_)
        return false;
    const auto& context = *static_cast<const otel::context::Context*>(context_.get());
    return otel::trace::GetSpan(context)->GetContext().IsValid();
}

/// Returns the logical operation identity captured by the active context.
const core::OperationId& ContextSnapshot::operation_id() const noexcept {
    return operation_id_;
}

/// Returns the active trace identifier in lowercase hexadecimal.
std::string ContextSnapshot::trace_id() const {
    if (!valid())
        return {};
    const auto& context = *static_cast<const otel::context::Context*>(context_.get());
    return format_trace_id(otel::trace::GetSpan(context)->GetContext().trace_id());
}

ContextScope::ContextScope(const ContextSnapshot& snapshot) {
    auto scope = std::make_shared<ContextState>();
    scope->previous_operation_id = active_operation_id();
    if (snapshot.context_) {
        const auto& context = *static_cast<const otel::context::Context*>(snapshot.context_.get());
        scope->token = otel::context::RuntimeContext::Attach(context);
    }
    active_operation_id() = snapshot.operation_id_;
    state_ = std::move(scope);
}

/// Releases resources owned by the runtime operation.
ContextScope::~ContextScope() {
    state_.reset();
}

ContextScope::ContextScope(ContextScope&& other) noexcept : state_(std::move(other.state_)) {}

Span::Span(std::string name, core::OperationId operation_id, SpanKind kind, std::string component,
           const ContextSnapshot* parent) {
    initialize("recode-backend");
    auto& current = state();
    if (!current.tracer)
        return;

    const core::OperationId effective_id = operation_id.empty() ? active_operation_id() : operation_id;
    auto span_state = std::make_shared<SpanState>();
    span_state->component = std::string{metric_component(component)};
    span_state->previous_operation_id = active_operation_id();
    if (!effective_id.empty()) {
        span_state->operation_id_changed = effective_id != active_operation_id();
        active_operation_id() = effective_id;
    }

    const auto context = parent != nullptr && parent->context_
                             ? *static_cast<const otel::context::Context*>(parent->context_.get())
                             : otel::context::RuntimeContext::GetCurrent();
    span_state->parent_token = otel::context::RuntimeContext::Attach(context);
    otel::trace::StartSpanOptions options;
    switch (kind) {
        case SpanKind::internal:
            options.kind = otel::trace::SpanKind::kInternal;
            break;
        case SpanKind::client:
            options.kind = otel::trace::SpanKind::kClient;
            break;
        case SpanKind::server:
            options.kind = otel::trace::SpanKind::kServer;
            break;
    }
    span_state->span = current.tracer->StartSpan(otel_view(name), options);
    if (!span_state->span)
        return;
    span_state->scope = std::make_unique<otel::trace::Scope>(span_state->span);
    state_ = std::move(span_state);
    if (!effective_id.empty())
        attribute("recode.operation_id", effective_id.value());
    if (!component.empty())
        attribute("recode.component", component);
}

/// Releases resources owned by the runtime operation.
Span::~Span() {
    state_.reset();
}

Span::Span(Span&& other) noexcept : state_(std::move(other.state_)) {}

/// Reports whether the telemetry handle is backed by an active SDK object.
bool Span::valid() const noexcept {
    return state_ != nullptr;
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Text value to attach to the span attribute.
void Span::attribute(std::string_view key, std::string_view value) noexcept {
    if (!state_)
        return;
    auto& span_state = *static_cast<SpanState*>(state_.get());
    try {
        const auto summary = set_attribute(*span_state.span, Field{std::string{key}, std::string{value}});
        if (summary.truncated) {
            span_state.span->SetAttribute("recode.telemetry.field_truncated", true);
            span_state.span->SetAttribute("recode.telemetry.field_truncated_count",
                                          static_cast<std::int64_t>(summary.truncated_value_count));
            span_state.span->SetAttribute("recode.telemetry.field_original_bytes",
                                          static_cast<std::int64_t>(summary.truncated_original_bytes));
        }
        if (summary.redacted)
            span_state.span->SetAttribute("recode.telemetry.field_redacted", true);
        if (summary.oversized_identity_count > 0U) {
            span_state.span->SetAttribute("recode.telemetry.identity_omitted_count",
                                          static_cast<std::int64_t>(summary.oversized_identity_count));
            span_state.span->SetAttribute("recode.telemetry.identity_original_bytes",
                                          static_cast<std::int64_t>(summary.oversized_identity_bytes));
        }
    } catch (...) {
        span_state.span->SetAttribute("recode.telemetry.field_redacted", true);
    }
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Text value to attach to the span attribute.
void Span::attribute(std::string_view key, const char* value) noexcept {
    attribute(key, std::string_view{value == nullptr ? "" : value});
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Boolean value to record or apply.
void Span::attribute(std::string_view key, bool value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Integer value to attach to the span attribute.
void Span::attribute(std::string_view key, std::int64_t value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Floating-point value to attach to the span attribute.
void Span::attribute(std::string_view key, double value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

/// Adds a named event to the active telemetry span.
/// @param name Name to resolve, look up, or assign.
void Span::event(std::string_view name) noexcept {
    if (!state_)
        return;
    const auto safe_name = sanitize_text(name, 128U);
    static_cast<SpanState*>(state_.get())->span->AddEvent(otel_view(safe_name));
}

/// Adds typed structured values to a span event without logging the serialized operation payload.
/// @param name Event category describing the decision or transition.
/// @param attributes Structured scalar details that explain this event.
void Span::event(std::string_view name, std::span<const Field> attributes) noexcept {
    if (!state_)
        return;
    try {
        constexpr std::size_t maximum_event_attributes = 32U;
        std::vector<std::pair<otel::nostd::string_view, otel::common::AttributeValue>> values;
        std::vector<std::string> safe_strings;
        const auto inspected_count =
            attributes.size() < maximum_event_attributes ? attributes.size() : maximum_event_attributes;
        values.reserve(inspected_count + 6U);
        safe_strings.reserve(inspected_count);
        FieldWriteSummary write_summary;
        for (std::size_t index = 0; index < inspected_count; ++index) {
            const auto& field = attributes[index];
            if (!safe_attribute_key(field.key)) {
                write_summary.redacted = true;
                continue;
            }
            if (sensitive_attribute_key(field.key)) {
                write_summary.redacted = true;
                continue;
            }
            std::visit(
                [&values, &safe_strings, &field, &write_summary](const auto& value) {
                    using ValueType = std::remove_cvref_t<decltype(value)>;
                    if constexpr (std::is_same_v<ValueType, std::string>) {
                        const auto maximum_bytes = attribute_text_limit(field.key);
                        if (value.size() > maximum_bytes && identity_attribute_key(field.key)) {
                            write_summary.redacted = true;
                            ++write_summary.oversized_identity_count;
                            write_summary.oversized_identity_bytes += value.size();
                            return;
                        }
                        safe_strings.push_back(sanitize_text(value, maximum_bytes));
                        write_summary.truncated = write_summary.truncated || safe_strings.back().size() < value.size();
                        if (safe_strings.back().size() < value.size()) {
                            ++write_summary.truncated_value_count;
                            write_summary.truncated_original_bytes += value.size();
                        }
                        values.emplace_back(otel_view(field.key),
                                            otel::common::AttributeValue{otel_view(safe_strings.back())});
                    } else {
                        values.emplace_back(otel_view(field.key), otel::common::AttributeValue{value});
                    }
                },
                field.value);
        }
        if (attributes.size() > inspected_count) {
            write_summary.truncated = true;
            write_summary.omitted_count = attributes.size() - inspected_count;
        }
        if (write_summary.truncated)
            values.emplace_back("recode.telemetry.field_truncated", otel::common::AttributeValue{true});
        if (write_summary.truncated_value_count > 0U)
            values.emplace_back("recode.telemetry.field_truncated_count",
                                static_cast<std::int64_t>(write_summary.truncated_value_count));
        if (write_summary.truncated_original_bytes > 0U)
            values.emplace_back("recode.telemetry.field_original_bytes",
                                static_cast<std::int64_t>(write_summary.truncated_original_bytes));
        if (write_summary.redacted)
            values.emplace_back("recode.telemetry.field_redacted", otel::common::AttributeValue{true});
        if (write_summary.oversized_identity_count > 0U)
            values.emplace_back("recode.telemetry.identity_omitted_count",
                                static_cast<std::int64_t>(write_summary.oversized_identity_count));
        if (write_summary.oversized_identity_bytes > 0U)
            values.emplace_back("recode.telemetry.identity_original_bytes",
                                static_cast<std::int64_t>(write_summary.oversized_identity_bytes));
        if (write_summary.omitted_count > 0U)
            values.emplace_back("recode.telemetry.field_omitted_count",
                                static_cast<std::int64_t>(write_summary.omitted_count));
        if (write_summary.oversized_identity_count > 0U)
            values.emplace_back("recode.telemetry.identity_omitted_count",
                                static_cast<std::int64_t>(write_summary.oversized_identity_count));
        if (write_summary.oversized_identity_bytes > 0U)
            values.emplace_back("recode.telemetry.identity_original_bytes",
                                static_cast<std::int64_t>(write_summary.oversized_identity_bytes));
        const auto safe_name = sanitize_text(name, 128U);
        static_cast<SpanState*>(state_.get())->span->AddEvent(otel_view(safe_name), values);
    } catch (...) {
        static_cast<SpanState*>(state_.get())->span->SetAttribute("recode.telemetry.event_attributes_dropped", true);
    }
}

/// Marks the active span as failed with the supplied diagnostic message.
/// @param message Message text to include in the diagnostic or log record.
void Span::fail(std::string_view message) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    auto& span_state = *static_cast<SpanState*>(state_.get());
    span_state.failed = true;
    span_state.outcome = "error";
    attribute("recode.result", std::string_view{"error"});
    const auto safe_message = sanitize_text(message, 2048U);
    if (safe_message.size() < message.size()) {
        span.SetAttribute("recode.telemetry.error_truncated", true);
        span.SetAttribute("recode.telemetry.error_original_bytes", static_cast<std::int64_t>(message.size()));
    }
    attribute("recode.error.message", safe_message);
    span.SetStatus(otel::trace::StatusCode::kError, otel_view(safe_message));
}

/// Attaches a stable domain diagnostic without claiming that an exception was thrown.
/// @param error Typed diagnostic returned by the failed domain or infrastructure operation.
/// @param stage Bounded algorithm or storage stage that returned the diagnostic.
void Span::fail(const core::Error& error, std::string_view stage) noexcept {
    if (!stage.empty())
        attribute("recode.error.stage", stage);
    attribute("recode.error.code", core::diagnostic_code_name(error.code));
    attribute("recode.error.remediation", error.remediation);
    attribute("recode.error.retryability", "not_classified_by_diagnostic_contract");
    fail(error.message);
}

/// Records an exception event at a boundary that caught an actual thrown exception.
/// @param type Stable exception category such as `std.exception` or `unknown`.
/// @param message Bounded exception message safe to attach to this span.
void Span::exception(std::string_view type, std::string_view message) noexcept {
    fail(message);
    const std::array exception_fields{Field{"exception.type", sanitize_text(type, 128U)},
                                      Field{"exception.message", sanitize_text(message, 2048U)}};
    event("exception", exception_fields);
}

/// Records the bounded outcome category on the active span.
/// @param outcome Result category recorded when the span completes.
void Span::result(std::string_view outcome) noexcept {
    if (!state_)
        return;
    auto& span_state = *static_cast<SpanState*>(state_.get());
    if (span_state.failed)
        return;
    span_state.outcome = std::string{metric_outcome(outcome)};
    attribute("recode.result", outcome);
    // Expected domain decisions remain OTel UNSET so error-only searches do not mistake staleness or cancellation for
    // infrastructure failure; the exact domain outcome remains queryable on the span and in bounded metrics.
    if (outcome == "cancelled" || outcome == "canceled" || outcome == "rejected" || outcome == "queue_full" ||
        outcome == "stale" || outcome == "partial" || outcome == "fallback" || outcome == "skipped")
        attribute("recode.telemetry.status_class", "expected_domain_outcome");
}

/// Returns the active trace identifier in lowercase hexadecimal.
std::string Span::trace_id() const {
    if (!state_)
        return {};
    return format_trace_id(static_cast<SpanState*>(state_.get())->span->GetContext().trace_id());
}

/// Initializes the OpenTelemetry providers using process settings or local dotenv logging settings.
/// @param default_service_name Service name used when no telemetry override is configured.
/// @param environment_file Preferred dotenv file beside the backend executable; an empty path uses the current
/// working directory. Explicit process environment variables take precedence over this file.
void initialize(std::string_view default_service_name, const std::filesystem::path& environment_file) noexcept {
    auto& current = state();
    try {
        std::call_once(current.initialize_once, [&current, default_service_name, &environment_file] {
            const auto dotenv = read_dotenv_logging_configuration(environment_file);
            const char* process_level = std::getenv("RECODE_LOG_LEVEL");
            const char* process_levels = std::getenv("RECODE_LOG_LEVELS");
            const auto configured_level = process_level != nullptr ? std::string_view{process_level}
                                          : dotenv.global_level    ? std::string_view{*dotenv.global_level}
                                                                   : std::string_view{};
            const auto configured_levels = process_levels != nullptr ? std::string_view{process_levels}
                                           : dotenv.component_levels ? std::string_view{*dotenv.component_levels}
                                                                     : std::string_view{};
            const std::string_view global_level_source = process_level != nullptr ? "process_environment"
                                                         : dotenv.global_level    ? "dotenv"
                                                                                  : "default";
            const std::string_view component_levels_source = process_levels != nullptr ? "process_environment"
                                                             : dotenv.component_levels ? "dotenv"
                                                                                       : "default";
            bool global_level_valid = true;
            if (!configured_level.empty())
                current.global_level = parse_severity(configured_level, &global_level_valid);
            const auto component_parse = configured_levels.empty()
                                             ? ComponentLevelParseSummary{}
                                             : parse_component_levels(configured_levels);

            std::string service_name(default_service_name);
            if (const char* configured = std::getenv("OTEL_SERVICE_NAME"); configured != nullptr && *configured != '\0')
                service_name = configured;
            // `service.version` remains the product release; the exact source build is separate resource metadata.
            const std::string service_version{RECODE_BUILD_VERSION};
            const std::string environment = "development";
            otel::sdk::resource::ResourceAttributes resource_attributes{
                {"service.name", service_name},
                {"service.version", service_version},
                {"deployment.environment", environment},
                {"recode.build.version", std::string{RECODE_BUILD_VERSION}},
                {"recode.build.revision", std::string{RECODE_BUILD_REVISION}},
                {"recode.build.configuration", std::string{RECODE_BUILD_CONFIGURATION}}};
            if (const char* attributes = std::getenv("OTEL_RESOURCE_ATTRIBUTES"); attributes != nullptr)
                parse_resource_attributes(attributes, resource_attributes);
            current.service_name = service_name;
            const auto resource = otel::sdk::resource::Resource::Create(resource_attributes);

            // Install the SDK-supported internal diagnostic hook before constructing providers so asynchronous
            // OTLP failures remain visible after normal application logging has stopped.
            current.sdk_internal_log_handler = std::make_shared<SdkInternalLogHandler>();
            const otel::nostd::shared_ptr<otel::sdk::common::internal_log::LogHandler> sdk_log_handler{
                std::static_pointer_cast<otel::sdk::common::internal_log::LogHandler>(
                    current.sdk_internal_log_handler)};
            otel::sdk::common::internal_log::GlobalLogHandler::SetLogHandler(sdk_log_handler);

            auto trace_exporter = otel::exporter::otlp::OtlpHttpExporterFactory::Create();
            const otel::sdk::trace::BatchSpanProcessorOptions trace_options{};
            auto trace_processor =
                std::make_unique<otel::sdk::trace::BatchSpanProcessor>(std::move(trace_exporter), trace_options);
            current.tracer_provider =
                std::make_shared<otel::sdk::trace::TracerProvider>(std::move(trace_processor), resource);
            const otel::nostd::shared_ptr<otel::trace::TracerProvider> trace_provider{
                std::static_pointer_cast<otel::trace::TracerProvider>(current.tracer_provider)};
            otel::trace::Provider::SetTracerProvider(trace_provider);
            // The instrumentation-scope version is intentionally empty because this facade has no independent
            // package version; publishing the product release here would assign the wrong ownership semantics.
            current.tracer = otel::trace::Provider::GetTracerProvider()->GetTracer("recode.runtime", "");

            auto log_exporter = otel::exporter::otlp::OtlpHttpLogRecordExporterFactory::Create();
            auto log_processor = std::make_unique<otel::sdk::logs::BatchLogRecordProcessor>(std::move(log_exporter));
            current.logger_provider =
                std::make_shared<otel::sdk::logs::LoggerProvider>(std::move(log_processor), resource);
            const otel::nostd::shared_ptr<otel::logs::LoggerProvider> log_provider{
                std::static_pointer_cast<otel::logs::LoggerProvider>(current.logger_provider)};
            otel::logs::Provider::SetLoggerProvider(log_provider);
            current.logger = otel::logs::Provider::GetLoggerProvider()->GetLogger("recode.runtime", "ReCode", "");

            // Report configuration mistakes only after the logger exists; invalid entries keep their documented
            // INFO fallback or accepted extension component so telemetry remains available during diagnosis.
            if (!configured_level.empty() && !global_level_valid)
                log(Severity::warning, "telemetry", "Invalid global logging severity; INFO fallback is active",
                    std::array{Field{"recode.telemetry.config.field", std::string{"RECODE_LOG_LEVEL"}},
                               Field{"recode.telemetry.config.fallback", std::string{"INFO"}}});
            if (component_parse.malformed_count > 0U)
                log(Severity::warning, "telemetry", "Malformed component logging overrides were ignored",
                    std::array{Field{"recode.telemetry.config.field", std::string{"RECODE_LOG_LEVELS"}},
                               Field{"recode.telemetry.config.malformed_count",
                                     static_cast<std::int64_t>(component_parse.malformed_count)}});
            if (component_parse.invalid_severity_count > 0U)
                log(Severity::warning, "telemetry", "Invalid component severities use the INFO fallback",
                    std::array{Field{"recode.telemetry.config.field", std::string{"RECODE_LOG_LEVELS"}},
                               Field{"recode.telemetry.config.invalid_severity_count",
                                     static_cast<std::int64_t>(component_parse.invalid_severity_count)},
                               Field{"recode.telemetry.config.fallback", std::string{"INFO"}}});
            if (component_parse.unknown_component_count > 0U)
                log(Severity::warning, "telemetry", "Logging overrides target undocumented components",
                    std::array{Field{"recode.telemetry.config.field", std::string{"RECODE_LOG_LEVELS"}},
                               Field{"recode.telemetry.config.unknown_component_count",
                                     static_cast<std::int64_t>(component_parse.unknown_component_count)},
                               Field{"recode.telemetry.config.extension_components_allowed", true}});

            // Runtime metrics use fixed component/outcome dimensions so operation IDs and other per-request values
            // remain on spans and cannot create an unbounded time-series cardinality.
            auto metric_exporter = otel::exporter::otlp::OtlpHttpMetricExporterFactory::Create();
            otel::sdk::metrics::PeriodicExportingMetricReaderOptions metric_options{};
            auto metric_reader = std::make_shared<otel::sdk::metrics::PeriodicExportingMetricReader>(
                std::move(metric_exporter), metric_options);
            current.meter_provider = std::make_shared<otel::sdk::metrics::MeterProvider>();
            current.meter_provider->AddMetricReader(metric_reader);
            const otel::nostd::shared_ptr<otel::metrics::MeterProvider> meter_provider{
                std::static_pointer_cast<otel::metrics::MeterProvider>(current.meter_provider)};
            otel::metrics::Provider::SetMeterProvider(meter_provider);
            current.meter = otel::metrics::Provider::GetMeterProvider()->GetMeter("recode.runtime", "");
            current.operations_completed = current.meter->CreateUInt64Counter(
                "recode.runtime.operations.completed", "Completed runtime spans by bounded component and outcome.",
                "{operation}");
            current.operation_duration = current.meter->CreateDoubleHistogram(
                "recode.runtime.operation.duration", "Duration of instrumented runtime spans.", "ms");

            std::vector<std::pair<std::string, Severity>> component_overrides;
            {
                const std::scoped_lock lock(current.mutex);
                component_overrides.assign(current.component_levels.begin(), current.component_levels.end());
            }
            std::sort(component_overrides.begin(), component_overrides.end(),
                      [](const auto& left, const auto& right) { return left.first < right.first; });
            std::string component_levels_summary;
            constexpr std::size_t maximum_reported_component_overrides = 32U;
            const auto reported_count = component_overrides.size() < maximum_reported_component_overrides
                                            ? component_overrides.size()
                                            : maximum_reported_component_overrides;
            for (std::size_t index = 0; index < reported_count; ++index) {
                if (!component_levels_summary.empty())
                    component_levels_summary.push_back(',');
                component_levels_summary.append(component_overrides[index].first);
                component_levels_summary.push_back('=');
                component_levels_summary.append(severity_name(component_overrides[index].second));
            }
            log(Severity::info, "telemetry", "Structured logging configuration initialized",
                std::array{
                    Field{"recode.telemetry.global_level_source", std::string(global_level_source)},
                    Field{"recode.telemetry.component_levels_source", std::string(component_levels_source)},
                    Field{"recode.build.revision", std::string{RECODE_BUILD_REVISION}},
                    Field{"recode.build.configuration", std::string{RECODE_BUILD_CONFIGURATION}},
                    Field{"service.version", service_version},
                    Field{"recode.telemetry.global_minimum_severity", std::string(severity_name(current.global_level))},
                    Field{"recode.telemetry.component_override_count",
                          static_cast<std::int64_t>(component_overrides.size())},
                    Field{"recode.telemetry.component_levels", std::move(component_levels_summary)},
                    Field{"recode.telemetry.component_override_summary_truncated",
                          component_overrides.size() > reported_count},
                    Field{"recode.telemetry.global_level_valid", global_level_valid},
                    Field{"recode.telemetry.config.malformed_component_count",
                          static_cast<std::int64_t>(component_parse.malformed_count)},
                    Field{"recode.telemetry.config.invalid_component_severity_count",
                          static_cast<std::int64_t>(component_parse.invalid_severity_count)},
                    Field{"recode.telemetry.config.unknown_component_count",
                          static_cast<std::int64_t>(component_parse.unknown_component_count)},
                    Field{"recode.telemetry.exporter.initialization_state",
                          std::string{"providers_created_connection_unverified"}}});
        });
    } catch (const std::exception& error) {
        std::cerr << "ReCode telemetry initialization failed; analysis will continue: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "ReCode telemetry initialization failed; analysis will continue.\n";
    }
}

/// Flushes telemetry providers and releases their runtime resources.
void shutdown() noexcept {
    auto& current = state();
    try {
        const auto flush_and_shutdown = [](std::string_view provider_name, auto& provider) {
            const auto flush_started = std::chrono::steady_clock::now();
            const bool flushed = provider->ForceFlush(std::chrono::seconds(5));
            const auto flush_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                                            std::chrono::steady_clock::now() - flush_started)
                                            .count();
            std::cerr << "ReCode telemetry provider phase=force_flush provider=" << provider_name
                      << " result=" << (flushed ? "success" : "failed_or_timed_out")
                      << " duration_ms=" << flush_duration << ".\n";
            const auto shutdown_started = std::chrono::steady_clock::now();
            const bool shutdown_ok = provider->Shutdown(std::chrono::seconds(5));
            const auto shutdown_duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::steady_clock::now() - shutdown_started)
                                               .count();
            std::cerr << "ReCode telemetry provider phase=shutdown provider=" << provider_name
                      << " result=" << (shutdown_ok ? "success" : "failed_or_timed_out")
                      << " duration_ms=" << shutdown_duration << ".\n";
        };
        if (current.tracer_provider)
            flush_and_shutdown("traces", current.tracer_provider);
        if (current.logger_provider)
            flush_and_shutdown("logs", current.logger_provider);
        if (current.meter_provider)
            flush_and_shutdown("metrics", current.meter_provider);
        if (current.sdk_internal_log_handler && current.sdk_internal_log_handler->diagnostic_count() > 0U)
            std::cerr << "OpenTelemetry SDK warning/error total="
                      << current.sdk_internal_log_handler->diagnostic_count() << ".\n";
    } catch (...) {
        std::cerr << "ReCode telemetry shutdown failed; process shutdown will continue.\n";
    }
}

/// Generates a unique logical identity for one runtime operation.
core::OperationId make_operation_id() {
    static std::atomic_uint64_t sequence{};
    std::array<std::uint32_t, 4> words{};
    try {
        std::random_device random;
        for (auto& word : words)
            word = random();
    } catch (...) {
        const auto ticks = static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        const auto ordinal = sequence.fetch_add(1, std::memory_order_relaxed);
        words = {static_cast<std::uint32_t>(ticks), static_cast<std::uint32_t>(ticks >> 32U),
                 static_cast<std::uint32_t>(ordinal), static_cast<std::uint32_t>(ordinal >> 32U)};
    }
    std::ostringstream value;
    value << "op_" << std::hex << std::setfill('0');
    for (const auto word : words)
        value << std::setw(8) << word;
    return core::OperationId{value.str()};
}

/// Captures the active trace context and logical operation identity.
/// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
ContextSnapshot capture_context(core::OperationId operation_id) {
    if (operation_id.empty())
        operation_id = active_operation_id();
    auto context = std::make_shared<otel::context::Context>(otel::context::RuntimeContext::GetCurrent());
    return ContextSnapshot{std::move(context), std::move(operation_id)};
}

/// Extracts W3C trace context and logical operation identity from request metadata.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity used to correlate this work across runtime boundaries.
ContextSnapshot extract_context(std::string_view traceparent, std::string_view tracestate,
                                core::OperationId operation_id) {
    return extract_context_diagnostic(traceparent, tracestate, std::move(operation_id)).context;
}

/// Extracts trace metadata while retaining only a bounded disposition, never raw header content.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity associated with the extracted context.
ContextExtraction extract_context_diagnostic(std::string_view traceparent, std::string_view tracestate,
                                             core::OperationId operation_id) {
    const bool operation_id_missing = operation_id.empty();
    const bool operation_id_regenerated =
        operation_id_missing || operation_id.value().size() > 128U ||
        std::any_of(operation_id.value().begin(), operation_id.value().end(),
                    [](unsigned char value) { return value < 0x21U || value > 0x7eU; });
    const auto operation_id_source = !operation_id_regenerated ? OperationIdSource::caller
                                      : operation_id_missing  ? OperationIdSource::generated_missing
                                                              : OperationIdSource::generated_invalid;
    if (operation_id_regenerated)
        operation_id = make_operation_id();

    const bool traceparent_oversized = traceparent.size() > 256U;
    const bool tracestate_oversized = tracestate.size() > 512U;
    const auto accepted_traceparent = traceparent_oversized ? std::string_view{} : traceparent;
    // Preserve a valid parent even when vendor state is too large to trust or pass into the SDK.
    const auto accepted_tracestate = tracestate_oversized ? std::string_view{} : tracestate;
    if (traceparent.empty() && tracestate.empty())
        return {ContextSnapshot{{}, std::move(operation_id)}, TraceContextDisposition::absent,
                TraceparentDisposition::absent, TracestateDisposition::absent, operation_id_source,
                operation_id_regenerated};

    MapCarrier carrier(accepted_traceparent, accepted_tracestate);
    otel::trace::propagation::HttpTraceContext propagator;
    otel::context::Context empty;
    auto extracted = propagator.Extract(carrier, empty);
    auto context = std::make_shared<otel::context::Context>(std::move(extracted));
    ContextSnapshot snapshot{std::move(context), std::move(operation_id)};
    const bool parent_present = !traceparent.empty();
    const auto parent_disposition = traceparent_oversized ? TraceparentDisposition::oversized
                                     : !parent_present   ? TraceparentDisposition::absent
                                     : snapshot.valid()  ? TraceparentDisposition::accepted
                                                         : TraceparentDisposition::rejected;
    const auto state_disposition = tracestate_oversized ? TracestateDisposition::oversized
                                     : tracestate.empty() ? TracestateDisposition::absent
                                     : snapshot.valid()   ? TracestateDisposition::forwarded_to_sdk
                                                          : TracestateDisposition::ignored_without_parent;
    const auto disposition = snapshot.valid() ? TraceContextDisposition::extracted
                             : traceparent_oversized || tracestate_oversized
                                 ? TraceContextDisposition::oversized
                             : traceparent.empty() && tracestate.empty()
                                 ? TraceContextDisposition::absent
                                 : TraceContextDisposition::invalid;
    return {std::move(snapshot), disposition, parent_disposition, state_disposition, operation_id_source,
            operation_id_regenerated};
}

/// Returns the stable diagnostic spelling for a W3C trace-context disposition.
/// @param disposition Extraction result category returned for inbound trace metadata.
/// @return A bounded category suitable for a span attribute or structured field.
std::string_view trace_context_disposition_name(TraceContextDisposition disposition) noexcept {
    switch (disposition) {
        case TraceContextDisposition::absent:
            return "absent";
        case TraceContextDisposition::extracted:
            return "extracted";
        case TraceContextDisposition::invalid:
            return "invalid";
        case TraceContextDisposition::oversized:
            return "oversized";
    }
    return "invalid";
}

/// Returns the stable diagnostic spelling for traceparent validation.
/// @param disposition Validation outcome for the traceparent header.
std::string_view traceparent_disposition_name(TraceparentDisposition disposition) noexcept {
    switch (disposition) {
        case TraceparentDisposition::absent:
            return "absent";
        case TraceparentDisposition::accepted:
            return "accepted";
        case TraceparentDisposition::rejected:
            return "rejected";
        case TraceparentDisposition::oversized:
            return "oversized";
    }
    return "rejected";
}

/// Returns the stable diagnostic spelling for tracestate handling.
/// @param disposition Handling outcome for the tracestate header.
std::string_view tracestate_disposition_name(TracestateDisposition disposition) noexcept {
    switch (disposition) {
        case TracestateDisposition::absent:
            return "absent";
        case TracestateDisposition::forwarded_to_sdk:
            return "forwarded_to_sdk";
        case TracestateDisposition::ignored_without_parent:
            return "ignored_without_parent";
        case TracestateDisposition::oversized:
            return "oversized";
    }
    return "ignored_without_parent";
}

/// Returns the stable diagnostic spelling for operation ID provenance.
/// @param source Validation and provenance outcome for the logical operation ID.
std::string_view operation_id_source_name(OperationIdSource source) noexcept {
    switch (source) {
        case OperationIdSource::caller:
            return "caller";
        case OperationIdSource::generated_missing:
            return "generated_missing";
        case OperationIdSource::generated_invalid:
            return "generated_invalid";
    }
    return "generated_invalid";
}

/// Returns the logical operation identity active on this thread.
core::OperationId current_operation_id() {
    return active_operation_id();
}

/// Emits a structured log record when its severity is enabled.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
/// @param message Message text to include in the diagnostic or log record.
/// @param fields Structured fields to serialize or attach to the record.
void log(Severity severity, std::string_view component, std::string_view message,
         std::span<const Field> fields) noexcept {
    auto& current = state();
    if (!enabled(severity, component))
        return;
    try {
        auto record = current.logger->CreateLogRecord();
        if (!record)
            return;
        record->SetSeverity(to_otel_severity(severity));
        const auto safe_message = sanitize_text(message, 65536U);
        record->SetBody(otel::common::AttributeValue{otel_view(safe_message)});
        if (safe_message.size() < message.size()) {
            record->SetAttribute("recode.telemetry.body_truncated", otel::common::AttributeValue{true});
            record->SetAttribute("recode.telemetry.body_original_bytes",
                                 static_cast<std::int64_t>(message.size()));
        }
        record->SetTimestamp(std::chrono::system_clock::now());
        record->SetAttribute("service.name", otel::common::AttributeValue{otel_view(current.service_name)});
        record->SetAttribute("recode.component", otel::common::AttributeValue{otel_view(component)});
        const auto operation_id = active_operation_id();
        if (!operation_id.empty())
            record->SetAttribute("recode.operation_id", otel::common::AttributeValue{otel_view(operation_id.value())});
        auto active_span = otel::trace::Tracer::GetCurrentSpan();
        const auto span_context = active_span->GetContext();
        if (span_context.IsValid()) {
            record->SetTraceId(span_context.trace_id());
            record->SetSpanId(span_context.span_id());
            record->SetTraceFlags(span_context.trace_flags());
        }
        FieldWriteSummary write_summary;
        constexpr std::size_t maximum_log_fields = 128U;
        const auto inspected_count = fields.size() < maximum_log_fields ? fields.size() : maximum_log_fields;
        for (std::size_t index = 0; index < inspected_count; ++index) {
            const auto& field = fields[index];
            const auto current_summary = set_attribute(*record, field);
            write_summary.truncated = write_summary.truncated || current_summary.truncated;
            write_summary.truncated_value_count += current_summary.truncated_value_count;
            write_summary.truncated_original_bytes += current_summary.truncated_original_bytes;
            write_summary.oversized_identity_count += current_summary.oversized_identity_count;
            write_summary.oversized_identity_bytes += current_summary.oversized_identity_bytes;
            write_summary.redacted = write_summary.redacted || current_summary.redacted;
        }
        write_summary.omitted_count = fields.size() - inspected_count;
        if (write_summary.truncated) {
            record->SetAttribute("recode.telemetry.field_truncated", otel::common::AttributeValue{true});
            record->SetAttribute("recode.telemetry.field_truncated_count",
                                 static_cast<std::int64_t>(write_summary.truncated_value_count));
            record->SetAttribute("recode.telemetry.field_original_bytes",
                                 static_cast<std::int64_t>(write_summary.truncated_original_bytes));
        }
        if (write_summary.redacted)
            record->SetAttribute("recode.telemetry.field_redacted", otel::common::AttributeValue{true});
        if (write_summary.oversized_identity_count > 0U) {
            record->SetAttribute("recode.telemetry.identity_omitted_count",
                                 static_cast<std::int64_t>(write_summary.oversized_identity_count));
            record->SetAttribute("recode.telemetry.identity_original_bytes",
                                 static_cast<std::int64_t>(write_summary.oversized_identity_bytes));
        }
        if (write_summary.omitted_count > 0U) {
            record->SetAttribute("recode.telemetry.field_count_truncated", true);
            record->SetAttribute("recode.telemetry.field_omitted_count",
                                 static_cast<std::int64_t>(write_summary.omitted_count));
        }
        current.logger->EmitLogRecord(std::move(record));
    } catch (...) {
        std::cerr << "ReCode structured log export failed.\n";
    }
}

/// Emits a typed domain/infrastructure error record with its stage and recovery hint.
/// @param severity Severity appropriate for the operation result category.
/// @param component Telemetry component name used for filtering and attribution.
/// @param stage Bounded algorithm or storage stage that returned the diagnostic.
/// @param error Typed diagnostic returned by the failed operation.
void log_diagnostic(Severity severity, std::string_view component, std::string_view stage,
                    const core::Error& error) noexcept {
    log(severity, component, "Operation returned a diagnostic",
        std::array{Field{"recode.error.stage", std::string{stage}},
                   Field{"recode.error.code", std::string{core::diagnostic_code_name(error.code)}},
                   Field{"recode.error.message", error.message},
                   Field{"recode.error.remediation", error.remediation},
                   Field{"recode.error.retryability", std::string{"not_classified_by_diagnostic_contract"}}});
}

/// Applies the configured component/global filter without allocating an OTel record.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
bool enabled(Severity severity, std::string_view component) noexcept {
    try {
        const auto& current = state();
        return current.logger &&
               static_cast<std::uint8_t>(severity) >= static_cast<std::uint8_t>(minimum_severity(component));
    } catch (...) {
        return false;
    }
}

} // namespace recode::runtime::telemetry
