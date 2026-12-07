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

    /// Parses only durable fields required for generated source, discarding debugger-only graphs and trimming P-Code
    /// operations to exact call provenance while still validating the complete JSON token stream.
    /// @param source Complete durable artifact JSON text.
    [[nodiscard]] static JsonValue parse_source_materialization(std::string_view source);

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
    enum class Mode : std::uint8_t { full, source_materialization };

    /// Stores the source view without copying the framed request and converts SAX events into the stable JsonValue DOM.
    explicit Parser(std::string_view source, Mode mode = Mode::full) : source_(source), mode_(mode) {}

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
        initialize_child_frame(frame);
        frames_.push_back(std::move(frame));
        return true;
    }

    /// Records an object key and rejects duplicate names before parsing the duplicate value.
    /// @param value Object key decoded from the JSON input.
    bool key(string_t& value) override {
        if (frames_.empty())
            return fail("object key appeared outside an object");
        auto& frame = frames_.back();
        if (frame.discarded)
            return true;
        if (!frame.object_mode)
            return fail("object key appeared outside an object");
        if (!frame.skip_next_value && frame.members.contains(value))
            return fail("duplicate object key");
        frame.skip_next_value = mode_ == Mode::source_materialization && !keep_source_member(frame.context, value);
        frame.pending_key = std::move(value);
        return true;
    }

    /// Completes the current object and attaches its DOM value to its parent container.
    bool end_object() override {
        if (frames_.empty() || !frames_.back().object_mode)
            return fail("object end appeared without an open object");
        if (frames_.back().discarded) {
            frames_.pop_back();
            return true;
        }
        if (frames_.back().pending_key)
            return fail("object ended before a member value");
        const auto context = frames_.back().context;
        JsonValue value{std::move(frames_.back().members)};
        frames_.pop_back();
        if (mode_ == Mode::source_materialization && context == SourceContext::pcode_operation) {
            const auto* opcode = value.find("opcode");
            if (opcode != nullptr && opcode->is_string()) {
                const auto& name = opcode->string();
                const auto* inputs = value.find("inputVarnodes");
                // Keep only source-relevant operations. In native display spelling PTRADD is "+";
                // the third operand distinguishes it from an ordinary two-input integer addition.
                const bool pointer_add = name == "PTRADD" || name == "ptradd" ||
                    (name == "+" && inputs && inputs->is_array() && inputs->array().size() == 3U);
                const bool memory_access = name == "LOAD" || name == "load" || name == "STORE" || name == "store";
                if (!pointer_add && !memory_access && name != "CALL" && name != "CALLIND" &&
                    name != "call" && name != "callind")
                    return true;
            }
        }
        return add_value(std::move(value));
    }

    /// Begins an array frame whose values are accumulated before it is attached to its parent.
    /// @param element_count Number of elements represented by the encoded object.
    bool start_array(std::size_t element_count) override {
        static_cast<void>(element_count);
        Frame frame;
        frame.object_mode = false;
        initialize_child_frame(frame);
        frames_.push_back(std::move(frame));
        return true;
    }

    /// Completes the current array and attaches its DOM value to its parent container.
    bool end_array() override {
        if (frames_.empty() || frames_.back().object_mode)
            return fail("array end appeared without an open array");
        if (frames_.back().discarded) {
            frames_.pop_back();
            return true;
        }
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
    enum class SourceContext : std::uint8_t {
        ordinary,
        root,
        rpc_build_input,
        markup_nodes,
        markup_node,
        pcode_operations,
        pcode_operation,
    };

    /// Owns one unfinished object or array and its pending object key until the matching closing event.
    struct Frame final {
        /// Whether this parser frame collects object members instead of array elements.
        bool object_mode{};
        /// True when this frame's value was omitted from the source-only DOM.
        bool discarded{};
        /// True when the current object member's value is intentionally omitted.
        bool skip_next_value{};
        /// Source-only structural role used to retain the small set of fields the renderer consumes.
        SourceContext context{SourceContext::ordinary};
        /// Array elements accumulated until the parser closes this array frame.
        JsonValue::Array elements;
        /// Object members accumulated until the parser closes this object frame.
        JsonValue::Object members;
        /// Object key awaiting the value that follows it in the input document.
        std::optional<std::string> pending_key;
    };

    /// Selects the bounded source-relevant subtrees while still parsing the complete durable JSON document.
    void initialize_child_frame(Frame& child) {
        if (mode_ != Mode::source_materialization)
            return;
        if (frames_.empty()) {
            child.context = SourceContext::root;
            return;
        }
        auto& parent = frames_.back();
        if (parent.discarded || parent.skip_next_value) {
            child.discarded = true;
            if (parent.skip_next_value) {
                parent.skip_next_value = false;
                parent.pending_key.reset();
            }
            return;
        }
        const auto key = parent.pending_key ? std::string_view{*parent.pending_key} : std::string_view{};
        if (parent.context == SourceContext::root && key == "rpcBuildInput")
            child.context = SourceContext::rpc_build_input;
        else if (parent.context == SourceContext::rpc_build_input && parent.object_mode && key == "markupNodes")
            child.context = SourceContext::markup_nodes;
        else if (parent.context == SourceContext::rpc_build_input && parent.object_mode && key == "pcodeOperations")
            child.context = SourceContext::pcode_operations;
        else if (!parent.object_mode && parent.context == SourceContext::markup_nodes)
            child.context = SourceContext::markup_node;
        else if (!parent.object_mode && parent.context == SourceContext::pcode_operations)
            child.context = SourceContext::pcode_operation;
    }

    /// Returns whether one member belongs in the source-only durable view.
    [[nodiscard]] static bool keep_source_member(SourceContext context, std::string_view key) noexcept {
        switch (context) {
            case SourceContext::root:
                return key == "readRevision" || key == "recoveredSignature" || key == "rpcArtifact" ||
                       key == "rpcBuildInput";
            case SourceContext::rpc_build_input:
                return key == "version" || key == "cSource" || key == "hasHiddenReturnParameter" ||
                       key == "hiddenReturnParameterName" || key == "markupNodes" || key == "varnodes" ||
                       key == "recoveredVariables" || key == "pcodeOperations";
            case SourceContext::markup_node:
                return key == "varnodeRef";
            case SourceContext::pcode_operation:
                return key == "opcode" || key == "addressSpace" || key == "address" ||
                       key == "callTargetSpace" || key == "callTargetAddress" ||
                       key == "inputVarnodes" || key == "outputVarnode";
            case SourceContext::ordinary:
            case SourceContext::markup_nodes:
            case SourceContext::pcode_operations:
                return true;
        }
        return true;
    }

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
        if (frame.discarded)
            return true;
        if (!frame.object_mode) {
            frame.elements.push_back(std::move(value));
            return true;
        }
        if (!frame.pending_key)
            return fail("object value appeared without a key");
        if (frame.skip_next_value) {
            frame.pending_key.reset();
            frame.skip_next_value = false;
            return true;
        }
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
    /// Optional internal projection for source-only materialization of durable artifacts.
    Mode mode_{Mode::full};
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

/// Copies only the bounded source-builder projection of a durable artifact.
/// The decompilation snapshot can contain hundreds of megabytes of debugger-only JSON. The previous SAX filter
/// discarded those values after nlohmann had already tokenized and decoded every string and number. This scanner
/// validates their JSON structure while walking the bytes once, and sends only renderer inputs to the DOM parser.
class SourceMaterializationProjector final {
public:
    explicit SourceMaterializationProjector(std::string_view source) : source_(source) {
        output_.reserve(std::min<std::size_t>(source.size(), 1U * 1024U * 1024U));
    }

    /// Returns compact JSON with only the fields used by source materialization.
    [[nodiscard]] std::string project() {
        skip_whitespace();
        if (position_ >= source_.size() || source_[position_] != '{')
            throw std::runtime_error("source materialization artifact root must be an object");
        project_object(Context::root);
        skip_whitespace();
        if (position_ != source_.size())
            fail();
        return std::move(output_);
    }

private:
    enum class Context : std::uint8_t {
        ordinary, root, rpc_artifact, rpc_build_input, markup_nodes, markup_node, pcode_operations, pcode_operation
    };

    /// Skips JSON whitespace without allocating token strings.
    void skip_whitespace() noexcept {
        while (position_ < source_.size()) {
            const char value = source_[position_];
            if (value != ' ' && value != '\t' && value != '\r' && value != '\n')
                break;
            ++position_;
        }
    }

    /// Throws a sanitized parse diagnostic without copying any part of the durable artifact into the message.
    [[noreturn]] void fail() const {
        throw std::runtime_error("invalid JSON document at byte " + std::to_string(position_));
    }

    /// Validates and advances over one JSON string token while retaining no decoded copy.
    void skip_string() {
        if (position_ >= source_.size() || source_[position_] != '"')
            fail();
        ++position_;
        while (position_ < source_.size()) {
            const auto value = static_cast<unsigned char>(source_[position_++]);
            if (value == '"')
                return;
            if (value < 0x20U)
                fail();
            if (value != '\\')
                continue;
            if (position_ >= source_.size())
                fail();
            const char escape = source_[position_++];
            if (escape == '"' || escape == '\\' || escape == '/' || escape == 'b' || escape == 'f' ||
                escape == 'n' || escape == 'r' || escape == 't')
                continue;
            if (escape != 'u' || source_.size() - position_ < 4U)
                fail();
            for (std::size_t digit = 0U; digit < 4U; ++digit) {
                const char code = source_[position_++];
                if (!((code >= '0' && code <= '9') || (code >= 'a' && code <= 'f') ||
                      (code >= 'A' && code <= 'F')))
                    fail();
            }
        }
        fail();
    }

    /// Checks an unescaped canonical JSON member key against a source-builder field name.
    [[nodiscard]] bool key_equals(std::size_t begin, std::size_t end, std::string_view key) const noexcept {
        if (end < begin + 2U || source_[begin] != '"' || source_[end - 1U] != '"' ||
            end - begin - 2U != key.size())
            return false;
        return source_.substr(begin + 1U, key.size()) == key;
    }

    /// Determines whether an object member is part of the bounded source projection.
    [[nodiscard]] static Context child_context(Context parent, std::size_t key_begin, std::size_t key_end,
                                               const SourceMaterializationProjector& projector) noexcept {
        const auto matches = [&](std::string_view key) { return projector.key_equals(key_begin, key_end, key); };
        switch (parent) {
            case Context::root:
                if (matches("readRevision") || matches("recoveredSignature"))
                    return Context::ordinary;
                if (matches("rpcArtifact"))
                    return Context::rpc_artifact;
                return matches("rpcBuildInput") ? Context::rpc_build_input : Context::ordinary;
            case Context::rpc_artifact:
                return Context::ordinary;
            case Context::rpc_build_input:
                if (matches("version") || matches("cSource") || matches("hasHiddenReturnParameter") ||
                    matches("hiddenReturnParameterName") || matches("varnodes") ||
                    matches("recoveredVariables"))
                    return Context::ordinary;
                if (matches("markupNodes"))
                    return Context::markup_nodes;
                return matches("pcodeOperations") ? Context::pcode_operations : Context::ordinary;
            case Context::markup_node:
                return matches("varnodeRef") ? Context::ordinary : Context::ordinary;
            case Context::pcode_operation:
                return Context::ordinary;
            case Context::ordinary:
            case Context::markup_nodes:
            case Context::pcode_operations:
                return Context::ordinary;
        }
        return Context::ordinary;
    }

    /// Returns whether a member should be copied in the current structural context.
    [[nodiscard]] static bool keep_member(Context context, std::size_t key_begin, std::size_t key_end,
                                          const SourceMaterializationProjector& projector) noexcept {
        const auto matches = [&](std::string_view key) { return projector.key_equals(key_begin, key_end, key); };
        switch (context) {
            case Context::root:
                return matches("readRevision") || matches("recoveredSignature") || matches("rpcArtifact") ||
                       matches("rpcBuildInput");
            case Context::rpc_artifact:
                // Source-only file publication reads the cached source/ABI/local-type projection and exact callee
                // dependencies. Debugger graph, CFG, instruction-map and global arrays are rebuilt from native
                // rpcBuildInput only when required; parsing them on the common source-text path is wasted work.
                return matches("schemaVersion") || matches("source") || matches("hasHiddenReturnParameter") ||
                       matches("cLinkage") || matches("signature") || matches("calleeDependencies") ||
                       matches("highPcodeLocalVariables") || matches("sourceLocalTypes");
            case Context::rpc_build_input:
                return matches("version") || matches("cSource") || matches("hasHiddenReturnParameter") ||
                       matches("hiddenReturnParameterName") || matches("markupNodes") || matches("varnodes") ||
                    matches("recoveredVariables") || matches("pcodeOperations");
            case Context::markup_node:
                return matches("varnodeRef");
            case Context::pcode_operation:
                return matches("opcode") || matches("addressSpace") || matches("address") ||
                       matches("callTargetSpace") || matches("callTargetAddress") ||
                       matches("inputVarnodes") || matches("outputVarnode");
            case Context::ordinary:
            case Context::markup_nodes:
            case Context::pcode_operations:
                return true;
        }
        return true;
    }

    /// Projects one object, copying selected raw member values and structurally skipping the rest.
    void project_object(Context context) {
        if (position_ >= source_.size() || source_[position_] != '{')
            fail();
        ++position_;
        output_.push_back('{');
        skip_whitespace();
        if (position_ < source_.size() && source_[position_] == '}') {
            ++position_;
            output_.push_back('}');
            return;
        }
        bool first = true;
        for (;;) {
            skip_whitespace();
            const auto key_begin = position_;
            skip_string();
            const auto key_end = position_;
            skip_whitespace();
            if (position_ >= source_.size() || source_[position_++] != ':')
                fail();
            skip_whitespace();
            if (keep_member(context, key_begin, key_end, *this)) {
                if (!first)
                    output_.push_back(',');
                first = false;
                output_.append(source_.substr(key_begin, key_end - key_begin));
                output_.push_back(':');
                project_value(child_context(context, key_begin, key_end, *this));
            } else {
                skip_value();
            }
            skip_whitespace();
            if (position_ >= source_.size())
                fail();
            const char delimiter = source_[position_++];
            if (delimiter == '}') {
                output_.push_back('}');
                return;
            }
            if (delimiter != ',')
                fail();
        }
    }

    /// Projects arrays containing markup or P-Code objects; unrelated arrays are copied as bounded raw spans.
    void project_array(Context context) {
        if (position_ >= source_.size() || source_[position_] != '[')
            fail();
        ++position_;
        output_.push_back('[');
        skip_whitespace();
        if (position_ < source_.size() && source_[position_] == ']') {
            ++position_;
            output_.push_back(']');
            return;
        }
        bool first = true;
        for (;;) {
            skip_whitespace();
            if (!first)
                output_.push_back(',');
            first = false;
            if (context == Context::markup_nodes && position_ < source_.size() && source_[position_] == '{')
                project_object(Context::markup_node);
            else if (context == Context::pcode_operations && position_ < source_.size() &&
                     source_[position_] == '{')
                project_object(Context::pcode_operation);
            else
                project_value(Context::ordinary);
            skip_whitespace();
            if (position_ >= source_.size())
                fail();
            const char delimiter = source_[position_++];
            if (delimiter == ']') {
                output_.push_back(']');
                return;
            }
            if (delimiter != ',')
                fail();
        }
    }

    /// Copies a useful value, recursively projecting only the durable source-renderer inputs.
    void project_value(Context context) {
        skip_whitespace();
        if ((context == Context::rpc_artifact || context == Context::rpc_build_input) &&
            position_ < source_.size() && source_[position_] == '{') {
            project_object(context);
            return;
        }
        if ((context == Context::markup_nodes || context == Context::pcode_operations) &&
            position_ < source_.size() && source_[position_] == '[') {
            project_array(context);
            return;
        }
        if ((context == Context::markup_node || context == Context::pcode_operation) &&
            position_ < source_.size() && source_[position_] == '{') {
            project_object(context);
            return;
        }
        const auto begin = position_;
        skip_value();
        output_.append(source_.substr(begin, position_ - begin));
    }

    /// Validates and skips one complete JSON value without allocating decoded strings or numeric tokens.
    void skip_value(std::size_t depth = 0U) {
        constexpr std::size_t maximum_depth = 512U;
        if (depth > maximum_depth)
            fail();
        skip_whitespace();
        if (position_ >= source_.size())
            fail();
        const char value = source_[position_];
        if (value == '"') {
            skip_string();
            return;
        }
        if (value == '{') {
            ++position_;
            skip_whitespace();
            if (position_ < source_.size() && source_[position_] == '}') {
                ++position_;
                return;
            }
            for (;;) {
                skip_whitespace();
                skip_string();
                skip_whitespace();
                if (position_ >= source_.size() || source_[position_++] != ':')
                    fail();
                skip_value(depth + 1U);
                skip_whitespace();
                if (position_ >= source_.size())
                    fail();
                const char delimiter = source_[position_++];
                if (delimiter == '}')
                    return;
                if (delimiter != ',')
                    fail();
            }
        }
        if (value == '[') {
            ++position_;
            skip_whitespace();
            if (position_ < source_.size() && source_[position_] == ']') {
                ++position_;
                return;
            }
            for (;;) {
                skip_value(depth + 1U);
                skip_whitespace();
                if (position_ >= source_.size())
                    fail();
                const char delimiter = source_[position_++];
                if (delimiter == ']')
                    return;
                if (delimiter != ',')
                    fail();
            }
        }
        if (source_.substr(position_, 4U) == "true") {
            position_ += 4U;
            return;
        }
        if (source_.substr(position_, 5U) == "false") {
            position_ += 5U;
            return;
        }
        if (source_.substr(position_, 4U) == "null") {
            position_ += 4U;
            return;
        }
        skip_number();
    }

    /// Validates the JSON number grammar directly on the source view.
    void skip_number() {
        const auto digits = [this] {
            const auto begin = position_;
            while (position_ < source_.size() && source_[position_] >= '0' && source_[position_] <= '9')
                ++position_;
            return position_ != begin;
        };
        if (position_ < source_.size() && source_[position_] == '-')
            ++position_;
        if (position_ >= source_.size())
            fail();
        if (source_[position_] == '0') {
            ++position_;
            if (position_ < source_.size() && source_[position_] >= '0' && source_[position_] <= '9')
                fail();
        } else if (source_[position_] >= '1' && source_[position_] <= '9') {
            if (!digits())
                fail();
        } else {
            fail();
        }
        if (position_ < source_.size() && source_[position_] == '.') {
            ++position_;
            if (!digits())
                fail();
        }
        if (position_ < source_.size() && (source_[position_] == 'e' || source_[position_] == 'E')) {
            ++position_;
            if (position_ < source_.size() && (source_[position_] == '+' || source_[position_] == '-'))
                ++position_;
            if (!digits())
                fail();
        }
    }

    std::string_view source_;
    std::size_t position_{};
    std::string output_;
};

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

/// Parses the bounded source-generation projection of one durable artifact.
JsonValue JsonValue::parse_source_materialization(std::string_view source) {
    const auto projected = SourceMaterializationProjector{source}.project();
    return Parser{projected, Parser::Mode::source_materialization}.document();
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
