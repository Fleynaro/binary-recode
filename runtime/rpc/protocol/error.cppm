export module recode.runtime.rpc.protocol.error;

import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc {

/// Carries one stable JSON-RPC code, message, and optional structured data value.
class RpcError final : public std::runtime_error {
public:
    /// Creates a protocol or domain error while preserving its public wire diagnostics.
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
    std::int64_t code_;
    std::optional<JsonValue> data_;
};

} // namespace recode::runtime::rpc
