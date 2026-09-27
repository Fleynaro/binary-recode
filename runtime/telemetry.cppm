module;

#include <opentelemetry/common/attribute_value.h>
#include <opentelemetry/context/context.h>
#include <opentelemetry/context/propagation/text_map_propagator.h>
#include <opentelemetry/context/runtime_context.h>
#include <opentelemetry/exporters/otlp/otlp_http_exporter.h>
#include <opentelemetry/exporters/otlp/otlp_http_exporter_factory.h>
#include <opentelemetry/exporters/otlp/otlp_http_log_record_exporter.h>
#include <opentelemetry/exporters/otlp/otlp_http_log_record_exporter_factory.h>
#include <opentelemetry/logs/logger.h>
#include <opentelemetry/logs/provider.h>
#include <opentelemetry/nostd/shared_ptr.h>
#include <opentelemetry/nostd/string_view.h>
#include <opentelemetry/sdk/logs/batch_log_record_processor.h>
#include <opentelemetry/sdk/logs/logger_provider.h>
#include <opentelemetry/sdk/resource/resource.h>
#include <opentelemetry/sdk/trace/batch_span_processor.h>
#include <opentelemetry/sdk/trace/tracer_provider.h>
#include <opentelemetry/trace/context.h>
#include <opentelemetry/trace/propagation/http_trace_context.h>
#include <opentelemetry/trace/provider.h>
#include <opentelemetry/trace/scope.h>
#include <opentelemetry/trace/tracer.h>

export module recode.runtime.telemetry;

import recode.core.identifiers;
import std;

export namespace recode::runtime::telemetry {

/// Selects the span kind used to describe a distributed operation boundary.
enum class SpanKind : std::uint8_t { internal, client, server };

/// Selects the minimum structured log severity accepted by the runtime.
enum class Severity : std::uint8_t { trace, debug, info, warning, error };

/// Owns a typed log key/value until export and keeps service APIs independent of OpenTelemetry headers.
struct Field {
    std::string key;
    std::variant<std::string, bool, std::int64_t, double> value;
};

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
    friend ContextSnapshot capture_context(core::OperationId);
    friend ContextSnapshot extract_context(std::string_view, std::string_view, core::OperationId);
    friend class ContextScope;
    friend class Span;

    /// Retains a copied OpenTelemetry Context behind an ABI-independent boundary.
    ContextSnapshot(std::shared_ptr<void> context, core::OperationId operation_id);

    std::shared_ptr<void> context_;
    core::OperationId operation_id_;
};

/// Restores a captured tracing context and operation ID for a bounded scope.
class ContextScope final {
public:
    /// Attaches the supplied context to the current thread until this scope is destroyed.
    explicit ContextScope(const ContextSnapshot& snapshot);

    /// Detaches the captured context and restores the operation ID that was previously active.
    ~ContextScope();

    /// Prevents two scopes from restoring one thread-local context token.
    ContextScope(const ContextScope&) = delete;

    /// Prevents two scopes from restoring one thread-local context token.
    ContextScope& operator=(const ContextScope&) = delete;

    /// Transfers sole ownership of the attached context token.
    ContextScope(ContextScope&& other) noexcept;

    /// Prevents reassignment from detaching a live scope out of order.
    ContextScope& operator=(ContextScope&&) = delete;

private:
    std::shared_ptr<void> state_;
};

/// Owns one active OpenTelemetry span and restores its parent context on destruction.
class Span final {
public:
    /// Starts a span under the current context or the supplied captured parent.
    explicit Span(std::string name, core::OperationId operation_id = {}, SpanKind kind = SpanKind::internal,
                  std::string component = {}, const ContextSnapshot* parent = nullptr);

    /// Ends the span after restoring its parent context.
    ~Span();

    /// Prevents copied owners from ending one span more than once.
    Span(const Span&) = delete;

    /// Prevents copied owners from ending one span more than once.
    Span& operator=(const Span&) = delete;

    /// Transfers sole span ownership while retaining its active lifetime.
    Span(Span&& other) noexcept;

    /// Prevents move assignment from ending an active span out of stack order.
    Span& operator=(Span&&) = delete;

    /// Reports whether the OpenTelemetry SDK produced an active span handle.
    [[nodiscard]] bool valid() const noexcept;

    /// Sets a string span attribute.
    void attribute(std::string_view key, std::string_view value) noexcept;

    /// Keeps string literals on the string overload and maps null pointers to empty strings.
    void attribute(std::string_view key, const char* value) noexcept;

    /// Sets a boolean span attribute.
    void attribute(std::string_view key, bool value) noexcept;

    /// Sets an integer span attribute.
    void attribute(std::string_view key, std::int64_t value) noexcept;

    /// Sets a floating-point span attribute.
    void attribute(std::string_view key, double value) noexcept;

    /// Adds a low-volume event to the span.
    void event(std::string_view name) noexcept;

    /// Marks a failed operation and attaches its sanitized diagnostic.
    void fail(std::string_view message) noexcept;

    /// Records a bounded result category on the span.
    void result(std::string_view outcome) noexcept;

    /// Returns the trace ID associated with this span, or an empty string when invalid.
    [[nodiscard]] std::string trace_id() const;

private:
    std::shared_ptr<void> state_;
};

/// Initializes the process-wide OTLP trace and log providers without making startup depend on export.
void initialize(std::string_view default_service_name) noexcept;

/// Flushes and shuts down configured exporters before process exit.
void shutdown() noexcept;

/// Creates a fresh opaque operation ID suitable for correlation across processes.
[[nodiscard]] core::OperationId make_operation_id();

/// Captures the current OpenTelemetry context and logical operation identity by value.
[[nodiscard]] ContextSnapshot capture_context(core::OperationId operation_id = {});

/// Extracts a validated W3C trace context and operation ID from RPC metadata.
[[nodiscard]] ContextSnapshot extract_context(std::string_view traceparent, std::string_view tracestate,
                                              core::OperationId operation_id);

/// Returns the operation ID currently active on this thread.
[[nodiscard]] core::OperationId current_operation_id();

/// Emits a structured OTel log record with current operation and span correlation.
void log(Severity severity, std::string_view component, std::string_view message,
         std::span<const Field> fields = {}) noexcept;

/// Reports whether a component will emit the requested severity without creating a log record.
[[nodiscard]] bool enabled(Severity severity, std::string_view component) noexcept;

} // namespace recode::runtime::telemetry

namespace recode::runtime::telemetry {
namespace {

namespace otel = opentelemetry;

/// Returns the standard OTel string-view adapter for a stable local string buffer.
[[nodiscard]] otel::nostd::string_view otel_view(std::string_view value) noexcept {
    return {value.data(), value.size()};
}

/// Returns the active logical operation identity for this thread.
core::OperationId& active_operation_id() {
    static thread_local core::OperationId value;
    return value;
}

/// Converts a fixed-width OTel trace ID into its lowercase W3C representation.
[[nodiscard]] std::string format_trace_id(const otel::trace::TraceId& trace_id) {
    std::array<char, otel::trace::TraceId::kSize * 2> bytes{};
    trace_id.ToLowerBase16(otel::nostd::span<char, otel::trace::TraceId::kSize * 2>{bytes.data(), bytes.size()});
    return {bytes.data(), bytes.size()};
}

/// Parses a configured log severity and uses INFO for unknown values.
[[nodiscard]] Severity parse_severity(std::string_view value) noexcept {
    if (value == "TRACE")
        return Severity::trace;
    if (value == "DEBUG")
        return Severity::debug;
    if (value == "WARN" || value == "WARNING")
        return Severity::warning;
    if (value == "ERROR")
        return Severity::error;
    return Severity::info;
}

/// Owns providers, log filtering and the named runtime instrumentation scopes.
struct State {
    std::once_flag initialize_once;
    std::mutex mutex;
    std::shared_ptr<otel::sdk::trace::TracerProvider> tracer_provider;
    std::shared_ptr<otel::sdk::logs::LoggerProvider> logger_provider;
    otel::nostd::shared_ptr<otel::trace::Tracer> tracer;
    otel::nostd::shared_ptr<otel::logs::Logger> logger;
    std::unordered_map<std::string, Severity> component_levels;
    std::string service_name;
    Severity global_level{Severity::info};
};

/// Returns the one process-wide telemetry state shared by all instrumented services.
State& state() {
    static State instance;
    return instance;
}

/// Sets one OpenTelemetry attribute from a strongly typed application field.
void set_attribute(otel::trace::Span& span, const Field& field) noexcept {
    const auto key = otel_view(field.key);
    std::visit(
        [&span, key](const auto& value) {
            using ValueType = std::remove_cvref_t<decltype(value)>;
            if constexpr (std::is_same_v<ValueType, std::string>) {
                span.SetAttribute(key, otel::common::AttributeValue{otel_view(value)});
            } else {
                span.SetAttribute(key, otel::common::AttributeValue{value});
            }
        },
        field.value);
}

/// Sets one OpenTelemetry log attribute from a strongly typed application field.
void set_attribute(otel::logs::LogRecord& record, const Field& field) noexcept {
    const auto key = otel_view(field.key);
    std::visit(
        [&record, key](const auto& value) {
            using ValueType = std::remove_cvref_t<decltype(value)>;
            if constexpr (std::is_same_v<ValueType, std::string>) {
                record.SetAttribute(key, otel::common::AttributeValue{otel_view(value)});
            } else {
                record.SetAttribute(key, otel::common::AttributeValue{value});
            }
        },
        field.value);
}

/// Returns the configured lower severity bound for one component.
[[nodiscard]] Severity minimum_severity(std::string_view component) {
    auto& current = state();
    const std::scoped_lock lock(current.mutex);
    const auto found = current.component_levels.find(std::string(component));
    return found == current.component_levels.end() ? current.global_level : found->second;
}

/// Retains the OTel parent context token while a span is active.
struct SpanState {
    otel::nostd::shared_ptr<otel::trace::Span> span;
    otel::nostd::unique_ptr<otel::context::Token> parent_token;
    std::unique_ptr<otel::trace::Scope> scope;
    core::OperationId previous_operation_id;
    bool operation_id_changed{};

    /// Restores parent context before ending the span and restoring the operation identity.
    ~SpanState() {
        scope.reset();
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
    otel::nostd::unique_ptr<otel::context::Token> token;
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
    MapCarrier(std::string_view traceparent, std::string_view tracestate) {
        values_.emplace("traceparent", traceparent);
        if (!tracestate.empty())
            values_.emplace("tracestate", tracestate);
    }

    /// Returns one case-insensitive W3C header value for the propagator.
    [[nodiscard]] otel::nostd::string_view Get(otel::nostd::string_view key) const noexcept override {
        const auto found = values_.find(std::string(key.data(), key.size()));
        if (found == values_.end())
            return {};
        return otel_view(found->second);
    }

    /// Stores one propagated header value without throwing through the OTel interface.
    void Set(otel::nostd::string_view key, otel::nostd::string_view value) noexcept override {
        try {
            values_.insert_or_assign(std::string(key.data(), key.size()), std::string(value.data(), value.size()));
        } catch (...) {
        }
    }

private:
    std::unordered_map<std::string, std::string> values_;
};

/// Maps the application severity to the OpenTelemetry Logs API severity enum.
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

/// Parses component log overrides from the comma-separated component=LEVEL environment value.
void parse_component_levels(std::string_view configured) {
    auto& current = state();
    std::size_t start = 0;
    while (start < configured.size()) {
        const auto end = configured.find(',', start);
        const auto part =
            configured.substr(start, end == std::string_view::npos ? configured.size() - start : end - start);
        const auto separator = part.find('=');
        if (separator != std::string_view::npos && separator != 0 && separator + 1 < part.size()) {
            const auto component = part.substr(0, separator);
            if (component.size() <= 64U) {
                const std::scoped_lock lock(current.mutex);
                current.component_levels.insert_or_assign(std::string(component),
                                                          parse_severity(part.substr(separator + 1)));
            }
        }
        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }
}

/// Adds bounded standard resource attributes while preserving explicit SDK identity fields.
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
            if (key.size() <= 128U && value.size() <= 512U && key != "service.name" && key != "service.version")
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

bool ContextSnapshot::valid() const noexcept {
    if (!context_)
        return false;
    const auto& context = *static_cast<const otel::context::Context*>(context_.get());
    return otel::trace::GetSpan(context)->GetContext().IsValid();
}

const core::OperationId& ContextSnapshot::operation_id() const noexcept {
    return operation_id_;
}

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

Span::~Span() {
    state_.reset();
}

Span::Span(Span&& other) noexcept : state_(std::move(other.state_)) {}

bool Span::valid() const noexcept {
    return state_ != nullptr;
}

void Span::attribute(std::string_view key, std::string_view value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{otel_view(value)});
}

void Span::attribute(std::string_view key, const char* value) noexcept {
    attribute(key, std::string_view{value == nullptr ? "" : value});
}

void Span::attribute(std::string_view key, bool value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

void Span::attribute(std::string_view key, std::int64_t value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

void Span::attribute(std::string_view key, double value) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    span.SetAttribute(otel_view(key), otel::common::AttributeValue{value});
}

void Span::event(std::string_view name) noexcept {
    if (!state_)
        return;
    static_cast<SpanState*>(state_.get())->span->AddEvent(otel_view(name));
}

void Span::fail(std::string_view message) noexcept {
    if (!state_)
        return;
    auto& span = *static_cast<SpanState*>(state_.get())->span;
    attribute("recode.result", std::string_view{"error"});
    span.SetStatus(otel::trace::StatusCode::kError, otel_view(message));
    span.AddEvent("exception", {{"exception.message", otel::common::AttributeValue{otel_view(message)}}});
}

void Span::result(std::string_view outcome) noexcept {
    attribute("recode.result", outcome);
    if (state_)
        static_cast<SpanState*>(state_.get())->span->SetStatus(otel::trace::StatusCode::kOk);
}

std::string Span::trace_id() const {
    if (!state_)
        return {};
    return format_trace_id(static_cast<SpanState*>(state_.get())->span->GetContext().trace_id());
}

void initialize(std::string_view default_service_name) noexcept {
    auto& current = state();
    try {
        std::call_once(current.initialize_once, [&current, default_service_name] {
            if (const char* level = std::getenv("RECODE_LOG_LEVEL"); level != nullptr)
                current.global_level = parse_severity(level);
            if (const char* levels = std::getenv("RECODE_LOG_LEVELS"); levels != nullptr)
                parse_component_levels(levels);

            std::string service_name(default_service_name);
            if (const char* configured = std::getenv("OTEL_SERVICE_NAME"); configured != nullptr && *configured != '\0')
                service_name = configured;
            const std::string service_version = "0.1.0";
            const std::string environment = "development";
            otel::sdk::resource::ResourceAttributes resource_attributes{{"service.name", service_name},
                                                                        {"service.version", service_version},
                                                                        {"deployment.environment", environment}};
            if (const char* attributes = std::getenv("OTEL_RESOURCE_ATTRIBUTES"); attributes != nullptr)
                parse_resource_attributes(attributes, resource_attributes);
            current.service_name = service_name;
            const auto resource = otel::sdk::resource::Resource::Create(resource_attributes);

            auto trace_exporter = otel::exporter::otlp::OtlpHttpExporterFactory::Create();
            const otel::sdk::trace::BatchSpanProcessorOptions trace_options{};
            auto trace_processor =
                std::make_unique<otel::sdk::trace::BatchSpanProcessor>(std::move(trace_exporter), trace_options);
            current.tracer_provider =
                std::make_shared<otel::sdk::trace::TracerProvider>(std::move(trace_processor), resource);
            const otel::nostd::shared_ptr<otel::trace::TracerProvider> trace_provider{
                std::static_pointer_cast<otel::trace::TracerProvider>(current.tracer_provider)};
            otel::trace::Provider::SetTracerProvider(trace_provider);
            current.tracer = otel::trace::Provider::GetTracerProvider()->GetTracer("recode.runtime", "0.1.0");

            auto log_exporter = otel::exporter::otlp::OtlpHttpLogRecordExporterFactory::Create();
            auto log_processor = std::make_unique<otel::sdk::logs::BatchLogRecordProcessor>(std::move(log_exporter));
            current.logger_provider =
                std::make_shared<otel::sdk::logs::LoggerProvider>(std::move(log_processor), resource);
            const otel::nostd::shared_ptr<otel::logs::LoggerProvider> log_provider{
                std::static_pointer_cast<otel::logs::LoggerProvider>(current.logger_provider)};
            otel::logs::Provider::SetLoggerProvider(log_provider);
            current.logger = otel::logs::Provider::GetLoggerProvider()->GetLogger("recode.runtime", "ReCode", "0.1.0");
        });
    } catch (const std::exception& error) {
        std::cerr << "ReCode telemetry initialization failed; analysis will continue: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "ReCode telemetry initialization failed; analysis will continue.\n";
    }
}

void shutdown() noexcept {
    auto& current = state();
    try {
        if (current.tracer_provider) {
            static_cast<void>(current.tracer_provider->ForceFlush(std::chrono::seconds(5)));
            static_cast<void>(current.tracer_provider->Shutdown(std::chrono::seconds(5)));
        }
        if (current.logger_provider) {
            static_cast<void>(current.logger_provider->ForceFlush(std::chrono::seconds(5)));
            static_cast<void>(current.logger_provider->Shutdown(std::chrono::seconds(5)));
        }
    } catch (...) {
        std::cerr << "ReCode telemetry shutdown failed; process shutdown will continue.\n";
    }
}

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

ContextSnapshot capture_context(core::OperationId operation_id) {
    if (operation_id.empty())
        operation_id = active_operation_id();
    auto context = std::make_shared<otel::context::Context>(otel::context::RuntimeContext::GetCurrent());
    return ContextSnapshot{std::move(context), std::move(operation_id)};
}

ContextSnapshot extract_context(std::string_view traceparent, std::string_view tracestate,
                                core::OperationId operation_id) {
    if (operation_id.empty() || operation_id.value().size() > 128U ||
        std::any_of(operation_id.value().begin(), operation_id.value().end(),
                    [](unsigned char value) { return value < 0x21U || value > 0x7eU; })) {
        operation_id = make_operation_id();
    }
    if (traceparent.size() > 256U || tracestate.size() > 512U)
        return ContextSnapshot{{}, std::move(operation_id)};

    MapCarrier carrier(traceparent, tracestate);
    otel::trace::propagation::HttpTraceContext propagator;
    otel::context::Context empty;
    auto extracted = propagator.Extract(carrier, empty);
    auto context = std::make_shared<otel::context::Context>(std::move(extracted));
    return ContextSnapshot{std::move(context), std::move(operation_id)};
}

core::OperationId current_operation_id() {
    return active_operation_id();
}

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
        record->SetBody(otel::common::AttributeValue{otel_view(message)});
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
        for (const auto& field : fields)
            set_attribute(*record, field);
        current.logger->EmitLogRecord(std::move(record));
    } catch (...) {
        std::cerr << "ReCode structured log export failed.\n";
    }
}

/// Applies the configured component/global filter without allocating an OTel record.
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
