// Module purpose: This module defines stable JSON-RPC error values and conversion rules, keeping client-visible failure
// categories consistent across endpoints.
export module recode.runtime.rpc.protocol.error;

import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc {

/// Carries one stable JSON-RPC code, message, and optional structured data value.
class RpcError final : public std::runtime_error {
public:
    /// Creates a protocol or domain error while preserving its public wire diagnostics.
    /// @param code Error or diagnostic code to include in the response.
    /// @param message Message text to include in the diagnostic or log record.
    /// @param data Optional JSON error data returned to the RPC caller.
    RpcError(std::int64_t code, std::string message, std::optional<JsonValue> data = std::nullopt)
        : std::runtime_error(message), code_(code), data_(std::move(data)) {}

    /// Returns the JSON-RPC error code that the server serializes on the wire.
    [[nodiscard]] std::int64_t code() const noexcept {
        return code_;
    }

    /// Returns the optional structured data object associated with this error.
    [[nodiscard]] const std::optional<JsonValue>& data() const noexcept {
        return data_;
    }

private:
    /// JSON-RPC error code returned to the client.
    std::int64_t code_;
    /// Data object or payload defined by the command.
    std::optional<JsonValue> data_;
};

} // namespace recode::runtime::rpc
