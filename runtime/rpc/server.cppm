export module recode.runtime.rpc.server;

import recode.runtime.rpc.json;
import recode.runtime.rpc.transport;
import recode.runtime.telemetry;
import recode.core.identifiers;
import std;

export namespace recode::runtime::rpc {

namespace core = recode::core;

/// Represents a JSON-RPC error that can be returned without losing its code or
/// structured diagnostic data.
class RpcError final : public std::runtime_error {
public:
    /// Creates a protocol/domain error with an optional JSON data value.
    RpcError(std::int64_t code, std::string message, std::optional<JsonValue> data = std::nullopt)
        : std::runtime_error(message), code_(code), data_(std::move(data)) {}

    /// Returns the JSON-RPC error code.
    [[nodiscard]] std::int64_t code() const noexcept {
        return code_;
    }

    /// Returns optional structured error data.
    [[nodiscard]] const std::optional<JsonValue>& data() const noexcept {
        return data_;
    }

private:
    std::int64_t code_;
    std::optional<JsonValue> data_;
};

/// Dispatches framed JSON-RPC requests in wire order while preserving response IDs.
class Server final {
public:
    using Handler = std::function<JsonValue(std::string_view method, const JsonValue& params)>;

    /// Binds one transport and one domain dispatch callback.
    Server(Transport& transport, Handler handler) : transport_(transport), handler_(std::move(handler)) {}

    /// Returns whether a method mutates backend state and must publish a completion event.
    [[nodiscard]] static bool is_write_method(std::string_view method) {
        static constexpr std::array write_methods{
            std::string_view{"workspace/initialize"},
            std::string_view{"project/create"},
            std::string_view{"project/close"},
            std::string_view{"analysis/start"},
            std::string_view{"instruction/delete"},
            std::string_view{"listing/bookmark/create"},
            std::string_view{"listing/bookmark/update"},
            std::string_view{"listing/bookmark/delete"},
            std::string_view{"listing/breakpoint/set"},
            std::string_view{"listing/settings/set"},
            std::string_view{"source/renameSymbol"},
            std::string_view{"source/setSymbolType"},
            std::string_view{"function/prototype/set"},
            std::string_view{"source/setEnumValue"},
            std::string_view{"source/setBitFieldSize"},
            std::string_view{"source/setComment"},
            std::string_view{"source/refreshEntity"},
            std::string_view{"type/create"},
            std::string_view{"type/update"},
            std::string_view{"type/delete"},
            std::string_view{"type/file/create"},
            std::string_view{"type/file/update"},
            std::string_view{"type/file/delete"},
            std::string_view{"search/delete"},
        };
        return std::ranges::find(write_methods, method) != write_methods.end();
    }

    /// Returns whether a write also changes generated files and requires source invalidation metadata.
    [[nodiscard]] static bool is_source_change_method(std::string_view method) {
        static constexpr std::array source_change_methods{
            std::string_view{"source/renameSymbol"},
            std::string_view{"source/setSymbolType"},
            std::string_view{"function/prototype/set"},
            std::string_view{"source/setEnumValue"},
            std::string_view{"source/setBitFieldSize"},
            std::string_view{"source/setComment"},
            std::string_view{"source/refreshEntity"},
            std::string_view{"type/create"},
            std::string_view{"type/update"},
            std::string_view{"type/delete"},
            std::string_view{"type/file/create"},
            std::string_view{"type/file/update"},
            std::string_view{"type/file/delete"},
        };
        return std::ranges::find(source_change_methods, method) != source_change_methods.end();
    }

    /// Reads and dispatches until clean input EOF under the provided service identity.
    [[nodiscard]] int run(std::string_view service_name = "recode-backend") {
        telemetry::initialize(service_name);
        while (true) {
            const auto body = transport_.read_body();
            if (!body)
                break;
            try {
                const auto request = JsonValue::parse(*body);
                if (const auto response = process(request, "stdio"))
                    transport_.write(*response);
            } catch (const RpcError& error) {
                transport_.log(error.what());
                transport_.write(error_response(nullptr, error));
            } catch (const std::exception& error) {
                transport_.log(error.what());
                transport_.write(error_response(nullptr, RpcError{-32700, error.what()}));
            }
        }
        return 0;
    }

    /// Processes one parsed request and returns a response without writing to the stdio transport.
    [[nodiscard]] std::optional<JsonValue> process(const JsonValue& request, std::string_view transport_name) {
        if (!request.is_object())
            return error_response(nullptr, RpcError{-32600, "JSON-RPC request must be an object"});
        const auto* version = request.find("jsonrpc");
        const auto* method = request.find("method");
        if (version == nullptr || !version->is_string() || version->string() != "2.0" || method == nullptr ||
            !method->is_string())
            return error_response(nullptr, RpcError{-32600, "invalid JSON-RPC envelope"});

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
        const auto context = telemetry::extract_context(traceparent, tracestate, core::OperationId{operation_text});
        telemetry::ContextScope operation_scope{context};
        const std::string method_name = method->string().substr(0, 128U);
        telemetry::Span span{"rpc.server", context.operation_id(), telemetry::SpanKind::server, "rpc", &context};
        span.attribute("rpc.system", "jsonrpc");
        span.attribute("rpc.method", method_name);
        span.attribute("rpc.transport", transport_name);
        const auto response_metadata = [&] {
            return object({{"trace_id", span.trace_id()}, {"operation_id", context.operation_id().value()}});
        };

        try {
            const auto result = handler_(method->string(), actual_params);
            span.result("ok");
            std::vector<telemetry::Field> completion_fields{
                telemetry::Field{"rpc.method", method_name},
                telemetry::Field{"recode.result", std::string{"ok"}},
            };
            const bool write_method = is_write_method(method_name);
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

                if (method_name == "source/renameSymbol") {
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

                if (method_name == "type/create" || method_name == "type/update") {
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
                           std::array{telemetry::Field{"rpc.method", method_name},
                                      telemetry::Field{"rpc.error.code", error.code()}});
            if (id == nullptr) {
                transport_.log(error.what());
                return std::nullopt;
            }
            return error_response(id, error, response_metadata());
        } catch (const std::exception&) {
            span.fail("Backend request raised an exception");
            telemetry::log(telemetry::Severity::error, "rpc", "Backend request raised an exception",
                           std::array{telemetry::Field{"rpc.method", method_name},
                                      telemetry::Field{"recode.error.type", std::string{"exception"}}});
            if (id == nullptr) {
                transport_.log("Backend notification handler failed");
                return std::nullopt;
            }
            return error_response(id, RpcError{-32001, "Backend request failed"}, response_metadata());
        } catch (...) {
            span.fail("Backend request raised a non-standard exception");
            telemetry::log(telemetry::Severity::error, "rpc", "Backend request raised a non-standard exception",
                           std::array{telemetry::Field{"rpc.method", method_name}});
            if (id == nullptr) {
                transport_.log("Backend notification handler failed");
                return std::nullopt;
            }
            return error_response(id, RpcError{-32001, "Backend request failed"}, response_metadata());
        }
    }

    /// Publishes a protocol notification after the underlying model is stable.
    void notify(std::string_view method, JsonValue params) {
        transport_.write(object({
            {"jsonrpc", "2.0"},
            {"method", std::string(method)},
            {"params", std::move(params)},
        }));
    }

    /// Registers a hook for successful writes before the request response is returned.
    void set_write_completed_hook(std::function<void(std::string_view, const JsonValue&)> hook) {
        write_completed_hook_ = std::move(hook);
    }

private:
    /// Publishes a write event without turning a committed mutation into a failed RPC on transport errors.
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

    Transport& transport_;
    Handler handler_;
    std::function<void(std::string_view, const JsonValue&)> write_completed_hook_;
};

} // namespace recode::runtime::rpc
