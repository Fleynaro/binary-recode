// Module purpose: This module implementation unit owns the out-of-line integrity boundary for typed structure-field
// records. Keeping validation out of the exported interface limits consumer template work while checking the typed
// payload owner before a pinned registry proposition can be interpreted as a field candidate.
module recode.core.struct_field;

namespace recode::core {

/// Rejects typed field records whose proposition header or stable owner disagrees with the canonical payload.
/// @param record Immutable hypothesis record supplied by a registry view.
/// @return Success when this record has the structure-field kind, no generic mandatory owners, and its payload owner;
/// the hypothesis registry separately checks the full canonical digest.
Result<void> validate_struct_field_hypothesis_record(const HypothesisRecord& record) {
    const bool has_expected_kind = record.identity.kind == struct_field_hypothesis_kind;
    const bool has_no_mandatory_owners = record.identity.required_references.empty();
    if (!has_expected_kind || !has_no_mandatory_owners)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A structure-field hypothesis has an unexpected kind or owner reference"));

    auto payload = decode_struct_field_hypothesis_payload(record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (record.identity.subject != payload->type_subject)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "A structure-field hypothesis identity differs from its payload"));
    return {};
}

} // namespace recode::core
