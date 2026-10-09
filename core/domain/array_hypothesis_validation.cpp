// Module purpose: This implementation unit owns the typed identity boundary for durable array-field proposals.
// Keeping record construction and validation out of the exported module interface reduces MSVC importer work for
// consumer test and runtime modules while ensuring the canonical payload, stable subject, and record digest agree.
module recode.core.array_hypothesis;

namespace recode::core {

/// Creates a stable immutable array-field proposal on its nominated type subject.
/// @param payload Candidate address shape, unknown extents, and exact applicability context.
/// @param scope Resource or module applicability inherited from the graph owners.
/// @return Canonical array-field hypothesis or a payload-validation diagnostic.
Result<HypothesisRecord> create_array_field_hypothesis_record(ArrayFieldHypothesisPayload payload, ScopeRef scope) {
    const auto encoded = encode_array_field_hypothesis_payload(payload);
    if (!encoded)
        return std::unexpected(encoded.error());
    return HypothesisRecord::create(HypothesisIdentity{std::string{array_field_hypothesis_kind}, payload.type_subject,
                                                       *encoded, std::move(scope), {}});
}

/// Validates the stable kind, subject, payload, and canonical digest before registry interpretation.
/// @param record Immutable registry record to check before interpreting its payload.
/// @return Success only for a canonical array-field identity with no generic owner references.
Result<void> validate_array_field_hypothesis_record(const HypothesisRecord& record) {
    if (record.identity.kind != array_field_hypothesis_kind || !record.identity.required_references.empty())
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An array-field hypothesis has an unexpected kind or owner reference"));
    const auto payload = decode_array_field_hypothesis_payload(record.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    if (record.identity.subject != payload->type_subject)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An array-field identity differs from its stable payload subject"));
    const auto canonical = HypothesisRecord::create(record.identity);
    if (canonical.id != record.id || canonical.canonical_key != record.canonical_key)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "An array-field record ID differs from its canonical identity"));
    return {};
}

} // namespace recode::core
