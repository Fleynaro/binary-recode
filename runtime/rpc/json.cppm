// Module purpose: This module provides the RPC JSON value and serialization boundary, including strict parsing, so
// protocol handlers consume validated values rather than transport text.
module;

#include <nlohmann/json.hpp>

export module recode.runtime.rpc.json;

import std;

export namespace recode::runtime::rpc {

/// Owns one JSON value and provides the exact object/array operations required
/// by the runtime process adapter. Numeric values preserve integer request IDs
/// and ordinary floating-point settings independently.
class JsonValue final {
public:
    using Array = std::vector<JsonValue>;
    using Object = std::map<std::string, JsonValue, std::less<>>;
    using Storage = std::variant<std::nullptr_t, bool, std::int64_t, double, std::string, Array, Object>;

    /// Constructs JSON null.
    JsonValue() : storage_(nullptr) {}

    /// Constructs JSON null explicitly.
    JsonValue(std::nullptr_t /* Null marker selecting the JSON null storage alternative. */) : storage_(nullptr) {}

    /// Constructs a JSON boolean.
    /// @param value Boolean value to record or apply.
    JsonValue(bool value) : storage_(value) {}

    /// Constructs a JSON signed integer.
    /// @param value Signed integer stored as a JSON number.
    JsonValue(std::int64_t value) : storage_(value) {}

    /// Constructs a JSON floating-point number.
    /// @param value Floating-point number stored as a JSON number.
    JsonValue(double value) : storage_(value) {}

    /// Constructs a JSON string from a C string.
    /// @param value C-string text copied into a JSON string value.
    JsonValue(const char* value) : storage_(std::string(value)) {}

    /// Constructs a JSON string by taking ownership of its bytes.
    /// @param value Owned text transferred into a JSON string value.
    JsonValue(std::string value) : storage_(std::move(value)) {}

    /// Constructs a JSON array by taking ownership of its elements.
    /// @param value Array elements transferred into the JSON value.
    JsonValue(Array value) : storage_(std::move(value)) {}

    /// Constructs a JSON object by taking ownership of its members.
    /// @param value Object members transferred into the JSON value.
    JsonValue(Object value) : storage_(std::move(value)) {}

    /// Returns the immutable variant storage for serialization and inspection.
    [[nodiscard]] const Storage& storage() const noexcept {
        return storage_;
    }

    /// Returns true when this value is JSON null.
    [[nodiscard]] bool is_null() const noexcept {
        return std::holds_alternative<std::nullptr_t>(storage_);
    }

    /// Returns true when this value is a JSON object.
    [[nodiscard]] bool is_object() const noexcept {
        return std::holds_alternative<Object>(storage_);
    }

    /// Returns true when this value is a JSON array.
    [[nodiscard]] bool is_array() const noexcept {
        return std::holds_alternative<Array>(storage_);
    }

    /// Returns true when this value is a JSON string.
    [[nodiscard]] bool is_string() const noexcept {
        return std::holds_alternative<std::string>(storage_);
    }

    /// Returns true when this value is a JSON boolean.
    [[nodiscard]] bool is_boolean() const noexcept {
        return std::holds_alternative<bool>(storage_);
    }

    /// Returns true when this value is an integer or floating-point number.
    [[nodiscard]] bool is_number() const noexcept {
        return std::holds_alternative<std::int64_t>(storage_) || std::holds_alternative<double>(storage_);
    }

    /// Returns true only when the JSON token is stored as an integer instead of a floating-point number.
    /// Page offsets and limits use this distinction so `integer()` cannot silently truncate fractional input.
    [[nodiscard]] bool is_integer() const noexcept {
        return std::holds_alternative<std::int64_t>(storage_);
    }

    /// Returns a read-only JSON object, or throws when the value is not one.
    [[nodiscard]] const Object& object() const {
        return std::get<Object>(storage_);
    }

    /// Returns a mutable JSON object, or throws when the value is not one.
    [[nodiscard]] Object& object() {
        return std::get<Object>(storage_);
    }

    /// Returns a read-only JSON array, or throws when the value is not one.
    [[nodiscard]] const Array& array() const {
        return std::get<Array>(storage_);
    }

    /// Returns a mutable JSON array, or throws when the value is not one.
    [[nodiscard]] Array& array() {
        return std::get<Array>(storage_);
    }

    /// Returns a required object member and throws when it is absent.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] const JsonValue& at(std::string_view key) const {
        const auto& values = object();
        const auto found = values.find(key);
        if (found == values.end())
            throw std::out_of_range(std::format("JSON object member '{}' is missing", key));
        return found->second;
    }

    /// Returns a mutable required object member and throws when it is absent.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] JsonValue& at(std::string_view key) {
        auto& values = object();
        const auto found = values.find(key);
        if (found == values.end())
            throw std::out_of_range(std::format("JSON object member '{}' is missing", key));
        return found->second;
    }

    /// Returns an optional object member without changing the object.
    /// @param key Key identifying the attribute, header, or map entry to access.
    [[nodiscard]] const JsonValue* find(std::string_view key) const noexcept {
        if (!is_object())
            return nullptr;
        const auto iterator = object().find(key);
        return iterator == object().end() ? nullptr : &iterator->second;
    }

    /// Returns an optional mutable object member without changing the object structure.
    [[nodiscard]] JsonValue* find(std::string_view key) noexcept {
        if (!is_object())
            return nullptr;
        auto& mutable_object = std::get<Object>(storage_);
        const auto iterator = mutable_object.find(key);
        return iterator == mutable_object.end() ? nullptr : &iterator->second;
    }

    /// Converts a JSON string and throws when the value has another type.
    [[nodiscard]] const std::string& string() const {
        return std::get<std::string>(storage_);
    }

    /// Converts a JSON integer or in-range double by truncation and throws for other types or out-of-range values.
    [[nodiscard]] std::int64_t integer() const {
        if (const auto* value = std::get_if<std::int64_t>(&storage_))
            return *value;
        const auto floating = std::get<double>(storage_);
        constexpr double signed_limit = 9'223'372'036'854'775'808.0;
        if (!std::isfinite(floating) || floating < -signed_limit || floating >= signed_limit)
            throw std::out_of_range("JSON number is outside the signed integer range");
        return static_cast<std::int64_t>(floating);
    }

    /// Converts a JSON boolean and throws when the value has another type.
    [[nodiscard]] bool boolean() const {
        return std::get<bool>(storage_);
    }

    /// Parses one complete UTF-8 JSON document.
    /// @param source Source text to inspect or transform.
    [[nodiscard]] static JsonValue parse(std::string_view source);

    /// Validates that text contains exactly one JSON object without building a DOM.
    /// @param source Complete JSON text to validate; leading and trailing JSON whitespace is permitted.
    /// @return True when the complete document is a valid object, false for any other JSON value or malformed text.
    [[nodiscard]] static bool is_valid_object(std::string_view source);

    /// Serializes this value as compact UTF-8 JSON.
    [[nodiscard]] std::string stringify() const;

private:
    /// Parses one JSON document with strict trailing-content validation.
    class Parser;

    /// Storage location assigned to the represented variable or value.
    Storage storage_;
};

/// Creates a JSON object from a fixed list of key/value pairs.
/// @param values Ordered values supplied to the encoder or query.
[[nodiscard]] inline JsonValue object(std::initializer_list<std::pair<std::string, JsonValue>> values) {
    JsonValue::Object result;
    for (auto&& [key, value] : values)
        result.emplace(std::move(key), std::move(value));
    return JsonValue{std::move(result)};
}

} // namespace recode::runtime::rpc

namespace recode::runtime::rpc {

/// Implements JSON parsing and serialization while keeping the parser private
/// to the value module so RPC handlers cannot depend on parser internals.
class JsonValue::Parser final : public nlohmann::json_sax<nlohmann::json> {
public:
    /// Stores the source view without copying the framed request and converts SAX events into the stable JsonValue DOM.
    explicit Parser(std::string_view source) : source_(source) {}

    /// Parses exactly one JSON text and returns its representation-preserving DOM.
    [[nodiscard]] JsonValue document() {
        const bool parsed = nlohmann::json::sax_parse(source_.begin(), source_.end(), this,
                                                      nlohmann::json::input_format_t::json, true, false);
        if (!parsed)
            throw std::runtime_error(error_.empty() ? "invalid JSON document" : std::move(error_));
        if (!root_seen_ || !frames_.empty())
            throw std::runtime_error("JSON document did not produce one complete value");
        return std::move(root_);
    }

    /// Adds a JSON null scalar to the current container or document root.
    bool null() override {
        return add_value(JsonValue{});
    }

    /// Adds a JSON boolean scalar to the current container or document root.
    /// @param value Boolean value to record or apply.
    bool boolean(bool value) override {
        return add_value(JsonValue{value});
    }

    /// Preserves a signed integer exactly in the stable JsonValue variant.
    /// @param value Signed integer supplied by the JSON parser.
    bool number_integer(number_integer_t value) override {
        return add_value(JsonValue{static_cast<std::int64_t>(value)});
    }

    /// Keeps representable unsigned values exact and maps larger values to the legacy floating representation.
    /// @param value Unsigned integer supplied by the JSON parser.
    bool number_unsigned(number_unsigned_t value) override {
        constexpr auto maximum = static_cast<number_unsigned_t>((std::numeric_limits<std::int64_t>::max)());
        if (value <= maximum)
            return add_value(JsonValue{static_cast<std::int64_t>(value)});
        return add_value(JsonValue{static_cast<double>(value)});
    }

    /// Adds a finite parsed floating-point value without changing JsonValue's public storage type.
    /// @param value Finite floating-point number supplied by the JSON parser.
    /// @param source_text JSON numeric source text being converted to a floating-point value.
    bool number_float(number_float_t value, const string_t& source_text) override {
        static_cast<void>(source_text);
        return add_value(JsonValue{value});
    }

    /// Transfers one decoded UTF-8 string scalar into the current container or document root.
    /// @param value Decoded UTF-8 string supplied by the JSON parser.
    bool string(string_t& value) override {
        return add_value(JsonValue{std::move(value)});
    }

    /// Rejects binary SAX values because the RPC wire format is JSON text rather than CBOR or MessagePack.
    /// @param value Binary payload rejected because the RPC format accepts JSON text.
    bool binary(binary_t& value) override {
        static_cast<void>(value);
        return fail("binary values are not valid JSON text");
    }

    /// Begins an object frame whose members are accumulated before it is attached to its parent.
    /// @param element_count Number of elements represented by the encoded object.
    bool start_object(std::size_t element_count) override {
        static_cast<void>(element_count);
        Frame frame;
        frame.object_mode = true;
        frames_.push_back(std::move(frame));
        return true;
    }

    /// Records an object key and rejects duplicate names before parsing the duplicate value.
    /// @param value Object key decoded from the JSON input.
    bool key(string_t& value) override {
        if (frames_.empty() || !frames_.back().object_mode)
            return fail("object key appeared outside an object");
        auto& frame = frames_.back();
        if (frame.members.contains(value))
            return fail("duplicate object key");
        frame.pending_key = std::move(value);
        return true;
    }

    /// Completes the current object and attaches its DOM value to its parent container.
    bool end_object() override {
        if (frames_.empty() || !frames_.back().object_mode)
            return fail("object end appeared without an open object");
        if (frames_.back().pending_key)
            return fail("object ended before a member value");
        JsonValue value{std::move(frames_.back().members)};
        frames_.pop_back();
        return add_value(std::move(value));
    }

    /// Begins an array frame whose values are accumulated before it is attached to its parent.
    /// @param element_count Number of elements represented by the encoded object.
    bool start_array(std::size_t element_count) override {
        static_cast<void>(element_count);
        Frame frame;
        frame.object_mode = false;
        frames_.push_back(std::move(frame));
        return true;
    }

    /// Completes the current array and attaches its DOM value to its parent container.
    bool end_array() override {
        if (frames_.empty() || frames_.back().object_mode)
            return fail("array end appeared without an open array");
        JsonValue value{std::move(frames_.back().elements)};
        frames_.pop_back();
        return add_value(std::move(value));
    }

    /// Stores a sanitized parser position without copying input tokens into errors or logs.
    /// @param position Replay or source position at which the operation begins.
    /// @param last_token Last parsed token used to explain the JSON parse error.
    /// @param exception Exception value to format as a sanitized diagnostic.
    bool parse_error(std::size_t position, const std::string& last_token,
                     const nlohmann::detail::exception& exception) override {
        static_cast<void>(last_token);
        static_cast<void>(exception);
        if (error_.empty())
            error_ = "invalid JSON document at byte " + std::to_string(position);
        return false;
    }

private:
    /// Owns one unfinished object or array and its pending object key until the matching closing event.
    struct Frame final {
        /// Whether this parser frame collects object members instead of array elements.
        bool object_mode{};
        /// Array elements accumulated until the parser closes this array frame.
        JsonValue::Array elements;
        /// Object members accumulated until the parser closes this object frame.
        JsonValue::Object members;
        /// Object key awaiting the value that follows it in the input document.
        std::optional<std::string> pending_key;
    };

    /// Adds one completed scalar or container to its parent while enforcing a single document root.
    /// @param value JSON value to encode, validate, or store.
    [[nodiscard]] bool add_value(JsonValue value) {
        if (frames_.empty()) {
            if (root_seen_)
                return fail("JSON document contains more than one root value");
            root_ = std::move(value);
            root_seen_ = true;
            return true;
        }
        auto& frame = frames_.back();
        if (!frame.object_mode) {
            frame.elements.push_back(std::move(value));
            return true;
        }
        if (!frame.pending_key)
            return fail("object value appeared without a key");
        const bool inserted = frame.members.emplace(std::move(*frame.pending_key), std::move(value)).second;
        frame.pending_key.reset();
        return inserted || fail("duplicate object key");
    }

    /// Retains the first callback diagnostic and stops the library parser without echoing request data.
    /// @param message Message text to include in the diagnostic or log record.
    [[nodiscard]] bool fail(std::string message) {
        if (error_.empty())
            error_ = std::move(message);
        return false;
    }

    /// Non-owning view of the JSON input text used during parsing.
    std::string_view source_;
    /// Stack frames captured for the selected thread.
    std::vector<Frame> frames_;
    /// Value assembled at the root of the parsed JSON document.
    JsonValue root_;
    /// Whether the JSON parser has accepted a root value.
    bool root_seen_{};
    /// Failure details associated with the operation.
    std::string error_;
};

namespace {

/// Escapes one UTF-8 string for compact JSON output.
/// @param output Output destination or value produced by the operation.
/// @param value UTF-8 text to escape and append as a JSON string.
void append_escaped(std::string& output, std::string_view value) {
    output.push_back('"');
    constexpr std::array<char, 16> digits{'0', '1', '2', '3', '4', '5', '6', '7',
                                          '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    for (const unsigned char byte : value) {
        switch (byte) {
            case '"':
                output += "\\\"";
                break;
            case '\\':
                output += "\\\\";
                break;
            case '\b':
                output += "\\b";
                break;
            case '\f':
                output += "\\f";
                break;
            case '\n':
                output += "\\n";
                break;
            case '\r':
                output += "\\r";
                break;
            case '\t':
                output += "\\t";
                break;
            default:
                if (byte < 0x20U) {
                    output += "\\u00";
                    output.push_back(digits[byte >> 4U]);
                    output.push_back(digits[byte & 0x0fU]);
                } else {
                    output.push_back(static_cast<char>(byte));
                }
        }
    }
    output.push_back('"');
}

/// Serializes one JSON value recursively.
/// @param output Output destination or value produced by the operation.
/// @param value JSON value to encode, validate, or store.
void append_value(std::string& output, const JsonValue& value) {
    const auto& storage = value.storage();
    std::visit(
        [&](const auto& item) {
            using ValueType = std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<ValueType, std::nullptr_t>) {
                output += "null";
            } else if constexpr (std::is_same_v<ValueType, bool>) {
                output += item ? "true" : "false";
            } else if constexpr (std::is_same_v<ValueType, std::int64_t>) {
                output += std::to_string(item);
            } else if constexpr (std::is_same_v<ValueType, double>) {
                if (!std::isfinite(item))
                    throw std::runtime_error("cannot serialize non-finite JSON number");
                output += std::to_string(item);
            } else if constexpr (std::is_same_v<ValueType, std::string>) {
                append_escaped(output, item);
            } else if constexpr (std::is_same_v<ValueType, JsonValue::Array>) {
                output.push_back('[');
                for (std::size_t index = 0; index < item.size(); ++index) {
                    if (index != 0)
                        output.push_back(',');
                    append_value(output, item[index]);
                }
                output.push_back(']');
            } else if constexpr (std::is_same_v<ValueType, JsonValue::Object>) {
                output.push_back('{');
                std::size_t index = 0;
                for (const auto& [key, nested] : item) {
                    if (index++ != 0)
                        output.push_back(',');
                    append_escaped(output, key);
                    output.push_back(':');
                    append_value(output, nested);
                }
                output.push_back('}');
            }
        },
        storage);
}

} // namespace

/// Parses one complete UTF-8 JSON document.
/// @param source Source text to inspect or transform.
JsonValue JsonValue::parse(std::string_view source) {
    return Parser{source}.document();
}

/// Validates one object snapshot without allocating the object and member DOM used by `parse`.
/// @param source Complete JSON text to validate; leading and trailing JSON whitespace is permitted.
/// @return True only when one complete JSON object occupies the input.
bool JsonValue::is_valid_object(std::string_view source) {
    const auto first = source.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos || source[first] != '{')
        return false;
    return nlohmann::json::accept(source.begin(), source.end());
}

/// Serializes one JSON value to a compact UTF-8 document.
std::string JsonValue::stringify() const {
    std::string result;
    append_value(result, *this);
    return result;
}

} // namespace recode::runtime::rpc
