// Module purpose: These tests protect the typed aggregate-layout contract. They verify stable partial identity,
// enumeration-bound complete identity, rejection of unsafe overlaps, and preservation of proof alternatives outside
// the immutable layout payload.
module;

#include <gtest/gtest.h>

export module recode.core.tests.type_aggregate;

import std;
import recode.core;

namespace recode::core::tests {

/// Creates one unconditional field fixture whose range and nominated type subject are explicit.
/// @param subject Stable type subject that owns the candidate field.
/// @param offset Byte offset of the field within the nominated subject.
/// @param width Nonzero storage width of the candidate field in bytes.
/// @param scope Resource/history scope shared by the field and its aggregate fixture.
/// @return Canonical field hypothesis, or the validation diagnostic for invalid fixture input.
[[nodiscard]] Result<HypothesisRecord> make_aggregate_field(const SubjectRef& subject, std::uint64_t offset,
                                                            std::uint32_t width, const ScopeRef& scope) {
    return create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{subject, offset, width, std::nullopt}, scope);
}

/// Verifies a partial aggregate names exact same-root fields and keeps field IDs as mandatory immutable owners.
TEST(TypeAggregate, PartialStructureRoundTripsWithExactFieldSetAndStableRoot) {
    const SubjectRef root{"type-root:fixture-player"};
    const ScopeRef scope{"resource:fixture-player"};
    const auto first = make_aggregate_field(root, 0x10U, 4U, scope);
    const auto second = make_aggregate_field(root, 0x18U, 8U, scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    const std::array fields{*second, *first};

    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate) << (aggregate ? "" : aggregate.error().message);
    EXPECT_TRUE(aggregate->identity.kind == type_aggregate_hypothesis_kind);
    EXPECT_TRUE(aggregate->identity.subject == root);
    EXPECT_TRUE(aggregate->identity.scope == scope);
    EXPECT_EQ(aggregate->identity.required_references.size(), 2U);
    EXPECT_TRUE(std::ranges::is_sorted(aggregate->identity.required_references));

    const auto payload = decode_type_aggregate_hypothesis_payload(aggregate->identity.payload_key);
    ASSERT_TRUE(payload);
    EXPECT_TRUE(payload->layout_kind == TypeAggregateLayoutKind::structure);
    EXPECT_TRUE(payload->completeness == TypeAggregateCompleteness::partial);
    EXPECT_TRUE(std::ranges::equal(payload->field_hypothesis_ids, aggregate->identity.required_references));
    const auto valid_record = validate_type_aggregate_hypothesis_record({*aggregate, fields});
    EXPECT_TRUE(valid_record.has_value());
}

/// Verifies independent field-support routes remain separate from the aggregate's stable exact field-set identity.
TEST(TypeAggregate, IndependentFieldProofsDoNotEnterAggregateIdentity) {
    const SubjectRef root{"type-root:fixture-object"};
    const ScopeRef scope{"resource:fixture-object"};
    const auto field = make_aggregate_field(root, 0x20U, 4U, scope);
    ASSERT_TRUE(field);
    const std::array fields{*field};
    const auto first_aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    const auto second_aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(first_aggregate);
    ASSERT_TRUE(second_aggregate);

    const HypothesisId first_source{"hyp-sha256-v1-source-a"};
    const HypothesisId first_relation{"hyp-sha256-v1-relation-a"};
    const HypothesisId second_source{"hyp-sha256-v1-source-b"};
    const HypothesisId second_relation{"hyp-sha256-v1-relation-b"};
    const auto first_field_recipe =
        DerivationRecord::create(field->id, "field-support-route.v1:a", {first_source, first_relation}, scope);
    const auto second_field_recipe =
        DerivationRecord::create(field->id, "field-support-route.v1:b", {second_source, second_relation}, scope);
    const auto first_aggregate_recipe = create_type_aggregate_support_derivation({*first_aggregate, fields});
    const auto second_aggregate_recipe = create_type_aggregate_support_derivation({*second_aggregate, fields});
    ASSERT_TRUE(first_aggregate_recipe);
    ASSERT_TRUE(second_aggregate_recipe);
    EXPECT_EQ(first_aggregate->id, second_aggregate->id);
    EXPECT_NE(first_field_recipe.id, second_field_recipe.id);
    EXPECT_TRUE(std::ranges::equal(first_aggregate_recipe->premises, second_aggregate_recipe->premises));
    EXPECT_TRUE(std::ranges::equal(first_aggregate_recipe->premises, first_aggregate->identity.required_references));
}

/// Verifies a complete layout needs a well-formed enumeration token and unsupported union claims remain rejected.
TEST(TypeAggregate, RejectsCompleteEnumerationAndUnsupportedLayoutKinds) {
    TypeAggregateHypothesisPayload complete;
    complete.completeness = TypeAggregateCompleteness::complete_enumeration;
    complete.field_hypothesis_ids = {HypothesisId{"hyp-sha256-v1-field"}};
    EXPECT_FALSE(encode_type_aggregate_hypothesis_payload(complete));

    const std::string complete_payload =
        R"({"version":1,"layoutKind":"structure","completeness":"completeEnumeration","fieldHypothesisIds":["hyp-sha256-v1-field"]})";
    EXPECT_FALSE(decode_type_aggregate_hypothesis_payload(complete_payload));
    complete.enumeration_fingerprint = "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'a');
    const auto encoded_complete = encode_type_aggregate_hypothesis_payload(complete);
    ASSERT_TRUE(encoded_complete) << (encoded_complete ? "" : encoded_complete.error().message);
    const auto decoded_complete = decode_type_aggregate_hypothesis_payload(*encoded_complete);
    ASSERT_TRUE(decoded_complete) << (decoded_complete ? "" : decoded_complete.error().message);
    EXPECT_EQ(decoded_complete->completeness, TypeAggregateCompleteness::complete_enumeration);
    EXPECT_EQ(decoded_complete->enumeration_fingerprint, complete.enumeration_fingerprint);
    complete.enumeration_fingerprint = "struct-fields-enumeration-sha256-v1-short";
    EXPECT_FALSE(encode_type_aggregate_hypothesis_payload(complete));

    const std::string union_payload =
        R"({"version":1,"layoutKind":"union","completeness":"partial","fieldHypothesisIds":["hyp-sha256-v1-field"]})";
    EXPECT_FALSE(decode_type_aggregate_hypothesis_payload(union_payload));
}

/// Verifies complete candidate identity changes with field membership while a partial observation remains independent.
TEST(TypeAggregate, CompleteMembershipFingerprintChangesIdentityWithoutChangingPartialCandidate) {
    const SubjectRef root{"type-root:complete-identity"};
    const ScopeRef scope{"resource:complete-identity"};
    const auto field = make_aggregate_field(root, 0x10U, 4U, scope);
    ASSERT_TRUE(field);
    const std::array fields{*field};
    const auto partial = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    const std::string first_fingerprint = "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'a');
    const std::string second_fingerprint = "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'b');
    const auto complete_first =
        create_complete_type_aggregate_hypothesis_record({root, fields, scope}, first_fingerprint);
    const auto complete_second =
        create_complete_type_aggregate_hypothesis_record({root, fields, scope}, second_fingerprint);
    ASSERT_TRUE(partial);
    ASSERT_TRUE(complete_first);
    ASSERT_TRUE(complete_second);
    EXPECT_NE(partial->id, complete_first->id);
    EXPECT_NE(complete_first->id, complete_second->id);
    const auto first_recipe = create_type_aggregate_support_derivation({*complete_first, fields});
    ASSERT_TRUE(first_recipe);
    EXPECT_TRUE(first_recipe->recipe_key.starts_with(type_aggregate_complete_enumeration_rule_version));
    EXPECT_NE(first_recipe->recipe_key.find(first_fingerprint), std::string::npos);
}

/// Verifies overlaps and members from another subject or scope cannot be folded into one aggregate.
TEST(TypeAggregate, RejectsOverlappingOrMismatchedMembers) {
    const SubjectRef root{"type-root:fixture-layout"};
    const ScopeRef scope{"resource:fixture-layout"};
    const auto first = make_aggregate_field(root, 0x08U, 4U, scope);
    const auto overlap = make_aggregate_field(root, 0x0aU, 2U, scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(overlap);
    const std::array overlapping_fields{*first, *overlap};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record({root, overlapping_fields, scope}));

    const SubjectRef other_root{"type-root:another-layout"};
    const auto other_subject = make_aggregate_field(other_root, 0x30U, 4U, scope);
    ASSERT_TRUE(other_subject);
    const std::array other_subject_fields{*other_subject};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record({root, other_subject_fields, scope}));

    const ScopeRef other_scope{"resource:other-layout"};
    const auto other_scope_field = make_aggregate_field(root, 0x30U, 4U, other_scope);
    ASSERT_TRUE(other_scope_field);
    const std::array mismatched_scope_fields{*other_scope_field};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record({root, mismatched_scope_fields, scope}));
}

/// Verifies overlap is admitted only when one explicit group names every alternative at one slot.
TEST(TypeAggregate, ExplicitUnionMemberGroupRecordsOverlapWithoutAutomaticInference) {
    const SubjectRef root{"type-root:explicit-union-group"};
    const ScopeRef scope{"resource:explicit-union-group"};
    const auto narrow = make_aggregate_field(root, 0x08U, 4U, scope);
    const auto wide = make_aggregate_field(root, 0x08U, 8U, scope);
    const auto following = make_aggregate_field(root, 0x10U, 4U, scope);
    ASSERT_TRUE(narrow);
    ASSERT_TRUE(wide);
    ASSERT_TRUE(following);
    const std::array fields{*following, *wide, *narrow};

    // The same overlapping observations remain invalid until the caller explicitly groups the two alternatives.
    const auto ungrouped = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_FALSE(ungrouped);
    EXPECT_NE(ungrouped.error().message.find("+0x8"), std::string::npos)
        << "The rejection should name the offset that the user needs to inspect.";
    const std::array group_members{narrow->id, wide->id};
    const std::array groups{
        TypeAggregateUnionMemberGroup{std::vector<HypothesisId>{group_members.begin(), group_members.end()}}};
    const auto grouped = create_partial_type_aggregate_hypothesis_record(
        {root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, groups});
    ASSERT_TRUE(grouped) << (grouped ? "" : grouped.error().message);

    const auto payload = decode_type_aggregate_hypothesis_payload(grouped->identity.payload_key);
    ASSERT_TRUE(payload);
    ASSERT_EQ(payload->explicit_union_member_groups.size(), 1U);
    EXPECT_EQ(payload->explicit_union_member_groups.front().field_hypothesis_ids.size(), 2U);
    EXPECT_TRUE(std::ranges::is_sorted(payload->explicit_union_member_groups.front().field_hypothesis_ids));
    EXPECT_EQ(payload->field_hypothesis_ids.size(), 3U);
    EXPECT_TRUE(std::ranges::equal(grouped->identity.required_references, payload->field_hypothesis_ids));

    const auto recipe = create_type_aggregate_support_derivation({*grouped, fields});
    ASSERT_TRUE(recipe) << (recipe ? "" : recipe.error().message);
    EXPECT_EQ(recipe->recipe_key, type_aggregate_explicit_union_group_rule_version);

    const std::string enumeration_fingerprint = "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'e');
    const auto complete_grouped = create_complete_type_aggregate_hypothesis_record(
        {root, fields, scope, TypeAggregateCompleteness::complete_enumeration, enumeration_fingerprint, groups},
        enumeration_fingerprint);
    ASSERT_TRUE(complete_grouped) << (complete_grouped ? "" : complete_grouped.error().message);
    EXPECT_NE(complete_grouped->id, grouped->id);
    const auto complete_payload = decode_type_aggregate_hypothesis_payload(complete_grouped->identity.payload_key);
    ASSERT_TRUE(complete_payload);
    EXPECT_EQ(complete_payload->completeness, TypeAggregateCompleteness::complete_enumeration);
    EXPECT_EQ(complete_payload->enumeration_fingerprint, enumeration_fingerprint);
    ASSERT_EQ(complete_payload->explicit_union_member_groups.size(), 1U);
    EXPECT_EQ(complete_payload->explicit_union_member_groups.front().field_hypothesis_ids.size(), 2U);
    const auto complete_recipe = create_type_aggregate_support_derivation({*complete_grouped, fields});
    ASSERT_TRUE(complete_recipe) << (complete_recipe ? "" : complete_recipe.error().message);
    EXPECT_EQ(complete_recipe->recipe_key,
              std::string{type_aggregate_complete_union_group_rule_version} + ":" + enumeration_fingerprint);

    const std::array reordered_group_members{wide->id, narrow->id};
    const std::array reordered_groups{TypeAggregateUnionMemberGroup{
        std::vector<HypothesisId>{reordered_group_members.begin(), reordered_group_members.end()}}};
    const auto same_grouped = create_partial_type_aggregate_hypothesis_record(
        {root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, reordered_groups});
    ASSERT_TRUE(same_grouped);
    EXPECT_EQ(grouped->id, same_grouped->id) << "Canonical group order must not create duplicate aggregate hypotheses.";
}

/// Verifies union member groups cannot conceal unrelated, differently based, or ungrouped overlapping fields.
TEST(TypeAggregate, RejectsMalformedOrIncompleteExplicitUnionGroups) {
    const SubjectRef root{"type-root:invalid-union-group"};
    const ScopeRef scope{"resource:invalid-union-group"};
    const auto first = make_aggregate_field(root, 0x08U, 8U, scope);
    const auto second = make_aggregate_field(root, 0x08U, 4U, scope);
    const auto third = make_aggregate_field(root, 0x0aU, 1U, scope);
    const auto elsewhere = make_aggregate_field(root, 0x20U, 4U, scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    ASSERT_TRUE(third);
    ASSERT_TRUE(elsewhere);
    const std::array fields{*first, *second, *third};

    const std::array partial_group_members{first->id, second->id};
    const std::array partial_group{TypeAggregateUnionMemberGroup{
        std::vector<HypothesisId>{partial_group_members.begin(), partial_group_members.end()}}};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record(
        {root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, partial_group}))
        << "An overlapping third interpretation outside the declared group must still reject the candidate.";

    const std::array mismatched_members{first->id, elsewhere->id};
    const std::array mismatched_group{
        TypeAggregateUnionMemberGroup{std::vector<HypothesisId>{mismatched_members.begin(), mismatched_members.end()}}};
    const std::array mismatched_fields{*first, *elsewhere};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record(
        {root, mismatched_fields, scope, TypeAggregateCompleteness::partial, std::nullopt, mismatched_group}));

    const std::array repeated_members{first->id, second->id};
    const std::array repeated_groups{
        TypeAggregateUnionMemberGroup{std::vector<HypothesisId>{repeated_members.begin(), repeated_members.end()}},
        TypeAggregateUnionMemberGroup{std::vector<HypothesisId>{repeated_members.begin(), repeated_members.end()}}};
    EXPECT_FALSE(encode_type_aggregate_hypothesis_payload(
        TypeAggregateHypothesisPayload{TypeAggregateLayoutKind::structure,
                                       TypeAggregateCompleteness::partial,
                                       {first->id, second->id},
                                       std::nullopt,
                                       {repeated_groups.begin(), repeated_groups.end()}}));

    const std::array unknown_members{first->id, HypothesisId{"hyp-sha256-v1-unknown-union-member"}};
    const std::array unknown_group{
        TypeAggregateUnionMemberGroup{std::vector<HypothesisId>{unknown_members.begin(), unknown_members.end()}}};
    EXPECT_FALSE(encode_type_aggregate_hypothesis_payload(
        TypeAggregateHypothesisPayload{TypeAggregateLayoutKind::structure,
                                       TypeAggregateCompleteness::partial,
                                       {first->id, second->id},
                                       std::nullopt,
                                       {unknown_group.begin(), unknown_group.end()}}));

    const std::array complete_group{TypeAggregateUnionMemberGroup{
        std::vector<HypothesisId>{partial_group_members.begin(), partial_group_members.end()}}};
    const std::string enumeration_fingerprint = "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'd');
    const std::array complete_members{*first, *second};
    const auto complete_grouped = create_complete_type_aggregate_hypothesis_record(
        {root, complete_members, scope, TypeAggregateCompleteness::complete_enumeration, enumeration_fingerprint,
         complete_group},
        enumeration_fingerprint);
    ASSERT_TRUE(complete_grouped) << (complete_grouped ? "" : complete_grouped.error().message);

    // A completeness token cannot conceal an overlapping alternative omitted from the caller-declared group.
    const auto incomplete_complete_group = create_complete_type_aggregate_hypothesis_record(
        {root, fields, scope, TypeAggregateCompleteness::complete_enumeration, enumeration_fingerprint, complete_group},
        enumeration_fingerprint);
    EXPECT_FALSE(incomplete_complete_group)
        << "Complete candidates must still account for every overlap in their exact enumerated member set.";
}

} // namespace recode::core::tests
