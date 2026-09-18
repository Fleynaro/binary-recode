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
    JsonValue(std::nullptr_t) : storage_(nullptr) {}

    /// Constructs a JSON boolean.
    JsonValue(bool value) : storage_(value) {}

    /// Constructs a JSON signed integer.
    JsonValue(std::int64_t value) : storage_(value) {}

    /// Constructs a JSON floating-point number.
    JsonValue(double value) : storage_(value) {}

    /// Constructs a JSON string from a C string.
    JsonValue(const char* value) : storage_(std::string(value)) {}

    /// Constructs a JSON string by taking ownership of its bytes.
    JsonValue(std::string value) : storage_(std::move(value)) {}

    /// Constructs a JSON array by taking ownership of its elements.
    JsonValue(Array value) : storage_(std::move(value)) {}

    /// Constructs a JSON object by taking ownership of its members.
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
    [[nodiscard]] const JsonValue& at(std::string_view key) const {
        return object().at(std::string(key));
    }

    /// Returns a mutable required object member and throws when it is absent.
    [[nodiscard]] JsonValue& at(std::string_view key) {
        return object().at(std::string(key));
    }

    /// Returns an optional object member without changing the object.
    [[nodiscard]] const JsonValue* find(std::string_view key) const noexcept {
        if (!is_object())
            return nullptr;
        const auto iterator = object().find(key);
        return iterator == object().end() ? nullptr : &iterator->second;
    }

    /// Converts a JSON string and throws when the value has another type.
    [[nodiscard]] const std::string& string() const {
        return std::get<std::string>(storage_);
    }

    /// Converts a JSON integer or integral double and throws otherwise.
    [[nodiscard]] std::int64_t integer() const {
        if (const auto* value = std::get_if<std::int64_t>(&storage_))
            return *value;
        return static_cast<std::int64_t>(std::get<double>(storage_));
    }

    /// Converts a JSON boolean and throws when the value has another type.
    [[nodiscard]] bool boolean() const {
        return std::get<bool>(storage_);
    }

    /// Parses one complete UTF-8 JSON document.
    [[nodiscard]] static JsonValue parse(std::string_view source);

    /// Serializes this value as compact UTF-8 JSON.
    [[nodiscard]] std::string stringify() const;

private:
    /// Parses one JSON document with strict trailing-content validation.
    class Parser;

    Storage storage_;
};

/// Creates a JSON object from a fixed list of key/value pairs.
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
class JsonValue::Parser final {
public:
    /// Stores the input view without copying the framed request body.
    explicit Parser(std::string_view source) : source_(source) {}

    /// Parses one complete JSON document.
    [[nodiscard]] JsonValue document() {
        skip_space();
        auto value = value_node();
        skip_space();
        if (position_ != source_.size())
            fail("unexpected trailing JSON content");
        return value;
    }

private:
    /// Parses a JSON value based on its leading byte.
    [[nodiscard]] JsonValue value_node() {
        skip_space();
        if (position_ >= source_.size())
            fail("unexpected end of JSON");
        switch (source_[position_]) {
            case '{':
                return object_node();
            case '[':
                return array_node();
            case '"':
                return JsonValue{string_node()};
            case 't':
                literal("true");
                return JsonValue{true};
            case 'f':
                literal("false");
                return JsonValue{false};
            case 'n':
                literal("null");
                return JsonValue{nullptr};
            default:
                return number_node();
        }
    }

    /// Parses an object and rejects duplicate keys.
    [[nodiscard]] JsonValue object_node() {
        expect('{');
        JsonValue::Object result;
        skip_space();
        if (consume('}'))
            return JsonValue{std::move(result)};
        while (true) {
            skip_space();
            if (position_ >= source_.size() || source_[position_] != '"')
                fail("object key expected");
            auto key = string_node();
            skip_space();
            expect(':');
            auto [iterator, inserted] = result.emplace(std::move(key), value_node());
            if (!inserted)
                fail("duplicate object key");
            skip_space();
            if (consume('}'))
                return JsonValue{std::move(result)};
            expect(',');
        }
    }

    /// Parses a JSON array.
    [[nodiscard]] JsonValue array_node() {
        expect('[');
        JsonValue::Array result;
        skip_space();
        if (consume(']'))
            return JsonValue{std::move(result)};
        while (true) {
            result.push_back(value_node());
            skip_space();
            if (consume(']'))
                return JsonValue{std::move(result)};
            expect(',');
        }
    }

    /// Parses a JSON string, including Unicode escape and surrogate pairs.
    [[nodiscard]] std::string string_node() {
        expect('"');
        std::string result;
        while (position_ < source_.size()) {
            const auto byte = static_cast<unsigned char>(source_[position_++]);
            if (byte == '"')
                return result;
            if (byte < 0x20U)
                fail("unescaped control character in string");
            if (byte != '\\') {
                result.push_back(static_cast<char>(byte));
                continue;
            }
            if (position_ >= source_.size())
                fail("unterminated string escape");
            switch (source_[position_++]) {
                case '"':
                    result.push_back('"');
                    break;
                case '\\':
                    result.push_back('\\');
                    break;
                case '/':
                    result.push_back('/');
                    break;
                case 'b':
                    result.push_back('\b');
                    break;
                case 'f':
                    result.push_back('\f');
                    break;
                case 'n':
                    result.push_back('\n');
                    break;
                case 'r':
                    result.push_back('\r');
                    break;
                case 't':
                    result.push_back('\t');
                    break;
                case 'u':
                    append_code_point(result, unicode_escape());
                    break;
                default:
                    fail("unsupported string escape");
            }
        }
        fail("unterminated JSON string");
    }

    /// Parses one or two UTF-16 escape units and returns a Unicode scalar.
    [[nodiscard]] std::uint32_t unicode_escape() {
        const auto first = hex_quad();
        if (first >= 0xd800U && first <= 0xdbffU) {
            if (position_ + 6U > source_.size() || source_[position_] != '\\' || source_[position_ + 1U] != 'u')
                fail("high surrogate is missing its low surrogate");
            position_ += 2U;
            const auto second = hex_quad();
            if (second < 0xdc00U || second > 0xdfffU)
                fail("invalid low surrogate");
            return 0x10000U + ((first - 0xd800U) << 10U) + (second - 0xdc00U);
        }
        if (first >= 0xdc00U && first <= 0xdfffU)
            fail("unexpected low surrogate");
        return first;
    }

    /// Reads one four-digit hexadecimal Unicode escape.
    [[nodiscard]] std::uint32_t hex_quad() {
        if (position_ + 4U > source_.size())
            fail("truncated Unicode escape");
        std::uint32_t value = 0;
        for (std::size_t index = 0; index < 4U; ++index) {
            const auto digit = hex_digit(source_[position_++]);
            if (!digit)
                fail("invalid Unicode escape");
            value = (value << 4U) | *digit;
        }
        return value;
    }

    /// Appends one Unicode scalar encoded as UTF-8.
    static void append_code_point(std::string& output, std::uint32_t code_point) {
        if (code_point <= 0x7fU) {
            output.push_back(static_cast<char>(code_point));
        } else if (code_point <= 0x7ffU) {
            output.push_back(static_cast<char>(0xc0U | (code_point >> 6U)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        } else if (code_point <= 0xffffU) {
            output.push_back(static_cast<char>(0xe0U | (code_point >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        } else if (code_point <= 0x10ffffU) {
            output.push_back(static_cast<char>(0xf0U | (code_point >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        } else {
            fail_static("invalid Unicode scalar");
        }
    }

    /// Parses a JSON number while rejecting malformed exponent/fraction forms.
    [[nodiscard]] JsonValue number_node() {
        const auto start = position_;
        if (position_ < source_.size() && source_[position_] == '-')
            ++position_;
        if (position_ >= source_.size() || !std::isdigit(static_cast<unsigned char>(source_[position_])))
            fail("invalid JSON value");
        if (source_[position_] == '0') {
            ++position_;
        } else {
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_])))
                ++position_;
        }
        bool floating = false;
        if (position_ < source_.size() && source_[position_] == '.') {
            floating = true;
            ++position_;
            const auto fraction_start = position_;
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_])))
                ++position_;
            if (fraction_start == position_)
                fail("JSON fraction requires digits");
        }
        if (position_ < source_.size() && (source_[position_] == 'e' || source_[position_] == 'E')) {
            floating = true;
            ++position_;
            if (position_ < source_.size() && (source_[position_] == '+' || source_[position_] == '-'))
                ++position_;
            const auto exponent_start = position_;
            while (position_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[position_])))
                ++position_;
            if (exponent_start == position_)
                fail("JSON exponent requires digits");
        }
        const auto token = source_.substr(start, position_ - start);
        try {
            if (!floating) {
                std::int64_t value{};
                const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);
                if (error == std::errc{} && end == token.data() + token.size())
                    return JsonValue{value};
            }
            return JsonValue{std::stod(std::string(token))};
        } catch (const std::exception&) {
            fail("JSON number is out of range");
        }
    }

    /// Consumes a literal token.
    void literal(std::string_view value) {
        if (source_.substr(position_, value.size()) != value)
            fail("invalid JSON literal");
        position_ += value.size();
    }

    /// Consumes one required punctuation character.
    void expect(char value) {
        if (position_ >= source_.size() || source_[position_++] != value)
            fail("invalid JSON syntax");
    }

    /// Consumes a punctuation character when it is present.
    [[nodiscard]] bool consume(char value) {
        if (position_ < source_.size() && source_[position_] == value) {
            ++position_;
            return true;
        }
        return false;
    }

    /// Skips JSON whitespace.
    void skip_space() {
        while (position_ < source_.size() && std::isspace(static_cast<unsigned char>(source_[position_])))
            ++position_;
    }

    /// Reports a parse failure with a source position.
    [[noreturn]] void fail(std::string_view message) const {
        throw std::runtime_error(std::string(message) + " at byte " + std::to_string(position_));
    }

    /// Reports a parse failure from a static helper.
    [[noreturn]] static void fail_static(std::string_view message) {
        throw std::runtime_error(std::string(message));
    }

    /// Converts one hexadecimal character to a nibble.
    [[nodiscard]] static std::optional<std::uint32_t> hex_digit(char value) {
        if (value >= '0' && value <= '9')
            return static_cast<std::uint32_t>(value - '0');
        if (value >= 'a' && value <= 'f')
            return static_cast<std::uint32_t>(value - 'a' + 10);
        if (value >= 'A' && value <= 'F')
            return static_cast<std::uint32_t>(value - 'A' + 10);
        return std::nullopt;
    }

    std::string_view source_;
    std::size_t position_{};
};

namespace {

/// Escapes one UTF-8 string for compact JSON output.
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
JsonValue JsonValue::parse(std::string_view source) {
    return Parser{source}.document();
}

/// Serializes one JSON value to a compact UTF-8 document.
std::string JsonValue::stringify() const {
    std::string result;
    append_value(result, *this);
    return result;
}

} // namespace recode::runtime::rpc
