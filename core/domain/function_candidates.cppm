// Module purpose: This module defines portable function-body candidate payloads and canonical resource/space/entry
// subjects. Its bounded codec preserves exact half-open body claims and instruction-byte evidence so project queries,
// replay, and candidate-specific consumers can inspect alternatives without depending on the legacy selected map.
export module recode.core.function_candidates;

import std;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.identifiers;

export namespace recode::core {

/// Represents one same-space body interval using a start-inclusive, end-exclusive convention.
struct FunctionBodyAddressRange final {
    /// First byte included in the candidate body.
    std::uint64_t start{};
    /// First byte after the candidate body; values outside the 64-bit address-offset domain are rejected.
    std::uint64_t end_exclusive{};

    /// Supports exact payload round-trip checks without normalizing distinct candidate ranges.
    friend bool operator==(const FunctionBodyAddressRange&, const FunctionBodyAddressRange&) = default;
};

/// Retains the original machine bytes for one decoded instruction claimed by a function candidate.
struct FunctionInstructionEvidence final {
    /// Start offset of the decoded instruction in the owning body's address space.
    std::uint64_t start{};
    /// Exact bytes used by the decoder; length is derived from this bounded sequence.
    std::vector<std::uint8_t> bytes;

    /// Supports exact comparison of retained decode evidence across persistence and replay.
    friend bool operator==(const FunctionInstructionEvidence&, const FunctionInstructionEvidence&) = default;
};

/// Carries the meaning-bearing body claim independently from name, producer, selection, and lifecycle state.
struct FunctionBodyHypothesisPayload final {
    /// Space-aware entry address that anchors this body interpretation.
    Address entry;
    /// Normalized start-inclusive, end-exclusive byte intervals belonging to the candidate.
    std::vector<FunctionBodyAddressRange> body_ranges;
    /// Ordered decoder start offsets, each paired with one exact instruction-byte observation.
    std::vector<std::uint64_t> instruction_starts;
    /// Exact decoded byte evidence in the same order as `instruction_starts`.
    std::vector<FunctionInstructionEvidence> instruction_evidence;

    /// Supports semantic payload round-trip and candidate identity checks.
    friend bool operator==(const FunctionBodyHypothesisPayload&, const FunctionBodyHypothesisPayload&) = default;
};

/// Creates the stable subject shared by body candidates that interpret one resource entry and address space.
/// @param resource_identity Stable resource identity, normally the primary artifact digest.
/// @param entry Exact address at which the competing function-body interpretations begin.
/// @return Versioned subject whose length-framed components cannot collide on embedded separators.
[[nodiscard]] inline SubjectRef function_body_subject(std::string_view resource_identity, const Address& entry) {
    const auto space = entry.space.name();
    return SubjectRef{"function-body.v1:" + std::to_string(resource_identity.size()) + ":" +
                      std::string{resource_identity} + ":" + std::to_string(space.size()) + ":" + space + ":" +
                      std::to_string(entry.offset)};
}

/// Represents the resource and exact entry parsed from a canonical function-body subject anchor.
struct FunctionBodySubject final {
    /// Stable artifact/resource identity that partitions competing body interpretations.
    std::string resource_identity;
    /// Space-aware entry address whose body interpretations answer this subject.
    Address entry;

    /// Supports verification that a subject parses back to the values used to create it.
    friend bool operator==(const FunctionBodySubject&, const FunctionBodySubject&) = default;
};

/// Decodes the length-framed resource, space, and entry fields from a stable function-body subject.
/// @param subject Canonical subject emitted by `function_body_subject`.
/// @return Parsed resource and entry, or an error for malformed, ambiguous, or non-canonical framing.
[[nodiscard]] Result<FunctionBodySubject> decode_function_body_subject(const SubjectRef& subject) {
    constexpr std::string_view prefix{"function-body.v1:"};
    const std::string_view encoded{subject.value()};
    if (!encoded.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A function-body subject has an unknown versioned prefix"));

    std::size_t offset = prefix.size();
    const auto read_decimal = [&](char delimiter) -> Result<std::uint64_t> {
        const auto end = encoded.find(delimiter, offset);
        if (end == std::string_view::npos || end == offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A function-body subject contains a missing numeric field"));
        std::uint64_t value{};
        const auto [parsed_end, error] = std::from_chars(encoded.data() + offset, encoded.data() + end, value);
        if (error != std::errc{} || parsed_end != encoded.data() + end)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A function-body subject contains an invalid numeric field"));
        offset = end + 1U;
        return value;
    };
    const auto read_component = [&](std::uint64_t length) -> Result<std::string> {
        if (length > encoded.size() - offset)
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "A function-body subject component exceeds its remaining bytes"));
        std::string value{encoded.substr(offset, static_cast<std::size_t>(length))};
        offset += static_cast<std::size_t>(length);
        return value;
    };
    const auto consume_separator = [&]() -> bool {
        if (offset >= encoded.size() || encoded[offset] != ':')
            return false;
        ++offset;
        return true;
    };

    const auto resource_length = read_decimal(':');
    if (!resource_length)
        return std::unexpected(resource_length.error());
    const auto resource = read_component(*resource_length);
    if (!resource || resource->empty() || !consume_separator())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-body subject has an empty resource or invalid boundary"));
    const auto space_length = read_decimal(':');
    if (!space_length)
        return std::unexpected(space_length.error());
    const auto space = read_component(*space_length);
    if (!space || space->empty() || !consume_separator() || offset >= encoded.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-body subject has an empty space or missing entry offset"));

    std::uint64_t entry_offset{};
    const auto [parsed_end, error] =
        std::from_chars(encoded.data() + offset, encoded.data() + encoded.size(), entry_offset);
    if (error != std::errc{} || parsed_end != encoded.data() + encoded.size())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A function-body subject contains an invalid entry offset"));
    FunctionBodySubject result{*resource, Address{AddressSpaceId{*space}, entry_offset}};
    if (function_body_subject(result.resource_identity, result.entry) != subject)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-body subject does not use canonical length framing"));
    return result;
}

/// Creates the stable subject for alternative names asserted at one resource entry.
/// @param resource_identity Stable resource identity, normally the primary artifact digest.
/// @param entry Exact address whose discovered or edited names are being queried.
/// @return Versioned subject whose length-framed components cannot collide on embedded separators.
[[nodiscard]] inline SubjectRef function_name_subject(std::string_view resource_identity, const Address& entry) {
    const auto space = entry.space.name();
    return SubjectRef{"function-name.v1:" + std::to_string(resource_identity.size()) + ":" +
                      std::string{resource_identity} + ":" + std::to_string(space.size()) + ":" + space + ":" +
                      std::to_string(entry.offset)};
}

/// Decodes a canonical function-name subject into its resource and entry anchor.
/// @param subject Canonical subject emitted by `function_name_subject`.
/// @return Parsed resource and entry, or an error for malformed or non-canonical framing.
[[nodiscard]] Result<FunctionBodySubject> decode_function_name_subject(const SubjectRef& subject) {
    constexpr std::string_view prefix{"function-name.v1:"};
    const std::string_view encoded{subject.value()};
    if (!encoded.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A function-name subject has an unknown versioned prefix"));
    const auto body_subject = SubjectRef{"function-body.v1:" + std::string{encoded.substr(prefix.size())}};
    const auto decoded = decode_function_body_subject(body_subject);
    if (!decoded || function_name_subject(decoded->resource_identity, decoded->entry) != subject)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-name subject does not use canonical length framing"));
    return decoded;
}

/// Creates the stable subject that groups competing user preferences for one function entry.
/// @param resource_identity Stable resource identity, normally the primary artifact digest.
/// @param entry Exact address whose candidate selection is being stated.
/// @return Versioned, length-framed subject distinct from body and name interpretation subjects.
[[nodiscard]] inline SubjectRef function_selection_subject(std::string_view resource_identity, const Address& entry) {
    const auto space = entry.space.name();
    return SubjectRef{"function-selection.v1:" + std::to_string(resource_identity.size()) + ":" +
                      std::string{resource_identity} + ":" + std::to_string(space.size()) + ":" + space + ":" +
                      std::to_string(entry.offset)};
}

/// Decodes a canonical function-selection subject into its resource and entry anchor.
/// @param subject Canonical subject emitted by `function_selection_subject`.
/// @return Parsed resource and entry, or an error for malformed or non-canonical framing.
[[nodiscard]] Result<FunctionBodySubject> decode_function_selection_subject(const SubjectRef& subject) {
    constexpr std::string_view prefix{"function-selection.v1:"};
    const std::string_view encoded{subject.value()};
    if (!encoded.starts_with(prefix))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-selection subject has an unknown versioned prefix"));
    const auto body_subject = SubjectRef{"function-body.v1:" + std::string{encoded.substr(prefix.size())}};
    const auto decoded = decode_function_body_subject(body_subject);
    if (!decoded || function_selection_subject(decoded->resource_identity, decoded->entry) != subject)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-selection subject does not use canonical length framing"));
    return decoded;
}

/// Encodes and validates one bounded function-body hypothesis payload using canonical little-endian framing.
/// @param body Entry, half-open ranges, instruction starts, and exact bytes proposed by one discovery interpretation.
/// @return Stable schema-versioned bytes or a diagnostic when evidence is incomplete, inconsistent, or oversized.
[[nodiscard]] inline Result<std::string>
encode_function_body_hypothesis_payload(const FunctionBodyHypothesisPayload& body) {
    constexpr std::size_t maximum_payload_size = 16U * 1024U * 1024U;
    constexpr std::size_t maximum_item_count = 1'000'000U;
    if (body.entry.space.name().empty() || body.body_ranges.empty() || body.body_ranges.size() > maximum_item_count ||
        body.instruction_starts.empty() || body.instruction_starts.size() > maximum_item_count ||
        body.instruction_starts.size() != body.instruction_evidence.size())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A function-body hypothesis requires bounded ranges and matching decode evidence"));

    bool entry_is_covered = false;
    std::uint64_t previous_end{};
    for (std::size_t index = 0; index < body.body_ranges.size(); ++index) {
        const auto& range = body.body_ranges[index];
        if (range.start >= range.end_exclusive || (index > 0U && range.start < previous_end))
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Function-body ranges must be non-empty, ordered, and non-overlapping"));
        previous_end = range.end_exclusive;
        entry_is_covered |= range.start <= body.entry.offset && body.entry.offset < range.end_exclusive;
    }
    if (!entry_is_covered)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A function-body hypothesis range does not cover its entry address"));

    std::uint64_t previous_instruction_end{};
    for (std::size_t index = 0; index < body.instruction_starts.size(); ++index) {
        const auto start = body.instruction_starts[index];
        const auto& evidence = body.instruction_evidence[index];
        if ((index > 0U && body.instruction_starts[index - 1U] >= start) || evidence.start != start ||
            (index > 0U && start < previous_instruction_end) || evidence.bytes.empty() ||
            evidence.bytes.size() > std::numeric_limits<std::uint64_t>::max() - start)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "Function-body instruction starts and their byte evidence must be ordered and consistent"));
        const auto end = start + static_cast<std::uint64_t>(evidence.bytes.size());
        previous_instruction_end = end;
        const bool body_contains_instruction = std::ranges::any_of(
            body.body_ranges, [&](const auto& range) { return range.start <= start && end <= range.end_exclusive; });
        if (!body_contains_instruction)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument,
                            "A decoded instruction extends beyond every owning function-body range"));
    }

    std::string payload;
    const auto append_u64 = [&](std::uint64_t value) {
        if (payload.size() > maximum_payload_size - sizeof(value))
            return false;
        for (unsigned shift = 0; shift < 64U; shift += 8U)
            payload.push_back(static_cast<char>((value >> shift) & 0xffU));
        return true;
    };
    const auto append_component = [&](std::string_view value) {
        if (value.size() > maximum_payload_size - sizeof(std::uint64_t) ||
            payload.size() > maximum_payload_size - sizeof(std::uint64_t) - value.size())
            return false;
        if (!append_u64(static_cast<std::uint64_t>(value.size())))
            return false;
        payload.append(value);
        return true;
    };
    if (!append_component("recode.function-body-hypothesis.v1") || !append_component(body.entry.space.name()) ||
        !append_u64(body.entry.offset) || !append_u64(static_cast<std::uint64_t>(body.body_ranges.size())))
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A function-body hypothesis exceeds the bounded payload size"));
    for (const auto& range : body.body_ranges)
        if (!append_u64(range.start) || !append_u64(range.end_exclusive))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A function-body hypothesis exceeds the bounded payload size"));
    if (!append_u64(static_cast<std::uint64_t>(body.instruction_starts.size())))
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A function-body hypothesis exceeds the bounded payload size"));
    for (const auto start : body.instruction_starts)
        if (!append_u64(start))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A function-body hypothesis exceeds the bounded payload size"));
    if (!append_u64(static_cast<std::uint64_t>(body.instruction_evidence.size())))
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A function-body hypothesis exceeds the bounded payload size"));
    for (const auto& evidence : body.instruction_evidence) {
        if (!append_u64(evidence.start) || !append_u64(static_cast<std::uint64_t>(evidence.bytes.size())))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A function-body hypothesis exceeds the bounded payload size"));
        if (evidence.bytes.size() > maximum_payload_size ||
            payload.size() > maximum_payload_size - evidence.bytes.size())
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "A function-body hypothesis exceeds the bounded payload size"));
        for (const auto byte : evidence.bytes)
            payload.push_back(static_cast<char>(byte));
    }
    return payload;
}

/// Decodes a bounded function-body payload and rejects malformed, incomplete, or non-canonical candidate evidence.
/// @param payload Versioned little-endian bytes retained by a FunctionBodyHypothesis record.
/// @return Validated typed body facts or an event-corruption diagnostic for any invalid field or framing.
[[nodiscard]] inline Result<FunctionBodyHypothesisPayload>
decode_function_body_hypothesis_payload(std::string_view payload) {
    constexpr std::size_t maximum_payload_size = 16U * 1024U * 1024U;
    constexpr std::uint64_t maximum_item_count = 1'000'000U;
    if (payload.size() > maximum_payload_size)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A function-body hypothesis exceeds the supported payload size"));

    std::size_t offset{};
    const auto read_u64 = [&](std::size_t& cursor) -> Result<std::uint64_t> {
        if (cursor > payload.size() || payload.size() - cursor < sizeof(std::uint64_t))
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis contains a truncated integer"));
        std::uint64_t value{};
        for (unsigned shift = 0; shift < 64U; shift += 8U)
            value |= static_cast<std::uint64_t>(static_cast<std::uint8_t>(payload[cursor++])) << shift;
        return value;
    };
    const auto read_component = [&](std::size_t& cursor) -> Result<std::string> {
        const auto length = read_u64(cursor);
        if (!length)
            return std::unexpected(length.error());
        if (*length > payload.size() - cursor)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A function-body component exceeds its remaining payload"));
        std::string value{payload.substr(cursor, static_cast<std::size_t>(*length))};
        cursor += static_cast<std::size_t>(*length);
        return value;
    };
    const auto schema = read_component(offset);
    const auto space = read_component(offset);
    if (!schema || !space || *schema != "recode.function-body-hypothesis.v1" || space->empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A function-body hypothesis has an unknown schema or empty address space"));
    const auto entry = read_u64(offset);
    const auto range_count = read_u64(offset);
    if (!entry || !range_count || *range_count == 0U || *range_count > maximum_item_count ||
        *range_count > (payload.size() - offset) / (2U * sizeof(std::uint64_t)))
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis has an invalid range count"));

    FunctionBodyHypothesisPayload body;
    body.entry = Address{AddressSpaceId{std::move(*space)}, *entry};
    body.body_ranges.reserve(static_cast<std::size_t>(*range_count));
    for (std::uint64_t index = 0; index < *range_count; ++index) {
        const auto start = read_u64(offset);
        const auto end_exclusive = read_u64(offset);
        if (!start || !end_exclusive)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis contains a truncated range"));
        body.body_ranges.push_back(FunctionBodyAddressRange{*start, *end_exclusive});
    }
    const auto start_count = read_u64(offset);
    if (!start_count || *start_count == 0U || *start_count > maximum_item_count ||
        *start_count > (payload.size() - offset) / sizeof(std::uint64_t))
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis has an invalid instruction count"));
    body.instruction_starts.reserve(static_cast<std::size_t>(*start_count));
    for (std::uint64_t index = 0; index < *start_count; ++index) {
        const auto start = read_u64(offset);
        if (!start)
            return std::unexpected(start.error());
        body.instruction_starts.push_back(*start);
    }
    const auto evidence_count = read_u64(offset);
    if (!evidence_count || *evidence_count != *start_count || *evidence_count > maximum_item_count ||
        *evidence_count > (payload.size() - offset) / (2U * sizeof(std::uint64_t)))
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A function-body hypothesis has inconsistent instruction evidence"));
    body.instruction_evidence.reserve(static_cast<std::size_t>(*evidence_count));
    for (std::uint64_t index = 0; index < *evidence_count; ++index) {
        const auto start = read_u64(offset);
        const auto byte_count = read_u64(offset);
        if (!start || !byte_count || *byte_count == 0U || *byte_count > payload.size() - offset)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A function-body hypothesis contains invalid instruction bytes"));
        std::vector<std::uint8_t> bytes;
        bytes.reserve(static_cast<std::size_t>(*byte_count));
        for (std::uint64_t byte = 0; byte < *byte_count; ++byte)
            bytes.push_back(static_cast<std::uint8_t>(payload[offset++]));
        body.instruction_evidence.push_back(FunctionInstructionEvidence{*start, std::move(bytes)});
    }
    if (offset != payload.size())
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis contains trailing bytes"));
    const auto canonical = encode_function_body_hypothesis_payload(body);
    if (!canonical || std::string_view{*canonical} != payload)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A function-body hypothesis payload is not canonical"));
    return body;
}

} // namespace recode::core
