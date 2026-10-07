// Module purpose: This module revalidates immutable SameType-based field-transfer recipes at runtime registry
// boundaries. It keeps the premise-kind and exact-evidence contract reusable without expanding the registry's large
// mutation method, and delegates the proposition-level rederivation to the core field domain.
export module recode.runtime.hypotheses.field_lift_validation;

import recode.core;

export namespace recode::runtime::hypotheses {

/// Validates one durable field-lift recipe against its two previously registered typed evidence premises.
/// @param conclusion Immutable destination field named by the recipe.
/// @param derivation Proposed producer rule and AND-premise list.
/// @param first_premise First registered premise, in canonical derivation ID order.
/// @param second_premise Second registered premise, in canonical derivation ID order.
/// @return Success only when the premises are one field and one SameType relation that exactly reproduce the field.
[[nodiscard]] inline core::Result<void>
validate_struct_field_lift_recipe(const core::HypothesisRecord& conclusion, const core::DerivationRecord& derivation,
                                  const core::HypothesisRecord& first_premise,
                                  const core::HypothesisRecord& second_premise) {
    const core::HypothesisRecord* source_field{};
    const core::HypothesisRecord* relation{};
    if (first_premise.identity.kind == core::struct_field_hypothesis_kind &&
        second_premise.identity.kind == core::same_type_hypothesis_kind) {
        source_field = &first_premise;
        relation = &second_premise;
    } else if (first_premise.identity.kind == core::same_type_hypothesis_kind &&
               second_premise.identity.kind == core::struct_field_hypothesis_kind) {
        source_field = &second_premise;
        relation = &first_premise;
    } else {
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_mismatch,
                              "A field lift must cite one StructField source and one SameType relation"));
    }
    return core::validate_struct_field_same_type_lift_derivation(
        core::StructFieldLiftValidation{conclusion, derivation, *source_field, *relation});
}

} // namespace recode::runtime::hypotheses
