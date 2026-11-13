// Module purpose: This module validates JSON-RPC envelopes and dispatches through the processor shared by stdio and
// HTTP, preserving one method behavior across transports.
export module recode.runtime.rpc.server;

import recode.runtime.rpc.json;
export import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.protocol.methods;
import recode.observability.telemetry;
import recode.core.identifiers;
import std;
/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;


export namespace recode::runtime::rpc {

namespace core = recode::core;

/// Dispatches framed JSON-RPC requests in wire order while preserving response IDs.
class Server final {
public:
    using Handler = std::function<JsonValue(std::string_view method, const JsonValue& params)>;

    /// Binds one transport and one domain dispatch callback.
    /// @param transport RPC transport used by the server to receive requests.
    /// @param handler Handler that receives the selected request.
    Server(Transport& transport, Handler handler) : transport_(transport), handler_(std::move(handler)) {}

    /// Returns whether a method mutates backend state and must publish a completion event.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    [[nodiscard]] static bool is_write_method(std::string_view method) {
        return protocol::is_write_method(method);
    }

    /// Returns whether a write also changes generated files and requires source invalidation metadata.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    [[nodiscard]] static bool is_source_change_method(std::string_view method) {
        return protocol::is_source_change_method(method);
    }

    /// Returns whether a method is explicitly approved to share dispatch with other reads.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    [[nodiscard]] static bool is_parallel_read_method(std::string_view method) {
        return protocol::is_parallel_read_method(method);
    }

    /// Reads and dispatches until clean input EOF under the provided service identity.
    /// @param service_name OpenTelemetry service name reported by the backend.
    [[nodiscard]] int run(std::string_view service_name = "recode-backend") {
        telemetry::initialize(service_name);
        while (true) {
            std::optional<std::string> body;
            // Keep framing time separate because RPC spans begin only after the complete request body is available.
            const auto frame_read_started = std::chrono::steady_clock::now();
            try {
                body = transport_.read_body();
            } catch (const TransportReadError& error) {
                telemetry::Span span{"rpc.transport.read", telemetry::make_operation_id(),
                                     telemetry::SpanKind::server, "rpc"};
                span.attribute("rpc.transport", "stdio");
                span.attribute("rpc.request.stage", "framing");
                span.attribute("rpc.request.id_present", false);
                span.attribute("rpc.transport.failure_category", error.category_name());
                if (const auto known_body_bytes = error.known_body_bytes())
                    span.attribute("rpc.request.body_bytes_known", static_cast<std::int64_t>(*known_body_bytes));
                const auto diagnostic = next_ingress_diagnostic(transport_read_failure_count_);
                attach_ingress_diagnostic(span, diagnostic);
                span.exception("transport.read_error", error.what());
                span.result(error.category_name());
                if (diagnostic.emit_log) {
                    telemetry::log(telemetry::Severity::warning, "rpc.transport",
                                   "JSON-RPC transport framing failed",
                                   std::array{telemetry::Field{"rpc.transport.failure_category",
                                                               std::string{error.category_name()}},
                                              telemetry::Field{"rpc.request.id_present", false},
                                              telemetry::Field{"rpc.request.body_bytes_known",
                                                               error.known_body_bytes()
                                                                   ? static_cast<std::int64_t>(
                                                                         *error.known_body_bytes())
                                                                   : std::int64_t{-1}},
                                              telemetry::Field{"rpc.ingress.occurrence_count",
                                                               static_cast<std::int64_t>(diagnostic.occurrence_count)},
                                              telemetry::Field{"rpc.ingress.log_suppressed_count",
                                                               static_cast<std::int64_t>(diagnostic.suppressed_count)}});
                    transport_.log(error.what());
                }
                throw;
            }
            if (!body) {
                telemetry::Span span{"rpc.server.stdin_eof", telemetry::make_operation_id(),
                                     telemetry::SpanKind::server, "rpc"};
                span.attribute("rpc.transport", "stdio");
                span.attribute("rpc.request.stage", "stream_read");
                span.result("clean_eof");
                telemetry::log(telemetry::Severity::info, "rpc",
                               "JSON-RPC stdio request stream reached clean EOF",
                               std::array{telemetry::Field{"rpc.transport", std::string{"stdio"}},
                                          telemetry::Field{"recode.result", std::string{"clean_eof"}}});
                break;
            }
            const auto frame_read_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                   std::chrono::steady_clock::now() - frame_read_started)
                                                   .count();
            try {
                const auto request = JsonValue::parse(*body);
                telemetry::ContextSnapshot response_context;
                if (const auto response = process(request, "stdio", frame_read_elapsed_ms,
                                                  static_cast<std::int64_t>(body->size()), &response_context)) {
                    // Reattach the caller's trace while the response is serialized and flushed to stdio.
                    telemetry::ContextScope response_context_scope{response_context};
                    write_transport(*response);
                }
            } catch (const RpcError& error) {
                telemetry::Span span{"rpc.parse", telemetry::make_operation_id(), telemetry::SpanKind::server, "rpc"};
                span.exception("json.parse_error", "JSON-RPC input is not valid JSON");
                span.attribute("rpc.transport", "stdio");
                span.attribute("rpc.request.body_bytes", static_cast<std::int64_t>(body->size()));
                span.attribute("rpc.request.id_present", false);
                const auto diagnostic = next_ingress_diagnostic(invalid_json_diagnostic_count_);
                attach_ingress_diagnostic(span, diagnostic);
                span.result("invalid_json");
                if (diagnostic.emit_log)
                    transport_.log(error.what());
                write_transport(error_response(nullptr, error));
            } catch (const std::exception& error) {
                telemetry::Span span{"rpc.parse", telemetry::make_operation_id(), telemetry::SpanKind::server, "rpc"};
                span.exception("json.parse_error", "JSON-RPC input is not valid JSON");
                span.attribute("rpc.transport", "stdio");
                span.attribute("rpc.request.body_bytes", static_cast<std::int64_t>(body->size()));
                span.attribute("rpc.request.id_present", false);
                const auto diagnostic = next_ingress_diagnostic(invalid_json_diagnostic_count_);
                attach_ingress_diagnostic(span, diagnostic);
                span.result("invalid_json");
                if (diagnostic.emit_log) {
                    telemetry::log(telemetry::Severity::warning, "rpc", "JSON-RPC request could not be parsed",
                                   std::array{telemetry::Field{"recode.error.type", std::string{"parse_error"}},
                                              telemetry::Field{"rpc.transport", std::string{"stdio"}},
                                              telemetry::Field{"rpc.request.body_bytes",
                                                               static_cast<std::int64_t>(body->size())},
                                              telemetry::Field{"rpc.ingress.occurrence_count",
                                                               static_cast<std::int64_t>(diagnostic.occurrence_count)},
                                              telemetry::Field{"rpc.ingress.log_suppressed_count",
                                                               static_cast<std::int64_t>(diagnostic.suppressed_count)}});
                    transport_.log(error.what());
                }
                write_transport(error_response(nullptr, RpcError{-32700, error.what()}));
            }
        }
        return 0;
    }

    /// Processes one parsed request and returns a response without writing to the stdio transport.
    /// @param request JSON-RPC request parameters to validate and dispatch; reserved `__recode` metadata may include
    /// an optional client wall-clock send time used only for bounded queue diagnostics.
    /// @param transport_name Name of the RPC transport being processed.
    /// @param stdio_read_elapsed_ms Elapsed time from the beginning of stdio frame reading until the complete body
    /// arrived; absent for callers that already received a complete message through another transport.
    /// @param request_body_bytes Encoded request size in bytes when the caller owns the framed stdio boundary.
    /// @param response_context Optional destination that retains the caller's extracted trace while the stdio response
    /// is serialized and flushed after dispatch returns.
    /// @return A protocol response for calls with an ID, or no response for notifications.
    [[nodiscard]] std::optional<JsonValue>
    process(const JsonValue& request, std::string_view transport_name,
            std::optional<std::int64_t> stdio_read_elapsed_ms = std::nullopt,
            std::optional<std::int64_t> request_body_bytes = std::nullopt,
            telemetry::ContextSnapshot* response_context = nullptr) {
        const auto reject_envelope = [&](std::string_view reason, std::string_view message) {
            telemetry::Span rejected{"rpc.server.reject", telemetry::make_operation_id(),
                                     telemetry::SpanKind::server, "rpc"};
            rejected.attribute("rpc.transport", transport_name);
            rejected.attribute("rpc.request.stage", "envelope_validation");
            rejected.attribute("rpc.request.id_present", request.find("id") != nullptr);
            rejected.attribute("recode.result.reason", reason);
            const auto diagnostic = next_ingress_diagnostic(envelope_rejection_count_);
            attach_ingress_diagnostic(rejected, diagnostic);
            rejected.result("rejected");
            if (diagnostic.emit_log)
                telemetry::log(telemetry::Severity::warning, "rpc", "JSON-RPC request envelope rejected",
                               std::array{telemetry::Field{"rpc.transport", std::string{transport_name}},
                                          telemetry::Field{"rpc.request.stage", std::string{"envelope_validation"}},
                                          telemetry::Field{"rpc.request.id_present",
                                                           request.find("id") != nullptr},
                                          telemetry::Field{"recode.result.reason", std::string{reason}},
                                          telemetry::Field{"rpc.ingress.occurrence_count",
                                                           static_cast<std::int64_t>(diagnostic.occurrence_count)},
                                          telemetry::Field{"rpc.ingress.log_suppressed_count",
                                                           static_cast<std::int64_t>(diagnostic.suppressed_count)}});
            return error_response(nullptr, RpcError{-32600, std::string{message}});
        };
        if (!request.is_object())
            return reject_envelope("request_not_object", "JSON-RPC request must be an object");
        const auto* version = request.find("jsonrpc");
        const auto* method = request.find("method");
        if (version == nullptr || !version->is_string() || version->string() != "2.0" || method == nullptr ||
            !method->is_string())
            return reject_envelope("invalid_jsonrpc_envelope", "invalid JSON-RPC envelope");

        const auto* id = request.find("id");
        const auto* params = request.find("params");
        const JsonValue empty_params{JsonValue::Object{}};
        const auto& actual_params = params == nullptr ? empty_params : *params;
        const auto* telemetry_metadata = actual_params.find("__recode");
        const auto* operation_member =
            telemetry_metadata == nullptr ? nullptr : telemetry_metadata->find("operation_id");
        const auto* traceparent_member =
            telemetry_metadata == nullptr ? nullptr : telemetry_metadata->find("traceparent");
        const auto* tracestate_member =
            telemetry_metadata == nullptr ? nullptr : telemetry_metadata->find("tracestate");
        const auto operation_text =
            operation_member != nullptr && operation_member->is_string() ? operation_member->string() : std::string{};
        const auto traceparent = traceparent_member != nullptr && traceparent_member->is_string()
                                     ? traceparent_member->string()
                                     : std::string{};
        const auto tracestate = tracestate_member != nullptr && tracestate_member->is_string()
                                    ? tracestate_member->string()
                                    : std::string{};
        const auto* client_send_unix_ms_member =
            telemetry_metadata == nullptr ? nullptr : telemetry_metadata->find("client_send_unix_ms");
        const auto extracted =
            telemetry::extract_context_diagnostic(traceparent, tracestate, core::OperationId{operation_text});
        const auto& context = extracted.context;
        if (response_context != nullptr)
            *response_context = context;
        telemetry::ContextScope operation_scope{context};
        constexpr std::size_t method_attribute_limit = 128U;
        const bool method_name_truncated = method->string().size() > method_attribute_limit;
        telemetry::Span span{"rpc.server", context.operation_id(), telemetry::SpanKind::server, "rpc", &context};
        span.attribute("rpc.system", "jsonrpc");
        span.attribute("rpc.transport", transport_name);
        if (stdio_read_elapsed_ms)
            span.attribute("rpc.transport.read_elapsed_ms", *stdio_read_elapsed_ms);
        if (request_body_bytes)
            span.attribute("rpc.request.body_bytes", *request_body_bytes);
        std::optional<std::int64_t> client_to_backend_elapsed_ms;
        std::string_view client_timestamp_disposition = "absent";
        if (client_send_unix_ms_member != nullptr) {
            if (!client_send_unix_ms_member->is_integer()) {
                client_timestamp_disposition = "invalid_type";
            } else {
                // Wall-clock time is required here because the client and backend run in separate process clocks;
                // reject future or implausibly old values so a malformed timestamp cannot create false queue data.
                constexpr std::int64_t maximum_client_age_ms{86'400'000};
                const auto server_now_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                    std::chrono::system_clock::now().time_since_epoch())
                                                    .count();
                const auto client_send_unix_ms = client_send_unix_ms_member->integer();
                if (client_send_unix_ms < 0) {
                    client_timestamp_disposition = "stale";
                } else if (client_send_unix_ms > server_now_unix_ms) {
                    client_timestamp_disposition = "future";
                } else {
                    const auto elapsed_ms = server_now_unix_ms - client_send_unix_ms;
                    if (elapsed_ms > maximum_client_age_ms) {
                        client_timestamp_disposition = "stale";
                    } else {
                        client_timestamp_disposition = "accepted";
                        client_to_backend_elapsed_ms = static_cast<std::int64_t>(elapsed_ms);
                        span.attribute("recode.rpc.client_to_backend_elapsed_ms", *client_to_backend_elapsed_ms);
                    }
                }
            }
        }
        span.attribute("recode.rpc.client_timestamp.disposition", client_timestamp_disposition);
        const auto* method_metadata = protocol::find_method(method->string());
        const bool debugger_method = method->string().starts_with("debug/");
        const auto method_category = method_metadata != nullptr ? "catalogued"
                                   : debugger_method          ? "debugger_prefix"
                                                              : "unknown";
        const std::string telemetry_method_name = method_metadata != nullptr ? method->string()
                                                   : debugger_method          ? "debug/*"
                                                                              : "unknown";
        span.attribute("rpc.method", telemetry_method_name);
        span.attribute("rpc.method.category", method_category);
        span.attribute("rpc.method.original_length", static_cast<std::int64_t>(method->string().size()));
        span.attribute("rpc.method.truncated", method_name_truncated);
        span.attribute("rpc.method.attribute_truncated", method_metadata == nullptr || method_name_truncated);
        span.attribute("recode.trace_context.disposition",
                       telemetry::trace_context_disposition_name(extracted.trace_context));
        span.attribute("recode.traceparent.disposition",
                       telemetry::traceparent_disposition_name(extracted.traceparent));
        span.attribute("recode.tracestate.disposition",
                       telemetry::tracestate_disposition_name(extracted.tracestate));
        span.attribute("recode.operation_id.source", telemetry::operation_id_source_name(extracted.operation_id_source));
        span.attribute("recode.operation_id.regenerated", extracted.operation_id_regenerated);
        if (extracted.traceparent == telemetry::TraceparentDisposition::rejected ||
            extracted.traceparent == telemetry::TraceparentDisposition::oversized ||
            extracted.tracestate == telemetry::TracestateDisposition::oversized ||
            extracted.tracestate == telemetry::TracestateDisposition::ignored_without_parent) {
            telemetry::log(telemetry::Severity::warning, "rpc", "Inbound trace metadata was rejected or ignored",
                           std::array{telemetry::Field{"rpc.transport", std::string{transport_name}},
                                      telemetry::Field{"recode.traceparent.disposition",
                                                       std::string{telemetry::traceparent_disposition_name(
                                                           extracted.traceparent)}},
                                      telemetry::Field{"recode.tracestate.disposition",
                                                       std::string{telemetry::tracestate_disposition_name(
                                                           extracted.tracestate)}}});
        }
        const auto response_metadata = [&] {
            return object({{"trace_id", span.trace_id()}, {"operation_id", context.operation_id().value()}});
        };

        // The outer RPC span covers dispatch and response shaping; retain handler-only time for low-cost log queries.
        const auto handler_started_at = std::chrono::steady_clock::now();
        try {
            JsonValue result;
            if (method->string() == "notifications/next" && notification_poller_) {
                result = notification_poller_(actual_params);
            } else {
                std::shared_lock dispatch_read_lock{dispatch_mutex_, std::defer_lock};
                std::unique_lock dispatch_write_lock{dispatch_mutex_, std::defer_lock};
                {
                    telemetry::Span dispatch_wait_span{"rpc.server.dispatch_lock_wait",
                                                       telemetry::current_operation_id(),
                                                       telemetry::SpanKind::internal, "rpc"};
                    dispatch_wait_span.attribute("rpc.method", telemetry_method_name);
                    const auto wait_started_at = std::chrono::steady_clock::now();
                    try {
                        if (is_parallel_read_method(method->string()))
                            dispatch_read_lock.lock();
                        else
                            dispatch_write_lock.lock();
                    } catch (...) {
                        dispatch_wait_span.fail("RPC dispatch lock could not be acquired");
                        throw;
                    }
                    dispatch_wait_span.attribute(
                        "recode.rpc.dispatch.lock_wait_us",
                        static_cast<std::int64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
                                                      std::chrono::steady_clock::now() - wait_started_at)
                                                      .count()));
                    dispatch_wait_span.result("acquired");
                }
                result = handler_(method->string(), actual_params);
            }
            const auto handler_elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(
                                                std::chrono::steady_clock::now() - handler_started_at)
                                                .count();
            span.attribute("recode.rpc.handler_elapsed_us", static_cast<std::int64_t>(handler_elapsed_us));
            span.result("ok");
            std::vector<telemetry::Field> completion_fields{
                telemetry::Field{"rpc.method", telemetry_method_name},
                telemetry::Field{"recode.result", std::string{"ok"}},
                telemetry::Field{"recode.rpc.handler_elapsed_us", static_cast<std::int64_t>(handler_elapsed_us)},
            };
            if (client_to_backend_elapsed_ms)
                completion_fields.emplace_back(telemetry::Field{
                    "recode.rpc.client_to_backend_elapsed_ms", *client_to_backend_elapsed_ms});
            if (stdio_read_elapsed_ms)
                completion_fields.emplace_back(telemetry::Field{"rpc.transport.read_elapsed_ms",
                                                                 *stdio_read_elapsed_ms});
            const bool write_method = is_write_method(method->string());
            if (write_method) {
                // Promote only writes to INFO and keep their outcome fields bounded and payload-free.
                span.attribute("recode.operation.kind", "write");
                const auto add_string_summary = [&](std::string_view json_key, std::string_view span_key,
                                                    std::string_view log_key) {
                    if (const auto* value = result.find(json_key); value != nullptr && value->is_string()) {
                        span.attribute(span_key, std::string_view{value->string()});
                        completion_fields.emplace_back(telemetry::Field{std::string{log_key}, value->string()});
                    }
                };
                add_string_summary("entityId", "recode.mutation.entity_id", "recode.mutation.entity_id");

                if (method->string() == "source/renameSymbol") {
                    if (const auto* symbol = actual_params.find("symbolId"); symbol != nullptr && symbol->is_string()) {
                        span.attribute("recode.symbol.id", std::string_view{symbol->string()});
                        completion_fields.emplace_back(telemetry::Field{"recode.symbol.id", symbol->string()});
                    }
                    if (const auto* new_name = actual_params.find("newName");
                        new_name != nullptr && new_name->is_string()) {
                        span.attribute("recode.symbol.new_name", std::string_view{new_name->string()});
                        completion_fields.emplace_back(telemetry::Field{"recode.symbol.new_name", new_name->string()});
                    }
                }

                if (method->string() == "source/renameNamespace") {
                    if (const auto* namespace_path = actual_params.find("namespacePath");
                        namespace_path != nullptr && namespace_path->is_string()) {
                        span.attribute("recode.namespace.path", std::string_view{namespace_path->string()});
                        completion_fields.emplace_back(
                            telemetry::Field{"recode.namespace.path", namespace_path->string()});
                    }
                    if (const auto* new_name = actual_params.find("newName");
                        new_name != nullptr && new_name->is_string()) {
                        span.attribute("recode.namespace.new_name", std::string_view{new_name->string()});
                        completion_fields.emplace_back(
                            telemetry::Field{"recode.namespace.new_name", new_name->string()});
                    }
                }

                if (method->string() == "type/create" || method->string() == "type/update") {
                    const auto* type = actual_params.find("type");
                    if (type == nullptr)
                        type = &actual_params;
                    if (type->is_object()) {
                        if (const auto* name = type->find("name"); name != nullptr && name->is_string()) {
                            span.attribute("recode.type.name", std::string_view{name->string()});
                            completion_fields.emplace_back(telemetry::Field{"recode.type.name", name->string()});
                        }
                        if (const auto* kind = type->find("kind"); kind != nullptr && kind->is_string()) {
                            span.attribute("recode.type.kind", std::string_view{kind->string()});
                            completion_fields.emplace_back(telemetry::Field{"recode.type.kind", kind->string()});
                        }
                    }
                }

                for (const auto& [json_key, span_key, log_key] : std::array<std::array<std::string_view, 3>, 3>{{
                         {"changedFiles", "recode.mutation.changed_file_count", "recode.mutation.changed_file_count"},
                         {"invalidatedFiles", "recode.mutation.invalidated_file_count",
                          "recode.mutation.invalidated_file_count"},
                         {"removedFiles", "recode.mutation.removed_file_count", "recode.mutation.removed_file_count"},
                     }}) {
                    if (const auto* paths = result.find(json_key); paths != nullptr && paths->is_array()) {
                        const auto count = static_cast<std::int64_t>(paths->array().size());
                        span.attribute(span_key, count);
                        completion_fields.emplace_back(telemetry::Field{std::string{log_key}, count});
                    }
                }

                if (const auto* changed_paths = result.find("changedFiles");
                    changed_paths != nullptr && changed_paths->is_array()) {
                    constexpr std::size_t path_summary_limit = 4096U;
                    std::string path_summary;
                    bool path_summary_truncated = false;
                    for (const auto& path : changed_paths->array()) {
                        if (!path.is_string())
                            continue;
                        const auto separator_size = path_summary.empty() ? 0U : 1U;
                        if (path_summary.size() + separator_size + path.string().size() > path_summary_limit) {
                            path_summary_truncated = true;
                            break;
                        }
                        if (separator_size != 0U)
                            path_summary.push_back(',');
                        path_summary.append(path.string());
                    }
                    if (!path_summary.empty()) {
                        span.attribute("recode.mutation.changed_paths", std::string_view{path_summary});
                        completion_fields.emplace_back(telemetry::Field{"recode.mutation.changed_paths", path_summary});
                    }
                    span.attribute("recode.mutation.changed_paths_truncated", path_summary_truncated);
                    completion_fields.emplace_back(
                        telemetry::Field{"recode.mutation.changed_paths_truncated", path_summary_truncated});
                }

                for (const auto key : {std::string_view{"sourceVersion"}, std::string_view{"revision"}}) {
                    if (const auto* revision = result.find(key); revision != nullptr && revision->is_number()) {
                        span.attribute("recode.mutation.revision", revision->integer());
                        completion_fields.emplace_back(
                            telemetry::Field{"recode.mutation.revision", revision->integer()});
                        break;
                    }
                }
            }
            telemetry::log(write_method ? telemetry::Severity::info : telemetry::Severity::debug, "rpc",
                           write_method ? "JSON-RPC write completed" : "JSON-RPC request completed", completion_fields);
            const auto metadata = response_metadata();
            publish_write_completed(method->string(), result, metadata);
            if (id == nullptr)
                return std::nullopt;
            return object({{"jsonrpc", "2.0"}, {"id", *id}, {"result", result}, {"recode", metadata}});
        } catch (const RpcError& error) {
            span.fail("JSON-RPC request failed");
            telemetry::log(telemetry::Severity::error, "rpc", "JSON-RPC request failed",
                           std::array{telemetry::Field{"rpc.method", telemetry_method_name},
                                      telemetry::Field{"rpc.error.code", error.code()}});
            if (id == nullptr) {
                transport_.log(error.what());
                return std::nullopt;
            }
            return error_response(id, error, response_metadata());
        } catch (const std::exception& error) {
            // Keep native failure details queryable in correlated telemetry while bounding the diagnostic payload.
            const auto exception_message = std::string_view{error.what()}.substr(0U, 512U);
            span.exception("std.exception", exception_message);
            telemetry::log(telemetry::Severity::error, "rpc", "Backend request raised an exception",
                           std::array{telemetry::Field{"rpc.method", telemetry_method_name},
                                      telemetry::Field{"recode.error.type", std::string{"exception"}},
                                      telemetry::Field{"recode.error.message", std::string{exception_message}}});
            if (id == nullptr) {
                transport_.log("Backend notification handler failed");
                return std::nullopt;
            }
            return error_response(id, RpcError{-32001, "Backend request failed"}, response_metadata());
        } catch (...) {
            span.exception("unknown", "Backend request raised a non-standard exception");
            telemetry::log(telemetry::Severity::error, "rpc", "Backend request raised a non-standard exception",
                           std::array{telemetry::Field{"rpc.method", telemetry_method_name}});
            if (id == nullptr) {
                transport_.log("Backend notification handler failed");
                return std::nullopt;
            }
            return error_response(id, RpcError{-32001, "Backend request failed"}, response_metadata());
        }
    }

    /// Publishes a protocol notification after the underlying model is stable.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    void notify(std::string_view method, JsonValue params) {
        auto notification = object({
            {"jsonrpc", "2.0"},
            {"method", std::string(method)},
            {"params", std::move(params)},
        });
        if (notification_hook_) {
            try {
                notification_hook_(notification);
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "rpc", "HTTP notification queue rejected an event",
                               std::array{telemetry::Field{"recode.result", std::string{"notification_dropped"}}});
            }
        }
        write_transport(notification);
    }

    /// Registers the bounded HTTP notification poller independently from the stdio publisher.
    /// @param handler Builds a notifications/next page from one validated request parameter object.
    void set_notification_poller(std::function<JsonValue(const JsonValue&)> handler) {
        notification_poller_ = std::move(handler);
    }

    /// Observes published notifications so the active HTTP server can retain them for its clients.
    /// @param hook Callback receiving the complete JSON-RPC notification object.
    void set_notification_hook(std::function<void(const JsonValue&)> hook) {
        notification_hook_ = std::move(hook);
    }

    /// Registers a hook for successful writes before the request response is returned.
    /// @param hook Callback invoked after a successful write request.
    void set_write_completed_hook(std::function<void(std::string_view, const JsonValue&)> hook) {
        write_completed_hook_ = std::move(hook);
    }

private:
    /// Serializes writes shared by request responses and asynchronous notification publishers.
    /// @param value JSON-RPC response or notification to write through the bound transport.
    void write_transport(const JsonValue& value) {
        const std::scoped_lock lock{transport_write_mutex_};
        transport_.write(value);
    }

    /// Carries the repeated-request count and warning-sampling decision for one ingress diagnostic.
    struct IngressDiagnosticSnapshot final {
        /// Total occurrences of the bounded rejection category in this server instance.
        std::uint64_t occurrence_count{};
        /// Number of repeated warning records suppressed before this occurrence.
        std::uint64_t suppressed_count{};
        /// Whether this occurrence is the first or one of the fixed periodic checkpoints.
        bool emit_log{};
    };

    /// Counts one ingress diagnostic and samples its normal warning record.
    /// @param counter Atomic per-category occurrence counter owned by the server.
    /// @return Occurrence total, suppressed-log total, and first/every-256th log decision.
    [[nodiscard]] static IngressDiagnosticSnapshot next_ingress_diagnostic(std::atomic_uint64_t& counter) noexcept {
        constexpr std::uint64_t log_interval = 256U;
        const auto occurrence = counter.fetch_add(1U, std::memory_order_relaxed) + 1U;
        const auto emitted_log_count = 1U + (occurrence - 1U) / log_interval;
        return IngressDiagnosticSnapshot{occurrence, occurrence - emitted_log_count,
                                         occurrence == 1U || occurrence % log_interval == 0U};
    }

    /// Attaches aggregate count and sampling evidence to every rejected-ingress span.
    /// @param span Rejected request span receiving the bounded fields.
    /// @param snapshot Cumulative category occurrence and warning-suppression state.
    static void attach_ingress_diagnostic(telemetry::Span& span, const IngressDiagnosticSnapshot& snapshot) {
        span.attribute("rpc.ingress.occurrence_count", static_cast<std::int64_t>(snapshot.occurrence_count));
        span.attribute("rpc.ingress.log_suppressed_count", static_cast<std::int64_t>(snapshot.suppressed_count));
        span.attribute("rpc.ingress.log_sampled", snapshot.emit_log);
    }

    /// Publishes a write event without turning a committed mutation into a failed RPC on transport errors.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param result Result value to inspect or return.
    /// @param metadata Metadata to associate with the generated artifact.
    void publish_write_completed(std::string_view method, const JsonValue& result, const JsonValue& metadata) {
        if (!is_write_method(method))
            return;
        try {
            notify("rpc/writeCompleted", object({{"method", std::string(method)},
                                                 {"operationId", metadata.at("operation_id")},
                                                 {"traceId", metadata.at("trace_id")}}));
        } catch (...) {
            telemetry::log(telemetry::Severity::error, "rpc", "Write completion event publication failed",
                           std::array{telemetry::Field{"rpc.method", std::string(method)},
                                      telemetry::Field{"recode.result", std::string{"notification_error"}}});
        }
        if (!write_completed_hook_)
            return;
        try {
            write_completed_hook_(method, result);
        } catch (...) {
            telemetry::log(telemetry::Severity::error, "rpc", "Source invalidation event publication failed",
                           std::array{telemetry::Field{"rpc.method", std::string(method)},
                                      telemetry::Field{"recode.result", std::string{"notification_error"}}});
        }
    }

    /// Builds one protocol error response while retaining the caller's request ID.
    /// @param id Stable identity of the item to look up or change.
    /// @param error Failure value to format or propagate.
    /// @param metadata Metadata to associate with the generated artifact.
    [[nodiscard]] static JsonValue error_response(const JsonValue* id, const RpcError& error,
                                                  std::optional<JsonValue> metadata = std::nullopt) {
        JsonValue::Object error_object;
        error_object.emplace("code", error.code());
        error_object.emplace("message", std::string(error.what()));
        if (error.data())
            error_object.emplace("data", *error.data());
        JsonValue::Object response;
        response.emplace("jsonrpc", "2.0");
        response.emplace("id", id == nullptr ? JsonValue{} : *id);
        response.emplace("error", JsonValue{std::move(error_object)});
        if (metadata)
            response.emplace("recode", std::move(*metadata));
        return JsonValue{std::move(response)};
    }

    /// Framed transport used to read requests and publish responses.
    Transport& transport_;
    /// Method dispatcher that handles each decoded JSON-RPC request.
    Handler handler_;
    /// Allows explicitly audited read-only methods to overlap; writes and unclassified methods remain exclusive.
    std::shared_mutex dispatch_mutex_;
    /// Protects stdio response framing when background threads publish notifications concurrently.
    std::mutex transport_write_mutex_;
    /// Handles the HTTP-only notifications/next method when an HTTP listener is active.
    std::function<JsonValue(const JsonValue&)> notification_poller_;
    /// Mirrors published events into the HTTP listener's bounded replay queue.
    std::function<void(const JsonValue&)> notification_hook_;
    /// Optional callback invoked after a write request completes successfully.
    std::function<void(std::string_view, const JsonValue&)> write_completed_hook_;
    /// Counts malformed parsed envelopes so repeated input does not flood warning logs.
    std::atomic_uint64_t envelope_rejection_count_{};
    /// Counts invalid JSON bodies so parse diagnostics can retain spans while sampling logs.
    std::atomic_uint64_t invalid_json_diagnostic_count_{};
    /// Counts malformed stream framing while preserving a distinct span for each unusable body.
    std::atomic_uint64_t transport_read_failure_count_{};
};

} // namespace recode::runtime::rpc
