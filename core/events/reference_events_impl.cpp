// Module purpose: This module defines a complete, replayable analyzer-reference output set. The event owns exact
// producer scope and read provenance so a successful replacement can retire only that producer's prior rows.
module recode.core.events.reference;

import std;
import recode.core.address;
import recode.core.digest;
import recode.core.reference;
import recode.core.events.event;

namespace recode::core::events::analyzer_reference_event_detail {

/// Appends a length-framed value so variable strings cannot collide in stable identities.
/// @param output Canonical identity material being assembled.
/// @param value Exact value appended with an unambiguous byte length.
static void append_component(std::string& output, std::string_view value) {
    output += std::to_string(value.size());
    output.push_back(':');
    output.append(value);
}

/// Checks canonical unsigned-decimal spelling without allocating a temporary std::string.
[[nodiscard]] static bool canonical_unsigned_decimal(std::string_view value) noexcept {
    return !value.empty() && (value.size() == 1U || value.front() != '0');
}

/// Checks canonical signed-decimal spelling without allocating a temporary std::string.
[[nodiscard]] static bool canonical_signed_decimal(std::string_view value) noexcept {
    return value == "0" || (!value.empty() &&
                             (value.front() == '-' ? value.size() > 1U && value[1U] != '0'
                                                   : value.front() != '0'));
}

/// Returns the stable spelling for a reference kind in durable event payloads.
/// @param kind Typed reference relation being encoded.
/// @return Versioned text-independent kind name.
[[nodiscard]] static std::string_view kind_name(core::ReferenceKind kind) noexcept {
    return core::reference_kind_name(kind);
}

/// Parses the stable spelling for a reference kind without relying on enum declaration order.
/// @param value Event text naming one supported reference kind.
/// @return The typed kind, or no value for an unknown spelling.
[[nodiscard]] static std::optional<core::ReferenceKind> parse_kind(std::string_view value) noexcept {
    static constexpr std::array values{
        std::pair{"fallthrough", core::ReferenceKind::fallthrough},
        std::pair{"conditional_jump", core::ReferenceKind::conditional_jump},
        std::pair{"unconditional_jump", core::ReferenceKind::unconditional_jump},
        std::pair{"conditional_call", core::ReferenceKind::conditional_call},
        std::pair{"unconditional_call", core::ReferenceKind::unconditional_call},
        std::pair{"computed_jump", core::ReferenceKind::computed_jump},
        std::pair{"computed_call", core::ReferenceKind::computed_call},
        std::pair{"data", core::ReferenceKind::data},
        std::pair{"scalar", core::ReferenceKind::scalar},
        std::pair{"stack", core::ReferenceKind::stack},
        std::pair{"external", core::ReferenceKind::external},
        std::pair{"read", core::ReferenceKind::read},
        std::pair{"write", core::ReferenceKind::write},
        std::pair{"read_write", core::ReferenceKind::read_write},
        std::pair{"read_indirect", core::ReferenceKind::read_indirect},
        std::pair{"write_indirect", core::ReferenceKind::write_indirect},
        std::pair{"read_write_indirect", core::ReferenceKind::read_write_indirect},
        std::pair{"parameter", core::ReferenceKind::parameter},
        std::pair{"indirection", core::ReferenceKind::indirection},
        std::pair{"call_override_unconditional", core::ReferenceKind::call_override_unconditional},
        std::pair{"jump_override_unconditional", core::ReferenceKind::jump_override_unconditional},
        std::pair{"callother_override_call", core::ReferenceKind::callother_override_call},
        std::pair{"callother_override_jump", core::ReferenceKind::callother_override_jump},
        std::pair{"thunk", core::ReferenceKind::thunk},
        std::pair{"external_reference", core::ReferenceKind::external_reference},
        std::pair{"conditional_computed_jump", core::ReferenceKind::conditional_computed_jump},
        std::pair{"conditional_computed_call", core::ReferenceKind::conditional_computed_call},
        std::pair{"data_indirect", core::ReferenceKind::data_indirect},
    };
    const auto found = std::ranges::find(values, value, [](const auto& item) { return std::string_view{item.first}; });
    return found == values.end() ? std::nullopt : std::optional{found->second};
}

/// Parses the source-priority classification retained independently from analyzer provenance text.
/// @param value Event token naming the source class.
/// @return A known source class, or no value for an unsupported token.
[[nodiscard]] static std::optional<core::ReferenceOrigin> parse_origin(std::string_view value) noexcept {
    if (value == "default") return core::ReferenceOrigin::default_origin;
    if (value == "analysis") return core::ReferenceOrigin::analysis;
    if (value == "imported") return core::ReferenceOrigin::imported;
    if (value == "user_defined") return core::ReferenceOrigin::user_defined;
    if (value == "ai") return core::ReferenceOrigin::ai;
    return std::nullopt;
}

/// Parses the address-space or specialized target representation retained by the reference.
/// @param value Event token naming a reference location subtype.
/// @return A known target representation, or no value for an unsupported token.
[[nodiscard]] static std::optional<core::ReferenceLocationKind> parse_location_kind(std::string_view value) noexcept {
    if (value == "memory") return core::ReferenceLocationKind::memory;
    if (value == "offset_memory") return core::ReferenceLocationKind::offset_memory;
    if (value == "shifted_memory") return core::ReferenceLocationKind::shifted_memory;
    if (value == "stack") return core::ReferenceLocationKind::stack;
    if (value == "register") return core::ReferenceLocationKind::register_location;
    if (value == "external") return core::ReferenceLocationKind::external;
    return std::nullopt;
}

/// Returns the stable spelling for a reference access direction.
/// @param access Query-visible access direction being encoded.
/// @return Versioned text-independent access name.
[[nodiscard]] static std::string_view access_name(core::ReferenceAccess access) noexcept {
    switch (access) {
        case core::ReferenceAccess::unspecified:
            return "unspecified";
        case core::ReferenceAccess::read:
            return "read";
        case core::ReferenceAccess::write:
            return "write";
        case core::ReferenceAccess::read_write:
            return "read_write";
    }
    return "unknown";
}

/// Parses the stable spelling for a reference access direction.
/// @param value Event text naming one supported access direction.
/// @return The typed access, or no value for an unknown spelling.
[[nodiscard]] static std::optional<core::ReferenceAccess> parse_access(std::string_view value) noexcept {
    if (value == "unspecified")
        return core::ReferenceAccess::unspecified;
    if (value == "read")
        return core::ReferenceAccess::read;
    if (value == "write")
        return core::ReferenceAccess::write;
    if (value == "read_write")
        return core::ReferenceAccess::read_write;
    return std::nullopt;
}

/// Appends an address to canonical identity material without dropping its address space.
/// @param output Canonical identity material being assembled.
/// @param address Address whose space and offset contribute to row identity.
static void append_address(std::string& output, const core::Address& address) {
    append_component(output, address.space.name());
    append_component(output, std::to_string(address.offset));
}

/// Appends stable address, relation, and ownership facts before the richer current location fields.
/// @param output Canonical identity material being assembled.
/// @param reference Reference row whose core query meaning contributes to its current identity.
static void append_reference_base_identity(std::string& output, const core::Reference& reference) {
    append_address(output, reference.source);
    append_component(output, reference.target ? "1" : "0");
    if (reference.target)
        append_address(output, *reference.target);
    append_component(output, reference.target_entity ? reference.target_entity->value() : std::string_view{});
    append_component(output, reference.operand_index ? std::to_string(*reference.operand_index) : std::string_view{});
    append_component(output, kind_name(reference.kind));
    append_component(output, reference.primary ? "1" : "0");
    append_component(output, reference.source_reference ? "1" : "0");
    append_component(output, reference.flow_override ? "1" : "0");
    if (reference.flow_override) {
        append_address(output, reference.flow_override->address);
        append_component(output, reference.flow_override->kind);
        append_component(output, reference.flow_override->target ? "1" : "0");
        if (reference.flow_override->target)
            append_address(output, *reference.flow_override->target);
    }
    append_component(output, reference.stack_offset ? std::to_string(*reference.stack_offset) : std::string_view{});
    append_component(output, reference.external ? "1" : "0");
    append_component(output, reference.entry_point ? "1" : "0");
    append_component(output, access_name(reference.access));
    append_component(output, reference.provenance);
}

/// Appends current location and source metadata after the core query facts.
/// @param output Canonical identity material being assembled.
/// @param reference Reference row whose richer source and target facts contribute to identity.
static void append_reference_identity(std::string& output, const core::Reference& reference) {
    append_reference_base_identity(output, reference);
    append_component(output, core::reference_origin_name(reference.origin));
    append_component(output, core::reference_location_kind_name(reference.location_kind));
    append_component(output, reference.offset ? std::to_string(*reference.offset) : std::string_view{});
    append_component(output, reference.shift ? std::to_string(*reference.shift) : std::string_view{});
    append_component(output, reference.location_name);
}

/// Reads one required event field without accepting absent or empty identities.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Field value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::string> required_text(const std::map<std::string, std::string>& fields,
                                                              std::string_view key) {
    const auto found = fields.find(std::string{key});
    if (found == fields.end() || found->second.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event is missing " + std::string{key}));
    return found->second;
}

/// Parses one unsigned decimal field using the event format's canonical spelling.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Parsed value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::uint64_t> required_unsigned(
    const std::map<std::string, std::string>& fields, std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text)
        return std::unexpected(text.error());
    std::uint64_t value{};
    const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
    if (error != std::errc{} || end != text->data() + text->size() || !canonical_unsigned_decimal(*text))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains a noncanonical number"));
    return value;
}

/// Parses one signed decimal field using the event format's canonical spelling.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Parsed value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<std::int64_t> required_signed(
    const std::map<std::string, std::string>& fields, std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text)
        return std::unexpected(text.error());
    std::int64_t value{};
    const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
    if (error != std::errc{} || end != text->data() + text->size() || !canonical_signed_decimal(*text))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains a noncanonical integer"));
    return value;
}

/// Parses one required event boolean using only its two canonical spellings.
/// @param fields Decoded escaped field map from the event payload.
/// @param key Required field name under validation.
/// @return Boolean value or an event-corruption diagnostic.
[[nodiscard]] static core::Result<bool> required_boolean(const std::map<std::string, std::string>& fields,
                                                          std::string_view key) {
    const auto text = required_text(fields, key);
    if (!text || (*text != "0" && *text != "1"))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event contains an invalid boolean"));
    return *text == "1";
}

/// Appends one escaped canonical event field without allocating a key/value node pair.
/// @param output Existing deterministic event payload receiving the field.
/// @param key Stable field name emitted in map-compatible lexical order.
/// @param value Field value before the compact event codec's three-character escaping.
static void append_encoded_field(std::string& output, std::string_view key, std::string_view value) {
    output.append(key);
    output.push_back('=');
    for (const char character : value) {
        if (character == '\\' || character == ';' || character == '=')
            output.push_back('\\');
        output.push_back(character);
    }
    output.push_back(';');
}

/// Appends one reference row field while formatting the bounded row index into stack storage.
/// @param output Event payload receiving one indexed reference field.
/// @param row_index Zero-based position after stable reference-ID ordering.
/// @param name Stable schema field name.
/// @param value Field value before compact event escaping.
static void append_reference_field(std::string& output, std::string_view row_index, std::string_view name,
                                   std::string_view value) {
    output.append("reference.");
    output.append(row_index);
    output.push_back('.');
    output.append(name);
    output.push_back('=');
    for (const char character : value) {
        if (character == '\\' || character == ';' || character == '=')
            output.push_back('\\');
        output.push_back(character);
    }
    output.push_back(';');
}

/// Appends one indexed unsigned number directly into a reference payload.
/// @param output Event payload receiving one indexed numeric reference field.
/// @param row_index Zero-based position after stable reference-ID ordering.
/// @param name Stable schema field name.
/// @param value Unsigned fact serialized in canonical decimal form.
static void append_reference_unsigned(std::string& output, std::string_view row_index, std::string_view name,
                                      std::uint64_t value) {
    std::array<char, 32U> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    if (error != std::errc{})
        throw std::runtime_error("Unable to encode an analyzer reference address");
    output.append("reference.");
    output.append(row_index);
    output.push_back('.');
    output.append(name);
    output.push_back('=');
    output.append(digits.data(), end);
    output.push_back(';');
}

/// Appends one indexed signed number directly into a reference payload.
/// @param output Event payload receiving one indexed numeric reference field.
/// @param row_index Zero-based position after stable reference-ID ordering.
/// @param name Stable schema field name.
/// @param value Signed fact serialized in canonical decimal form.
static void append_reference_signed(std::string& output, std::string_view row_index, std::string_view name,
                                    std::int64_t value) {
    std::array<char, 32U> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    if (error != std::errc{})
        throw std::runtime_error("Unable to encode an analyzer reference offset");
    output.append("reference.");
    output.append(row_index);
    output.push_back('.');
    output.append(name);
    output.push_back('=');
    output.append(digits.data(), end);
    output.push_back(';');
}

/// Appends one reference's 32 fields in the same lexical key order used by the map-based event writer.
/// @param output Bounded payload being assembled without per-field map-node allocations.
/// @param index Stable row position in the complete reference set.
/// @param id Precomputed stable row identity, computed exactly once by the part writer.
/// @param reference Typed source and target facts represented by this row.
static void append_reference_row(std::string& output, std::size_t index, std::string_view id,
                                 const core::Reference& reference) {
    std::array<char, 32U> index_digits{};
    const auto [index_end, index_error] = std::to_chars(index_digits.data(), index_digits.data() + index_digits.size(),
                                                        index);
    if (index_error != std::errc{})
        throw std::runtime_error("Unable to encode a bounded analyzer reference row index");
    const std::string_view row_index{index_digits.data(),
                                     static_cast<std::size_t>(index_end - index_digits.data())};
    append_reference_field(output, row_index, "access", access_name(reference.access));
    append_reference_field(output, row_index, "entry_point", reference.entry_point ? "1" : "0");
    append_reference_field(output, row_index, "external", reference.external ? "1" : "0");
    if (reference.flow_override)
        append_reference_unsigned(output, row_index, "flow_override_address", reference.flow_override->address.offset);
    else
        append_reference_field(output, row_index, "flow_override_address", "");
    append_reference_field(output, row_index, "flow_override_kind",
                           reference.flow_override ? std::string_view{reference.flow_override->kind} : "");
    append_reference_field(output, row_index, "flow_override_present", reference.flow_override ? "1" : "0");
    append_reference_field(output, row_index, "flow_override_space",
                           reference.flow_override ? reference.flow_override->address.space.name() : "");
    if (reference.flow_override && reference.flow_override->target)
        append_reference_unsigned(output, row_index, "flow_override_target_address",
                                  reference.flow_override->target->offset);
    else
        append_reference_field(output, row_index, "flow_override_target_address", "");
    append_reference_field(output, row_index, "flow_override_target_present",
                           reference.flow_override && reference.flow_override->target ? "1" : "0");
    append_reference_field(output, row_index, "flow_override_target_space",
                           reference.flow_override && reference.flow_override->target
                               ? reference.flow_override->target->space.name()
                               : "");
    append_reference_field(output, row_index, "id", id);
    append_reference_field(output, row_index, "kind", kind_name(reference.kind));
    append_reference_field(output, row_index, "location_kind", core::reference_location_kind_name(reference.location_kind));
    append_reference_field(output, row_index, "location_name", reference.location_name);
    append_reference_field(output, row_index, "offset_present", reference.offset ? "1" : "0");
    if (reference.operand_index)
        append_reference_unsigned(output, row_index, "operand_index", *reference.operand_index);
    else
        append_reference_field(output, row_index, "operand_index", "");
    append_reference_field(output, row_index, "operand_index_present", reference.operand_index ? "1" : "0");
    append_reference_field(output, row_index, "origin", core::reference_origin_name(reference.origin));
    append_reference_field(output, row_index, "primary", reference.primary ? "1" : "0");
    append_reference_field(output, row_index, "provenance", reference.provenance);
    if (reference.offset)
        append_reference_signed(output, row_index, "reference_offset", *reference.offset);
    else
        append_reference_field(output, row_index, "reference_offset", "");
    if (reference.shift)
        append_reference_unsigned(output, row_index, "reference_shift", *reference.shift);
    else
        append_reference_field(output, row_index, "reference_shift", "");
    append_reference_field(output, row_index, "shift_present", reference.shift ? "1" : "0");
    append_reference_unsigned(output, row_index, "source_address", reference.source.offset);
    append_reference_field(output, row_index, "source_reference", reference.source_reference ? "1" : "0");
    append_reference_field(output, row_index, "source_space", reference.source.space.name());
    if (reference.stack_offset)
        append_reference_signed(output, row_index, "stack_offset", *reference.stack_offset);
    else
        append_reference_field(output, row_index, "stack_offset", "");
    append_reference_field(output, row_index, "stack_offset_present", reference.stack_offset ? "1" : "0");
    if (reference.target)
        append_reference_unsigned(output, row_index, "target_address", reference.target->offset);
    else
        append_reference_field(output, row_index, "target_address", "");
    append_reference_field(output, row_index, "target_entity",
                           reference.target_entity ? reference.target_entity->value() : "");
    append_reference_field(output, row_index, "target_present", reference.target ? "1" : "0");
    append_reference_field(output, row_index, "target_space",
                           reference.target ? reference.target->space.name() : "");
}

inline constexpr std::array<std::string_view, 9U> reference_part_header_names{
    "payload_schema", "publication_id", "part_index", "part_count", "scope", "producer_id",
    "producer_version", "read_set_fingerprint", "reference_count"};
inline constexpr std::array<std::string_view, 32U> reference_row_field_names{
    "access", "entry_point", "external", "flow_override_address", "flow_override_kind", "flow_override_present",
    "flow_override_space", "flow_override_target_address", "flow_override_target_present",
    "flow_override_target_space", "id", "kind", "location_kind", "location_name", "offset_present",
    "operand_index", "operand_index_present", "origin", "primary", "provenance", "reference_offset",
    "reference_shift", "shift_present", "source_address", "source_reference", "source_space", "stack_offset",
    "stack_offset_present", "target_address", "target_entity", "target_present", "target_space"};
static_assert(std::ranges::is_sorted(reference_row_field_names));
using ReferencePartRowFields = std::array<std::string_view, reference_row_field_names.size()>;

struct ParsedReferencePartFields final {
    std::array<std::string_view, reference_part_header_names.size()> header{};
    std::uint16_t header_mask{};
    std::vector<ReferencePartRowFields> rows;
    std::vector<std::uint32_t> row_field_masks;
    std::string unescaped_values;
    std::size_t field_count{};
};

/// Decodes a reference part into bounded views rather than allocating a red-black tree node and two strings per field.
/// @param payload Escaped key/value bytes from one part, already limited to four MiB by the event boundary.
/// @return Views into the payload and one bounded escape buffer, or a corruption diagnostic.
[[nodiscard]] static core::Result<ParsedReferencePartFields> parse_reference_part_fields(std::string_view payload) {
    ParsedReferencePartFields parsed;
    parsed.unescaped_values.reserve(payload.size());
    std::string key;
    key.reserve(80U);
    std::string last_row_index_text;
    std::size_t last_row_index{};
    std::size_t position{};
    constexpr std::uint32_t complete_row_mask = std::numeric_limits<std::uint32_t>::max();
    const auto corrupt = [] {
        return core::Error::make(core::DiagnosticCode::event_corrupt,
                                 "Analyzer reference-set part has malformed or duplicate field data");
    };
    while (position < payload.size()) {
        key.clear();
        bool found_separator{};
        while (position < payload.size()) {
            const auto character = payload[position++];
            if (character == '\\') {
                if (position >= payload.size())
                    return std::unexpected(corrupt());
                key.push_back(payload[position++]);
            } else if (character == '=') {
                found_separator = true;
                break;
            } else if (character == ';') {
                return std::unexpected(corrupt());
            } else {
                key.push_back(character);
            }
        }
        if (!found_separator)
            return std::unexpected(corrupt());

        const auto value_start = position;
        bool escaped{};
        while (position < payload.size() && payload[position] != ';') {
            if (payload[position] == '\\') {
                escaped = true;
                if (position + 1U >= payload.size())
                    return std::unexpected(corrupt());
                position += 2U;
            } else {
                ++position;
            }
        }
        if (position >= payload.size())
            return std::unexpected(corrupt());
        const auto value_end = position++;
        std::string_view value = payload.substr(value_start, value_end - value_start);
        if (escaped) {
            const auto decoded_start = parsed.unescaped_values.size();
            for (auto cursor = value_start; cursor < value_end; ++cursor) {
                if (payload[cursor] == '\\')
                    ++cursor;
                parsed.unescaped_values.push_back(payload[cursor]);
            }
            value = std::string_view{parsed.unescaped_values.data() + decoded_start,
                                     parsed.unescaped_values.size() - decoded_start};
        }

        if (key.starts_with("reference.")) {
            const auto rest = std::string_view{key}.substr(std::string_view{"reference."}.size());
            const auto separator = rest.find('.');
            if (separator == std::string_view::npos || separator == 0U || separator + 1U >= rest.size())
                return std::unexpected(corrupt());
            const auto index_text = rest.substr(0U, separator);
            if (index_text != last_row_index_text) {
                const auto [index_end, index_error] =
                    std::from_chars(index_text.data(), index_text.data() + index_text.size(), last_row_index);
                if (index_error != std::errc{} || index_end != index_text.data() + index_text.size() ||
                    !canonical_unsigned_decimal(index_text) ||
                    last_row_index >= maximum_analyzer_reference_set_part_rows)
                    return std::unexpected(corrupt());
                last_row_index_text.assign(index_text);
            }
            const auto row_index = last_row_index;
            const auto field_name = rest.substr(separator + 1U);
            const auto row_field = std::lower_bound(
                reference_row_field_names.begin(), reference_row_field_names.end(), field_name,
                [](std::string_view left, std::string_view right) { return left < right; });
            if (row_field == reference_row_field_names.end() || *row_field != field_name)
                return std::unexpected(corrupt());
            if (parsed.rows.size() <= row_index) {
                parsed.rows.resize(row_index + 1U);
                parsed.row_field_masks.resize(row_index + 1U);
            }
            const auto field_index = static_cast<std::size_t>(row_field - reference_row_field_names.begin());
            const auto mask = std::uint32_t{1U} << field_index;
            if ((parsed.row_field_masks[row_index] & mask) != 0U)
                return std::unexpected(corrupt());
            parsed.rows[row_index][field_index] = value;
            parsed.row_field_masks[row_index] |= mask;
        } else {
            const auto header = std::ranges::find(reference_part_header_names, std::string_view{key});
            if (header == reference_part_header_names.end())
                return std::unexpected(corrupt());
            const auto index = static_cast<std::size_t>(header - reference_part_header_names.begin());
            const auto mask = std::uint16_t{1U} << index;
            if ((parsed.header_mask & mask) != 0U)
                return std::unexpected(corrupt());
            parsed.header[index] = value;
            parsed.header_mask |= mask;
        }
        ++parsed.field_count;
        if (parsed.field_count > reference_part_header_names.size() +
                                     maximum_analyzer_reference_set_part_rows * reference_row_field_names.size())
            return std::unexpected(corrupt());
    }
    if (std::ranges::any_of(parsed.header, [](std::string_view value) { return value.empty(); }))
        return std::unexpected(corrupt());
    std::uint64_t reference_count{};
    const auto count_text = parsed.header[8U];
    const auto [count_end, count_error] =
        std::from_chars(count_text.data(), count_text.data() + count_text.size(), reference_count);
    if (count_error != std::errc{} || count_end != count_text.data() + count_text.size() ||
        !canonical_unsigned_decimal(count_text) || reference_count == 0U ||
        reference_count > maximum_analyzer_reference_set_part_rows || parsed.rows.size() != reference_count ||
        parsed.field_count != reference_part_header_names.size() +
                                  static_cast<std::size_t>(reference_count) * reference_row_field_names.size() ||
        std::ranges::any_of(parsed.row_field_masks, [](std::uint32_t mask) { return mask != complete_row_mask; }))
        return std::unexpected(corrupt());
    return parsed;
}

} // namespace recode::core::events::analyzer_reference_event_detail

namespace recode::core::events {

/// Creates the deterministic row identity for one producer-owned reference.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns this row.
/// @param reference Query-visible reference facts used to derive the identity.
/// @return A versioned SHA-256 entity ID stable across reruns and replay.
[[nodiscard]] EntityId analyzer_reference_row_id(std::string_view scope, std::string_view producer_id,
                                                         const core::Reference& reference) {
    std::string identity{"analyzer-reference-row.v2"};
    analyzer_reference_event_detail::append_component(identity, scope);
    analyzer_reference_event_detail::append_component(identity, producer_id);
    analyzer_reference_event_detail::append_reference_identity(identity, reference);
    return EntityId{"analyzer-reference.v2:" + core::sha256_digest_hex(identity)};
}

/// Returns the stable projection provenance owned by one analyzer reference producer and resource.
/// @param scope Stable resource identity to which the complete producer set belongs.
/// @param producer_id Stable producer namespace that owns the rows.
/// @return Exact provenance value used by replacement reducers to preserve other producers' rows.
[[nodiscard]] std::string analyzer_reference_provenance(std::string_view scope,
                                                               std::string_view producer_id) {
    std::string result{"analyzer-reference-provenance.v1:"};
    analyzer_reference_event_detail::append_component(result, producer_id);
    analyzer_reference_event_detail::append_component(result, scope);
    return result;
}

/// Creates a run-specific identity so a canceled publication cannot be confused with a later replacement.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace that owns the set.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param correlation Operation identity shared by the run and all of its part events.
/// @return Lowercase SHA-256 publication key shared by every part and the manifest.
[[nodiscard]] std::string analyzer_reference_set_publication_id(
    std::string_view scope, std::string_view producer_id, std::string_view producer_version,
    std::string_view read_set_fingerprint, const CorrelationId& correlation) {
    std::string material{"analyzer-reference-set-publication.v1"};
    analyzer_reference_event_detail::append_component(material, scope);
    analyzer_reference_event_detail::append_component(material, producer_id);
    analyzer_reference_event_detail::append_component(material, producer_version);
    analyzer_reference_event_detail::append_component(material, read_set_fingerprint);
    analyzer_reference_event_detail::append_component(material, correlation.value());
    return "reference-set.v1:" + core::sha256_digest_hex(material);
}

/// Builds canonical fields for a reference-set payload.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Reference rows to encode; fields are ordered by stable row identity.
/// @return Canonical payload fields or a diagnostic for invalid identities or rows.
[[nodiscard]] static core::Result<std::map<std::string, std::string>> analyzer_reference_set_fields(
    std::string_view scope, std::string_view producer_id, std::string_view producer_version,
    std::string_view read_set_fingerprint, std::span<const core::Reference> references) {
    using namespace analyzer_reference_event_detail;
    if (scope.empty() || producer_id.empty() || producer_version.empty() || read_set_fingerprint.empty() ||
        references.size() > maximum_analyzer_reference_set_rows)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "A complete analyzer reference set requires bounded rows and nonempty scope, producer, version, and inputs"));

    std::vector<const core::Reference*> ordered;
    ordered.reserve(references.size());
    for (const auto& reference : references) {
        if (reference.id.empty() || reference.source.space.name().empty() ||
            reference.id != analyzer_reference_row_id(scope, producer_id, reference) ||
            reference.provenance != analyzer_reference_provenance(scope, producer_id))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An analyzer reference row has an invalid stable identity, scope, or producer provenance"));
        ordered.push_back(&reference);
    }
    std::ranges::sort(ordered, {}, [](const auto* reference) { return reference->id.value(); });
    if (std::ranges::adjacent_find(ordered, [](const auto* left, const auto* right) {
            return left->id == right->id;
        }) != ordered.end())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "A complete analyzer reference set contains a duplicate row ID"));

    std::map<std::string, std::string> fields{
        {"payload_schema", "analyzer-reference-set.v2"},
        {"scope", std::string{scope}},
        {"producer_id", std::string{producer_id}},
        {"producer_version", std::string{producer_version}},
        {"read_set_fingerprint", std::string{read_set_fingerprint}},
        {"reference_count", std::to_string(ordered.size())},
    };
    for (std::size_t index = 0; index < ordered.size(); ++index) {
        const auto& reference = *ordered[index];
        const auto prefix = "reference." + std::to_string(index) + ".";
        const auto put = [&](std::string_view name, std::string value) {
            fields.emplace(prefix + std::string{name}, std::move(value));
        };
        put("id", reference.id.value());
        put("source_space", reference.source.space.name());
        put("source_address", std::to_string(reference.source.offset));
        put("target_present", reference.target ? "1" : "0");
        put("target_space", reference.target ? reference.target->space.name() : "");
        put("target_address", reference.target ? std::to_string(reference.target->offset) : "");
        put("target_entity", reference.target_entity ? reference.target_entity->value() : "");
        put("operand_index_present", reference.operand_index ? "1" : "0");
        put("operand_index", reference.operand_index ? std::to_string(*reference.operand_index) : "");
        put("kind", std::string{kind_name(reference.kind)});
        put("origin", std::string{core::reference_origin_name(reference.origin)});
        put("location_kind", std::string{core::reference_location_kind_name(reference.location_kind)});
        put("offset_present", reference.offset ? "1" : "0");
        put("reference_offset", reference.offset ? std::to_string(*reference.offset) : "");
        put("shift_present", reference.shift ? "1" : "0");
        put("reference_shift", reference.shift ? std::to_string(*reference.shift) : "");
        put("location_name", reference.location_name);
        put("primary", reference.primary ? "1" : "0");
        put("source_reference", reference.source_reference ? "1" : "0");
        put("flow_override_present", reference.flow_override ? "1" : "0");
        put("flow_override_space", reference.flow_override ? reference.flow_override->address.space.name() : "");
        put("flow_override_address", reference.flow_override ? std::to_string(reference.flow_override->address.offset)
                                                              : "");
        put("flow_override_kind", reference.flow_override ? reference.flow_override->kind : "");
        put("flow_override_target_present",
            reference.flow_override && reference.flow_override->target ? "1" : "0");
        put("flow_override_target_space",
            reference.flow_override && reference.flow_override->target
                ? reference.flow_override->target->space.name()
                : "");
        put("flow_override_target_address",
            reference.flow_override && reference.flow_override->target
                ? std::to_string(reference.flow_override->target->offset)
                : "");
        put("stack_offset_present", reference.stack_offset ? "1" : "0");
        put("stack_offset", reference.stack_offset ? std::to_string(*reference.stack_offset) : "");
        put("external", reference.external ? "1" : "0");
        put("entry_point", reference.entry_point ? "1" : "0");
        put("access", std::string{access_name(reference.access)});
        put("provenance", reference.provenance);
    }
    return fields;
}

/// Encodes a complete producer-owned reference snapshot as one atomic durable event draft.
/// @param project Project whose projection receives this producer output.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Complete current references; an empty span deliberately withdraws all prior rows in scope.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded event draft or a diagnostic for invalid identities, rows, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_state_changed(
    const ProjectId& project, std::string scope, std::string producer_id, std::string producer_version,
    std::string read_set_fingerprint, std::span<const core::Reference> references,
    const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    auto fields = analyzer_reference_set_fields(scope, producer_id, producer_version, read_set_fingerprint, references);
    if (!fields)
        return std::unexpected(fields.error());
    auto payload = encode_fields(*fields);
    if (payload.size() > maximum_analyzer_reference_set_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "The complete analyzer reference set exceeds the 32 MiB durable event budget",
            "Reduce the analyzer scope or publish a bounded complete-set format before retrying."));
    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_state_changed_event_type},
                      analyzer_reference_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-sha256-v2:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Validates and decodes canonical fields for a complete analyzer reference set.
/// @param fields Already-decoded canonical event fields.
/// @return Validated producer replacement or an event-corruption diagnostic.
[[nodiscard]] static core::Result<AnalyzerReferenceSet> decode_analyzer_reference_set_fields(
    const std::map<std::string, std::string>& fields) {
    using namespace analyzer_reference_event_detail;
    auto schema = required_text(fields, "payload_schema");
    auto scope = required_text(fields, "scope");
    auto producer = required_text(fields, "producer_id");
    auto version = required_text(fields, "producer_version");
    auto read_set = required_text(fields, "read_set_fingerprint");
    auto count = required_unsigned(fields, "reference_count");
    if (!schema || !scope || !producer || !version || !read_set || !count || *schema != "analyzer-reference-set.v2" ||
        *count > maximum_analyzer_reference_set_rows)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set header is invalid or over budget"));
    constexpr std::size_t fields_per_reference{32U};
    if (fields.size() != 6U + static_cast<std::size_t>(*count) * fields_per_reference)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set event has incomplete or unknown row fields"));

    AnalyzerReferenceSet result{std::move(*scope), std::move(*producer), std::move(*version), std::move(*read_set), {}};
    result.references.reserve(static_cast<std::size_t>(*count));
    for (std::uint64_t index = 0; index < *count; ++index) {
        const auto prefix = "reference." + std::to_string(index) + ".";
        const auto key = [&](std::string_view name) { return prefix + std::string{name}; };
        const auto text = [&](std::string_view name) { return required_text(fields, key(name)); };
        const auto boolean = [&](std::string_view name) { return required_boolean(fields, key(name)); };
        const auto number = [&](std::string_view name) { return required_unsigned(fields, key(name)); };
        auto id = text("id");
        auto source_space = text("source_space");
        auto source_address = number("source_address");
        auto target_present = boolean("target_present");
        auto target_space = fields.find(key("target_space"));
        auto target_address = fields.find(key("target_address"));
        auto target_entity = fields.find(key("target_entity"));
        auto operand_present = boolean("operand_index_present");
        auto operand_index = fields.find(key("operand_index"));
        auto kind_text = text("kind");
        core::Result<std::string> origin_text{std::string{"analysis"}};
        core::Result<std::string> location_kind_text{std::string{"memory"}};
        core::Result<bool> offset_present{false};
        core::Result<bool> shift_present{false};
        auto offset_value = fields.end();
        auto shift_value = fields.end();
        auto location_name = fields.end();
        // The active event schema requires typed location metadata, so decoding has no legacy fallback.
        origin_text = text("origin");
        location_kind_text = text("location_kind");
        offset_present = boolean("offset_present");
        shift_present = boolean("shift_present");
        offset_value = fields.find(key("reference_offset"));
        shift_value = fields.find(key("reference_shift"));
        location_name = fields.find(key("location_name"));
        auto primary = boolean("primary");
        auto source_reference = boolean("source_reference");
        auto flow_present = boolean("flow_override_present");
        auto flow_space = fields.find(key("flow_override_space"));
        auto flow_address = fields.find(key("flow_override_address"));
        auto flow_kind = fields.find(key("flow_override_kind"));
        auto flow_target_present = boolean("flow_override_target_present");
        auto flow_target_space = fields.find(key("flow_override_target_space"));
        auto flow_target_address = fields.find(key("flow_override_target_address"));
        auto stack_present = boolean("stack_offset_present");
        auto stack_offset = fields.find(key("stack_offset"));
        auto external = boolean("external");
        auto entry_point = boolean("entry_point");
        auto access_text = text("access");
        auto provenance = text("provenance");
        if (!id || !source_space || !source_address || !target_present || target_space == fields.end() ||
            target_address == fields.end() || target_entity == fields.end() || !operand_present ||
            operand_index == fields.end() || !kind_text || !primary || !source_reference || !flow_present ||
            flow_space == fields.end() || flow_address == fields.end() || flow_kind == fields.end() ||
            !flow_target_present || flow_target_space == fields.end() || flow_target_address == fields.end() ||
            !stack_present || stack_offset == fields.end() || !external || !entry_point || !access_text || !provenance)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference-set row is incomplete"));
        const auto kind = parse_kind(*kind_text);
        const auto access = parse_access(*access_text);
        const auto origin = parse_origin(*origin_text);
        const auto location = parse_location_kind(*location_kind_text);
        if (!kind || !access || !origin || !location || source_space->size() > 256U || target_space->second.size() > 256U ||
            provenance->size() > 4096U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference-set row contains an unsupported value"));
        core::Reference reference;
        reference.id = core::EntityId{std::move(*id)};
        reference.source = core::Address{core::AddressSpaceId{std::move(*source_space)}, *source_address};
        if (*target_present) {
            if (target_space->second.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference-set target space is missing"));
            auto parsed_target = required_unsigned(fields, key("target_address"));
            if (!parsed_target)
                return std::unexpected(parsed_target.error());
            reference.target = core::Address{core::AddressSpaceId{target_space->second}, *parsed_target};
        } else if (!target_space->second.empty() || !target_address->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent analyzer reference target carries address data"));
        }
        if (!target_entity->second.empty())
            reference.target_entity = core::EntityId{target_entity->second};
        if (*operand_present) {
            auto parsed_operand = required_unsigned(fields, key("operand_index"));
            if (!parsed_operand || *parsed_operand > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference operand index is invalid"));
            reference.operand_index = static_cast<std::uint32_t>(*parsed_operand);
        } else if (!operand_index->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent analyzer operand index carries a value"));
        }
        reference.kind = *kind;
        reference.origin = *origin;
        reference.location_kind = *location;
        if (!offset_present || !shift_present || offset_value == fields.end() || shift_value == fields.end() ||
            location_name == fields.end() || location_name->second.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Analyzer reference location metadata is incomplete"));
        if (*offset_present) {
            auto parsed_offset = required_signed(fields, key("reference_offset"));
            if (!parsed_offset)
                return std::unexpected(parsed_offset.error());
            reference.offset = *parsed_offset;
        } else if (!offset_value->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent reference offset carries a value"));
        }
        if (*shift_present) {
            auto parsed_shift = required_unsigned(fields, key("reference_shift"));
            if (!parsed_shift || *parsed_shift > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer reference shift is invalid"));
            reference.shift = static_cast<std::uint32_t>(*parsed_shift);
        } else if (!shift_value->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent reference shift carries a value"));
        }
        reference.location_name = std::move(location_name->second);
        reference.primary = *primary;
        reference.source_reference = *source_reference;
        if (*flow_present) {
            if (flow_space->second.empty() || flow_kind->second.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Analyzer flow override is incomplete"));
            auto parsed_flow_address = required_unsigned(fields, key("flow_override_address"));
            if (!parsed_flow_address)
                return std::unexpected(parsed_flow_address.error());
            core::FlowOverride override_value{core::Address{core::AddressSpaceId{flow_space->second},
                                                             *parsed_flow_address},
                                               flow_kind->second,
                                               std::nullopt};
            if (*flow_target_present) {
                if (flow_target_space->second.empty())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "Analyzer flow override target space is missing"));
                auto parsed_target = required_unsigned(fields, key("flow_override_target_address"));
                if (!parsed_target)
                    return std::unexpected(parsed_target.error());
                override_value.target = core::Address{core::AddressSpaceId{flow_target_space->second},
                                                      *parsed_target};
            } else if (!flow_target_space->second.empty() || !flow_target_address->second.empty()) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                         "Absent flow override target carries address data"));
            }
            reference.flow_override = std::move(override_value);
        } else if (!flow_space->second.empty() || !flow_address->second.empty() || !flow_kind->second.empty() ||
                   *flow_target_present || !flow_target_space->second.empty() || !flow_target_address->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent flow override carries metadata"));
        }
        if (*stack_present) {
            auto parsed_offset = required_signed(fields, key("stack_offset"));
            if (!parsed_offset)
                return std::unexpected(parsed_offset.error());
            reference.stack_offset = *parsed_offset;
        } else if (!stack_offset->second.empty()) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "Absent stack offset carries a value"));
        }
        reference.external = *external;
        reference.entry_point = *entry_point;
        reference.access = *access;
        reference.provenance = std::move(*provenance);
        const auto expected_id = analyzer_reference_row_id(result.scope, result.producer_id, reference);
        if (reference.id != expected_id ||
            reference.provenance != analyzer_reference_provenance(result.scope, result.producer_id) ||
            (!result.references.empty() && result.references.back().id.value() >= reference.id.value()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set row identity, ownership, or canonical order is invalid"));
        result.references.push_back(std::move(reference));
    }
    return result;
}

/// Decodes one complete analyzer reference snapshot from its bounded canonical event payload.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated producer replacement or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSet>
decode_analyzer_reference_set(std::string_view event_type, std::uint32_t schema_version,
                              std::string_view payload) {
    if (event_type != analyzer_reference_set_state_changed_event_type ||
        schema_version != analyzer_reference_event_schema_version)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Analyzer reference-set event schema is not supported",
                                                 "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_payload_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "Analyzer reference-set payload exceeds its durable byte budget"));
    const auto fields = decode_fields(payload);
    return decode_analyzer_reference_set_fields(fields);
}

/// Encodes one bounded reference slice for hidden staging under a complete producer scope replacement.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the final manifest.
/// @param part_index Zero-based position of this part within `part_count`.
/// @param part_count Complete number of parts expected before the scope can be activated.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param references Canonically ordered slice; it must contain no more than the configured part row bound.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded part event or a diagnostic for invalid identities, rows, metadata, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_part(
    const ProjectId& project, std::string set_id, std::size_t part_index, std::size_t part_count,
    std::string scope, std::string producer_id, std::string producer_version, std::string read_set_fingerprint,
    std::span<const core::Reference> references, const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    if (set_id.empty() || part_count == 0U || part_count > maximum_analyzer_reference_set_parts ||
        part_index >= part_count || references.empty() ||
        references.size() > maximum_analyzer_reference_set_part_rows)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference part requires a nonempty bounded row slice and valid publication coordinates"));

    if (scope.empty() || producer_id.empty() || producer_version.empty() || read_set_fingerprint.empty())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference part requires nonempty scope, producer, version, and input identity"));
    struct EncodedReference final {
        const core::Reference* reference{};
        std::string id;
    };
    std::vector<EncodedReference> ordered;
    ordered.reserve(references.size());
    const auto expected_provenance = analyzer_reference_provenance(scope, producer_id);
    for (const auto& reference : references) {
        const auto expected_id = analyzer_reference_row_id(scope, producer_id, reference);
        if (reference.source.space.name().empty() ||
            (!reference.id.empty() && reference.id != expected_id) || reference.provenance != expected_provenance)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An analyzer reference row has an invalid stable identity, scope, or producer provenance"));
        ordered.push_back(EncodedReference{&reference, reference.id.empty() ? expected_id.value()
                                                                            : reference.id.value()});
    }
    std::ranges::sort(ordered, {}, [](const EncodedReference& reference) { return reference.id; });
    const auto duplicate_row = std::ranges::adjacent_find(ordered, [](const auto& left, const auto& right) {
        return left.id == right.id;
    });
    if (duplicate_row != ordered.end()) {
        const auto& reference = *duplicate_row->reference;
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference part contains duplicate row ID " + duplicate_row->id + " for source " +
                reference.source.space.name() + ":0x" + std::format("{:X}", reference.source.offset) +
                " and target " + (reference.target ? reference.target->space.name() + ":0x" +
                                       std::format("{:X}", reference.target->offset)
                                 : std::string{"<none>"}) +
                " (kind=" + std::string{kind_name(reference.kind)} + ", operand=" +
                (reference.operand_index ? std::to_string(*reference.operand_index) : std::string{"<none>"}) + ")"));
    }

    std::string payload;
    payload.reserve(std::min(maximum_analyzer_reference_set_part_payload_bytes,
                             512U + references.size() * 512U));
    // Emit top-level keys in the same lexical order as the former std::map encoder. Reference row keys sort between
    // read_set_fingerprint and reference_count; only the tiny bounded row-index list is sorted for its decimal-key
    // spelling (0, 1, 10, 100, 2, ...).
    append_encoded_field(payload, "part_count", std::to_string(part_count));
    append_encoded_field(payload, "part_index", std::to_string(part_index));
    append_encoded_field(payload, "payload_schema", "analyzer-reference-set-part.v1");
    append_encoded_field(payload, "producer_id", producer_id);
    append_encoded_field(payload, "producer_version", producer_version);
    append_encoded_field(payload, "publication_id", set_id);
    append_encoded_field(payload, "read_set_fingerprint", read_set_fingerprint);
    struct LexicalRowIndex final {
        std::size_t ordinal{};
        std::array<char, 32U> digits{};
        std::size_t length{};
    };
    std::vector<LexicalRowIndex> lexical_row_order;
    lexical_row_order.reserve(ordered.size());
    for (std::size_t ordinal{}; ordinal < ordered.size(); ++ordinal) {
        LexicalRowIndex row_index{.ordinal = ordinal};
        const auto [end, error] = std::to_chars(row_index.digits.data(),
                                                row_index.digits.data() + row_index.digits.size(), ordinal);
        if (error != std::errc{})
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Unable to encode a bounded analyzer reference row index"));
        row_index.length = static_cast<std::size_t>(end - row_index.digits.data());
        lexical_row_order.push_back(row_index);
    }
    std::ranges::sort(lexical_row_order, {}, [](const LexicalRowIndex& row_index) {
        return std::string_view{row_index.digits.data(), row_index.length};
    });
    for (const auto& row_index : lexical_row_order)
        append_reference_row(payload, row_index.ordinal, ordered[row_index.ordinal].id,
                             *ordered[row_index.ordinal].reference);
    append_encoded_field(payload, "reference_count", std::to_string(ordered.size()));
    append_encoded_field(payload, "scope", scope);
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "One analyzer reference-set part exceeds the 4 MiB durable event budget",
            "Retry with a smaller part row bound before publishing the complete scope."));

    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_part_event_type},
                      analyzer_reference_part_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-part-sha256-v1:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Decodes one staged part and validates its row identities and publication coordinates.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated staged rows or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetPart>
decode_analyzer_reference_set_part(std::string_view event_type, std::uint32_t schema_version,
                                   std::string_view payload) {
    using namespace analyzer_reference_event_detail;
    if (event_type != analyzer_reference_set_part_event_type ||
        schema_version != analyzer_reference_part_event_schema_version)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Analyzer reference-set part schema is not supported",
            "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Analyzer reference-set part exceeds its durable byte budget"));
    auto parsed = analyzer_reference_event_detail::parse_reference_part_fields(payload);
    if (!parsed)
        return std::unexpected(parsed.error());
    const auto& header = parsed->header;
    const auto invalid = [] {
        return core::Error::make(core::DiagnosticCode::event_corrupt,
                                 "Analyzer reference-set part publication identity or row data is invalid");
    };
    const auto parse_unsigned = [&](std::string_view value) -> core::Result<std::uint64_t> {
        std::uint64_t result{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
        if (error != std::errc{} || end != value.data() + value.size() || !canonical_unsigned_decimal(value))
            return std::unexpected(invalid());
        return result;
    };
    const auto parse_signed = [&](std::string_view value) -> core::Result<std::int64_t> {
        std::int64_t result{};
        const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
        if (error != std::errc{} || end != value.data() + value.size() || !canonical_signed_decimal(value))
            return std::unexpected(invalid());
        return result;
    };
    const auto parse_boolean = [&](std::string_view value) -> core::Result<bool> {
        if (value == "0")
            return false;
        if (value == "1")
            return true;
        return std::unexpected(invalid());
    };
    if (header[0U] != "analyzer-reference-set-part.v1" || header[1U].empty() || header[4U].empty() ||
        header[5U].empty() || header[6U].empty() || header[7U].empty())
        return std::unexpected(invalid());
    const auto part_index = parse_unsigned(header[2U]);
    const auto part_count = parse_unsigned(header[3U]);
    if (!part_index || !part_count || *part_count == 0U || *part_count > maximum_analyzer_reference_set_parts ||
        *part_index >= *part_count)
        return std::unexpected(invalid());

    AnalyzerReferenceSet rows{std::string{header[4U]}, std::string{header[5U]}, std::string{header[6U]},
                              std::string{header[7U]}, {}};
    rows.references.reserve(parsed->rows.size());
    for (const auto& fields : parsed->rows) {
        const auto value = [&](std::size_t index) { return fields[index]; };
        const auto source_space = value(25U);
        const auto target_space = value(31U);
        const auto flow_space = value(6U);
        const auto flow_target_space = value(9U);
        const auto location_name = value(13U);
        const auto provenance = value(19U);
        const auto id = value(10U);
        if (id.empty() || source_space.empty() || source_space.size() > 256U || target_space.size() > 256U ||
            flow_space.size() > 256U || flow_target_space.size() > 256U || location_name.size() > 256U ||
            provenance.empty() || provenance.size() > 4096U)
            return std::unexpected(invalid());
        const auto source_address = parse_unsigned(value(23U));
        const auto target_present = parse_boolean(value(30U));
        const auto operand_present = parse_boolean(value(16U));
        const auto offset_present = parse_boolean(value(14U));
        const auto shift_present = parse_boolean(value(22U));
        const auto flow_present = parse_boolean(value(5U));
        const auto flow_target_present = parse_boolean(value(8U));
        const auto stack_present = parse_boolean(value(27U));
        const auto primary = parse_boolean(value(18U));
        const auto source_reference = parse_boolean(value(24U));
        const auto external = parse_boolean(value(2U));
        const auto entry_point = parse_boolean(value(1U));
        const auto kind = analyzer_reference_event_detail::parse_kind(value(11U));
        const auto access = analyzer_reference_event_detail::parse_access(value(0U));
        const auto origin = analyzer_reference_event_detail::parse_origin(value(17U));
        const auto location = analyzer_reference_event_detail::parse_location_kind(value(12U));
        if (!source_address || !target_present || !operand_present || !offset_present || !shift_present ||
            !flow_present || !flow_target_present || !stack_present || !primary || !source_reference || !external ||
            !entry_point || !kind || !access || !origin || !location)
            return std::unexpected(invalid());

        core::Reference reference;
        reference.id = core::EntityId{std::string{id}};
        reference.source = core::Address{core::AddressSpaceId{std::string{source_space}}, *source_address};
        reference.kind = *kind;
        reference.access = *access;
        reference.origin = *origin;
        reference.location_kind = *location;
        reference.location_name.assign(location_name);
        reference.primary = *primary;
        reference.source_reference = *source_reference;
        reference.external = *external;
        reference.entry_point = *entry_point;
        reference.provenance.assign(provenance);

        if (*target_present) {
            if (target_space.empty())
                return std::unexpected(invalid());
            const auto address = parse_unsigned(value(28U));
            if (!address)
                return std::unexpected(invalid());
            reference.target = core::Address{core::AddressSpaceId{std::string{target_space}}, *address};
        } else if (!target_space.empty() || !value(28U).empty()) {
            return std::unexpected(invalid());
        }
        if (!value(29U).empty())
            reference.target_entity = core::EntityId{std::string{value(29U)}};
        if (*operand_present) {
            const auto operand = parse_unsigned(value(15U));
            if (!operand || *operand > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(invalid());
            reference.operand_index = static_cast<std::uint32_t>(*operand);
        } else if (!value(15U).empty()) {
            return std::unexpected(invalid());
        }
        if (*offset_present) {
            const auto offset = parse_signed(value(20U));
            if (!offset)
                return std::unexpected(invalid());
            reference.offset = *offset;
        } else if (!value(20U).empty()) {
            return std::unexpected(invalid());
        }
        if (*shift_present) {
            const auto shift = parse_unsigned(value(21U));
            if (!shift || *shift > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(invalid());
            reference.shift = static_cast<std::uint32_t>(*shift);
        } else if (!value(21U).empty()) {
            return std::unexpected(invalid());
        }
        if (*flow_present) {
            if (flow_space.empty() || value(4U).empty())
                return std::unexpected(invalid());
            const auto address = parse_unsigned(value(3U));
            if (!address)
                return std::unexpected(invalid());
            core::FlowOverride override_value{
                core::Address{core::AddressSpaceId{std::string{flow_space}}, *address}, std::string{value(4U)},
                std::nullopt};
            if (*flow_target_present) {
                if (flow_target_space.empty())
                    return std::unexpected(invalid());
                const auto target = parse_unsigned(value(7U));
                if (!target)
                    return std::unexpected(invalid());
                override_value.target = core::Address{core::AddressSpaceId{std::string{flow_target_space}}, *target};
            } else if (!flow_target_space.empty() || !value(7U).empty()) {
                return std::unexpected(invalid());
            }
            reference.flow_override = std::move(override_value);
        } else if (!flow_space.empty() || !value(3U).empty() || !value(4U).empty() || *flow_target_present ||
                   !flow_target_space.empty() || !value(7U).empty()) {
            return std::unexpected(invalid());
        }
        if (*stack_present) {
            const auto offset = parse_signed(value(26U));
            if (!offset)
                return std::unexpected(invalid());
            reference.stack_offset = *offset;
        } else if (!value(26U).empty()) {
            return std::unexpected(invalid());
        }
        const auto expected_id = analyzer_reference_row_id(rows.scope, rows.producer_id, reference);
        if (reference.id != expected_id ||
            reference.provenance != analyzer_reference_provenance(rows.scope, rows.producer_id) ||
            (!rows.references.empty() && rows.references.back().id.value() >= reference.id.value()))
            return std::unexpected(invalid());
        rows.references.push_back(std::move(reference));
    }
    return AnalyzerReferenceSetPart{std::string{header[1U]}, static_cast<std::size_t>(*part_index),
                                    static_cast<std::size_t>(*part_count), std::move(rows)};
}

/// Encodes the final publication marker that activates a complete ordered set of staged reference parts.
/// @param project Project whose projection receives this producer output.
/// @param set_id Unique publication identity shared with the staged parts.
/// @param scope Stable resource identity whose output set is being replaced.
/// @param producer_id Stable producer namespace used for scoped replacement and idempotency.
/// @param producer_version Semantic version of the reference-producing behavior and effective profile.
/// @param read_set_fingerprint Fingerprint of the immutable artifact and decoder inputs consumed by the run.
/// @param reference_count Total number of rows across every part.
/// @param part_payload_sha256 SHA-256 digest for each exact part payload, in part order; empty for an empty set.
/// @param correlation Request identity shared by this output and the enclosing analysis operation.
/// @return A bounded manifest event or a diagnostic for invalid metadata, digests, or payload size.
[[nodiscard]] core::Result<EventDraft> analyzer_reference_set_manifest(
    const ProjectId& project, std::string set_id, std::string scope, std::string producer_id,
    std::string producer_version, std::string read_set_fingerprint, std::uint64_t reference_count,
    std::span<const std::string> part_payload_sha256, const CorrelationId& correlation) {
    using namespace analyzer_reference_event_detail;
    constexpr std::uint64_t maximum_total_rows =
        static_cast<std::uint64_t>(maximum_analyzer_reference_set_part_rows) * maximum_analyzer_reference_set_parts;
    if (set_id.empty() || scope.empty() || producer_id.empty() || producer_version.empty() ||
        read_set_fingerprint.empty() || reference_count > maximum_total_rows ||
        part_payload_sha256.size() > maximum_analyzer_reference_set_parts ||
        ((reference_count == 0U) != part_payload_sha256.empty()) ||
        (!part_payload_sha256.empty() &&
         part_payload_sha256.size() > reference_count))
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "An analyzer reference-set manifest has incomplete metadata or an invalid row/part count"));
    for (const auto& digest : part_payload_sha256)
        if (digest.size() != 64U ||
            !std::ranges::all_of(digest, [](unsigned char value) { return std::isxdigit(value) != 0; }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An analyzer reference-set manifest contains a malformed part digest"));

    std::map<std::string, std::string> fields{
        {"payload_schema", "analyzer-reference-set-manifest.v1"},
        {"publication_id", set_id},
        {"scope", scope},
        {"producer_id", producer_id},
        {"producer_version", producer_version},
        {"read_set_fingerprint", read_set_fingerprint},
        {"reference_count", std::to_string(reference_count)},
        {"part_count", std::to_string(part_payload_sha256.size())},
    };
    for (std::size_t index = 0; index < part_payload_sha256.size(); ++index)
        fields.emplace("part." + std::to_string(index) + ".sha256", part_payload_sha256[index]);
    auto payload = encode_fields(fields);
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "The analyzer reference-set manifest exceeds the 4 MiB durable event budget",
            "Reduce the number of parts or use a larger bounded part row count."));

    std::string aggregate_material{"analyzer-reference-set-aggregate.v1"};
    append_component(aggregate_material, scope);
    append_component(aggregate_material, producer_id);
    return EventDraft{project,
                      "analyzer_reference_set",
                      "analyzer-reference-set.v1:" + core::sha256_digest_hex(aggregate_material),
                      std::string{analyzer_reference_set_manifest_event_type},
                      analyzer_reference_manifest_event_schema_version,
                      correlation,
                      std::nullopt,
                      "legacy_analysis",
                      "analyzer-reference-set-manifest-sha256-v1:" + core::sha256_digest_hex(payload),
                      std::move(payload)};
}

/// Decodes the manifest that verifies staged parts before changing the active owner/scope head.
/// @param event_type Event spelling selected by the durable envelope.
/// @param schema_version Event schema version selected by the durable envelope.
/// @param payload Canonical escaped-field bytes retained in the event log.
/// @return Validated publication metadata or an event-corruption/unsupported-schema diagnostic.
[[nodiscard]] core::Result<AnalyzerReferenceSetManifest>
decode_analyzer_reference_set_manifest(std::string_view event_type, std::uint32_t schema_version,
                                       std::string_view payload) {
    using namespace analyzer_reference_event_detail;
    if (event_type != analyzer_reference_set_manifest_event_type ||
        schema_version != analyzer_reference_manifest_event_schema_version)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Analyzer reference-set manifest schema is not supported",
            "Recreate the project from its primary inputs with the current runtime."));
    if (payload.size() > maximum_analyzer_reference_set_part_payload_bytes)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt, "Analyzer reference-set manifest exceeds its durable byte budget"));

    const auto fields = decode_fields(payload);
    auto payload_schema = required_text(fields, "payload_schema");
    auto set_id = required_text(fields, "publication_id");
    auto scope = required_text(fields, "scope");
    auto producer_id = required_text(fields, "producer_id");
    auto producer_version = required_text(fields, "producer_version");
    auto read_set = required_text(fields, "read_set_fingerprint");
    auto reference_count = required_unsigned(fields, "reference_count");
    auto part_count = required_unsigned(fields, "part_count");
    constexpr std::uint64_t maximum_total_rows =
        static_cast<std::uint64_t>(maximum_analyzer_reference_set_part_rows) * maximum_analyzer_reference_set_parts;
    if (!payload_schema || !set_id || !scope || !producer_id || !producer_version || !read_set || !reference_count ||
        !part_count || *payload_schema != "analyzer-reference-set-manifest.v1" || set_id->empty() || scope->empty() ||
        producer_id->empty() || producer_version->empty() || read_set->empty() ||
        *reference_count > maximum_total_rows || *part_count > maximum_analyzer_reference_set_parts ||
        (( *reference_count == 0U) != (*part_count == 0U)) || fields.size() != 8U + *part_count)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::event_corrupt,
            "Analyzer reference-set manifest header or declared digest count is invalid"));

    AnalyzerReferenceSetManifest manifest{std::move(*set_id), std::move(*scope), std::move(*producer_id),
                                          std::move(*producer_version), std::move(*read_set), *reference_count, {}};
    manifest.part_payload_sha256.reserve(static_cast<std::size_t>(*part_count));
    for (std::size_t index = 0; index < static_cast<std::size_t>(*part_count); ++index) {
        const auto field = fields.find("part." + std::to_string(index) + ".sha256");
        if (field == fields.end() || field->second.size() != 64U ||
            !std::ranges::all_of(field->second, [](unsigned char value) { return std::isxdigit(value) != 0; }))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt,
                "Analyzer reference-set manifest has a missing or malformed part digest"));
        manifest.part_payload_sha256.push_back(field->second);
    }
    return manifest;
}

} // namespace recode::core::events
