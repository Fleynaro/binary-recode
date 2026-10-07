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

/// Lifts an unconditional candidate to a stable destination selected by an exact pointee-equality proposition.
/// @param source_field Typed field candidate on the graph-local source subject.
/// @param same_type_record Exact unguarded SameType proposition connecting source and nominated subjects.
/// @param nominated_subject Stable aggregate subject chosen from explicit binding evidence.
/// @return One destination field and its exact source-field/equality recipe, or a typed validation error.
Result<StructFieldLiftInference> derive_struct_field_same_type_lift(const StructFieldLiftEvidence& evidence) {
    const auto& source_field = evidence.source_field;
    const auto& same_type_record = evidence.same_type_record;
    const auto& nominated_subject = evidence.nominated_subject;
    if (nominated_subject.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "A field lift requires a stable nominated type subject"));

    const auto source_valid = validate_struct_field_hypothesis_record(source_field);
    if (!source_valid)
        return std::unexpected(source_valid.error());
    const auto relation = decode_same_type_hypothesis_record(same_type_record, false);
    if (!relation)
        return std::unexpected(relation.error());
    if (source_field.identity.scope != same_type_record.identity.scope)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field and its SameType lift proof must have the same scope"));

    const auto source_payload = decode_struct_field_hypothesis_payload(source_field.identity.payload_key);
    if (!source_payload)
        return std::unexpected(source_payload.error());
    if (source_payload->type_subject == nominated_subject)
        return std::unexpected(Error::make(
            DiagnosticCode::invalid_argument,
            "A field lift must move evidence to a distinct stable subject; the source already names that subject"));
    const TypeOccurrenceRef source_type{source_payload->type_subject, TypeInterpretationLevel::pointee};
    const TypeOccurrenceRef destination_type{nominated_subject, TypeInterpretationLevel::pointee};
    const bool connects_source_to_destination =
        (relation->payload.left == source_type && relation->payload.right == destination_type) ||
        (relation->payload.right == source_type && relation->payload.left == destination_type);
    if (!connects_source_to_destination || relation->payload.guard_expression ||
        !relation->payload.condition_context.empty() || relation->payload.guard_precision != GuardPrecision::exact ||
        source_payload->guard_expression || !source_payload->condition_context.empty() ||
        source_payload->guard_precision != GuardPrecision::exact)
        return std::unexpected(Error::make(
            DiagnosticCode::resource_mismatch,
            "A field lift requires an exact unconditional pointee relation and an unconditional source field"));

    // Identity is computed only after replacing the graph-local subject with the explicit, durable nomination.
    auto lifted_payload = *source_payload;
    lifted_payload.type_subject = std::move(nominated_subject);
    auto lifted_field = create_struct_field_hypothesis_record(std::move(lifted_payload), source_field.identity.scope);
    if (!lifted_field)
        return std::unexpected(lifted_field.error());
    auto derivation = DerivationRecord::create(lifted_field->id, std::string{struct_field_same_type_lift_rule_version},
                                               {source_field.id, same_type_record.id}, source_field.identity.scope);
    return StructFieldLiftInference{std::move(*lifted_field), std::move(derivation)};
}

/// Recomputes the nominated field and its complete proof recipe before a runtime boundary accepts it.
/// @param conclusion Immutable field record named by the recipe's conclusion ID.
/// @param derivation Proposed recipe whose rule, scope, and premise set must reproduce exactly.
/// @param source_field Typed source field record named by one recipe premise.
/// @param same_type_record Typed SameType proof named by the other recipe premise.
/// @return Success only when the supplied conclusion and derivation equal the independently reproduced values.
Result<void> validate_struct_field_same_type_lift_derivation(const StructFieldLiftValidation& validation) {
    const auto& conclusion = validation.conclusion;
    const auto& derivation = validation.derivation;
    const auto& source_field = validation.source_field;
    const auto& same_type_record = validation.same_type_record;
    if (derivation.recipe_key != struct_field_same_type_lift_rule_version || derivation.conclusion != conclusion.id ||
        derivation.premises.size() != 2U || !std::ranges::contains(derivation.premises, source_field.id) ||
        !std::ranges::contains(derivation.premises, same_type_record.id))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch,
                        "A field-lift recipe must cite exactly its source field and SameType proof"));

    const auto conclusion_valid = validate_struct_field_hypothesis_record(conclusion);
    if (!conclusion_valid)
        return std::unexpected(conclusion_valid.error());
    const auto payload = decode_struct_field_hypothesis_payload(conclusion.identity.payload_key);
    if (!payload)
        return std::unexpected(payload.error());
    const auto reproduced = derive_struct_field_same_type_lift(
        StructFieldLiftEvidence{source_field, same_type_record, payload->type_subject});
    if (!reproduced)
        return std::unexpected(reproduced.error());
    if (reproduced->hypothesis.id != conclusion.id ||
        reproduced->hypothesis.canonical_key != conclusion.canonical_key ||
        reproduced->hypothesis.identity != conclusion.identity || reproduced->derivation != derivation)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "A field-lift recipe differs from the exact nominated field evidence"));
    return {};
}

} // namespace recode::core
