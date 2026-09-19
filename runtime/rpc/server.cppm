export module recode.runtime.rpc.server;

import recode.runtime.rpc.json;
import recode.runtime.rpc.transport;
import std;

export namespace recode::runtime::rpc {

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

/// Dispatches framed JSON-RPC requests while preserving response IDs and
/// serializing mutations through the caller-provided handler.
class Server final {
public:
    using Handler = std::function<JsonValue(std::string_view method, const JsonValue& params)>;

    /// Binds one transport and one domain dispatch callback.
    Server(Transport& transport, Handler handler) : transport_(transport), handler_(std::move(handler)) {}

    /// Reads and dispatches until clean input EOF, returning a process status.
    [[nodiscard]] int run() {
        std::vector<std::jthread> workers;
        while (true) {
            const auto body = transport_.read_body();
            if (!body)
                return 0;
            try {
                const auto request = JsonValue::parse(*body);
                // Request handlers own their response write. Transport output
                // locking keeps frames intact while allowing searches and
                // lifecycle requests to complete out of order.
                workers.emplace_back([this, request]() { dispatch(request); });
                if (workers.size() > 128U) {
                    workers.front().join();
                    workers.erase(workers.begin());
                }
            } catch (const RpcError& error) {
                transport_.log(error.what());
                write_error(nullptr, error);
            } catch (const std::exception& error) {
                transport_.log(error.what());
                write_error(nullptr, RpcError{-32700, error.what()});
            }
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
    /// Validates and dispatches one parsed request envelope.
    void dispatch(const JsonValue& request) {
        if (!request.is_object())
            throw RpcError{-32600, "JSON-RPC request must be an object"};
        const auto* version = request.find("jsonrpc");
        const auto* method = request.find("method");
        if (version == nullptr || !version->is_string() || version->string() != "2.0" || method == nullptr ||
            !method->is_string())
            throw RpcError{-32600, "invalid JSON-RPC envelope"};
        const auto* id = request.find("id");
        const auto* params = request.find("params");
        const JsonValue empty_params{JsonValue::Object{}};
        const auto& actual_params = params == nullptr ? empty_params : *params;
        try {
            const auto result = handler_(method->string(), actual_params);
            if (id != nullptr) {
                transport_.write(object({{"jsonrpc", "2.0"}, {"id", *id}, {"result", result}}));
                if (after_response_)
                    after_response_(method->string(), result);
            }
        } catch (const RpcError& error) {
            if (id != nullptr)
                write_error(id, error);
            else
                transport_.log(error.what());
        } catch (const std::exception& error) {
            if (id != nullptr)
                write_error(id, RpcError{-32001, error.what()});
            else
                transport_.log(error.what());
        }
    }

    /// Writes one protocol error while retaining the caller's request ID.
    void write_error(const JsonValue* id, const RpcError& error) {
        JsonValue::Object error_object;
        error_object.emplace("code", error.code());
        error_object.emplace("message", std::string(error.what()));
        if (error.data())
            error_object.emplace("data", *error.data());
        JsonValue::Object response;
        response.emplace("jsonrpc", "2.0");
        response.emplace("id", id == nullptr ? JsonValue{} : *id);
        response.emplace("error", JsonValue{std::move(error_object)});
        transport_.write(JsonValue{std::move(response)});
    }

    Transport& transport_;
    Handler handler_;
    std::function<void(std::string_view, const JsonValue&)> after_response_;
};

} // namespace recode::runtime::rpc
