// Module purpose: This module defines durable, type-unknown or typed structure-member candidates on a nominated
// subject. It owns only the canonical field proposition and its bounded codec; graph-derived inference and layout
// aggregation live in their own runtime paths so an observed byte range never becomes an authoritative declaration.
module;

#include <nlohmann/json.hpp>

export module recode.core.struct_field;

import std;
import recode.core.diagnostics;
import recode.core.hypothesis;
import recode.core.identifiers;

export namespace recode::core {

/// Stable proposition kind for one candidate member interpretation on a nominated type subject.
inline constexpr std::string_view struct_field_hypothesis_kind{"StructFieldHypothesis.v1"};
/// Bounds the canonical JSON payload size accepted for one field candidate.
inline constexpr std::size_t maximum_struct_field_hypothesis_payload_bytes{64U * 1024U};

/// Stores one non-overflowing byte-range field proposal without treating the proposal as a selected declaration.
struct StructFieldHypothesisPayload final {
    /// Stable structure/type subject that owns the proposed member.
    SubjectRef type_subject;
    /// Nonnegative byte offset of the candidate member relative to its nominated subject.
    std::uint64_t byte_offset{};
    /// Candidate member storage width in bytes; access support does not make this width authoritative.
    std::uint32_t storage_width_bytes{};
    /// Interpreted member value type, or empty when observations do not establish one.
    std::optional<TypeOccurrenceRef> field_type;

    /// Compares the member's stable subject, range, width, and optional type interpretation.
    friend bool operator==(const StructFieldHypothesisPayload&, const StructFieldHypothesisPayload&) = default;
};

/// Validates the stable subject, storage interval, and optional type of a field proposal.
/// @param payload Candidate member interpretation decoded from source or an untrusted event.
/// @return Success only when the byte range and optional typed reference are valid.
[[nodiscard]] inline Result<void>
validate_struct_field_hypothesis_payload(const StructFieldHypothesisPayload& payload) {
    if (payload.type_subject.empty() || payload.storage_width_bytes == 0U ||
        payload.storage_width_bytes > std::numeric_limits<std::uint64_t>::max() - payload.byte_offset)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "A structure-field candidate needs a stable subject and a nonempty nonoverflowing byte range"));
    if (payload.field_type &&
        (payload.field_type->subject.empty() || !is_valid_type_interpretation_level(payload.field_type->level)))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A structure-field candidate has an invalid optional type"));
    return {};
}

/// Encodes one field proposal as bounded canonical JSON while preserving unknown member type explicitly.
/// @param payload Candidate offset, storage width, and optional type to persist.
/// @return Canonical JSON bytes, or a diagnostic when the values are invalid or exceed the payload limit.
[[nodiscard]] inline Result<std::string> encode_struct_field_hypothesis_payload(StructFieldHypothesisPayload payload) {
    if (const auto valid = validate_struct_field_hypothesis_payload(payload); !valid)
        return std::unexpected(valid.error());
    nlohmann::json field_type = nullptr;
    if (payload.field_type)
        field_type = nlohmann::json{{"subject", payload.field_type->subject.value()},
                                    {"level", type_interpretation_level_name(payload.field_type->level)}};
    const nlohmann::json encoded{{"version", 1},
                                 {"typeSubject", payload.type_subject.value()},
                                 {"byteOffset", std::to_string(payload.byte_offset)},
                                 {"storageWidthBytes", payload.storage_width_bytes},
                                 {"fieldType", std::move(field_type)}};
    auto bytes = encoded.dump();
    if (bytes.size() > maximum_struct_field_hypothesis_payload_bytes)
        return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                           "A structure-field hypothesis payload exceeds its byte limit"));
    return bytes;
}

/// Decodes and canonically verifies one bounded field-candidate payload.
/// @param bytes Exact UTF-8 JSON bytes retained in the immutable hypothesis identity.
/// @return Typed field-candidate values or a corruption/size diagnostic.
[[nodiscard]] inline Result<StructFieldHypothesisPayload>
decode_struct_field_hypothesis_payload(std::string_view bytes) {
    if (bytes.empty() || bytes.size() > maximum_struct_field_hypothesis_payload_bytes)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A structure-field payload has an invalid byte length"));
    try {
        const auto encoded = nlohmann::json::parse(bytes);
        if (!encoded.is_object() || encoded.size() != 5U || !encoded.contains("version") ||
            !encoded.at("version").is_number_integer() || encoded.at("version").get<int>() != 1 ||
            !encoded.contains("typeSubject") || !encoded.at("typeSubject").is_string() ||
            !encoded.contains("byteOffset") || !encoded.at("byteOffset").is_string() ||
            !encoded.contains("storageWidthBytes") || !encoded.at("storageWidthBytes").is_number_unsigned() ||
            !encoded.contains("fieldType"))
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field payload has an unknown schema or missing fields"));

        std::uint64_t byte_offset{};
        const auto& offset_text = encoded.at("byteOffset").get_ref<const std::string&>();
        const auto [offset_end, offset_error] =
            std::from_chars(offset_text.data(), offset_text.data() + offset_text.size(), byte_offset);
        if (offset_text.empty() || offset_error != std::errc{} || offset_end != offset_text.data() + offset_text.size())
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field offset is not a canonical unsigned decimal"));

        const auto width = encoded.at("storageWidthBytes").get<std::uint32_t>();
        std::optional<TypeOccurrenceRef> field_type;
        const auto& encoded_type = encoded.at("fieldType");
        if (!encoded_type.is_null()) {
            if (!encoded_type.is_object() || encoded_type.size() != 2U || !encoded_type.contains("subject") ||
                !encoded_type.at("subject").is_string() || !encoded_type.contains("level") ||
                !encoded_type.at("level").is_string())
                return std::unexpected(
                    Error::make(DiagnosticCode::event_corrupt, "A structure-field value type has an invalid shape"));
            std::optional<TypeInterpretationLevel> level;
            const auto& level_name = encoded_type.at("level").get_ref<const std::string&>();
            if (level_name == "value")
                level = TypeInterpretationLevel::value;
            else if (level_name == "pointer")
                level = TypeInterpretationLevel::pointer;
            else if (level_name == "pointee")
                level = TypeInterpretationLevel::pointee;
            else if (level_name == "qualified_storage")
                level = TypeInterpretationLevel::qualified_storage;
            if (!level)
                return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                                   "A structure-field type uses an unknown interpretation level"));
            field_type = TypeOccurrenceRef{SubjectRef{encoded_type.at("subject").get<std::string>()}, *level};
        }

        StructFieldHypothesisPayload payload{SubjectRef{encoded.at("typeSubject").get<std::string>()}, byte_offset,
                                             width, std::move(field_type)};
        if (const auto valid = validate_struct_field_hypothesis_payload(payload); !valid)
            return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                               "A structure-field payload violates its range or type contract"));
        const auto canonical = encode_struct_field_hypothesis_payload(payload);
        if (!canonical || *canonical != bytes)
            return std::unexpected(
                Error::make(DiagnosticCode::event_corrupt, "A structure-field payload is not in canonical JSON form"));
        return payload;
    } catch (const std::exception&) {
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "A structure-field payload contains malformed JSON"));
    }
}

/// Creates a stable candidate record whose identity is the nominated type subject and canonical field payload.
/// @param payload Candidate offset, storage width, and optional type interpretation.
/// @param scope Resource/module applicability inherited by the immutable proposition.
/// @return Canonical field hypothesis, or a validation/encoding diagnostic.
[[nodiscard]] inline Result<HypothesisRecord>
create_struct_field_hypothesis_record(StructFieldHypothesisPayload payload, ScopeRef scope = {}) {
    auto encoded = encode_struct_field_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    const auto subject = payload.type_subject;
    return HypothesisRecord::create(HypothesisIdentity{
        std::string{struct_field_hypothesis_kind}, subject, std::move(*encoded), std::move(scope), {}});
}

/// Validates a typed field proposition against its canonical payload and kind/subject identity.
/// @param record Immutable hypothesis record supplied by a pinned registry snapshot.
/// @return Success only when the kind and stable subject agree; the registry verifies the record digest.
[[nodiscard]] Result<void> validate_struct_field_hypothesis_record(const HypothesisRecord& record);

} // namespace recode::core
