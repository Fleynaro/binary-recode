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

export module recode.observability.telemetry;

import recode.core.identifiers;
import recode.core.diagnostics;
export import recode.observability.telemetry.types;
import std;

export namespace recode::observability::telemetry {

/// Tracks required ERROR emission within one synchronous boundary to prevent duplicate propagation logs.
class RequiredErrorCaptureScope final {
public:
    /// Installs a zero-allocation error counter on the current thread.
    RequiredErrorCaptureScope();

    /// Restores the enclosing error counter without changing the observed total.
    ~RequiredErrorCaptureScope();

    /// Prevents one error capture from being shared across unrelated stack lifetimes.
    RequiredErrorCaptureScope(const RequiredErrorCaptureScope&) = delete;

    /// Prevents assignment from detaching a nested error capture.
    RequiredErrorCaptureScope& operator=(const RequiredErrorCaptureScope&) = delete;

    /// Reports whether a nested boundary already emitted a mandatory ERROR record.
    /// @return Whether any required error was observed before the owning boundary caught the failure.
    [[nodiscard]] bool observed() const noexcept;

    /// Counts a mandatory ERROR record before provider availability or severity filters are checked.
    void record() noexcept;

private:
    /// Enclosing counter restored when nested native operations leave.
    RequiredErrorCaptureScope* previous_{};
    /// Number of required ERROR paths encountered in this scope.
    std::uint64_t count_{};
    /// Whether this scope participates in duplicate-error suppression while telemetry is enabled.
    bool active_{};
};

/// Retains a mandatory structured log record observed during a synchronous diagnostics contract test.
struct CapturedDiagnosticLog final {
    /// Severity selected by the diagnostic call site.
    Severity severity{Severity::info};
    /// Bounded component owning the diagnostic.
    std::string component;
    /// Human-readable log body after the standard body-size limit is applied.
    std::string message;
    /// Structured diagnostic fields forwarded to the logging provider.
    std::vector<Field> fields;
};

/// Retains a typed diagnostic event observed during a synchronous telemetry contract test.
struct CapturedDiagnosticEvent final {
    /// Event name attached to the active span.
    std::string name;
    /// Typed fields attached to that event.
    std::vector<Field> fields;
};

/// Retains one finished span for deterministic instrumentation contract tests.
struct CapturedSpanRecord final {
    /// Name of the completed span.
    std::string name;
    /// Logical request or background-operation identity active when the span started.
    std::string operation_id;
    /// Bounded result category set by the caller or inferred during unwinding.
    std::string outcome;
    /// Monotonic wall-clock duration in milliseconds.
    double duration_ms{};
    /// RPC, decompiler, function, result, and error attributes retained under a fixed per-span cap.
    std::vector<Field> attributes;
};

/// Captures bounded span records for deterministic tests on this thread and propagated queued work.
class SpanCaptureScope final {
public:
    /// Installs a new capture and restores the enclosing capture when destroyed.
    /// @param name_filter Optional exact span name to capture; empty captures all spans up to the fixed limit.
    explicit SpanCaptureScope(std::string_view name_filter = {});

    /// Installs a capture that retains spans matching one of the exact names.
    /// @param name_filters Exact span names to capture; an empty set captures all spans up to the fixed limit.
    explicit SpanCaptureScope(std::initializer_list<std::string_view> name_filters);

    /// Installs a capture from a caller-owned bounded span of exact-name filters.
    /// @param included_span_names Exact names retained by this capture scope.
    explicit SpanCaptureScope(std::span<const std::string_view> included_span_names);

    /// Restores the previous capture without changing records already observed.
    ~SpanCaptureScope();

    /// Prevents one capture buffer from being shared across unrelated stack lifetimes.
    SpanCaptureScope(const SpanCaptureScope&) = delete;

    /// Prevents reassignment from detaching a live capture out of stack order.
    SpanCaptureScope& operator=(const SpanCaptureScope&) = delete;

    /// Returns completed spans retained before the global capture limit was reached.
    /// @return Ordered bounded span records captured before the owning operation completes.
    [[nodiscard]] const std::vector<CapturedSpanRecord>& spans() const noexcept;

    /// Copies completed spans under the capture lock for assertions after asynchronous work has completed.
    /// @return An ordered snapshot of the bounded span records currently retained.
    [[nodiscard]] std::vector<CapturedSpanRecord> snapshot_spans() const;

    /// Returns the number of span records omitted after reaching the global cap.
    /// @return Omitted record count, saturated at the size type limit.
    [[nodiscard]] std::size_t truncated_span_count() const noexcept;

    /// Retains one span and its already bounded decompiler-oriented attributes.
    /// @param name Stable instrumentation span name.
    /// @param operation_id Logical operation identity active when the span started.
    /// @param outcome Normalized span result category.
    /// @param duration_ms Wall-clock duration measured by the owning span state.
    /// @param attributes Bounded attributes recorded by the span.
    void capture_span(std::string_view name, std::string_view operation_id, std::string_view outcome, double duration_ms,
                      std::span<const Field> attributes) noexcept;

private:
    /// Enclosing capture buffer restored when this test scope leaves.
    std::shared_ptr<void> previous_state_;
    /// Shared bounded buffer retained by operation snapshots created inside this scope.
    std::shared_ptr<void> state_;
};

/// Enables per-statement SQLite spans only inside one diagnostic or test scope.
/// The process-wide query-span setting remains off by default; this scope keeps focused captures precise without
/// generating statement spans for the rest of a long-running test process.
class SqliteQuerySpanCaptureScope final {
public:
    /// Enables detailed SQLite statement spans for the current thread until this scope leaves.
    SqliteQuerySpanCaptureScope() noexcept;

    /// Restores the previous scoped behavior, including correctly nested captures.
    ~SqliteQuerySpanCaptureScope();

    /// Prevents one thread-local scope from being shared across unrelated lifetimes.
    SqliteQuerySpanCaptureScope(const SqliteQuerySpanCaptureScope&) = delete;

    /// Prevents reassignment from detaching a live scope out of stack order.
    SqliteQuerySpanCaptureScope& operator=(const SqliteQuerySpanCaptureScope&) = delete;

private:
    /// Whether construction incremented the current thread's scoped detail depth.
    bool active_{};
};

/// Captures mandatory logs and typed events on this thread and propagated queued work for deterministic tests.
class DiagnosticCaptureScope final {
public:
    /// Installs this capture until it leaves scope and attaches it to snapshots created in that scope.
    DiagnosticCaptureScope();

    /// Restores the previous capture without affecting other threads.
    ~DiagnosticCaptureScope();

    /// Prevents one capture buffer from being shared across unrelated stack lifetimes.
    DiagnosticCaptureScope(const DiagnosticCaptureScope&) = delete;

    /// Prevents assignment from detaching a capture scope out of stack order.
    DiagnosticCaptureScope& operator=(const DiagnosticCaptureScope&) = delete;

    /// Returns required logs observed before the caller joins operations using this capture.
    /// @return Ordered mandatory logs, including severity, body, and typed attributes.
    [[nodiscard]] const std::vector<CapturedDiagnosticLog>& logs() const noexcept;

    /// Returns typed events observed before the caller joins operations using this capture.
    /// @return Ordered span events with their event names and typed attributes.
    [[nodiscard]] const std::vector<CapturedDiagnosticEvent>& span_events() const noexcept;

    /// Returns the number of mandatory logs omitted after the bounded test capture filled.
    [[nodiscard]] std::size_t truncated_log_count() const noexcept;

    /// Returns the number of typed events omitted after the bounded test capture filled.
    [[nodiscard]] std::size_t truncated_span_event_count() const noexcept;

    /// Retains one mandatory diagnostic log for the active contract-test scope.
    /// @param severity Severity assigned by the required diagnostic path.
    /// @param component Owning component name.
    /// @param message Human-readable body emitted by the diagnostic path.
    /// @param fields Structured fields emitted with the body.
    void capture_log(Severity severity, std::string_view component, std::string_view message,
                     std::span<const Field> fields);

    /// Retains a typed event for the active contract-test scope.
    /// @param name Event name emitted on a real active span.
    /// @param fields Structured event attributes.
    void capture_span_event(std::string_view name, std::span<const Field> fields);

private:
    /// Enclosing capture buffer restored when this test scope leaves.
    std::shared_ptr<void> previous_state_;
    /// Shared capture buffer retained by operation snapshots created in this scope.
    std::shared_ptr<void> state_;
};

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

    /// Serializes the captured active span as a W3C traceparent for durable asynchronous work.
    /// @return Valid W3C traceparent text, or an empty string when no valid span context is available.
    [[nodiscard]] std::string traceparent() const;

private:
    /// Captures the active trace context and logical operation identity.
    friend ContextSnapshot
        capture_context(core::OperationId /* Logical operation identity to propagate with the trace context. */);
    /// Creates an explicit empty OTel context so a delayed operation can begin a new trace root.
    friend ContextSnapshot
        create_root_context(core::OperationId /* Logical operation identity assigned to the new trace root. */);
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
    /// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
    ContextSnapshot(std::shared_ptr<void> context, core::OperationId operation_id);

    /// Context captured or propagated by this operation.
    std::shared_ptr<void> context_;
    /// Logical operation identity propagated across asynchronous execution boundaries.
    core::OperationId operation_id_;
    /// Test-only required-diagnostic buffer captured with the current operation, when enabled.
    std::shared_ptr<void> diagnostic_capture_context_;
    /// Test-only span buffer captured with the current operation, when enabled.
    std::shared_ptr<void> span_capture_context_;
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
    /// Prior logical operation ID retained inline when only operation correlation is active.
    core::OperationId disabled_previous_operation_id_;
    /// Whether this disabled-mode scope changed the thread-local operation ID.
    bool disabled_operation_id_changed_{};
};

/// Owns one active OpenTelemetry span and restores its parent context on destruction.
class Span final {
public:
    /// Starts a span under the current context or the supplied captured parent.
    /// @param name Span name; the view needs to remain valid only until construction returns.
    /// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
    /// @param kind Telemetry span kind assigned when the span is created.
    /// @param component Component name; the view needs to remain valid only until construction returns.
    /// @param parent Captured parent telemetry context for the new span.
    /// @param enabled False creates a no-op span without initializing or touching the OTel provider.
    explicit Span(std::string_view name, const core::OperationId& operation_id = {}, SpanKind kind = SpanKind::internal,
                  std::string_view component = {}, const ContextSnapshot* parent = nullptr, bool enabled = true);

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

    /// Ends the span at an explicit stage boundary and restores its prior trace and operation identity.
    /// @return Nothing; repeated calls are safe and leave an already-ended span inactive.
    void end() noexcept;

    /// Returns the trace ID associated with this span, or an empty string when invalid.
    [[nodiscard]] std::string trace_id() const;

private:
    /// Opaque span lifecycle state and active context token held for the span lifetime.
    std::shared_ptr<void> state_;
    /// Prior logical operation ID retained inline when telemetry spans are disabled.
    core::OperationId disabled_previous_operation_id_;
    /// Whether this disabled-mode span changed the thread-local operation ID.
    bool disabled_operation_id_changed_{};
};

/// Initializes providers unless the process or local dotenv file disables backend telemetry.
/// @param default_service_name Service name used when no telemetry override is configured.
/// @param environment_file Preferred `.env` path beside the backend executable; an empty path uses the current
/// working directory. Explicit process environment variables take precedence over this file. A truthy
/// `RECODE_DISABLE_TELEMETRY` value leaves all providers uninitialized.
void initialize(std::string_view default_service_name, const std::filesystem::path& environment_file = {}) noexcept;

/// Reports whether detailed spans are enabled for individual SQLite statements.
/// @return True when RECODE_SQLITE_QUERY_SPANS or a scoped diagnostic capture is enabled; operation-level storage
/// spans remain available otherwise.
[[nodiscard]] bool sqlite_query_spans_enabled() noexcept;

/// Flushes and shuts down configured exporters before process exit.
void shutdown() noexcept;

/// Returns the configured minimum restart-amplification ratio for mandatory decompiler WARN records.
/// @return A finite threshold from 1.0 through 1000.0, or zero when threshold warnings are disabled.
[[nodiscard]] double decompiler_restart_amplification_threshold() noexcept;

/// Creates a fresh opaque operation ID suitable for correlation across processes.
[[nodiscard]] core::OperationId make_operation_id();

/// Captures the current OpenTelemetry context and logical operation identity by value.
/// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
[[nodiscard]] ContextSnapshot capture_context(core::OperationId operation_id = {});

/// Creates a valid empty OTel context that explicitly prevents a child span from inheriting the caller's trace.
/// @param operation_id Logical operation identity assigned to the independent root operation.
/// @return A context snapshot whose OTel context is empty but whose operation identity is retained.
[[nodiscard]] ContextSnapshot create_root_context(core::OperationId operation_id);

/// Extracts a validated W3C trace context and operation ID from RPC metadata.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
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

/// Returns a borrowed reference to the operation ID currently active on this thread.
/// @return Thread-local value that remains valid until its enclosing telemetry operation changes or restores it.
[[nodiscard]] const core::OperationId& current_operation_id() noexcept;

/// Emits a structured OTel log record with current operation and span correlation.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
/// @param message Message text to include in the diagnostic or log record.
/// @param fields Structured fields to serialize or attach to the record.
void log(Severity severity, std::string_view component, std::string_view message,
         std::span<const Field> fields = {}) noexcept;

/// Emits a structured diagnostic even when ordinary component logging is filtered.
/// @param severity Severity assigned to a user-visible warning or terminal failure.
/// @param component Telemetry component name used for attribution.
/// @param message Exact readable diagnostic text that should remain discoverable.
/// @param fields Structured diagnostic identity and bounded contextual details.
void log_required(Severity severity, std::string_view component, std::string_view message,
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

/// Reports whether a high-volume detail span is enabled by TRACE logging or an exact test capture.
/// @param name Stable instrumentation span name.
/// @param component Component name used for TRACE-level overrides.
/// @return Whether the span should be created; ordinary detail spans stay off at INFO and above.
[[nodiscard]] bool detailed_span_enabled(std::string_view name, std::string_view component) noexcept;

} // namespace recode::observability::telemetry

namespace recode::observability::telemetry {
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

/// Converts one fixed-width OTel span ID into the lowercase W3C hexadecimal representation.
/// @param span_id Span identifier to format for a persisted traceparent field.
/// @return The 16-character lowercase hexadecimal span identifier.
[[nodiscard]] std::string format_span_id(const otel::trace::SpanId& span_id) {
    std::array<char, otel::trace::SpanId::kSize * 2> bytes{};
    span_id.ToLowerBase16(otel::nostd::span<char, otel::trace::SpanId::kSize * 2>{bytes.data(), bytes.size()});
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
        // Keep stderr strictly bounded under queue saturation; shutdown prints the complete count once.
        if (occurrence == 1U)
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

/// Holds only dotenv settings consumed by backend telemetry initialization.
struct DotEnvTelemetryConfiguration {
    /// Optional switch that prevents all backend telemetry providers from starting.
    std::optional<std::string> disable_telemetry;
    /// Optional global minimum severity parsed from the local dotenv file.
    std::optional<std::string> global_level;
    /// Optional per-component severity overrides parsed from the local dotenv file.
    std::optional<std::string> component_levels;
    /// Optional switch for high-volume per-statement SQLite client spans.
    std::optional<std::string> sqlite_query_spans;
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

/// Loads the backend telemetry switch and bounded logging keys without importing unrelated or secret settings.
/// @param preferred_file Executable-adjacent dotenv path, or empty to start from the current working directory.
/// @return The last values for RECODE_DISABLE_TELEMETRY, RECODE_LOG_LEVEL, and RECODE_LOG_LEVELS, if present.
[[nodiscard]] DotEnvTelemetryConfiguration
read_dotenv_telemetry_configuration(const std::filesystem::path& preferred_file) {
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

    DotEnvTelemetryConfiguration configuration;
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
                if (key == "RECODE_DISABLE_TELEMETRY" || key == "RECODE_LOG_LEVEL" || key == "RECODE_LOG_LEVELS" ||
                    key == "RECODE_SQLITE_QUERY_SPANS")
                    std::cerr << "ReCode telemetry ignored an oversized setting in .env.\n";
                continue;
            }

            // The executable-adjacent file wins when it defines a key; the working-directory file fills gaps only.
            if (key == "RECODE_DISABLE_TELEMETRY" &&
                (candidate_index == 0U || !configuration.disable_telemetry))
                configuration.disable_telemetry = std::string(value);
            else if (key == "RECODE_LOG_LEVEL" && (candidate_index == 0U || !configuration.global_level))
                configuration.global_level = std::string(value);
            else if (key == "RECODE_LOG_LEVELS" && (candidate_index == 0U || !configuration.component_levels))
                configuration.component_levels = std::string(value);
            else if (key == "RECODE_SQLITE_QUERY_SPANS" &&
                     (candidate_index == 0U || !configuration.sqlite_query_spans))
                configuration.sqlite_query_spans = std::string(value);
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

/// Owns providers, log filtering, and the shared backend instrumentation scope.
struct State {
    /// Guards one-time initialization of telemetry providers and log filtering.
    std::once_flag initialize_once;
    /// Marks that the dotenv and process settings needed by hot-path telemetry switches have been read.
    std::atomic_bool configuration_loaded{};
    /// Enables detailed per-statement SQLite spans for targeted diagnostics; off the normal hot path by default.
    std::atomic_bool sqlite_query_spans_enabled{};
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex;
    /// OpenTelemetry SDK provider that creates tracing resources and spans.
    std::shared_ptr<otel::sdk::trace::TracerProvider> tracer_provider;
    /// OpenTelemetry SDK provider that creates structured loggers.
    std::shared_ptr<otel::sdk::logs::LoggerProvider> logger_provider;
    /// OpenTelemetry SDK provider that exports low-cardinality backend measurements.
    std::shared_ptr<otel::sdk::metrics::MeterProvider> meter_provider;
    /// Retained handler that bounds SDK-level exporter failure reporting to stderr.
    std::shared_ptr<SdkInternalLogHandler> sdk_internal_log_handler;
    /// Tracer used to create spans for backend operations.
    otel::nostd::shared_ptr<otel::trace::Tracer> tracer;
    /// Logger used to emit structured backend records.
    otel::nostd::shared_ptr<otel::logs::Logger> logger;
    /// Meter used to construct stable operation counters and duration histograms.
    otel::nostd::shared_ptr<otel::metrics::Meter> meter;
    /// Counts completed backend spans by normalized bounded result category.
    otel::nostd::unique_ptr<otel::metrics::Counter<std::uint64_t>> operations_completed;
    /// Counts completed top-level native function runs by bounded result category.
    otel::nostd::unique_ptr<otel::metrics::Counter<std::uint64_t>> decompiler_functions_completed;
    /// Measures instrumented backend span duration in milliseconds.
    otel::nostd::unique_ptr<otel::metrics::Histogram<double>> operation_duration;
    /// Measures top-level native function duration in milliseconds.
    otel::nostd::unique_ptr<otel::metrics::Histogram<double>> decompiler_function_duration;
    /// Measures generated C source bytes by bounded native result category.
    otel::nostd::unique_ptr<otel::metrics::Histogram<std::uint64_t>> decompiler_output_bytes;
    /// Measures decompiler stage duration using only a bounded stage and result dimension.
    otel::nostd::unique_ptr<otel::metrics::Histogram<double>> decompiler_stage_duration;
    /// Measures decompiler duration normalized to one thousand decoded instructions.
    otel::nostd::unique_ptr<otel::metrics::Histogram<double>> decompiler_stage_duration_per_1k_instructions;
    /// Per-component minimum log-severity overrides.
    std::unordered_map<std::string, Severity> component_levels;
    /// Service identity attached to exported telemetry resources.
    std::string service_name;
    /// Minimum log severity used when no component-specific override exists.
    Severity global_level{Severity::info};
    /// Optional configured threshold for a WARN on a pathological decompiler stage.
    std::uint64_t slow_decompiler_stage_threshold_ms{};
    /// Optional configured threshold for a WARN on repeated decompiler action-group work.
    double restart_amplification_threshold{};
};

/// Is set once during startup so disabled instrumentation avoids provider lookup and per-span allocation.
std::atomic_bool backend_telemetry_disabled{};

/// Returns the one process-wide telemetry state shared by all instrumented services.
State& state() {
    static State instance;
    return instance;
}

/// Owns typed required diagnostics captured for one test operation across propagated worker contexts.
struct DiagnosticCaptureBuffer final {
    /// Caps test-only diagnostic retention so high-volume analysis cannot retain one record per fact.
    static constexpr std::size_t maximum_captured_records{4096U};
    /// Protects records when one logical operation emits from multiple worker threads.
    mutable std::mutex mutex;
    /// Required logs observed by the operation before its capture owner is read.
    std::vector<CapturedDiagnosticLog> logs;
    /// Typed diagnostic and flow events observed by the operation before its capture owner is read.
    std::vector<CapturedDiagnosticEvent> span_events;
    /// Required logs omitted after the capture bound was reached.
    std::size_t truncated_log_count{};
    /// Typed events omitted after the capture bound was reached.
    std::size_t truncated_span_event_count{};

    /// Retains one required structured log for deterministic cross-thread test assertions.
    /// @param severity Severity assigned by the mandatory logging call.
    /// @param component Owning backend component.
    /// @param message Human-readable log body before the standard capture limit.
    /// @param fields Typed attributes emitted with the log.
    void capture_log(Severity severity, std::string_view component, std::string_view message,
                     std::span<const Field> fields) {
        constexpr std::size_t message_limit = 65536U;
        const std::scoped_lock lock(mutex);
        if (logs.size() >= maximum_captured_records) {
            if (truncated_log_count != (std::numeric_limits<std::size_t>::max)())
                ++truncated_log_count;
            return;
        }
        logs.push_back(CapturedDiagnosticLog{severity, std::string{component},
                                             std::string{message.substr(0, message_limit)},
                                             std::vector<Field>{fields.begin(), fields.end()}});
    }

    /// Retains one typed diagnostic or flow event for the same operation.
    /// @param name Stable event name emitted by the owning span.
    /// @param fields Typed event attributes.
    void capture_span_event(std::string_view name, std::span<const Field> fields) {
        const std::scoped_lock lock(mutex);
        if (span_events.size() >= maximum_captured_records) {
            if (truncated_span_event_count != (std::numeric_limits<std::size_t>::max)())
                ++truncated_span_event_count;
            return;
        }
        span_events.push_back(CapturedDiagnosticEvent{std::string{name.substr(0, 128U)},
                                                      std::vector<Field>{fields.begin(), fields.end()}});
    }
};

/// Owns bounded span records captured for one test operation across propagated worker contexts.
struct SpanCaptureBuffer final {
    /// Exact span names retained by this scope; empty accepts every span.
    const std::vector<std::string> name_filters;
    /// Protects records when nested or parallel work completes spans concurrently.
    mutable std::mutex mutex;
    /// Completed spans retained before the fixed cap is reached.
    std::vector<CapturedSpanRecord> spans;
    /// Records omitted after reaching the global cap or after an allocation failure.
    std::size_t truncated_span_count{};

    /// Checks the immutable exact-name filter without taking the record mutex.
    /// @param name Stable instrumentation span name.
    /// @return Whether this capture scope retains the supplied span.
    [[nodiscard]] bool captures(std::string_view name) const noexcept {
        return name_filters.empty() || std::ranges::any_of(name_filters, [name](const auto& filter) {
                   return name == filter;
               });
    }

    /// Initializes one optional exact-name filter before sharing the capture with propagated contexts.
    /// @param filter Exact span name to retain, or empty for the ordinary all-span capture.
    explicit SpanCaptureBuffer(std::string filter = {})
        : name_filters(filter.empty() ? std::vector<std::string>{}
                                      : std::vector<std::string>{std::move(filter)}) {}

    /// Initializes a bounded exact-name filter set before sharing the capture with propagated contexts.
    /// @param filters Exact span names to retain; an empty set accepts every span.
    explicit SpanCaptureBuffer(std::initializer_list<std::string_view> filters)
        : name_filters([&filters] {
              std::vector<std::string> selected;
              selected.reserve(filters.size());
              for (const auto filter : filters)
                  if (!filter.empty() && std::ranges::find(selected, filter) == selected.end())
                      selected.emplace_back(filter);
              return selected;
          }()) {}

    /// Copies an exact-name filter span before sharing this buffer with propagated operations.
    /// @param filters Span of names selected by the owner.
    explicit SpanCaptureBuffer(std::span<const std::string_view> filters)
        : name_filters([filters] {
              std::vector<std::string> selected;
              selected.reserve(filters.size());
              for (const auto filter : filters)
                  if (!filter.empty() && std::ranges::find(selected, filter) == selected.end())
                      selected.emplace_back(filter);
              return selected;
          }()) {}

    /// Appends one completed span while enforcing the test-only capture cap.
    /// @param name Stable instrumentation span name.
    /// @param operation_id Logical operation identity active when the span started.
    /// @param outcome Normalized result category assigned by the owning span.
    /// @param duration_ms Wall-clock duration measured by the owning span.
    /// @param attributes Bounded attributes retained for deterministic assertions.
    void capture_span(std::string_view name, std::string_view operation_id, std::string_view outcome, double duration_ms,
                      std::span<const Field> attributes) noexcept {
        if (!name_filters.empty() &&
            std::ranges::none_of(name_filters, [name](const auto& filter) { return name == filter; }))
            return;
        constexpr std::size_t maximum_captured_spans = 4096U;
        const std::scoped_lock lock(mutex);
        if (spans.size() >= maximum_captured_spans) {
            if (truncated_span_count != (std::numeric_limits<std::size_t>::max)())
                ++truncated_span_count;
            return;
        }
        try {
            spans.push_back(CapturedSpanRecord{std::string{name.substr(0, 128U)}, std::string{operation_id},
                                               std::string{outcome.substr(0, 64U)}, duration_ms,
                                               std::vector<Field>{attributes.begin(), attributes.end()}});
        } catch (...) {
            if (truncated_span_count != (std::numeric_limits<std::size_t>::max)())
                ++truncated_span_count;
        }
    }
};

/// Active required-diagnostic capture buffer propagated only through explicit telemetry snapshots.
thread_local std::shared_ptr<void> active_diagnostic_capture_state;
/// Active span capture buffer propagated only through explicit telemetry snapshots.
thread_local std::shared_ptr<void> active_span_capture_state;
/// Scoped opt-in for detailed SQLite statement spans, used only around focused diagnostics and tests.
thread_local std::size_t scoped_sqlite_query_span_depth{};
/// Bounded processor family inherited by nested decompiler spans on the current worker.
thread_local std::string active_decompiler_processor_family{"unknown"};
/// Bounded input-size bucket inherited by nested decompiler spans on the current worker.
thread_local std::string active_decompiler_input_size_bucket{"unknown"};
/// Active error counter lets an outer catch avoid repeating an ERROR already emitted by an inner boundary.
thread_local RequiredErrorCaptureScope* active_required_error_capture_scope = nullptr;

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

/// Maps developer-owned span names to a bounded metric dimension.
/// @param name Span name selected by an instrumentation call site.
/// @return The stable stage key or `other` when the name is not in the decompiler stage schema.
[[nodiscard]] std::string_view decompiler_metric_stage(std::string_view name) noexcept {
    constexpr std::array known_stages{
        std::string_view{"decompiler.native"},
        std::string_view{"decompiler.request"},
        std::string_view{"decompiler.queue"},
        std::string_view{"decompiler.queue_wait"},
        std::string_view{"decompiler.completion"},
        std::string_view{"decompiler.cancellation"},
        std::string_view{"decompiler.decode_body"},
        std::string_view{"decompiler.decode_bodies"},
        std::string_view{"decompiler.provider.contract"},
        std::string_view{"decompiler.provider.types.snapshot"},
        std::string_view{"decompiler.prototype.install"},
        std::string_view{"decompiler.prototype.assumptions.capture"},
        std::string_view{"decompiler.override.apply"},
        std::string_view{"decompiler.metadata.install"},
        std::string_view{"decompiler.variable_mapping"},
        std::string_view{"decompiler.call_specs.summarize"},
        std::string_view{"decompiler.flow_recovery"},
        std::string_view{"decompiler.flow.recovery"},
        std::string_view{"decompiler.flow.raw_pcode"},
        std::string_view{"decompiler.flow.cfg"},
        std::string_view{"decompiler.control_flow.structure"},
        std::string_view{"decompiler.raw_pcode_snapshot"},
        std::string_view{"decompiler.signature_normalize"},
        std::string_view{"decompiler.native_action_pipeline"},
        std::string_view{"decompiler.graph_ast_provenance"},
        std::string_view{"decompiler.type_recovery.summary"},
        std::string_view{"decompiler.c_render"},
        std::string_view{"decompiler.markup_render"},
        std::string_view{"decompiler.raw_pcode.capture"},
        std::string_view{"decompiler.trace.snapshot"},
        std::string_view{"decompiler.signature.normalize"},
        std::string_view{"decompiler.architecture.prepare"},
        std::string_view{"decompiler.architecture.initialize"},
        std::string_view{"decompiler.result_materialize"},
        std::string_view{"decompiler.materialize.raw_instructions"},
        std::string_view{"decompiler.materialize.markup_nodes"},
        std::string_view{"decompiler.materialize.provenance"},
        std::string_view{"decompiler.materialize.high_cfg"},
        std::string_view{"decompiler.materialize.instruction_provenance"},
        std::string_view{"decompiler.jump_table_recovery"},
        std::string_view{"decompiler.jump_table.assisted_model"},
        std::string_view{"decompiler.jump_table.assisted_emulation"},
        std::string_view{"decompiler.jump_table.assisted_recovery"},
        std::string_view{"decompiler.switch_recovery"},
        std::string_view{"decompiler.heritage"},
        std::string_view{"decompiler.action_group"},
        std::string_view{"decompiler.action_pool"},
        std::string_view{"decompiler.action_pool.snapshot"},
        std::string_view{"decompiler.action_restart"},
        std::string_view{"decompiler.processing.initialize"},
        std::string_view{"decompiler.diagnostic"},
    };
    const auto found = std::find(known_stages.begin(), known_stages.end(), name);
    return found == known_stages.end() ? std::string_view{"other"} : *found;
}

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
    if (outcome == "ok" || outcome == "success" || outcome == "completed" || outcome == "complete" ||
        outcome == "complete_already" || outcome == "already_translated")
        return "ok";
    if (outcome == "complete_with_warnings" || outcome == "completed_with_warnings" || outcome == "partial")
        return "partial";
    if (outcome == "completed_with_telemetry_mismatch")
        return "telemetry_mismatch";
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
        std::string_view{"event_store"}, std::string_view{"function_id"},
        std::string_view{"pe_loader"},  std::string_view{"project"},     std::string_view{"rpc"},
        std::string_view{"rpc.http"},   std::string_view{"sleigh"},     std::string_view{"storage"},
        std::string_view{"telemetry"},  std::string_view{"worker_pool"}};
    const auto found = std::find(known_components.begin(), known_components.end(), component);
    return found == known_components.end() ? std::string_view{"other"} : *found;
}

/// Maps an architecture identifier to a stable, low-cardinality processor family.
/// @param architecture Architecture, processor, or language identifier supplied by the caller.
/// @return A fixed processor family value suitable for span and metric dimensions.
[[nodiscard]] std::string_view decompiler_processor_family(std::string_view architecture) noexcept {
    std::array<char, 256U> normalized{};
    const auto length = (std::min)(architecture.size(), normalized.size());
    for (std::size_t index = 0; index < length; ++index) {
        const char value = architecture[index];
        normalized[index] = value >= 'A' && value <= 'Z' ? static_cast<char>(value + ('a' - 'A')) : value;
    }
    const std::string_view value{normalized.data(), length};
    if (value.find("x86") != std::string_view::npos || value.find("i386") != std::string_view::npos ||
        value.find("i486") != std::string_view::npos || value.find("i586") != std::string_view::npos ||
        value.find("i686") != std::string_view::npos || value.find("amd64") != std::string_view::npos)
        return "x86";
    if (value.find("arm") != std::string_view::npos || value.find("aarch64") != std::string_view::npos)
        return "arm";
    if (value.find("mips") != std::string_view::npos)
        return "mips";
    if (value.find("powerpc") != std::string_view::npos || value.find("ppc") != std::string_view::npos)
        return "powerpc";
    if (value.find("riscv") != std::string_view::npos)
        return "riscv";
    if (value.find("sparc") != std::string_view::npos)
        return "sparc";
    if (value.find("m68k") != std::string_view::npos || value.find("68000") != std::string_view::npos)
        return "m68k";
    if (value.find("wasm") != std::string_view::npos || value.find("webassembly") != std::string_view::npos)
        return "wasm";
    return architecture.empty() ? "unknown" : "other";
}

/// Buckets an input count into a bounded size dimension shared by decompiler metrics.
/// @param count Instruction or body-byte count used as the available complexity proxy.
/// @return A stable bucket that does not expose exact function size as a metric label.
[[nodiscard]] std::string_view decompiler_input_size_bucket(std::int64_t count) noexcept {
    if (count <= 0)
        return "0";
    if (count <= 16)
        return "1-16";
    if (count <= 64)
        return "17-64";
    if (count <= 256)
        return "65-256";
    if (count <= 1024)
        return "257-1024";
    return "1025+";
}

/// Retains the OTel parent context token while a span is active.
struct SpanState {
    /// Span name retained only when a test capture is active.
    std::string name;
    /// Logical operation identity retained for request-scoped test capture.
    std::string operation_id;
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
    /// Stable decompiler stage key used by duration metrics.
    std::string decompiler_stage;
    /// Low-cardinality processor family attached to stage and function metrics.
    std::string processor_family{"unknown"};
    /// Low-cardinality complexity bucket attached to stage and function metrics.
    std::string input_size_bucket{"unknown"};
    /// Processor family that was active before this nested span started.
    std::string previous_processor_family{"unknown"};
    /// Input-size bucket that was active before this nested span started.
    std::string previous_input_size_bucket{"unknown"};
    /// Decoded instruction count used for per-function complexity normalization when available.
    std::int64_t instruction_count{};
    /// Generated C source size captured for top-level function output metrics.
    std::uint64_t output_bytes{};
    /// Readable function name captured for opt-in slow-stage diagnostics.
    std::string function_name;
    /// Exact address text captured for opt-in slow-stage diagnostics.
    std::string function_address;
    /// Exception nesting depth when this span started, used to report an escaping exception outcome.
    int uncaught_exceptions_on_create{std::uncaught_exceptions()};
    /// Normalized operation result, updated by result() and fail().
    std::string outcome{"unset"};
    /// Sticky error state that prevents later result annotations from erasing a failure.
    bool failed{};
    /// Attributes retained only for an active in-memory span capture.
    std::vector<Field> captured_attributes;
    /// Whether this span started while a test capture was active.
    bool capture_enabled{};

    /// Restores parent context before ending the span and restoring the operation identity.
    ~SpanState() {
        const bool exception_escaped = std::uncaught_exceptions() > uncaught_exceptions_on_create;
        if (exception_escaped && !failed && span) {
            failed = true;
            outcome = "error";
            span->SetAttribute("recode.result", otel::common::AttributeValue{otel_view("error")});
            span->SetAttribute("recode.error.uncaught_exception", otel::common::AttributeValue{true});
            span->SetStatus(otel::trace::StatusCode::kError, otel_view("exception escaped instrumentation scope"));
        }
        const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started_at);
        auto& telemetry_state = state();
        if (component == "decompiler" && !decompiler_stage.empty() && span &&
            telemetry_state.slow_decompiler_stage_threshold_ms > 0U &&
            elapsed.count() >= static_cast<double>(telemetry_state.slow_decompiler_stage_threshold_ms) &&
            decompiler_stage != "decompiler.diagnostic") {
            span->SetAttribute("recode.decompiler.stage.slow", true);
            span->SetAttribute("recode.decompiler.stage.slow_threshold_ms",
                               static_cast<std::int64_t>(telemetry_state.slow_decompiler_stage_threshold_ms));
            const std::array fields{
                Field{"recode.diagnostic.code", std::string{"decompiler.slow_stage"}},
                Field{"recode.diagnostic.scope", std::string{"performance"}},
                Field{"recode.diagnostic.origin", decompiler_stage},
                Field{"recode.diagnostic.severity", std::string{"WARN"}},
                Field{"recode.decompiler.stage", decompiler_stage},
                Field{"recode.decompiler.stage.duration_ms", elapsed.count()},
                Field{"recode.decompiler.stage.threshold_ms",
                      static_cast<std::int64_t>(telemetry_state.slow_decompiler_stage_threshold_ms)},
                Field{"recode.function.name", function_name},
                Field{"recode.function.address", function_address},
                Field{"recode.decompiler.instruction_count", instruction_count},
            };
            log_required(Severity::warning, "decompiler", "Decompiler stage exceeded the configured duration threshold",
                         fields);
        }
        if (capture_enabled && active_span_capture_state != nullptr)
            static_cast<SpanCaptureBuffer*>(active_span_capture_state.get())
                ->capture_span(name, operation_id, outcome, elapsed.count(), captured_attributes);
        scope.reset();
        const otel::context::Context metric_context;
        const std::array dimensions{
            std::pair<otel::nostd::string_view, otel::common::AttributeValue>{"recode.component",
                                                                              otel::common::AttributeValue{otel_view(component)}},
            std::pair<otel::nostd::string_view, otel::common::AttributeValue>{"recode.result",
                                                                              otel::common::AttributeValue{otel_view(outcome)}}};
        if (telemetry_state.operations_completed && telemetry_state.operation_duration) {
            telemetry_state.operations_completed->Add(1, dimensions, metric_context);
            telemetry_state.operation_duration->Record(elapsed.count(), dimensions, metric_context);
            if (component == "decompiler" && !decompiler_stage.empty()) {
                const std::array stage_dimensions{
                    std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                        "recode.decompiler.stage", otel::common::AttributeValue{otel_view(decompiler_stage)}},
                    std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                        "recode.result", otel::common::AttributeValue{otel_view(outcome)}},
                    std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                        "recode.decompiler.processor_family",
                        otel::common::AttributeValue{otel_view(processor_family)}},
                    std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                        "recode.decompiler.input_size_bucket",
                        otel::common::AttributeValue{otel_view(input_size_bucket)}}};
                if (telemetry_state.decompiler_stage_duration)
                    telemetry_state.decompiler_stage_duration->Record(elapsed.count(), stage_dimensions, metric_context);
                if (instruction_count > 0 && telemetry_state.decompiler_stage_duration_per_1k_instructions) {
                    const double normalized = elapsed.count() * 1000.0 / static_cast<double>(instruction_count);
                    telemetry_state.decompiler_stage_duration_per_1k_instructions->Record(
                        normalized, stage_dimensions, metric_context);
                }
            }
        }
        if (component == "decompiler" && decompiler_stage == "decompiler.native") {
            const std::array function_dimensions{
                std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                    "recode.result", otel::common::AttributeValue{otel_view(outcome)}},
                std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                    "recode.decompiler.processor_family", otel::common::AttributeValue{otel_view(processor_family)}},
                std::pair<otel::nostd::string_view, otel::common::AttributeValue>{
                    "recode.decompiler.input_size_bucket", otel::common::AttributeValue{otel_view(input_size_bucket)}}};
            if (telemetry_state.decompiler_functions_completed)
                telemetry_state.decompiler_functions_completed->Add(1, function_dimensions, metric_context);
            if (telemetry_state.decompiler_function_duration)
                telemetry_state.decompiler_function_duration->Record(elapsed.count(), function_dimensions, metric_context);
            if (output_bytes > 0U && telemetry_state.decompiler_output_bytes)
                telemetry_state.decompiler_output_bytes->Record(output_bytes, function_dimensions, metric_context);
        }
        if (span)
            span->End();
        // OpenTelemetry Token detaches itself on destruction; an explicit Detach here can pop an equal parent frame.
        parent_token.reset();
        if (operation_id_changed)
            active_operation_id() = std::move(previous_operation_id);
        active_decompiler_processor_family = std::move(previous_processor_family);
        active_decompiler_input_size_bucket = std::move(previous_input_size_bucket);
    }
};

/// Retains only bounded RPC and analysis diagnostics while an in-memory span test is active.
/// @param span Span state that owns the record until its destructor captures it.
/// @param field Attribute to retain for the test assertion.
void retain_captured_span_attribute(SpanState& span, Field field) noexcept {
    if (!span.capture_enabled || active_span_capture_state == nullptr)
        return;
    if (!(field.key.starts_with("recode.rpc.") || field.key.starts_with("recode.search.") ||
          field.key.starts_with("recode.source.") ||
           field.key.starts_with("recode.dependency_index.") ||
          field.key.starts_with("recode.storage.") ||
          field.key.starts_with("recode.event_store.") ||
          field.key.starts_with("recode.listing.") || field.key.starts_with("recode.projection.") ||
          field.key.starts_with("recode.migration.") || field.key.starts_with("recode.project.migration.") ||
          field.key.starts_with("recode.decompiler.") ||
          field.key.starts_with("recode.program_analysis.") ||
          field.key.starts_with("recode.global_dfg.") || field.key.starts_with("class_recovery.") ||
          field.key.starts_with("recode.function.") ||
          field.key.starts_with("recode.result") || field.key.starts_with("recode.error.")))
        return;
    try {
        if (auto* value = std::get_if<std::string>(&field.value))
            *value = sanitize_text(*value, 512U);
        const auto existing = std::ranges::find(span.captured_attributes, field.key, &Field::key);
        if (existing != span.captured_attributes.end()) {
            // Captured test records should match OTel's last-write-wins attribute behavior.
            *existing = std::move(field);
            return;
        }
        // Preserve the completion category even when setup contributes more diagnostics than the in-memory test
        // capture can retain; production span attributes use the SDK's independent limits.
        // Preserve complete bounded PSM summary spans; this remains a test-only capture ceiling and does not
        // change the SDK's production export limits.
        constexpr std::size_t maximum_captured_span_attributes = 256U;
        constexpr std::size_t reserved_result_attribute_count = 1U;
        const bool is_result_attribute = field.key.starts_with("recode.result");
        const auto maximum_non_result_attributes =
            maximum_captured_span_attributes - reserved_result_attribute_count;
        if (span.captured_attributes.size() >= maximum_captured_span_attributes ||
            (!is_result_attribute && span.captured_attributes.size() >= maximum_non_result_attributes))
            return;
        span.captured_attributes.push_back(std::move(field));
    } catch (...) {
        // The test-only capture cannot change whether a production span is recorded or completed.
    }
}

/// Owns the attached OpenTelemetry context and operation ID restoration token.
struct ContextState {
    /// The token associated with this context state.
    otel::nostd::unique_ptr<otel::context::Token> token;
    /// Logical operation identity that was active before this scope.
    core::OperationId previous_operation_id;
    /// Diagnostic capture buffer that was active before this propagated worker scope.
    std::shared_ptr<void> previous_diagnostic_capture;
    /// Span capture buffer that was active before this propagated worker scope.
    std::shared_ptr<void> previous_span_capture;

    /// Restores the prior operation identity after the OTel context token is detached.
    ~ContextState() {
        // OpenTelemetry Token detaches itself on destruction; do not detach the same stack frame twice.
        token.reset();
        active_diagnostic_capture_state = std::move(previous_diagnostic_capture);
        active_span_capture_state = std::move(previous_span_capture);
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
    /// Number of accepted assignments for components outside the documented component catalogue.
    std::size_t unknown_component_count{};
};

/// Checks whether a component is part of the shared published severity catalogue.
/// @param component Component identifier supplied in a per-component log override.
/// @return True when the component is documented as a built-in override target.
[[nodiscard]] bool known_component(std::string_view component) noexcept {
    constexpr std::array<std::string_view, 17> components{
        "analysis", "analyzer", "bsim", "debugger", "decompiler", "event_bus", "event_store", "function_id",
        "pe_loader", "project", "rpc", "rpc.http", "sleigh", "storage", "telemetry",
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

/// Installs a zero-allocation error counter unless backend telemetry is disabled.
RequiredErrorCaptureScope::RequiredErrorCaptureScope() {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return;
    previous_ = active_required_error_capture_scope;
    active_ = true;
    active_required_error_capture_scope = this;
}

/// Restores the enclosing error counter without changing the observed total.
RequiredErrorCaptureScope::~RequiredErrorCaptureScope() {
    if (active_ && active_required_error_capture_scope == this)
        active_required_error_capture_scope = previous_;
}

/// Reports whether a nested boundary already emitted a mandatory ERROR record.
/// @return Whether any required error was observed before the owning boundary caught the failure.
bool RequiredErrorCaptureScope::observed() const noexcept {
    return active_ && count_ != 0U;
}

/// Counts a mandatory ERROR record before provider availability or severity filters are checked.
void RequiredErrorCaptureScope::record() noexcept {
    if (!active_)
        return;
    for (RequiredErrorCaptureScope* scope = this; scope != nullptr; scope = scope->previous_)
        ++scope->count_;
}

/// Installs a shared capture buffer that operation snapshots can carry to worker threads.
DiagnosticCaptureScope::DiagnosticCaptureScope() {
    previous_state_ = active_diagnostic_capture_state;
    state_ = std::make_shared<DiagnosticCaptureBuffer>();
    active_diagnostic_capture_state = state_;
}

/// Restores the previous buffer on this thread; queued snapshots retain their own shared lifetime.
DiagnosticCaptureScope::~DiagnosticCaptureScope() {
    if (active_diagnostic_capture_state == state_)
        active_diagnostic_capture_state = previous_state_;
}

/// Returns required diagnostic logs observed since this scope was installed.
/// @return Ordered mandatory logs, including severity, body, and typed attributes.
const std::vector<CapturedDiagnosticLog>& DiagnosticCaptureScope::logs() const noexcept {
    return static_cast<const DiagnosticCaptureBuffer*>(state_.get())->logs;
}

/// Returns typed diagnostic span events observed since this scope was installed.
/// @return Ordered span events with their event names and typed attributes.
const std::vector<CapturedDiagnosticEvent>& DiagnosticCaptureScope::span_events() const noexcept {
    return static_cast<const DiagnosticCaptureBuffer*>(state_.get())->span_events;
}

/// Returns the number of required logs omitted after the bounded test capture filled.
std::size_t DiagnosticCaptureScope::truncated_log_count() const noexcept {
    const auto& buffer = *static_cast<const DiagnosticCaptureBuffer*>(state_.get());
    const std::scoped_lock lock(buffer.mutex);
    return buffer.truncated_log_count;
}

/// Returns the number of typed span events omitted after the bounded test capture filled.
std::size_t DiagnosticCaptureScope::truncated_span_event_count() const noexcept {
    const auto& buffer = *static_cast<const DiagnosticCaptureBuffer*>(state_.get());
    const std::scoped_lock lock(buffer.mutex);
    return buffer.truncated_span_event_count;
}

/// Retains one mandatory diagnostic log for the active contract-test scope.
/// @param severity Severity assigned by the required diagnostic path.
/// @param component Owning component name.
/// @param message Human-readable body emitted by the diagnostic path.
/// @param fields Structured fields emitted with the body.
void DiagnosticCaptureScope::capture_log(Severity severity, std::string_view component, std::string_view message,
                                         std::span<const Field> fields) {
    static_cast<DiagnosticCaptureBuffer*>(state_.get())->capture_log(severity, component, message, fields);
}

/// Retains a typed event for the active contract-test scope.
/// @param name Event name emitted on a real active span.
/// @param fields Structured event attributes.
void DiagnosticCaptureScope::capture_span_event(std::string_view name, std::span<const Field> fields) {
    static_cast<DiagnosticCaptureBuffer*>(state_.get())->capture_span_event(name, fields);
}

/// Installs a shared span buffer that operation snapshots can carry to worker threads.
SpanCaptureScope::SpanCaptureScope(std::string_view name_filter) {
    previous_state_ = active_span_capture_state;
    state_ = std::make_shared<SpanCaptureBuffer>(std::string{name_filter.substr(0U, 128U)});
    active_span_capture_state = state_;
}

/// Installs an exact-name set so high-volume child spans cannot evict a later parent span from the test buffer.
SpanCaptureScope::SpanCaptureScope(std::initializer_list<std::string_view> name_filters) {
    previous_state_ = active_span_capture_state;
    state_ = std::make_shared<SpanCaptureBuffer>(name_filters);
    active_span_capture_state = state_;
}

/// Installs a bounded exact-name filter copied from a caller-owned span.
SpanCaptureScope::SpanCaptureScope(std::span<const std::string_view> included_span_names) {
    previous_state_ = active_span_capture_state;
    state_ = std::make_shared<SpanCaptureBuffer>(included_span_names);
    active_span_capture_state = state_;
}

SqliteQuerySpanCaptureScope::SqliteQuerySpanCaptureScope() noexcept {
    if (scoped_sqlite_query_span_depth != (std::numeric_limits<std::size_t>::max)()) {
        ++scoped_sqlite_query_span_depth;
        active_ = true;
    }
}

SqliteQuerySpanCaptureScope::~SqliteQuerySpanCaptureScope() {
    if (active_ && scoped_sqlite_query_span_depth > 0U)
        --scoped_sqlite_query_span_depth;
}

/// Restores the enclosing buffer while queued snapshots retain a safe shared lifetime.
SpanCaptureScope::~SpanCaptureScope() {
    if (active_span_capture_state == state_)
        active_span_capture_state = previous_state_;
}

/// Returns completed spans retained before the global capture limit was reached.
/// @return Ordered bounded span records captured on the current thread.
const std::vector<CapturedSpanRecord>& SpanCaptureScope::spans() const noexcept {
    return static_cast<const SpanCaptureBuffer*>(state_.get())->spans;
}

/// Copies captured span records while preventing races with propagated worker completion.
std::vector<CapturedSpanRecord> SpanCaptureScope::snapshot_spans() const {
    const auto& buffer = *static_cast<const SpanCaptureBuffer*>(state_.get());
    const std::scoped_lock lock(buffer.mutex);
    return buffer.spans;
}

/// Returns the number of span records omitted after reaching the global cap.
/// @return Omitted record count, saturated at the size type limit.
std::size_t SpanCaptureScope::truncated_span_count() const noexcept {
    const auto& buffer = *static_cast<const SpanCaptureBuffer*>(state_.get());
    const std::scoped_lock lock(buffer.mutex);
    return buffer.truncated_span_count;
}

/// Retains one completed span under a fixed record limit.
/// @param name Stable instrumentation span name.
/// @param outcome Normalized span result category.
/// @param duration_ms Wall-clock duration measured by the owning span state.
/// @param attributes Bounded attributes recorded by the span.
void SpanCaptureScope::capture_span(std::string_view name, std::string_view operation_id,
                                    std::string_view outcome, double duration_ms,
                                    std::span<const Field> attributes) noexcept {
    static_cast<SpanCaptureBuffer*>(state_.get())->capture_span(name, operation_id, outcome, duration_ms, attributes);
}

ContextSnapshot::ContextSnapshot(std::shared_ptr<void> context, core::OperationId operation_id)
    : context_(std::move(context)), operation_id_(std::move(operation_id)),
      diagnostic_capture_context_(active_diagnostic_capture_state), span_capture_context_(active_span_capture_state) {}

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

/// Serializes the captured span context so SQLite-backed work can restore the exact parent after a delay or restart.
std::string ContextSnapshot::traceparent() const {
    if (!valid())
        return {};
    const auto span_context = otel::trace::GetSpan(*static_cast<const otel::context::Context*>(context_.get()))
                                 ->GetContext();
    if (!span_context.IsValid())
        return {};
    // The backend owns W3C extraction but does not install a process-global injection propagator. Serialize the
    // active SpanContext directly so durable tasks always retain a usable parent across queue delay and restart.
    return "00-" + format_trace_id(span_context.trace_id()) + "-" + format_span_id(span_context.span_id()) + "-" +
           (span_context.trace_flags().IsSampled() ? "01" : "00");
}

ContextScope::ContextScope(const ContextSnapshot& snapshot) {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed)) {
        if (snapshot.operation_id_ != active_operation_id()) {
            disabled_previous_operation_id_ = std::move(active_operation_id());
            active_operation_id() = snapshot.operation_id_;
            disabled_operation_id_changed_ = true;
        }
        return;
    }
    auto scope = std::make_shared<ContextState>();
    scope->previous_operation_id = active_operation_id();
    scope->previous_diagnostic_capture = active_diagnostic_capture_state;
    scope->previous_span_capture = active_span_capture_state;
    active_diagnostic_capture_state = snapshot.diagnostic_capture_context_;
    active_span_capture_state = snapshot.span_capture_context_;
    if (snapshot.context_) {
        const auto& context = *static_cast<const otel::context::Context*>(snapshot.context_.get());
        scope->token = otel::context::RuntimeContext::Attach(context);
    }
    active_operation_id() = snapshot.operation_id_;
    state_ = std::move(scope);
}

/// Releases resources owned by the traced operation.
ContextScope::~ContextScope() {
    state_.reset();
    if (disabled_operation_id_changed_)
        active_operation_id() = std::move(disabled_previous_operation_id_);
}

ContextScope::ContextScope(ContextScope&& other) noexcept
    : state_(std::move(other.state_)), disabled_previous_operation_id_(std::move(other.disabled_previous_operation_id_)),
      disabled_operation_id_changed_(std::exchange(other.disabled_operation_id_changed_, false)) {}

Span::Span(std::string_view name, const core::OperationId& operation_id, SpanKind kind, std::string_view component,
           const ContextSnapshot* parent, bool enabled) {
    const auto install_operation_id = [this, &operation_id] {
        if (!operation_id.empty() && operation_id != active_operation_id()) {
            disabled_previous_operation_id_ = std::move(active_operation_id());
            active_operation_id() = operation_id;
            disabled_operation_id_changed_ = true;
        }
    };
    if (!enabled)
        return;
    if (backend_telemetry_disabled.load(std::memory_order_relaxed)) {
        install_operation_id();
        return;
    }
    initialize("recode-backend");
    if (backend_telemetry_disabled.load(std::memory_order_relaxed)) {
        install_operation_id();
        return;
    }
    auto& current = state();
    if (!current.tracer)
        return;

    const auto& effective_id = operation_id.empty() ? active_operation_id() : operation_id;
    auto span_state = std::make_shared<SpanState>();
    span_state->capture_enabled = active_span_capture_state != nullptr;
    if (span_state->capture_enabled)
        span_state->name = name;
    span_state->operation_id = effective_id.value();
    span_state->component = std::string{metric_component(component)};
    if (component == "decompiler")
        span_state->decompiler_stage = std::string{decompiler_metric_stage(name)};
    span_state->processor_family = active_decompiler_processor_family;
    span_state->input_size_bucket = active_decompiler_input_size_bucket;
    span_state->previous_processor_family = active_decompiler_processor_family;
    span_state->previous_input_size_bucket = active_decompiler_input_size_bucket;
    span_state->previous_operation_id = active_operation_id();
    if (!effective_id.empty()) {
        span_state->operation_id_changed = effective_id != active_operation_id();
        if (span_state->operation_id_changed)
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
    if (component == "decompiler") {
        // These bounded values are copied to child spans and reused as metric dimensions.
        attribute("recode.decompiler.processor_family", active_decompiler_processor_family);
        attribute("recode.decompiler.input_size_bucket", active_decompiler_input_size_bucket);
    }
}

/// Releases resources owned by the traced operation.
Span::~Span() {
    end();
}

/// Ends a measured stage before its owning scope exits so later work cannot inflate its duration.
void Span::end() noexcept {
    state_.reset();
    if (disabled_operation_id_changed_) {
        active_operation_id() = std::move(disabled_previous_operation_id_);
        disabled_operation_id_changed_ = false;
    }
}

Span::Span(Span&& other) noexcept
    : state_(std::move(other.state_)), disabled_previous_operation_id_(std::move(other.disabled_previous_operation_id_)),
      disabled_operation_id_changed_(std::exchange(other.disabled_operation_id_changed_, false)) {}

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
        if (key == "recode.function.name")
            span_state.function_name = sanitize_text(value, 256U);
        else if (key == "recode.function.address_hex")
            span_state.function_address = sanitize_text(value, 128U);
        if (key == "recode.decompiler.architecture.language_id" ||
            key == "recode.decompiler.architecture.architecture_id" ||
            key == "recode.decompiler.architecture.name" || key == "recode.decompiler.architecture.family") {
            span_state.processor_family = std::string{decompiler_processor_family(value)};
            active_decompiler_processor_family = span_state.processor_family;
        } else if (key == "recode.decompiler.processor_family") {
            constexpr std::array known_families{std::string_view{"unknown"}, std::string_view{"x86"},
                                                std::string_view{"arm"},     std::string_view{"mips"},
                                                std::string_view{"powerpc"}, std::string_view{"riscv"},
                                                std::string_view{"sparc"},   std::string_view{"m68k"},
                                                std::string_view{"wasm"},    std::string_view{"other"}};
            span_state.processor_family =
                std::ranges::find(known_families, value) == known_families.end() ? "other" : std::string{value};
            active_decompiler_processor_family = span_state.processor_family;
        } else if (key == "recode.decompiler.input_size_bucket") {
            span_state.input_size_bucket = std::string{value.substr(0U, 16U)};
            active_decompiler_input_size_bucket = span_state.input_size_bucket;
        }
        const auto summary = set_attribute(*span_state.span, Field{std::string{key}, std::string{value}});
        if (span_state.capture_enabled && active_span_capture_state != nullptr)
            retain_captured_span_attribute(span_state, Field{std::string{key}, sanitize_text(value, 512U)});
        if (summary.truncated) {
            span_state.span->SetAttribute("recode.telemetry.field_truncated", true);
            span_state.span->SetAttribute("recode.telemetry.field_truncated_count",
                                          static_cast<std::int64_t>(summary.truncated_value_count));
            span_state.span->SetAttribute("recode.telemetry.field_original_bytes",
                                          static_cast<std::int64_t>(summary.truncated_original_bytes));
        }
        if (summary.redacted)
            span_state.span->SetAttribute("recode.telemetry.field_redacted", true);
        if (key == "recode.decompiler.architecture.language_id" ||
            key == "recode.decompiler.architecture.architecture_id" ||
            key == "recode.decompiler.architecture.name" || key == "recode.decompiler.architecture.family") {
            span_state.span->SetAttribute("recode.decompiler.processor_family",
                                          otel::common::AttributeValue{otel_view(span_state.processor_family)});
            if (span_state.capture_enabled && active_span_capture_state != nullptr)
                retain_captured_span_attribute(span_state,
                                               Field{"recode.decompiler.processor_family", span_state.processor_family});
        }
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
    auto& span_state = *static_cast<SpanState*>(state_.get());
    auto& span = *span_state.span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
    if (span_state.capture_enabled && active_span_capture_state != nullptr)
        retain_captured_span_attribute(span_state, Field{std::string{key}, value});
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Integer value to attach to the span attribute.
void Span::attribute(std::string_view key, std::int64_t value) noexcept {
    if (!state_)
        return;
    auto& span_state = *static_cast<SpanState*>(state_.get());
    const bool instruction_count_attribute =
        key == "recode.decompiler.instruction_count" || key == "recode.decompiler.raw_instruction_count" ||
        key == "recode.decompiler.visited_instruction_count" || key == "recode.decompiler.flow.instruction_count" ||
        key == "recode.decompiler.instruction_start_count" || key.ends_with(".input_instruction_count") ||
        key.ends_with(".decoded_instruction_count") || key.ends_with(".native_instruction_count") ||
        key.ends_with(".output_instruction_count");
    if (instruction_count_attribute)
        span_state.instruction_count = std::max<std::int64_t>(0, value);
    if (instruction_count_attribute || key == "recode.decompiler.body_byte_count") {
        const bool empty_start_inventory = key == "recode.decompiler.instruction_start_count" && value <= 0;
        const bool body_bytes_are_fallback = key == "recode.decompiler.body_byte_count" &&
                                             span_state.input_size_bucket == "unknown";
        if (instruction_count_attribute && !empty_start_inventory) {
            span_state.input_size_bucket = std::string{decompiler_input_size_bucket(std::max<std::int64_t>(0, value))};
        } else if (empty_start_inventory) {
            // A request with no instruction-start index is unknown until decoding or body-size metadata arrives.
            span_state.input_size_bucket = "unknown";
        } else if (body_bytes_are_fallback) {
            span_state.input_size_bucket =
                std::string{decompiler_input_size_bucket(std::max<std::int64_t>(0, value))};
        }
        active_decompiler_input_size_bucket = span_state.input_size_bucket;
        span_state.span->SetAttribute("recode.decompiler.input_size_bucket",
                                      otel::common::AttributeValue{otel_view(span_state.input_size_bucket)});
        if (span_state.capture_enabled && active_span_capture_state != nullptr)
            retain_captured_span_attribute(span_state,
                                           Field{"recode.decompiler.input_size_bucket", span_state.input_size_bucket});
    }
    if (key == "recode.decompiler.output_bytes")
        span_state.output_bytes = static_cast<std::uint64_t>(std::max<std::int64_t>(0, value));
    span_state.span->SetAttribute(otel_view(key), otel::common::AttributeValue{value});
    if (span_state.capture_enabled && active_span_capture_state != nullptr)
        retain_captured_span_attribute(span_state, Field{std::string{key}, value});
}

/// Sets one bounded attribute on the active telemetry span.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param value Floating-point value to attach to the span attribute.
void Span::attribute(std::string_view key, double value) noexcept {
    if (!state_)
        return;
    auto& span_state = *static_cast<SpanState*>(state_.get());
    auto& span = *span_state.span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
    if (span_state.capture_enabled && active_span_capture_state != nullptr)
        retain_captured_span_attribute(span_state, Field{std::string{key}, value});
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
        if (active_diagnostic_capture_state != nullptr &&
            (name.starts_with("decompiler.diagnostic") || name.starts_with("decompiler.flow."))) {
            try {
                static_cast<DiagnosticCaptureBuffer*>(active_diagnostic_capture_state.get())
                    ->capture_span_event(name, attributes);
            } catch (...) {
                // Optional in-memory test capture must not suppress a production span event.
            }
        }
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

/// Initializes providers unless the process or local dotenv file disables backend telemetry.
/// @param default_service_name Service name used when no telemetry override is configured.
/// @param environment_file Preferred dotenv file beside the backend executable; an empty path uses the current
/// working directory. Explicit process environment variables take precedence over this file.
void initialize(std::string_view default_service_name, const std::filesystem::path& environment_file) noexcept {
    auto& current = state();
    try {
        std::call_once(current.initialize_once, [&current, default_service_name, &environment_file] {
            const auto dotenv = read_dotenv_telemetry_configuration(environment_file);
            const char* process_disable_telemetry = std::getenv("RECODE_DISABLE_TELEMETRY");
            const char* process_sqlite_query_spans = std::getenv("RECODE_SQLITE_QUERY_SPANS");
            const auto sqlite_query_spans = process_sqlite_query_spans != nullptr
                                                ? std::string_view{process_sqlite_query_spans}
                                                : dotenv.sqlite_query_spans
                                                      ? std::string_view{*dotenv.sqlite_query_spans}
                                                      : std::string_view{};
            const auto equals_ascii_case_insensitive = [](std::string_view value, std::string_view expected) {
                return value.size() == expected.size() &&
                       std::equal(value.begin(), value.end(), expected.begin(), [](unsigned char left, unsigned char right) {
                           return std::tolower(left) == std::tolower(right);
                       });
            };
            current.sqlite_query_spans_enabled.store(
                sqlite_query_spans == "1" || equals_ascii_case_insensitive(sqlite_query_spans, "true") ||
                    equals_ascii_case_insensitive(sqlite_query_spans, "yes") ||
                    equals_ascii_case_insensitive(sqlite_query_spans, "on"),
                std::memory_order_relaxed);
            current.configuration_loaded.store(true, std::memory_order_release);
            const auto disable_telemetry = process_disable_telemetry != nullptr
                                               ? std::string_view{process_disable_telemetry}
                                               : dotenv.disable_telemetry
                                                     ? std::string_view{*dotenv.disable_telemetry}
                                                     : std::string_view{};
            if (disable_telemetry == "1" || equals_ascii_case_insensitive(disable_telemetry, "true") ||
                equals_ascii_case_insensitive(disable_telemetry, "yes") ||
                equals_ascii_case_insensitive(disable_telemetry, "on")) {
                // Avoid constructing providers or starting exporter threads when operators opt out at startup.
                backend_telemetry_disabled.store(true, std::memory_order_relaxed);
                return;
            }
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
            const std::string_view sqlite_query_spans_source = process_sqlite_query_spans != nullptr
                                                                   ? "process_environment"
                                                                   : dotenv.sqlite_query_spans ? "dotenv" : "default";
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
            otel::sdk::trace::BatchSpanProcessorOptions trace_options{};
            // Bulk decompilation emits many nested stage spans at once; the SDK drops ended spans when its queue
            // fills and reports that only through its internal diagnostic handler. Keep standard OTel overrides,
            // but provide bounded headroom and a faster drain for normal desktop runs when they are absent.
            if (std::getenv("OTEL_BSP_MAX_QUEUE_SIZE") == nullptr)
                trace_options.max_queue_size = 32768U;
            if (std::getenv("OTEL_BSP_SCHEDULE_DELAY") == nullptr)
                trace_options.schedule_delay_millis = std::chrono::milliseconds{1000};
            if (std::getenv("OTEL_BSP_MAX_EXPORT_BATCH_SIZE") == nullptr)
                trace_options.max_export_batch_size = std::max<std::size_t>(
                    1U, std::min<std::size_t>(1024U, trace_options.max_queue_size));
            auto trace_processor =
                std::make_unique<otel::sdk::trace::BatchSpanProcessor>(std::move(trace_exporter), trace_options);
            current.tracer_provider =
                std::make_shared<otel::sdk::trace::TracerProvider>(std::move(trace_processor), resource);
            const otel::nostd::shared_ptr<otel::trace::TracerProvider> trace_provider{
                std::static_pointer_cast<otel::trace::TracerProvider>(current.tracer_provider)};
            otel::trace::Provider::SetTracerProvider(trace_provider);
            // The instrumentation-scope version is intentionally empty because this facade has no independent
            // package version; publishing the product release here would assign the wrong ownership semantics.
            current.tracer = otel::trace::Provider::GetTracerProvider()->GetTracer("recode.backend", "");

            auto log_exporter = otel::exporter::otlp::OtlpHttpLogRecordExporterFactory::Create();
            auto log_processor = std::make_unique<otel::sdk::logs::BatchLogRecordProcessor>(std::move(log_exporter));
            current.logger_provider =
                std::make_shared<otel::sdk::logs::LoggerProvider>(std::move(log_processor), resource);
            const otel::nostd::shared_ptr<otel::logs::LoggerProvider> log_provider{
                std::static_pointer_cast<otel::logs::LoggerProvider>(current.logger_provider)};
            otel::logs::Provider::SetLoggerProvider(log_provider);
            current.logger = otel::logs::Provider::GetLoggerProvider()->GetLogger("recode.backend", "ReCode", "");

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
            current.meter = otel::metrics::Provider::GetMeterProvider()->GetMeter("recode.backend", "");
            current.operations_completed = current.meter->CreateUInt64Counter(
                "recode.runtime.operations.completed", "Completed backend spans by bounded component and outcome.",
                "{operation}");
            current.operation_duration = current.meter->CreateDoubleHistogram(
                "recode.runtime.operation.duration", "Duration of instrumented backend spans.", "ms");
            current.decompiler_stage_duration = current.meter->CreateDoubleHistogram(
                "recode.decompiler.stage.duration",
                "Duration of decompiler stages by bounded stage, result, processor family, and input size.", "ms");
            current.decompiler_stage_duration_per_1k_instructions = current.meter->CreateDoubleHistogram(
                "recode.decompiler.stage.duration_per_1k_instructions",
                "Decompiler stage duration normalized to one thousand decoded instructions by bounded dimensions.",
                "ms/1k_instructions");
            current.decompiler_functions_completed = current.meter->CreateUInt64Counter(
                "recode.decompiler.functions.completed",
                "Completed top-level native decompilations by bounded result, processor family, and input size.",
                "{function}");
            current.decompiler_function_duration = current.meter->CreateDoubleHistogram(
                "recode.decompiler.function.duration",
                "End-to-end native function decompilation duration by bounded result, processor family, and input size.",
                "ms");
            current.decompiler_output_bytes = current.meter->CreateUInt64Histogram(
                "recode.decompiler.output.bytes",
                "Generated C source bytes by bounded native result, processor family, and input size.", "By");
            if (const char* threshold = std::getenv("RECODE_DECOMPILER_SLOW_STAGE_MS"); threshold != nullptr &&
                *threshold != '\0') {
                std::uint64_t parsed_threshold{};
                const std::string_view threshold_text{threshold};
                const auto [end, error] = std::from_chars(threshold_text.data(),
                                                          threshold_text.data() + threshold_text.size(),
                                                          parsed_threshold);
                if (error == std::errc{} && end == threshold_text.data() + threshold_text.size() &&
                    parsed_threshold <= 600000U) {
                    current.slow_decompiler_stage_threshold_ms = parsed_threshold;
                } else {
                    log(Severity::warning, "telemetry", "Invalid decompiler slow-stage threshold was ignored",
                        std::array{Field{"recode.telemetry.config.field", std::string{"RECODE_DECOMPILER_SLOW_STAGE_MS"}},
                                   Field{"recode.telemetry.config.maximum_ms", std::int64_t{600000}}});
                }
            }
            if (const char* threshold = std::getenv("RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN");
                threshold != nullptr && *threshold != '\0') {
                double parsed_threshold{};
                const std::string_view threshold_text{threshold};
                const auto [end, error] = std::from_chars(threshold_text.data(),
                                                          threshold_text.data() + threshold_text.size(),
                                                          parsed_threshold, std::chars_format::general);
                if (error == std::errc{} && end == threshold_text.data() + threshold_text.size() &&
                    parsed_threshold >= 0.0 && parsed_threshold <= 1000.0) {
                    current.restart_amplification_threshold = parsed_threshold;
                } else {
                    log(Severity::warning, "telemetry", "Invalid decompiler restart-amplification threshold was ignored",
                        std::array{Field{"recode.telemetry.config.field",
                                         std::string{"RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN"}},
                                   Field{"recode.telemetry.config.minimum_ratio", 0.0},
                                   Field{"recode.telemetry.config.maximum_ratio", 1000.0}});
                }
            }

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
                    Field{"recode.telemetry.sqlite_query_spans_source", std::string(sqlite_query_spans_source)},
                    Field{"recode.telemetry.sqlite_query_spans_enabled",
                          current.sqlite_query_spans_enabled.load(std::memory_order_relaxed)},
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

/// Reports whether detailed per-statement SQLite spans are enabled after startup settings load.
/// @return The parsed switch, or false when backend telemetry is disabled.
bool sqlite_query_spans_enabled() noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return false;
    auto& current = state();
    if (!current.configuration_loaded.load(std::memory_order_acquire))
        initialize("recode-backend");
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return false;
    return current.sqlite_query_spans_enabled.load(std::memory_order_relaxed) ||
           scoped_sqlite_query_span_depth != 0U;
}

/// Flushes telemetry providers and releases their process-owned resources.
void shutdown() noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return;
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

/// Returns the bounded restart-amplification warning threshold loaded during telemetry initialization.
/// @return The configured ratio threshold, or zero when restart warnings are disabled.
double decompiler_restart_amplification_threshold() noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return 0.0;
    initialize("recode-backend");
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return 0.0;
    return state().restart_amplification_threshold;
}

/// Generates a unique logical identity for one traced backend operation.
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
/// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
ContextSnapshot capture_context(core::OperationId operation_id) {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed)) {
        if (operation_id.empty())
            operation_id = active_operation_id();
        return ContextSnapshot{{}, std::move(operation_id)};
    }
    if (operation_id.empty())
        operation_id = active_operation_id();
    auto context = std::make_shared<otel::context::Context>(otel::context::RuntimeContext::GetCurrent());
    return ContextSnapshot{std::move(context), std::move(operation_id)};
}

/// Creates an empty parent token so independent queued operations never inherit a bulk caller's trace.
ContextSnapshot create_root_context(core::OperationId operation_id) {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return ContextSnapshot{{}, std::move(operation_id)};
    auto context = std::make_shared<otel::context::Context>();
    return ContextSnapshot{std::move(context), std::move(operation_id)};
}

/// Extracts W3C trace context and logical operation identity from request metadata.
/// @param traceparent W3C traceparent header value received with the request.
/// @param tracestate W3C tracestate header value received with the request.
/// @param operation_id Logical operation identity used to correlate this work across asynchronous execution boundaries.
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

    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return {ContextSnapshot{{}, std::move(operation_id)}, TraceContextDisposition::absent,
                TraceparentDisposition::absent, TracestateDisposition::absent, operation_id_source,
                operation_id_regenerated};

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
const core::OperationId& current_operation_id() noexcept {
    return active_operation_id();
}

/// Emits a structured log record, optionally bypassing filters for required diagnostics.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
/// @param message Message text to include in the diagnostic or log record.
/// @param fields Structured fields to serialize or attach to the record.
/// @param required Whether this record is a mandatory user-visible diagnostic that bypasses severity filters.
static void emit_log(Severity severity, std::string_view component, std::string_view message,
                     std::span<const Field> fields, bool required) noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return;
    auto& current = state();
    if (!required && !enabled(severity, component))
        return;
    if (required && active_diagnostic_capture_state != nullptr) {
        try {
            static_cast<DiagnosticCaptureBuffer*>(active_diagnostic_capture_state.get())
                ->capture_log(severity, component, message, fields);
        } catch (...) {
            // A test capture must not interfere with the mandatory production diagnostic path.
        }
    }
    if (!current.logger)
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

/// Emits a structured log record when its severity is enabled.
/// @param severity Minimum log severity or severity assigned to this record.
/// @param component Telemetry component name used for filtering and attribution.
/// @param message Message text to include in the diagnostic or log record.
/// @param fields Structured fields to serialize or attach to the record.
void log(Severity severity, std::string_view component, std::string_view message,
         std::span<const Field> fields) noexcept {
    emit_log(severity, component, message, fields, false);
}

/// Emits a required user-visible diagnostic without applying configured severity filters.
/// @param severity Severity assigned to a user-visible warning or terminal failure.
/// @param component Telemetry component name used for attribution.
/// @param message Exact readable diagnostic text that should remain discoverable.
/// @param fields Structured diagnostic identity and bounded contextual details.
void log_required(Severity severity, std::string_view component, std::string_view message,
                  std::span<const Field> fields) noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return;
    if (severity == Severity::error && active_required_error_capture_scope != nullptr)
        active_required_error_capture_scope->record();
    emit_log(severity, component, message, fields, true);
}

/// Emits a typed domain/infrastructure error record with its stage and recovery hint.
/// @param severity Severity appropriate for the operation result category.
/// @param component Telemetry component name used for filtering and attribution.
/// @param stage Bounded algorithm or storage stage that returned the diagnostic.
/// @param error Typed diagnostic returned by the failed operation.
void log_diagnostic(Severity severity, std::string_view component, std::string_view stage,
                    const core::Error& error) noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return;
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
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return false;
    try {
        const auto& current = state();
        return current.logger &&
               static_cast<std::uint8_t>(severity) >= static_cast<std::uint8_t>(minimum_severity(component));
    } catch (...) {
        return false;
    }
}

/// Avoids repeatedly locking telemetry configuration on high-frequency event and snapshot paths.
/// @param name Stable instrumentation span name.
/// @param component Component name used for TRACE-level overrides.
/// @return Whether the span is explicitly selected for capture or TRACE logging.
bool detailed_span_enabled(std::string_view name, std::string_view component) noexcept {
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return false;
    if (active_span_capture_state != nullptr &&
        static_cast<const SpanCaptureBuffer*>(active_span_capture_state.get())->captures(name))
        return true;

    struct CachedComponentSetting final {
        std::string_view component;
        std::atomic<std::int8_t> trace_enabled{-1};
    };
    static std::array<CachedComponentSetting, 3> cached_settings{{
        {"event_store"}, {"storage"}, {"analysis"},
    }};

    // Loading configuration is the same one-time startup work the next Span would perform anyway.
    if (!state().configuration_loaded.load(std::memory_order_acquire))
        initialize("recode-backend");
    if (backend_telemetry_disabled.load(std::memory_order_relaxed))
        return false;

    const auto found = std::ranges::find(cached_settings, component, &CachedComponentSetting::component);
    if (found == cached_settings.end())
        return enabled(Severity::trace, component);
    auto configured = found->trace_enabled.load(std::memory_order_relaxed);
    if (configured < 0) {
        const auto resolved = enabled(Severity::trace, component);
        found->trace_enabled.store(resolved ? 1 : 0, std::memory_order_relaxed);
        return resolved;
    }
    return configured != 0;
}

} // namespace recode::observability::telemetry
