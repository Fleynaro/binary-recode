// Module purpose: This module validates and converts shared RPC parameters so endpoint handlers receive checked inputs
// and report malformed requests consistently.
export module recode.runtime.rpc.protocol.parameters;

import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import std;

export namespace recode::runtime::rpc::protocol {

/// Returns a required non-empty string member after enforcing its wire-size limit.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param maximum_length Maximum number of characters accepted for the string.
[[nodiscard]] std::string required_string(const JsonValue& params, std::string_view key,
                                          std::size_t maximum_length = 32'768U) {
    const auto* value = params.find(key);
    if (value == nullptr || !value->is_string() || value->string().empty() || value->string().size() > maximum_length)
        throw RpcError{-32602, std::string{key} + " must be a non-empty string within the supported length"};
    return value->string();
}

/// Returns an optional string member, using the fallback for absent or null values.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param fallback Fallback value used when the preferred value is unavailable.
/// @param maximum_length Maximum number of characters accepted for the string.
[[nodiscard]] std::string optional_string(const JsonValue& params, std::string_view key, std::string fallback = {},
                                          std::size_t maximum_length = 32'768U) {
    const auto* value = params.find(key);
    if (value == nullptr || value->is_null())
        return fallback;
    if (!value->is_string() || value->string().size() > maximum_length)
        throw RpcError{-32602, std::string{key} + " must be a string within the supported length"};
    return value->string();
}

/// Returns an optional boolean member without accepting strings or numeric coercions.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param fallback Whether the operation should use its fallback behavior.
[[nodiscard]] bool optional_boolean(const JsonValue& params, std::string_view key, bool fallback) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_boolean())
        throw RpcError{-32602, std::string{key} + " must be a boolean"};
    return value->boolean();
}

/// Returns an optional non-negative integer no greater than the caller's domain limit.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param fallback Fallback value used when the preferred value is unavailable.
/// @param maximum Maximum number of values to return or inspect.
[[nodiscard]] std::uint64_t optional_bounded_integer(const JsonValue& params, std::string_view key,
                                                     std::uint64_t fallback, std::uint64_t maximum) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_number())
        throw RpcError{-32602, std::string{key} + " must be an integer"};

    std::uint64_t integer{};
    if (const auto* signed_value = std::get_if<std::int64_t>(&value->storage())) {
        if (*signed_value < 0)
            throw RpcError{-32602, std::string{key} + " must be between 0 and " + std::to_string(maximum)};
        integer = static_cast<std::uint64_t>(*signed_value);
    } else {
        const auto floating = std::get<double>(value->storage());
        constexpr double unsigned_limit = 18'446'744'073'709'551'616.0;
        if (!std::isfinite(floating) || floating < 0.0 || std::trunc(floating) != floating ||
            floating >= unsigned_limit)
            throw RpcError{-32602, std::string{key} + " must be an integer"};
        integer = static_cast<std::uint64_t>(floating);
    }

    if (integer > maximum)
        throw RpcError{-32602, std::string{key} + " must be between 0 and " + std::to_string(maximum)};
    return integer;
}

/// Parses an optional full-width unsigned value from decimal text without losing precision.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param fallback Fallback value used when the preferred value is unavailable.
[[nodiscard]] std::uint64_t optional_unsigned_decimal(const JsonValue& params, std::string_view key,
                                                      std::uint64_t fallback) {
    const auto* value = params.find(key);
    if (value == nullptr)
        return fallback;
    if (!value->is_string() || value->string().empty() || value->string().size() > 20U)
        throw RpcError{-32602, std::string{key} + " must be a decimal uint64 string"};
    std::uint64_t parsed{};
    const auto& digits = value->string();
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), parsed, 10);
    if (error != std::errc{} || end != digits.data() + digits.size())
        throw RpcError{-32602, std::string{key} + " must be a decimal uint64 string"};
    return parsed;
}

/// Returns a required object member and rejects missing or differently typed fields.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
[[nodiscard]] const JsonValue::Object& required_object(const JsonValue& params, std::string_view key) {
    const auto* value = params.find(key);
    if (value == nullptr || !value->is_object())
        throw RpcError{-32602, std::string{key} + " must be an object"};
    return value->object();
}

/// Returns a required array member after enforcing inclusive element-count bounds.
/// @param params JSON-RPC parameter object supplied by the caller.
/// @param key Key identifying the attribute, header, or map entry to access.
/// @param minimum_size Minimum number of elements required in the JSON array.
/// @param maximum_size Maximum number of elements accepted in the JSON array.
[[nodiscard]] const JsonValue::Array& required_array(const JsonValue& params, std::string_view key,
                                                     std::size_t minimum_size = 0U,
                                                     std::size_t maximum_size = 65'536U) {
    const auto* value = params.find(key);
    if (value == nullptr || !value->is_array())
        throw RpcError{-32602, std::string{key} + " must be an array"};
    if (value->array().size() < minimum_size || value->array().size() > maximum_size)
        throw RpcError{-32602, std::string{key} + " must contain between " + std::to_string(minimum_size) + " and " +
                                   std::to_string(maximum_size) + " entries"};
    return value->array();
}

} // namespace recode::runtime::rpc::protocol
