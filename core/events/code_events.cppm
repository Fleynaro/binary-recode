// Module purpose: This module creates typed event drafts for instruction, basic-block, and code changes, preserving
// facts required to rebuild listing projections.
export module recode.core.events.code;

import std;
import recode.core.events.event;
import recode.core.events.schema_registry;
import recode.core.digest;
import recode.core.diagnostics;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.operand;
import recode.core.processor_context;

namespace recode::core::events::code_event_detail {

/// Parses an unsigned decimal listing field without accepting whitespace, signs, or trailing characters.
/// @param fields Complete decoded event field map.
/// @param key Exact field name to parse.
/// @return Parsed value, or an event-corruption diagnostic when the field is absent or malformed.
[[nodiscard]] inline Result<std::uint64_t> unsigned_field(const std::map<std::string, std::string>& fields,
                                                          std::string_view key) {
    const auto found = fields.find(std::string{key});
    if (found == fields.end() || found->second.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot is missing numeric field " + std::string{key}));
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
    if (error != std::errc{} || end != found->second.data() + found->second.size())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot contains an invalid unsigned field"));
    return value;
}

/// Parses a signed decimal operand-object field while preserving the full signed range.
/// @param fields Complete decoded event field map.
/// @param key Exact field name to parse.
/// @return Parsed value, or an event-corruption diagnostic when the field is absent or malformed.
[[nodiscard]] inline Result<std::int64_t> signed_field(const std::map<std::string, std::string>& fields,
                                                       std::string_view key) {
    const auto found = fields.find(std::string{key});
    if (found == fields.end() || found->second.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot is missing signed field " + std::string{key}));
    std::int64_t value{};
    const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
    if (error != std::errc{} || end != found->second.data() + found->second.size())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot contains an invalid signed field"));
    return value;
}

/// Parses a strict one-character boolean field used by the listing wire format.
/// @param fields Complete decoded event field map.
/// @param key Exact field name to parse.
/// @return Boolean value, or an event-corruption diagnostic when the field is absent or not `0`/`1`.
[[nodiscard]] inline Result<bool> boolean_field(const std::map<std::string, std::string>& fields, std::string_view key) {
    const auto found = fields.find(std::string{key});
    if (found == fields.end() || (found->second != "0" && found->second != "1"))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot contains an invalid boolean field " + std::string{key}));
    return found->second == "1";
}

/// Decodes a canonical even-length hexadecimal field into bytes.
/// @param encoded Lowercase or uppercase hexadecimal representation.
/// @return Decoded bytes, or an event-corruption diagnostic for malformed text.
[[nodiscard]] inline Result<std::vector<std::uint8_t>> decode_hex(std::string_view encoded) {
    if ((encoded.size() % 2U) != 0U)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot contains an odd-length hexadecimal field"));
    const auto digit = [](char value) -> std::optional<std::uint8_t> {
        if (value >= '0' && value <= '9')
            return static_cast<std::uint8_t>(value - '0');
        if (value >= 'a' && value <= 'f')
            return static_cast<std::uint8_t>(value - 'a' + 10);
        if (value >= 'A' && value <= 'F')
            return static_cast<std::uint8_t>(value - 'A' + 10);
        return std::nullopt;
    };
    std::vector<std::uint8_t> result;
    result.reserve(encoded.size() / 2U);
    for (std::size_t index{}; index < encoded.size(); index += 2U) {
        const auto high = digit(encoded[index]);
        const auto low = digit(encoded[index + 1U]);
        if (!high || !low)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "Listing snapshot contains invalid hexadecimal bytes"));
        result.push_back(static_cast<std::uint8_t>((*high << 4U) | *low));
    }
    return result;
}

/// Appends one already ordered field using the canonical compact event escaping rules.
/// @param payload Destination payload buffer.
/// @param key Field name in canonical lexical order.
/// @param value Field value to escape and append.
inline void append_encoded_field(std::string& payload, std::string_view key, std::string_view value) {
    payload.append(key);
    payload.push_back('=');
    for (const auto character : value) {
        if (character == '\\' || character == ';' || character == '=')
            payload.push_back('\\');
        payload.push_back(character);
    }
    payload.push_back(';');
}

/// Formats an integer directly into a caller-owned key buffer without allocating a temporary decimal string.
/// @param output Destination key buffer.
/// @param value Unsigned or signed integer to format.
template <typename Integer>
inline void append_decimal(std::string& output, Integer value) {
    std::array<char, 32> buffer{};
    const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    if (error == std::errc{})
        output.append(buffer.data(), end);
}

/// Formats one integer field directly into the payload without constructing an owned decimal value.
/// @param payload Destination payload buffer.
/// @param key Field name in canonical lexical order.
/// @param value Integer to format.
template <typename Integer>
inline void append_decimal_field(std::string& payload, std::string_view key, Integer value) {
    std::array<char, 32> buffer{};
    const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
    if (error == std::errc{})
        append_encoded_field(payload, key, std::string_view{buffer.data(), static_cast<std::size_t>(end - buffer.data())});
}

/// Formats a present optional integer field or appends the empty value used by the listing snapshot schema.
/// @param payload Destination payload buffer.
/// @param key Field name in canonical lexical order.
/// @param present Whether the value exists.
/// @param value Integer value to append when present.
template <typename Integer>
inline void append_optional_decimal_field(std::string& payload, std::string_view key, bool present, Integer value) {
    if (present) {
        append_decimal_field(payload, key, value);
        return;
    }
    append_encoded_field(payload, key, {});
}

/// Returns whether two nonnegative integers sort by their decimal spellings in ascending byte order.
/// @param left First key suffix.
/// @param right Second key suffix.
/// @return True when `std::to_string(left)` is lexically smaller than `std::to_string(right)`.
[[nodiscard]] inline bool decimal_lexical_less(std::size_t left, std::size_t right) noexcept {
    const auto leading_divisor = [](std::size_t value) {
        std::size_t divisor{1U};
        while (value / divisor >= 10U)
            divisor *= 10U;
        return divisor;
    };
    auto left_divisor = leading_divisor(left);
    auto right_divisor = leading_divisor(right);
    while (left_divisor != 0U && right_divisor != 0U) {
        const auto left_digit = left / left_divisor % 10U;
        const auto right_digit = right / right_divisor % 10U;
        if (left_digit != right_digit)
            return left_digit < right_digit;
        left_divisor /= 10U;
        right_divisor /= 10U;
    }
    return left_divisor == 0U && right_divisor != 0U;
}

} // namespace recode::core::events::code_event_detail

export namespace recode::core::events {

/// Active schema for complete point-in-time instruction listing snapshots.
inline constexpr std::uint32_t listing_state_event_schema_version{event_schema_versions::listing_state_changed};
/// Active schema for user-authored instruction overlay events.
inline constexpr std::uint32_t instruction_override_event_schema_version{
    event_schema_versions::instruction_override_changed};
/// Active schema for listing-scope publication event payloads.
inline constexpr std::uint32_t listing_chunk_published_event_schema_version{
    event_schema_versions::listing_chunk_published};
/// Active schema for listing-scope invalidation event payloads.
inline constexpr std::uint32_t listing_chunk_unpublished_event_schema_version{
    event_schema_versions::listing_chunk_unpublished};

/// Encodes binary instruction data into the delimiter-safe hexadecimal event representation.
/// @param bytes Bytes to render as hexadecimal text.
/// @return Lowercase hexadecimal text with two digits per byte.
[[nodiscard]] inline std::string encode_hex(const std::vector<std::uint8_t>& bytes) {
    std::string result;
    result.reserve(bytes.size() * 2U);
    constexpr std::array<char, 16> digits{'0', '1', '2', '3', '4', '5', '6', '7',
                                          '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'};
    for (const auto byte : bytes) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0fU]);
    }
    return result;
}

/// Encodes every non-derived instruction listing fact into a bounded key/value snapshot.
/// @param instruction Decoded instruction whose typed operands and control-flow metadata must survive replay.
/// @return Escaped schema-two payload shared by point events, chunk snapshots, and user instruction overrides.
[[nodiscard]] inline std::string listing_state_payload(const Instruction& instruction) {
    using code_event_detail::append_decimal;
    using code_event_detail::append_decimal_field;
    using code_event_detail::append_encoded_field;
    using code_event_detail::append_optional_decimal_field;
    using code_event_detail::decimal_lexical_less;

    // The hot migration path serializes millions of instructions. Build the same sorted key/value wire format
    // directly instead of allocating a tree node and owned key/value strings for every field of every instruction.
    std::string payload;
    payload.reserve(256U + instruction.mnemonic.size() + instruction.assembly.size() +
                    instruction.architecture.size() + instruction.provenance.size() +
                    instruction.operands.size() * 512U);
    append_decimal_field(payload, "address", instruction.key.address.offset);
    append_encoded_field(payload, "architecture", instruction.architecture);
    append_encoded_field(payload, "assembly", instruction.assembly);
    const auto encoded_bytes = encode_hex(instruction.bytes.values());
    append_encoded_field(payload, "bytes", encoded_bytes);
    append_encoded_field(payload, "flow_fallthrough", instruction.flow.has_fallthrough ? "1" : "0");
    append_optional_decimal_field(payload, "flow_indirect_offset", instruction.flow.indirect_target.has_value(),
                                  instruction.flow.indirect_target ? instruction.flow.indirect_target->offset : 0U);
    append_encoded_field(payload, "flow_indirect_present", instruction.flow.indirect_target ? "1" : "0");
    append_optional_decimal_field(payload, "flow_indirect_size", instruction.flow.indirect_target.has_value(),
                                  instruction.flow.indirect_target ? instruction.flow.indirect_target->size : 0U);
    append_encoded_field(payload, "flow_indirect_space",
                         instruction.flow.indirect_target ? instruction.flow.indirect_target->space.name() : "");
    append_decimal_field(payload, "flow_kind", std::to_underlying(instruction.flow.kind));
    append_optional_decimal_field(payload, "flow_target", instruction.flow.target.has_value(),
                                  instruction.flow.target ? instruction.flow.target->offset : 0U);
    append_encoded_field(payload, "flow_target_present", instruction.flow.target ? "1" : "0");
    append_encoded_field(payload, "flow_target_space",
                         instruction.flow.target ? instruction.flow.target->space.name() : "");
    append_encoded_field(payload, "flow_terminal", instruction.flow.terminal ? "1" : "0");
    append_encoded_field(payload, "id", instruction.key.entity.value());
    const auto encoded_mask = encode_hex(instruction.instruction_mask);
    append_encoded_field(payload, "instruction_mask", encoded_mask);
    append_decimal_field(payload, "length", instruction.length);
    append_encoded_field(payload, "mnemonic", instruction.mnemonic);

    if (instruction.operands.size() > 256U) {
        // Schema validation rejects more than 256 operands; preserve the legacy encoder's deterministic representation
        // for malformed oversized values so validation continues to report the same downstream diagnostic.
        return encode_fields([&] {
            std::map<std::string, std::string> fields = decode_fields(payload);
            fields.emplace("operand_count", std::to_string(instruction.operands.size()));
            fields.emplace("pcode_count", std::to_string(instruction.pcode.operations.size()));
            fields.emplace("provenance", instruction.provenance);
            fields.emplace("space", instruction.key.address.space.name());
            fields.emplace("version", "2");
            for (std::size_t index{}; index < instruction.operands.size(); ++index) {
                const auto& operand = instruction.operands[index];
                const auto prefix = "operand." + std::to_string(index) + ".";
                fields.emplace(prefix + "text", operand.text);
                fields.emplace(prefix + "kind", std::to_string(std::to_underlying(operand.kind)));
                fields.emplace(prefix + "scalar_present", operand.scalar ? "1" : "0");
                fields.emplace(prefix + "scalar_value", operand.scalar ? std::to_string(operand.scalar->value) : "");
                fields.emplace(prefix + "scalar_width", operand.scalar ? std::to_string(operand.scalar->bit_width) : "");
                fields.emplace(prefix + "scalar_signed", operand.scalar ? (operand.scalar->signed_value ? "1" : "0") : "");
                fields.emplace(prefix + "scalar_address", operand.scalar ? (operand.scalar->address_value ? "1" : "0") : "");
                fields.emplace(prefix + "scalar_relocated", operand.scalar ? (operand.scalar->relocated ? "1" : "0") : "");
                fields.emplace(prefix + "address_present", operand.address ? "1" : "0");
                fields.emplace(prefix + "address_space", operand.address ? operand.address->space.name() : "");
                fields.emplace(prefix + "address_offset", operand.address ? std::to_string(operand.address->offset) : "");
                fields.emplace(prefix + "register_present", operand.register_value ? "1" : "0");
                fields.emplace(prefix + "register_name", operand.register_value ? operand.register_value->name : "");
                fields.emplace(prefix + "register_storage_space", operand.register_value ? operand.register_value->storage.space.name() : "");
                fields.emplace(prefix + "register_storage_offset", operand.register_value ? std::to_string(operand.register_value->storage.offset) : "");
                fields.emplace(prefix + "register_storage_size", operand.register_value ? std::to_string(operand.register_value->storage.size) : "");
                fields.emplace(prefix + "register_display_name", operand.register_value ? operand.register_value->display_name : "");
                fields.emplace(prefix + "register_parent_present", operand.register_value && operand.register_value->parent ? "1" : "0");
                fields.emplace(prefix + "register_parent", operand.register_value && operand.register_value->parent ? *operand.register_value->parent : "");
                fields.emplace(prefix + "register_bit_offset", operand.register_value ? std::to_string(operand.register_value->bit_offset) : "");
                fields.emplace(prefix + "register_bit_size", operand.register_value ? std::to_string(operand.register_value->bit_size) : "");
                fields.emplace(prefix + "value_mask", encode_hex(operand.value_mask));
                fields.emplace(prefix + "object_count", std::to_string(operand.objects.size()));
                for (std::size_t object_index{}; object_index < operand.objects.size(); ++object_index) {
                    const auto& object = operand.objects[object_index];
                    const auto object_prefix = prefix + "object." + std::to_string(object_index) + ".";
                    fields.emplace(object_prefix + "kind", std::to_string(std::to_underlying(object.kind)));
                    fields.emplace(object_prefix + "value", std::to_string(object.value));
                    fields.emplace(object_prefix + "whole_scalar", object.whole_scalar ? "1" : "0");
                    fields.emplace(object_prefix + "address_scalar", object.address_scalar ? "1" : "0");
                    fields.emplace(object_prefix + "relocated", object.relocated ? "1" : "0");
                }
            }
            return fields;
        }());
    }

    std::array<std::size_t, 256U> operand_order{};
    for (std::size_t index{}; index < instruction.operands.size(); ++index)
        operand_order[index] = index;
    std::sort(operand_order.begin(), operand_order.begin() +
                  static_cast<std::ptrdiff_t>(instruction.operands.size()), decimal_lexical_less);
    std::string key;
    key.reserve(96U);
    for (std::size_t order_index{}; order_index < instruction.operands.size(); ++order_index) {
        const auto index = operand_order[order_index];
        const auto& operand = instruction.operands[index];
        const auto& scalar = operand.scalar;
        const auto& address = operand.address;
        const auto& reg = operand.register_value;
        key.assign("operand.");
        append_decimal(key, index);
        key.push_back('.');
        const auto prefix_size = key.size();
        const auto append_operand_field = [&](std::string_view suffix, std::string_view value) {
            key.resize(prefix_size);
            key.append(suffix);
            append_encoded_field(payload, key, value);
        };
        const auto append_operand_number = [&](std::string_view suffix, auto value) {
            key.resize(prefix_size);
            key.append(suffix);
            append_decimal_field(payload, key, value);
        };
        const auto append_operand_optional_number = [&](std::string_view suffix, bool present, auto value) {
            key.resize(prefix_size);
            key.append(suffix);
            code_event_detail::append_optional_decimal_field(payload, key, present, value);
        };
        append_operand_optional_number("address_offset", address.has_value(), address ? address->offset : 0U);
        append_operand_field("address_present", address ? "1" : "0");
        append_operand_field("address_space", address ? address->space.name() : "");
        append_operand_number("kind", std::to_underlying(operand.kind));
        std::array<std::size_t, 256U> object_order{};
        std::vector<std::size_t> oversized_object_order;
        std::span<std::size_t> ordered_objects;
        if (operand.objects.size() <= object_order.size()) {
            ordered_objects = std::span{object_order}.first(operand.objects.size());
        } else {
            oversized_object_order.resize(operand.objects.size());
            ordered_objects = oversized_object_order;
        }
        for (std::size_t object_index{}; object_index < ordered_objects.size(); ++object_index)
            ordered_objects[object_index] = object_index;
        std::sort(ordered_objects.begin(), ordered_objects.end(), decimal_lexical_less);
        for (const auto object_index : ordered_objects) {
            const auto& object = operand.objects[object_index];
            key.resize(prefix_size);
            key.append("object.");
            append_decimal(key, object_index);
            key.push_back('.');
            const auto object_prefix_size = key.size();
            key.append("address_scalar");
            append_encoded_field(payload, key, object.address_scalar ? "1" : "0");
            key.resize(object_prefix_size);
            key.append("kind");
            append_decimal_field(payload, key, std::to_underlying(object.kind));
            key.resize(object_prefix_size);
            key.append("relocated");
            append_encoded_field(payload, key, object.relocated ? "1" : "0");
            key.resize(object_prefix_size);
            key.append("value");
            append_decimal_field(payload, key, object.value);
            key.resize(object_prefix_size);
            key.append("whole_scalar");
            append_encoded_field(payload, key, object.whole_scalar ? "1" : "0");
        }
        append_operand_number("object_count", operand.objects.size());
        append_operand_optional_number("register_bit_offset", reg.has_value(), reg ? reg->bit_offset : 0U);
        append_operand_optional_number("register_bit_size", reg.has_value(), reg ? reg->bit_size : 0U);
        append_operand_field("register_display_name", reg ? std::string_view{reg->display_name} : std::string_view{});
        append_operand_field("register_name", reg ? std::string_view{reg->name} : std::string_view{});
        append_operand_field("register_parent", reg && reg->parent ? std::string_view{*reg->parent} : std::string_view{});
        append_operand_field("register_parent_present", reg && reg->parent ? "1" : "0");
        append_operand_field("register_present", reg ? "1" : "0");
        append_operand_optional_number("register_storage_offset", reg.has_value(), reg ? reg->storage.offset : 0U);
        append_operand_optional_number("register_storage_size", reg.has_value(), reg ? reg->storage.size : 0U);
        append_operand_field("register_storage_space", reg ? std::string_view{reg->storage.space.name()} : std::string_view{});
        append_operand_field("scalar_address", scalar ? (scalar->address_value ? "1" : "0") : "");
        append_operand_field("scalar_present", scalar ? "1" : "0");
        append_operand_field("scalar_relocated", scalar ? (scalar->relocated ? "1" : "0") : "");
        append_operand_field("scalar_signed", scalar ? (scalar->signed_value ? "1" : "0") : "");
        append_operand_optional_number("scalar_value", scalar.has_value(), scalar ? scalar->value : 0U);
        append_operand_optional_number("scalar_width", scalar.has_value(), scalar ? scalar->bit_width : 0U);
        append_operand_field("text", operand.text);
        const auto encoded_value_mask = encode_hex(operand.value_mask);
        append_operand_field("value_mask", encoded_value_mask);
    }
    append_decimal_field(payload, "operand_count", instruction.operands.size());
    append_decimal_field(payload, "pcode_count", instruction.pcode.operations.size());
    append_encoded_field(payload, "provenance", instruction.provenance);
    append_encoded_field(payload, "space", instruction.key.address.space.name());
    append_encoded_field(payload, "version", "2");
    return payload;
}

/// Compares the persisted Listing facts used by analyzer promotion without building a wire payload.
///
/// The compatibility adapter uses encoded payloads to compare decoded instructions against an existing snapshot,
/// while deliberately ignoring decoder-derived P-code counts and hash-derived operand-object values. Preserve those
/// comparison semantics without allocating and sorting temporary field strings for every instruction.
/// @param left First instruction snapshot.
/// @param right Second instruction snapshot.
/// @return True when canonical Listing facts match under analyzer-promotion comparison semantics.
[[nodiscard]] inline bool listing_state_equivalent_for_reconciliation(const Instruction& left,
                                                                      const Instruction& right) {
    if (left.key != right.key || left.length != right.length || left.bytes != right.bytes ||
        left.mnemonic != right.mnemonic || left.assembly != right.assembly ||
        left.instruction_mask != right.instruction_mask || left.architecture != right.architecture ||
        left.flow.kind != right.flow.kind || left.flow.target != right.flow.target ||
        left.flow.indirect_target != right.flow.indirect_target ||
        left.flow.has_fallthrough != right.flow.has_fallthrough || left.flow.terminal != right.flow.terminal ||
        left.provenance != right.provenance || left.operands.size() != right.operands.size()) {
        return false;
    }

    for (std::size_t operand_index{}; operand_index < left.operands.size(); ++operand_index) {
        const auto& left_operand = left.operands[operand_index];
        const auto& right_operand = right.operands[operand_index];
        if (left_operand.text != right_operand.text || left_operand.kind != right_operand.kind ||
            left_operand.scalar != right_operand.scalar || left_operand.address != right_operand.address ||
            left_operand.value_mask != right_operand.value_mask ||
            left_operand.objects.size() != right_operand.objects.size() ||
            left_operand.register_value.has_value() != right_operand.register_value.has_value()) {
            return false;
        }
        if (left_operand.register_value) {
            const auto& left_register = *left_operand.register_value;
            const auto& right_register = *right_operand.register_value;
            if (left_register.name != right_register.name || left_register.storage != right_register.storage ||
                left_register.display_name != right_register.display_name ||
                left_register.parent != right_register.parent ||
                left_register.bit_offset != right_register.bit_offset ||
                left_register.bit_size != right_register.bit_size) {
                return false;
            }
        }
        for (std::size_t object_index{}; object_index < left_operand.objects.size(); ++object_index) {
            const auto& left_object = left_operand.objects[object_index];
            const auto& right_object = right_operand.objects[object_index];
            if (left_object.kind != right_object.kind || left_object.whole_scalar != right_object.whole_scalar ||
                left_object.address_scalar != right_object.address_scalar ||
                left_object.relocated != right_object.relocated) {
                return false;
            }
        }
    }
    return true;
}

/// Validates the exact schema-two instruction snapshot, including all optional operand and flow subrecords.
/// @param fields Decoded key/value payload to validate before projection or SQLite materialization.
/// @return True only when identifiers, values, bounded counts, enums, and exact field membership are valid.
[[nodiscard]] inline bool has_supported_listing_state_fields_v2(
    const std::map<std::string, std::string>& fields) {
    static constexpr auto fixed_fields = std::to_array<std::string_view>({
        "version", "id", "space", "address", "length", "mnemonic", "assembly", "bytes", "instruction_mask",
        "architecture", "provenance", "flow_kind", "flow_fallthrough", "flow_terminal", "flow_target_present",
        "flow_target_space", "flow_target", "flow_indirect_present", "flow_indirect_space", "flow_indirect_offset",
        "flow_indirect_size", "pcode_count", "operand_count"});
    const auto unsigned_value = [&](std::string_view key) -> std::optional<std::uint64_t> {
        const auto found = fields.find(std::string{key});
        if (found == fields.end() || found->second.empty())
            return std::nullopt;
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(found->second.data(), found->second.data() + found->second.size(), value);
        if (error != std::errc{} || end != found->second.data() + found->second.size())
            return std::nullopt;
        return value;
    };
    const auto flag = [&](std::string_view key) {
        const auto found = fields.find(std::string{key});
        return found != fields.end() && (found->second == "0" || found->second == "1");
    };
    const auto present = [&](std::string_view key) -> std::optional<bool> {
        const auto found = fields.find(std::string{key});
        if (found == fields.end() || (found->second != "0" && found->second != "1"))
            return std::nullopt;
        return found->second == "1";
    };
    const auto expected_text = [&](std::set<std::string>& expected, std::string_view prefix,
                                   std::span<const std::string_view> suffixes) {
        for (const auto suffix : suffixes)
            expected.emplace(std::string{prefix} + std::string{suffix});
    };
    std::set<std::string> expected;
    for (const auto key : fixed_fields)
        expected.emplace(key);
    if (!std::ranges::all_of(fixed_fields, [&](std::string_view key) { return fields.contains(std::string{key}); }) ||
        fields.at("version") != "2" || fields.at("id").empty() || fields.at("space").empty() ||
        !unsigned_value("address") || !unsigned_value("length") || *unsigned_value("length") == 0U ||
        *unsigned_value("length") > 1'048'576U ||
        !unsigned_value("pcode_count") || !unsigned_value("operand_count") || *unsigned_value("operand_count") > 256U ||
        !unsigned_value("flow_kind") || *unsigned_value("flow_kind") > std::to_underlying(FlowKind::return_op) ||
        !flag("flow_fallthrough") || !flag("flow_terminal") || !flag("flow_target_present") ||
        !flag("flow_indirect_present"))
        return false;
    const auto target_present = present("flow_target_present");
    const auto indirect_present = present("flow_indirect_present");
    if (!target_present || !indirect_present ||
        (*target_present ? fields.at("flow_target_space").empty() || !unsigned_value("flow_target")
                         : !fields.at("flow_target_space").empty() || !fields.at("flow_target").empty()) ||
        (*indirect_present ? fields.at("flow_indirect_space").empty() || !unsigned_value("flow_indirect_offset") ||
                                 !unsigned_value("flow_indirect_size")
                           : !fields.at("flow_indirect_space").empty() || !fields.at("flow_indirect_offset").empty() ||
                                 !fields.at("flow_indirect_size").empty()))
        return false;
    const auto bytes = code_event_detail::decode_hex(fields.at("bytes"));
    const auto mask = code_event_detail::decode_hex(fields.at("instruction_mask"));
    if (!bytes || !mask)
        return false;
    static constexpr auto operand_fields = std::to_array<std::string_view>({
        "text", "kind", "scalar_present", "scalar_value", "scalar_width", "scalar_signed", "scalar_address",
        "scalar_relocated", "address_present", "address_space", "address_offset", "register_present", "register_name",
        "register_storage_space", "register_storage_offset", "register_storage_size", "register_display_name",
        "register_parent_present", "register_parent", "register_bit_offset", "register_bit_size", "value_mask",
        "object_count"});
    static constexpr auto object_fields = std::to_array<std::string_view>(
        {"kind", "value", "whole_scalar", "address_scalar", "relocated"});
    std::uint64_t total_object_count{};
    for (std::uint64_t index{}; index < *unsigned_value("operand_count"); ++index) {
        const auto prefix = "operand." + std::to_string(index) + ".";
        expected_text(expected, prefix, operand_fields);
        if (!std::ranges::all_of(operand_fields, [&](std::string_view suffix) {
                return fields.contains(prefix + std::string{suffix});
            }))
            return false;
        const auto kind = unsigned_value(prefix + "kind");
        const auto scalar = present(prefix + "scalar_present");
        const auto address = present(prefix + "address_present");
        const auto reg = present(prefix + "register_present");
        const auto parent = present(prefix + "register_parent_present");
        const auto object_count = unsigned_value(prefix + "object_count");
        if (!kind || *kind > std::to_underlying(OperandKind::address) || !scalar || !address || !reg || !parent ||
            !object_count || *object_count > 1024U - total_object_count ||
            !flag(prefix + "register_parent_present"))
            return false;
        total_object_count += *object_count;
        if (*scalar) {
            if (!unsigned_value(prefix + "scalar_value") || !unsigned_value(prefix + "scalar_width") ||
                !flag(prefix + "scalar_signed") || !flag(prefix + "scalar_address") ||
                !flag(prefix + "scalar_relocated"))
                return false;
        } else if (!fields.at(prefix + "scalar_value").empty() || !fields.at(prefix + "scalar_width").empty() ||
                   !fields.at(prefix + "scalar_signed").empty() || !fields.at(prefix + "scalar_address").empty() ||
                   !fields.at(prefix + "scalar_relocated").empty())
            return false;
        if (*address ? fields.at(prefix + "address_space").empty() || !unsigned_value(prefix + "address_offset")
                     : !fields.at(prefix + "address_space").empty() || !fields.at(prefix + "address_offset").empty())
            return false;
        if (*reg) {
            if (fields.at(prefix + "register_name").empty() || fields.at(prefix + "register_storage_space").empty() ||
                !unsigned_value(prefix + "register_storage_offset") || !unsigned_value(prefix + "register_storage_size") ||
                fields.at(prefix + "register_display_name").empty() || !unsigned_value(prefix + "register_bit_offset") ||
                !unsigned_value(prefix + "register_bit_size") || (*parent && fields.at(prefix + "register_parent").empty()) ||
                (!*parent && !fields.at(prefix + "register_parent").empty()))
                return false;
        } else {
            for (const auto suffix : {"register_name", "register_storage_space", "register_storage_offset",
                                      "register_storage_size", "register_display_name", "register_parent",
                                      "register_bit_offset", "register_bit_size"})
                if (!fields.at(prefix + suffix).empty())
                    return false;
            if (*parent)
                return false;
        }
        if (!code_event_detail::decode_hex(fields.at(prefix + "value_mask")))
            return false;
        for (std::uint64_t object_index{}; object_index < *object_count; ++object_index) {
            const auto object_prefix = prefix + "object." + std::to_string(object_index) + ".";
            expected_text(expected, object_prefix, object_fields);
            const auto object_kind = unsigned_value(object_prefix + "kind");
            std::int64_t object_value{};
            const auto value = fields.find(object_prefix + "value");
            if (!object_kind || *object_kind > std::to_underlying(OperandObject::Kind::address) || value == fields.end())
                return false;
            const auto [end, error] = std::from_chars(value->second.data(), value->second.data() + value->second.size(),
                                                      object_value);
            static_cast<void>(object_value);
            if (error != std::errc{} || end != value->second.data() + value->second.size() ||
                !flag(object_prefix + "whole_scalar") || !flag(object_prefix + "address_scalar") ||
                !flag(object_prefix + "relocated"))
                return false;
        }
    }
    return fields.size() == expected.size() &&
           std::ranges::all_of(expected, [&](const auto& key) { return fields.contains(key); });
}

/// Rebuilds an instruction from a complete schema-two snapshot without relying on decoder availability.
/// @param payload Escaped fields written by listing_state_payload.
/// @param provenance_override Optional candidate provenance supplied by the owning immutable chunk record.
/// @return Fully typed instruction facts, or an event-corruption diagnostic for unsupported or malformed fields.
[[nodiscard]] inline Result<Instruction> decode_listing_state_payload(
    std::string_view payload, std::optional<std::string_view> provenance_override = std::nullopt) {
    const auto fields = decode_fields(payload);
    if (!has_supported_listing_state_fields_v2(fields))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Listing snapshot schema or field set is unsupported"));
    const auto unsigned_value = [&](std::string_view key) { return code_event_detail::unsigned_field(fields, key); };
    const auto boolean_value = [&](std::string_view key) { return code_event_detail::boolean_field(fields, key); };
    const auto text = [&](std::string_view key) -> const std::string& { return fields.at(std::string{key}); };
    const auto address = unsigned_value("address");
    const auto length = unsigned_value("length");
    const auto flow_kind = unsigned_value("flow_kind");
    const auto target_present = boolean_value("flow_target_present");
    const auto indirect_present = boolean_value("flow_indirect_present");
    const auto fallthrough = boolean_value("flow_fallthrough");
    const auto terminal = boolean_value("flow_terminal");
    const auto operand_count = unsigned_value("operand_count");
    if (!address || !length || !flow_kind || !target_present || !indirect_present || !fallthrough || !terminal ||
        !operand_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Listing snapshot header is malformed"));
    Instruction instruction;
    instruction.key = InstructionKey{EntityId{text("id")}, Address{AddressSpaceId{text("space")}, *address}};
    instruction.length = static_cast<std::size_t>(*length);
    instruction.mnemonic = text("mnemonic");
    instruction.assembly = text("assembly");
    instruction.architecture = text("architecture");
    instruction.provenance = provenance_override ? std::string{*provenance_override} : text("provenance");
    instruction.flow.kind = static_cast<FlowKind>(*flow_kind);
    instruction.flow.has_fallthrough = *fallthrough;
    instruction.flow.terminal = *terminal;
    instruction.pcode.instruction = instruction.key.address;
    auto bytes = code_event_detail::decode_hex(text("bytes"));
    auto mask = code_event_detail::decode_hex(text("instruction_mask"));
    if (!bytes || !mask)
        return std::unexpected(!bytes ? bytes.error() : mask.error());
    instruction.bytes = Bytes{std::move(*bytes)};
    instruction.instruction_mask = std::move(*mask);
    if (*target_present) {
        const auto target = unsigned_value("flow_target");
        if (!target)
            return std::unexpected(target.error());
        instruction.flow.target = Address{AddressSpaceId{text("flow_target_space")}, *target};
    }
    if (*indirect_present) {
        const auto offset = unsigned_value("flow_indirect_offset");
        const auto size = unsigned_value("flow_indirect_size");
        if (!offset || !size || *size > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Indirect flow target is malformed"));
        instruction.flow.indirect_target = StorageLocation{text("flow_indirect_space"), *offset,
                                                           static_cast<std::uint32_t>(*size)};
    }
    instruction.operands.reserve(static_cast<std::size_t>(*operand_count));
    for (std::uint64_t index{}; index < *operand_count; ++index) {
        const auto prefix = "operand." + std::to_string(index) + ".";
        const auto scalar_present = boolean_value(prefix + "scalar_present");
        const auto address_present = boolean_value(prefix + "address_present");
        const auto register_present = boolean_value(prefix + "register_present");
        const auto parent_present = boolean_value(prefix + "register_parent_present");
        const auto kind = unsigned_value(prefix + "kind");
        const auto object_count = unsigned_value(prefix + "object_count");
        if (!scalar_present || !address_present || !register_present || !parent_present || !kind || !object_count)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Listing operand header is malformed"));
        InstructionOperand operand;
        operand.text = text(prefix + "text");
        operand.kind = static_cast<OperandKind>(*kind);
        auto value_mask = code_event_detail::decode_hex(text(prefix + "value_mask"));
        if (!value_mask)
            return std::unexpected(value_mask.error());
        operand.value_mask = std::move(*value_mask);
        if (*scalar_present) {
            const auto value = unsigned_value(prefix + "scalar_value");
            const auto width = unsigned_value(prefix + "scalar_width");
            const auto signed_value = boolean_value(prefix + "scalar_signed");
            const auto address_value = boolean_value(prefix + "scalar_address");
            const auto relocated = boolean_value(prefix + "scalar_relocated");
            if (!value || !width || *width > std::numeric_limits<std::uint32_t>::max() || !signed_value ||
                !address_value || !relocated)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Listing scalar is malformed"));
            operand.scalar = Scalar{*value, static_cast<std::uint32_t>(*width), *signed_value, *address_value, *relocated};
        }
        if (*address_present) {
            const auto offset = unsigned_value(prefix + "address_offset");
            if (!offset)
                return std::unexpected(offset.error());
            operand.address = Address{AddressSpaceId{text(prefix + "address_space")}, *offset};
        }
        if (*register_present) {
            const auto offset = unsigned_value(prefix + "register_storage_offset");
            const auto size = unsigned_value(prefix + "register_storage_size");
            const auto bit_offset = unsigned_value(prefix + "register_bit_offset");
            const auto bit_size = unsigned_value(prefix + "register_bit_size");
            if (!offset || !size || *size > std::numeric_limits<std::uint32_t>::max() || !bit_offset ||
                *bit_offset > std::numeric_limits<std::uint32_t>::max() || !bit_size ||
                *bit_size > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Listing register value is malformed"));
            RegisterDescriptor descriptor;
            descriptor.name = text(prefix + "register_name");
            descriptor.storage = StorageLocation{text(prefix + "register_storage_space"), *offset,
                                                 static_cast<std::uint32_t>(*size)};
            descriptor.display_name = text(prefix + "register_display_name");
            if (*parent_present)
                descriptor.parent = text(prefix + "register_parent");
            descriptor.bit_offset = static_cast<std::uint32_t>(*bit_offset);
            descriptor.bit_size = static_cast<std::uint32_t>(*bit_size);
            operand.register_value = std::move(descriptor);
        }
        operand.objects.reserve(static_cast<std::size_t>(*object_count));
        for (std::uint64_t object_index{}; object_index < *object_count; ++object_index) {
            const auto object_prefix = prefix + "object." + std::to_string(object_index) + ".";
            const auto object_kind = unsigned_value(object_prefix + "kind");
            const auto object_value = code_event_detail::signed_field(fields, object_prefix + "value");
            const auto whole = boolean_value(object_prefix + "whole_scalar");
            const auto object_address = boolean_value(object_prefix + "address_scalar");
            const auto relocated = boolean_value(object_prefix + "relocated");
            if (!object_kind || !object_value || !whole || !object_address || !relocated)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt, "Listing operand object is malformed"));
            operand.objects.push_back(OperandObject{static_cast<OperandObject::Kind>(*object_kind), *object_value,
                                                    *whole, *object_address, *relocated});
        }
        instruction.operands.push_back(std::move(operand));
    }
    return instruction;
}

/// Identifies the two supported scope publication contracts for durable instruction chunks.
enum class ListingChunkReplacementSemantics : std::uint8_t {
    replace_producer_scope ///< Replace the current instruction stream owned by this producer in the scope.
};

/// Selects the durable operation applied by one sparse user-owned instruction overlay.
enum class InstructionOverrideOperation : std::uint8_t {
    /// Replace one candidate's complete decoded instruction while retaining its logical identity.
    replace,
    /// Hide one candidate from the current view without deleting its base publication or history.
    undefine,
    /// Replace only the instruction mask while retaining decoded bytes and flow.
    set_mask,
    /// Add or replace named processor context values used by a later decode at this location.
    set_context,
    /// Revert one earlier override while keeping both events in durable history.
    revert,
    /// Restore one reverted override while keeping both events in durable history.
    restore
};

/// Carries one address-scoped edit or undo action without rewriting its immutable listing chunk.
struct InstructionOverride final {
    /// Stable identity for this override event's current-state row.
    std::string override_identity;
    /// Operation represented by this event.
    InstructionOverrideOperation operation{InstructionOverrideOperation::replace};
    /// Exact logical address modified by this overlay.
    Address address;
    /// Loaded module whose listing scope owns the base candidate.
    std::string module_identity;
    /// Producer that published the base candidate used for optimistic validation.
    std::string base_producer_identity;
    /// Candidate identity in the immutable publication that the edit is based on.
    std::string base_candidate_identity;
    /// Candidate identity in the sole immutable publication owning this address.
    std::string candidate_identity;
    /// Immutable publication identity required for the edit to apply; empty disables this precondition.
    std::string base_publication_identity;
    /// Complete decoded snapshot for a replacement operation.
    std::optional<Instruction> instruction;
    /// Replacement instruction mask for a mask-only operation.
    std::vector<std::uint8_t> instruction_mask;
    /// Named Sleigh context values layered at this address for later decoding.
    ProcessorContext processor_context;
    /// Earlier override toggled by a revert or restore operation.
    std::string target_override_identity;
};

/// Returns the stable event spelling for one sparse instruction override operation.
/// @param operation Typed operation encoded in a project override event.
/// @return Lowercase operation name retained in the event payload and SQLite overlay index.
[[nodiscard]] inline std::string_view instruction_override_operation_name(InstructionOverrideOperation operation) {
    switch (operation) {
        case InstructionOverrideOperation::replace:
            return "replace";
        case InstructionOverrideOperation::undefine:
            return "undefine";
        case InstructionOverrideOperation::set_mask:
            return "set_mask";
        case InstructionOverrideOperation::set_context:
            return "set_context";
        case InstructionOverrideOperation::revert:
            return "revert";
        case InstructionOverrideOperation::restore:
            return "restore";
    }
    return "replace";
}

/// Creates an append-only event whose materialized effect is one sparse instruction overlay row.
/// @param project Project whose active listing view receives this edit.
/// @param override_value Address-scoped edit, candidate identity, and optional immutable publication precondition.
/// @param correlation Correlation identity shared with the interactive command.
/// @return Version-one event draft with deterministic retry identity and no binary bytes outside an instruction edit.
[[nodiscard]] inline EventDraft instruction_override_changed(const ProjectId& project,
                                                              const InstructionOverride& override_value,
                                                              const CorrelationId& correlation) {
    std::map<std::string, std::string> payload_fields{
        {"version", "1"},
        {"override_id", override_value.override_identity},
        {"operation", std::string{instruction_override_operation_name(override_value.operation)}},
        {"space", std::string{override_value.address.space.name()}},
        {"address", std::to_string(override_value.address.offset)},
        {"module_id", override_value.module_identity},
        {"base_producer_id", override_value.base_producer_identity},
        {"base_candidate_id", override_value.base_candidate_identity},
        {"candidate_id", override_value.candidate_identity},
        {"base_publication_id", override_value.base_publication_identity},
        {"instruction", override_value.instruction ? listing_state_payload(*override_value.instruction) : ""},
        {"instruction_mask", encode_hex(override_value.instruction_mask)},
        {"context_count", std::to_string(override_value.processor_context.values.size())},
        {"target_override_id", override_value.target_override_identity}};
    for (std::size_t index = 0U; index < override_value.processor_context.values.size(); ++index) {
        const auto& [name, value] = override_value.processor_context.values[index];
        payload_fields.emplace("context." + std::to_string(index) + ".name", name);
        payload_fields.emplace("context." + std::to_string(index) + ".value", std::to_string(value));
    }
    const auto payload = encode_fields(payload_fields);
    const auto target_identity = encode_fields({{"space", std::string{override_value.address.space.name()}},
                                                {"address", std::to_string(override_value.address.offset)},
                                                {"module", override_value.module_identity},
                                                {"base_candidate", override_value.base_candidate_identity}});
    const auto aggregate_id = "instruction-overlay-v1-" + sha256_digest_hex(target_identity);
    // Retry identity follows the stable edit ID so two identical edits can still own separate undoable events.
    const auto idempotency_key = "instruction-override-v1-" + sha256_digest_hex(override_value.override_identity);
    return EventDraft{project,
                      "instruction_overlay",
                      aggregate_id,
                      "InstructionOverrideChanged",
                      instruction_override_event_schema_version,
                      correlation,
                      std::nullopt,
                      "user",
                      idempotency_key,
                      payload};
}

/// Creates a deterministic bounded event that points at an already published instruction chunk object.
/// @param project Project whose listing scope is being materialized.
/// @param address_space Address-space identity used by the chunk and its aligned scope.
/// @param module_id Stable loaded-image or module identity.
/// @param scope_start Inclusive 16 KiB-aligned scope start.
/// @param scope_end_inclusive Inclusive end of the complete aligned scope.
/// @param candidate_identity Stable candidate/hypothesis identity represented by this publication.
/// @param producer_id Stable service identity that owns replacement semantics.
/// @param input_digest SHA-256 of the pinned original input bytes.
/// @param decoder_fingerprint Versioned identity of the decoder and adapter semantics.
/// @param object_id Content SHA-256 of the canonical chunk bytes.
/// @param object_namespace Versioned object-store namespace used to resolve the immutable chunk.
/// @param object_schema Positive schema version of the object namespace.
/// @param object_byte_length Exact canonical object length checked before loading.
/// @param entry_count Number of instruction candidate records in the chunk.
/// @param semantics Whether the event replaces the producer's scope or adds a candidate claim.
/// @param correlation Correlation identity shared with the project load or analysis operation.
/// @return Version-one event draft whose key is stable for identical semantic publication content.
[[nodiscard]] inline EventDraft listing_chunk_published(
    const ProjectId& project, std::string_view address_space, std::string_view module_id, std::uint64_t scope_start,
    std::uint64_t scope_end_inclusive, std::string_view candidate_identity, std::string_view producer_id,
    std::string_view input_digest, std::string_view decoder_fingerprint, std::string_view object_id,
    std::string_view object_namespace, std::uint32_t object_schema, std::uint64_t object_byte_length,
    std::uint32_t entry_count, ListingChunkReplacementSemantics semantics, const CorrelationId& correlation) {
    static_cast<void>(semantics);
    constexpr std::string_view semantics_name{"replace_producer_scope"};
    const auto scope_identity = encode_fields({{"space", std::string{address_space}},
                                               {"module", std::string{module_id}},
                                               {"scope_start", std::to_string(scope_start)},
                                               {"producer", std::string{producer_id}},
                                               {"candidate", std::string{candidate_identity}}});
    const auto publication_identity = sha256_digest_hex(encode_fields({
        {"scope_identity", scope_identity}, {"scope_end", std::to_string(scope_end_inclusive)},
        {"input_digest", std::string{input_digest}}, {"decoder_fingerprint", std::string{decoder_fingerprint}},
        {"object_id", std::string{object_id}}, {"object_namespace", std::string{object_namespace}},
        {"object_schema", std::to_string(object_schema)}, {"object_byte_length", std::to_string(object_byte_length)},
        {"entry_count", std::to_string(entry_count)}, {"semantics", std::string{semantics_name}}}));
    const auto aggregate_id = "listing-scope-v1-" + sha256_digest_hex(scope_identity);
    auto payload = encode_fields({{"version", "1"},
                                  {"space", std::string{address_space}},
                                  {"module_id", std::string{module_id}},
                                  {"scope_start", std::to_string(scope_start)},
                                  {"scope_end", std::to_string(scope_end_inclusive)},
                                  {"candidate_id", std::string{candidate_identity}},
                                  {"producer_id", std::string{producer_id}},
                                  {"input_digest", std::string{input_digest}},
                                  {"decoder_fingerprint", std::string{decoder_fingerprint}},
                                  {"object_id", std::string{object_id}},
                                  {"object_namespace", std::string{object_namespace}},
                                  {"object_schema", std::to_string(object_schema)},
                                  {"object_byte_length", std::to_string(object_byte_length)},
                                  {"entry_count", std::to_string(entry_count)},
                                  {"replacement_semantics", std::string{semantics_name}},
                                  {"publication_id", publication_identity}});
    return EventDraft{project, "listing_scope", aggregate_id, "ListingChunkPublished",
                      listing_chunk_published_event_schema_version, correlation, std::nullopt,
                      std::string{producer_id}, "listing-chunk-published-v1-" + publication_identity,
                      std::move(payload)};
}

/// Creates an idempotent producer-scope invalidation for scopes omitted by a successful rerun.
/// @param project Project whose current listing view is being invalidated.
/// @param address_space Address-space identity containing the invalidated scope.
/// @param module_id Stable loaded-image or module identity.
/// @param scope_start Inclusive 16 KiB-aligned scope start.
/// @param scope_end_inclusive Inclusive end of the complete aligned scope.
/// @param candidate_identity Stable candidate identity previously owned in the scope.
/// @param producer_id Stable producer identity whose former claim is being removed.
/// @param input_digest SHA-256 of the input revision for which the invalidation is authoritative.
/// @param decoder_fingerprint Versioned decoder/adapter identity for the rerun.
/// @param correlation Correlation identity shared with the project load or analysis operation.
/// @return Version-one unpublication event draft with deterministic retry identity.
[[nodiscard]] inline EventDraft listing_chunk_unpublished(
    const ProjectId& project, std::string_view address_space, std::string_view module_id, std::uint64_t scope_start,
    std::uint64_t scope_end_inclusive, std::string_view candidate_identity, std::string_view producer_id,
    std::string_view input_digest, std::string_view decoder_fingerprint, const CorrelationId& correlation) {
    const auto scope_identity = encode_fields({{"space", std::string{address_space}},
                                               {"module", std::string{module_id}},
                                               {"scope_start", std::to_string(scope_start)},
                                               {"producer", std::string{producer_id}},
                                               {"candidate", std::string{candidate_identity}}});
    const auto invalidation_identity = sha256_digest_hex(encode_fields({
        {"scope_identity", scope_identity}, {"scope_end", std::to_string(scope_end_inclusive)},
        {"input_digest", std::string{input_digest}}, {"decoder_fingerprint", std::string{decoder_fingerprint}}}));
    const auto aggregate_id = "listing-scope-v1-" + sha256_digest_hex(scope_identity);
    auto payload = encode_fields({{"version", "1"},
                                  {"space", std::string{address_space}},
                                  {"module_id", std::string{module_id}},
                                  {"scope_start", std::to_string(scope_start)},
                                  {"scope_end", std::to_string(scope_end_inclusive)},
                                  {"candidate_id", std::string{candidate_identity}},
                                  {"producer_id", std::string{producer_id}},
                                  {"input_digest", std::string{input_digest}},
                                  {"decoder_fingerprint", std::string{decoder_fingerprint}},
                                  {"replacement_semantics", "replace_producer_scope"},
                                  {"publication_id", invalidation_identity}});
    return EventDraft{project, "listing_scope", aggregate_id, "ListingChunkUnpublished",
                      listing_chunk_unpublished_event_schema_version, correlation,
                      std::nullopt, std::string{producer_id}, "listing-chunk-unpublished-v1-" + invalidation_identity,
                      std::move(payload)};
}

/// Creates a compact instruction snapshot event suitable for replay and content-aware retries.
/// @param project Project identity that scopes this operation.
/// @param instruction Decoded instruction to encode, inspect, or add to the function snapshot.
/// @param correlation Correlation identity used to associate this request with its result.
/// @return Durable event whose idempotency key deduplicates identical snapshots while allowing later instruction
/// content to replace an older projection value.
/// @throws std::runtime_error If OpenSSL cannot compute the SHA-256 snapshot fingerprint.
[[nodiscard]] inline EventDraft listing_state_changed(const ProjectId& project, const Instruction& instruction,
                                                      const CorrelationId& correlation) {
    const auto source_service = instruction.provenance.empty() ? std::string{"sleigh"} : instruction.provenance;
    auto payload = listing_state_payload(instruction);
    // A loader and later analyzer can publish different snapshots for one address; bind retries to both producer and
    // content so identical retries deduplicate while a later state update replaces the earlier projection value.
    const auto snapshot_identity = encode_fields({{"source_service", source_service}, {"payload", payload}});
    const auto idempotency_key = "instruction-" + instruction.key.entity.value() + "-snapshot-sha256-v2-" +
                                 sha256_digest_hex(snapshot_identity);
    return EventDraft{
        project,
        "instruction",
        instruction.key.entity.value(),
        "ListingStateChanged",
        listing_state_event_schema_version,
        correlation,
        std::nullopt,
        source_service,
        idempotency_key,
        std::move(payload)};
}

} // namespace recode::core::events
