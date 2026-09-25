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

    /// Reads and dispatches until clean input EOF, returning a process status.
    [[nodiscard]] int run() {
        telemetry::initialize("recode-backend");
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
            telemetry::log(telemetry::Severity::debug, "rpc", "JSON-RPC request completed",
                           std::array{telemetry::Field{"rpc.method", method_name},
                                      telemetry::Field{"recode.result", std::string{"ok"}}});
            if (id == nullptr)
                return std::nullopt;
            if (after_response_)
                after_response_(method->string(), result);
            return object({{"jsonrpc", "2.0"}, {"id", *id}, {"result", result}, {"recode", response_metadata()}});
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

    /// Registers a hook invoked after a successful response frame is written.
    void set_after_response(std::function<void(std::string_view, const JsonValue&)> hook) {
        after_response_ = std::move(hook);
    }

private:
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
    std::function<void(std::string_view, const JsonValue&)> after_response_;
};

} // namespace recode::runtime::rpc
