// Module purpose: This translation unit verifies typed field-record validation at an ordinary C++ consumer boundary.
// It keeps the record integrity contract covered while avoiding a compiler module-importer failure on this API call.

#include <gtest/gtest.h>

import recode.core;

namespace recode::core::tests {

/// Verifies valid typed records pass and owner tampering is rejected before a field hypothesis is trusted.
TEST(StructFieldRecord, ValidationChecksIdentityAndPayloadOwner) {
    const StructFieldHypothesisPayload payload{
        SubjectRef{"type-root:caller-pointee"}, 16U, 8U, std::nullopt, std::nullopt, GuardPrecision::exact, {}};
    const auto record = create_struct_field_hypothesis_record(payload, ScopeRef{"resource:fixture"});
    ASSERT_TRUE(record);
    const auto valid_record = validate_struct_field_hypothesis_record(*record);
    ASSERT_TRUE(valid_record);

    auto forged = *record;
    forged.identity.subject = SubjectRef{"type-root:forged-owner"};
    const auto invalid_record = validate_struct_field_hypothesis_record(forged);
    EXPECT_FALSE(invalid_record);

    forged = *record;
    forged.identity.kind = "DifferentHypothesis.v1";
    EXPECT_FALSE(validate_struct_field_hypothesis_record(forged));

    forged = *record;
    forged.identity.required_references.push_back(record->id);
    EXPECT_FALSE(validate_struct_field_hypothesis_record(forged));
}

} // namespace recode::core::tests
