// Module purpose: These tests protect the durable representation of tentative structure members. They ensure memory
// observations retain exact byte ranges and applicability context without inventing an authoritative member type.
module;

#include <gtest/gtest.h>

export module recode.core.tests.struct_field;

import std;
import recode.core;

namespace recode::core::tests {

/// Verifies that a field with unknown value type round-trips without losing its exact range or context.
TEST(StructField, UnknownTypePayloadPreservesRangeAndContext) {
    const StructFieldHypothesisPayload payload{SubjectRef{"type-root:caller-pointee"},
                                               32U,
                                               4U,
                                               std::nullopt,
                                               std::nullopt,
                                               GuardPrecision::exact,
                                               ConditionContextRef{"abi-call-endpoint-pointee.v1:endpoint-one"}};
    const auto encoded = encode_struct_field_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);
    EXPECT_NE(encoded->find("\"byteOffset\":\"32\""), std::string::npos);
    EXPECT_NE(encoded->find("\"fieldType\":null"), std::string::npos);

    const auto decoded = decode_struct_field_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->byte_offset, 32U);
    EXPECT_EQ(decoded->storage_width_bytes, 4U);
    EXPECT_FALSE(decoded->field_type);
    EXPECT_EQ(decoded->condition_context.value(), "abi-call-endpoint-pointee.v1:endpoint-one");
}

/// Verifies a known candidate type and exact guard remain explicit optional evidence after canonical serialization.
TEST(StructField, TypedGuardedPayloadPreservesTypeAndPrecision) {
    const StructFieldHypothesisPayload payload{
        SubjectRef{"type-root:object"},
        40U,
        8U,
        TypeOccurrenceRef{SubjectRef{"type-root:member"}, TypeInterpretationLevel::pointer},
        ConditionExpressionId{"condition:field-present"},
        GuardPrecision::necessary_overapproximation,
        ConditionContextRef{"call:callee-one"}};
    const auto encoded = encode_struct_field_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);
    const auto decoded = decode_struct_field_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->field_type, payload.field_type);
    EXPECT_EQ(decoded->guard_expression, payload.guard_expression);
    EXPECT_EQ(decoded->guard_precision, GuardPrecision::necessary_overapproximation);
    EXPECT_EQ(decoded->condition_context, payload.condition_context);
}

/// Verifies the stable hypothesis identity includes analysis context for otherwise equal member candidates.
TEST(StructField, CandidateIdentitySeparatesContexts) {
    const SubjectRef owner{"type-root:caller-pointee"};
    const StructFieldHypothesisPayload first_payload{
        owner, 32U, 4U, std::nullopt, std::nullopt, GuardPrecision::exact, ConditionContextRef{"endpoint:first"}};
    const StructFieldHypothesisPayload second_payload{
        owner, 32U, 4U, std::nullopt, std::nullopt, GuardPrecision::exact, ConditionContextRef{"endpoint:second"}};
    const auto first = create_struct_field_hypothesis_record(first_payload, ScopeRef{"resource:fixture"});
    ASSERT_TRUE(first);
    const auto second = create_struct_field_hypothesis_record(second_payload, ScopeRef{"resource:fixture"});
    ASSERT_TRUE(second);
    EXPECT_NE(first->id.value(), second->id.value());
    EXPECT_EQ(first->identity.subject.value(), owner.value());
}

/// Verifies invalid owner and storage intervals are rejected before they can become durable field hypotheses.
TEST(StructField, RejectsInvalidOwnerAndStorageIntervals) {
    const StructFieldHypothesisPayload empty_owner{SubjectRef{},          0U, 4U, std::nullopt, std::nullopt,
                                                   GuardPrecision::exact, {}};
    const StructFieldHypothesisPayload empty_width{SubjectRef{"type-root"}, 0U, 0U, std::nullopt, std::nullopt,
                                                   GuardPrecision::exact,   {}};
    const StructFieldHypothesisPayload overflowing_range{SubjectRef{"type-root"},
                                                         std::numeric_limits<std::uint64_t>::max(),
                                                         1U,
                                                         std::nullopt,
                                                         std::nullopt,
                                                         GuardPrecision::exact,
                                                         {}};
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(empty_owner));
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(empty_width));
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(overflowing_range));
}

/// Verifies durable decoding rejects alternate encodings and over-limit payloads instead of changing their identity.
TEST(StructField, RejectsNoncanonicalOffsetAndOversizedPayload) {
    const StructFieldHypothesisPayload payload{SubjectRef{"type-root"}, 32U, 4U, std::nullopt, std::nullopt,
                                               GuardPrecision::exact,   {}};
    const auto encoded = encode_struct_field_hypothesis_payload(payload);
    ASSERT_TRUE(encoded);

    auto noncanonical = *encoded;
    const auto offset = noncanonical.find("\"byteOffset\":\"32\"");
    ASSERT_NE(offset, std::string::npos);
    noncanonical.replace(offset, std::string_view{"\"byteOffset\":\"32\""}.size(), "\"byteOffset\":\"032\"");
    EXPECT_FALSE(decode_struct_field_hypothesis_payload(noncanonical));

    const std::string oversized(maximum_struct_field_hypothesis_payload_bytes + 1U, 'x');
    EXPECT_FALSE(decode_struct_field_hypothesis_payload(oversized));
}

/// Verifies the typed payload is tied to the generic hypothesis identity before any registry append is attempted.
TEST(StructField, TypedRecordRetainsTheNominatedOwner) {
    const StructFieldHypothesisPayload payload{
        SubjectRef{"type-root:caller-pointee"}, 16U, 8U, std::nullopt, std::nullopt, GuardPrecision::exact, {}};
    const auto record = create_struct_field_hypothesis_record(payload, ScopeRef{"resource:fixture"});
    ASSERT_TRUE(record);
    EXPECT_EQ(record->identity.subject.value(), "type-root:caller-pointee");
    EXPECT_EQ(record->identity.kind, struct_field_hypothesis_kind);
}

/// Verifies that SameType cannot generate a self-lift whose conclusion would depend on its own field identity.
TEST(StructField, RejectsLiftToTheAlreadyNamedSourceSubject) {
    const ScopeRef scope{"resource:fixture"};
    const SubjectRef source_subject{"type-root:source"};
    const auto source_field = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{source_subject, 16U, 4U, std::nullopt, std::nullopt, GuardPrecision::exact, {}},
        scope);
    ASSERT_TRUE(source_field);
    const auto reflexive_relation = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{source_subject, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{source_subject, TypeInterpretationLevel::pointee}},
        scope);
    ASSERT_TRUE(reflexive_relation);

    const auto self_lift =
        derive_struct_field_same_type_lift(StructFieldLiftEvidence{*source_field, *reflexive_relation, source_subject});
    ASSERT_FALSE(self_lift) << "A self-lift would add a circular recipe for the same immutable field";
    EXPECT_EQ(self_lift.error().code, DiagnosticCode::invalid_argument);
}

} // namespace recode::core::tests
