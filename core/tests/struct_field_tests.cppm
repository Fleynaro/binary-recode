// Module purpose: These tests protect the retained durable structure-member proposal after path guards and type
// equivalence routes were removed. They keep the field codec limited to an owning subject, byte range, and optional
// member type so callers cannot persist condition or context state through this hypothesis kind.
module;

#include <gtest/gtest.h>

export module recode.core.tests.struct_field;

import std;
import recode.core;

namespace recode::core::tests {

/// Verifies the compact field payload round-trips its owning subject, byte interval, and optional type.
TEST(StructField, UnknownAndTypedPayloadsRoundTrip) {
    const StructFieldHypothesisPayload unknown{SubjectRef{"type-root:caller-pointee"}, 32U, 4U, std::nullopt};
    const auto encoded_unknown = encode_struct_field_hypothesis_payload(unknown);
    ASSERT_TRUE(encoded_unknown);
    EXPECT_NE(encoded_unknown->find("\"byteOffset\":\"32\""), std::string::npos);
    EXPECT_NE(encoded_unknown->find("\"fieldType\":null"), std::string::npos);

    const auto decoded_unknown = decode_struct_field_hypothesis_payload(*encoded_unknown);
    ASSERT_TRUE(decoded_unknown);
    EXPECT_EQ(decoded_unknown->type_subject, unknown.type_subject);
    EXPECT_EQ(decoded_unknown->byte_offset, 32U);
    EXPECT_EQ(decoded_unknown->storage_width_bytes, 4U);
    EXPECT_FALSE(decoded_unknown->field_type);

    const StructFieldHypothesisPayload typed{
        SubjectRef{"type-root:object"}, 40U, 8U,
        TypeOccurrenceRef{SubjectRef{"type-root:member"}, TypeInterpretationLevel::pointer}};
    const auto encoded_typed = encode_struct_field_hypothesis_payload(typed);
    ASSERT_TRUE(encoded_typed);
    const auto decoded_typed = decode_struct_field_hypothesis_payload(*encoded_typed);
    ASSERT_TRUE(decoded_typed);
    EXPECT_EQ(decoded_typed->field_type, typed.field_type);
}

/// Verifies a field candidate's content-derived identity changes when its range or interpreted type changes.
TEST(StructField, CandidateIdentityIncludesPayloadMeaning) {
    const SubjectRef owner{"type-root:caller-pointee"};
    const ScopeRef scope{"resource:fixture"};
    const auto first = create_struct_field_hypothesis_record({owner, 32U, 4U, std::nullopt}, scope);
    const auto moved = create_struct_field_hypothesis_record({owner, 36U, 4U, std::nullopt}, scope);
    const auto typed = create_struct_field_hypothesis_record(
        {owner, 32U, 4U, TypeOccurrenceRef{SubjectRef{"type-root:member"}, TypeInterpretationLevel::value}}, scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(moved);
    ASSERT_TRUE(typed);
    EXPECT_NE(first->id, moved->id);
    EXPECT_NE(first->id, typed->id);
    EXPECT_EQ(first->identity.subject, owner);
    EXPECT_EQ(first->identity.kind, struct_field_hypothesis_kind);
}

/// Verifies owner and interval validation rejects empty, zero-width, and overflowing byte ranges before persistence.
TEST(StructField, RejectsInvalidOwnerAndStorageIntervals) {
    const StructFieldHypothesisPayload empty_owner{SubjectRef{}, 0U, 4U, std::nullopt};
    const StructFieldHypothesisPayload empty_width{SubjectRef{"type-root"}, 0U, 0U, std::nullopt};
    const StructFieldHypothesisPayload overflowing_range{
        SubjectRef{"type-root"}, std::numeric_limits<std::uint64_t>::max(), 1U, std::nullopt};
    const StructFieldHypothesisPayload invalid_type{
        SubjectRef{"type-root"}, 0U, 4U,
        TypeOccurrenceRef{SubjectRef{}, static_cast<TypeInterpretationLevel>(255U)}};
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(empty_owner));
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(empty_width));
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(overflowing_range));
    EXPECT_FALSE(validate_struct_field_hypothesis_payload(invalid_type));
}

/// Verifies canonical decoding rejects the retired guarded/contextual shape and over-limit payloads.
TEST(StructField, RejectsRetiredPayloadFieldsAndOversizedPayload) {
    const std::string retired_shape =
        R"({"version":1,"typeSubject":"type-root","byteOffset":"32","storageWidthBytes":4,"fieldType":null,"guardExpression":null,"guardPrecision":"exact","conditionContext":"call:one"})";
    EXPECT_FALSE(decode_struct_field_hypothesis_payload(retired_shape));

    const std::string oversized(maximum_struct_field_hypothesis_payload_bytes + 1U, 'x');
    EXPECT_FALSE(decode_struct_field_hypothesis_payload(oversized));
}

} // namespace recode::core::tests
