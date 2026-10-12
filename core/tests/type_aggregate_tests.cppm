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
        StructFieldHypothesisPayload{subject, offset, width, std::nullopt, std::nullopt, GuardPrecision::exact, {}},
        scope);
}

/// Creates one exact unguarded pointee SameType proposition for a synthetic route fixture.
/// @param left Stable type subject at the first route endpoint.
/// @param right Stable type subject at the second route endpoint.
/// @param scope Resource/history scope for the relation, or empty for project-wide evidence.
/// @return Canonical SameType proposition, or a diagnostic for an invalid fixture endpoint.
[[nodiscard]] Result<HypothesisRecord> make_aggregate_relation(const SubjectRef& left, const SubjectRef& right,
                                                               const ScopeRef& scope) {
    return create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{left, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{right, TypeInterpretationLevel::pointee},
                                  std::nullopt,
                                  GuardPrecision::exact,
                                  {}},
        scope);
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
    EXPECT_TRUE(payload->applicability_context.empty());
    EXPECT_TRUE(std::ranges::equal(payload->field_hypothesis_ids, aggregate->identity.required_references));
    const auto valid_record = validate_type_aggregate_hypothesis_record({*aggregate, fields});
    EXPECT_TRUE(valid_record.has_value());
}

/// Verifies the starting call context changes aggregate identity while exact member IDs remain unchanged.
TEST(TypeAggregate, PartialContextIsCanonicalIdentityContent) {
    const SubjectRef root{"type-root:context-identity"};
    const ScopeRef scope{"resource:context-identity"};
    const auto field = make_aggregate_field(root, 0x18U, 8U, scope);
    ASSERT_TRUE(field);
    const std::array fields{*field};
    const auto first = create_partial_type_aggregate_hypothesis_record(
        TypeAggregateCreationInput{root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, {},
                                  ConditionContextRef{"callsite:first"}});
    const auto second = create_partial_type_aggregate_hypothesis_record(
        TypeAggregateCreationInput{root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, {},
                                  ConditionContextRef{"callsite:second"}});
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    EXPECT_NE(first->id, second->id);
    const auto decoded = decode_type_aggregate_hypothesis_payload(first->identity.payload_key);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(decoded->applicability_context, ConditionContextRef{"callsite:first"});

    TypeAggregateHypothesisPayload invalid_complete;
    invalid_complete.completeness = TypeAggregateCompleteness::complete_enumeration;
    invalid_complete.field_hypothesis_ids = {field->id};
    invalid_complete.enumeration_fingerprint =
        "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'c');
    invalid_complete.applicability_context = ConditionContextRef{"callsite:first"};
    EXPECT_FALSE(encode_type_aggregate_hypothesis_payload(invalid_complete));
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
    const auto first_aggregate_recipe = create_type_aggregate_support_derivation({*first_aggregate, fields, {}});
    const auto second_aggregate_recipe = create_type_aggregate_support_derivation({*second_aggregate, fields, {}});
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
    const auto first_recipe = create_type_aggregate_support_derivation({*complete_first, fields, {}});
    ASSERT_TRUE(first_recipe);
    EXPECT_TRUE(first_recipe->recipe_key.starts_with(type_aggregate_complete_enumeration_rule_version));
    EXPECT_NE(first_recipe->recipe_key.find(first_fingerprint), std::string::npos);
}

/// Verifies partial layouts retain exact applicability while full layouts and approximate guards remain fail-closed.
TEST(TypeAggregate, PartialLayoutPreservesExactGuardsAndRejectsUnsafeApplicability) {
    const SubjectRef root{"type-root:fixture-layout"};
    const ScopeRef scope{"resource:fixture-layout"};
    const auto first = make_aggregate_field(root, 0x08U, 4U, scope);
    const auto overlap = make_aggregate_field(root, 0x0aU, 2U, scope);
    ASSERT_TRUE(first);
    ASSERT_TRUE(overlap);
    const std::array overlapping_fields{*first, *overlap};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record({root, overlapping_fields, scope}));

    const auto contextual = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{root, 0x20U, 4U, std::nullopt, std::nullopt, GuardPrecision::exact,
                                     ConditionContextRef{"caller-context:one"}},
        scope);
    ASSERT_TRUE(contextual);
    const std::array contextual_fields{*contextual};
    const auto contextual_aggregate = create_partial_type_aggregate_hypothesis_record({root, contextual_fields, scope});
    ASSERT_TRUE(contextual_aggregate) << (contextual_aggregate ? "" : contextual_aggregate.error().message);
    EXPECT_TRUE(create_type_aggregate_support_derivation({*contextual_aggregate, contextual_fields, {}}));
    EXPECT_FALSE(create_complete_type_aggregate_hypothesis_record(
        {root, contextual_fields, scope}, "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'b')));

    const auto guarded = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{root, 0x28U, 4U, std::nullopt, ConditionExpressionId{"guard:layout"},
                                     GuardPrecision::exact, ConditionContextRef{"caller-context:two"}},
        scope);
    ASSERT_TRUE(guarded);
    const std::array guarded_fields{*guarded};
    const auto guarded_aggregate = create_partial_type_aggregate_hypothesis_record({root, guarded_fields, scope});
    ASSERT_TRUE(guarded_aggregate) << (guarded_aggregate ? "" : guarded_aggregate.error().message);
    const auto guarded_payload = decode_type_aggregate_hypothesis_payload(guarded_aggregate->identity.payload_key);
    ASSERT_TRUE(guarded_payload);
    ASSERT_EQ(guarded_payload->field_hypothesis_ids.size(), 1U);
    const auto retained_guard = decode_struct_field_hypothesis_payload(guarded->identity.payload_key);
    ASSERT_TRUE(retained_guard);
    EXPECT_EQ(retained_guard->guard_expression, ConditionExpressionId{"guard:layout"});
    EXPECT_EQ(retained_guard->condition_context, ConditionContextRef{"caller-context:two"});
    EXPECT_TRUE(create_type_aggregate_support_derivation({*guarded_aggregate, guarded_fields, {}}));
    EXPECT_FALSE(create_complete_type_aggregate_hypothesis_record(
        {root, guarded_fields, scope}, "struct-fields-enumeration-sha256-v1-" + std::string(64U, 'c')))
        << "A valid token cannot turn a guarded field interpretation into an unconditional complete member.";

    const auto widened_guard = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{root, 0x2cU, 4U, std::nullopt, ConditionExpressionId{"guard:widened"},
                                     GuardPrecision::necessary_overapproximation,
                                     ConditionContextRef{"caller-context:two"}},
        scope);
    ASSERT_TRUE(widened_guard);
    const std::array widened_guard_fields{*widened_guard};
    EXPECT_FALSE(create_partial_type_aggregate_hypothesis_record({root, widened_guard_fields, scope}))
        << "A widened path condition cannot be presented as an exact conditional member.";

    const SubjectRef other_root{"type-root:another-layout"};
    const auto other_subject = make_aggregate_field(other_root, 0x30U, 4U, scope);
    ASSERT_TRUE(other_subject);
    const std::array other_subject_fields{*other_subject};
    const auto routed_candidate = create_partial_type_aggregate_hypothesis_record({root, other_subject_fields, scope});
    ASSERT_TRUE(routed_candidate);
    EXPECT_FALSE(create_type_aggregate_support_derivation({*routed_candidate, other_subject_fields, {}}));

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

    const auto recipe = create_type_aggregate_support_derivation({*grouped, fields, {}});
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
    const auto complete_recipe = create_type_aggregate_support_derivation({*complete_grouped, fields, {}});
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

/// Verifies F05's three source subjects can support one fixed-root layout through different exact SameType paths.
TEST(TypeAggregate, ThreeFunctionFieldsUseProofRoutesOutsideAggregateIdentity) {
    const SubjectRef root{"type-root:f05-layout"};
    const SubjectRef function_x{"function-entry:X-pointee"};
    const SubjectRef function_y{"function-entry:Y-pointee"};
    const SubjectRef function_z{"function-entry:Z-pointee"};
    const ScopeRef scope{"resource:f05-layout"};
    const auto field_x = make_aggregate_field(function_x, 0x20U, 4U, scope);
    const auto field_y = make_aggregate_field(function_y, 0x30U, 4U, scope);
    const auto field_z = make_aggregate_field(function_z, 0x40U, 8U, scope);
    ASSERT_TRUE(field_x);
    ASSERT_TRUE(field_y);
    ASSERT_TRUE(field_z);
    const std::array fields{*field_x, *field_y, *field_z};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);

    const auto root_to_x = make_aggregate_relation(root, function_x, scope);
    const auto root_to_y = make_aggregate_relation(root, function_y, scope);
    const auto root_to_z = make_aggregate_relation(root, function_z, scope);
    ASSERT_TRUE(root_to_x);
    ASSERT_TRUE(root_to_y);
    ASSERT_TRUE(root_to_z);
    const std::array direct_routes{*root_to_x, *root_to_y, *root_to_z};
    const auto direct_recipe = create_type_aggregate_support_derivation({*aggregate, fields, direct_routes});
    ASSERT_TRUE(direct_recipe) << (direct_recipe ? "" : direct_recipe.error().message);
    const auto project_wide_root_to_x = make_aggregate_relation(root, function_x, {});
    ASSERT_TRUE(project_wide_root_to_x);
    const std::array project_wide_route{*project_wide_root_to_x, *root_to_y, *root_to_z};
    const auto project_wide_recipe = create_type_aggregate_support_derivation({*aggregate, fields, project_wide_route});
    ASSERT_TRUE(project_wide_recipe) << (project_wide_recipe ? "" : project_wide_recipe.error().message);

    const SubjectRef bridge_x{"type-bridge:X"};
    const SubjectRef bridge_y{"type-bridge:Y"};
    const auto root_to_bridge_x = make_aggregate_relation(root, bridge_x, scope);
    const auto bridge_x_to_x = make_aggregate_relation(bridge_x, function_x, scope);
    const auto root_to_bridge_y = make_aggregate_relation(root, bridge_y, scope);
    const auto bridge_y_to_y = make_aggregate_relation(bridge_y, function_y, scope);
    ASSERT_TRUE(root_to_bridge_x);
    ASSERT_TRUE(bridge_x_to_x);
    ASSERT_TRUE(root_to_bridge_y);
    ASSERT_TRUE(bridge_y_to_y);
    const std::array transitive_routes{*root_to_bridge_x, *bridge_x_to_x, *root_to_bridge_y, *bridge_y_to_y,
                                       *root_to_z};
    const auto transitive_recipe = create_type_aggregate_support_derivation({*aggregate, fields, transitive_routes});
    ASSERT_TRUE(transitive_recipe) << (transitive_recipe ? "" : transitive_recipe.error().message);

    EXPECT_EQ(direct_recipe->conclusion, aggregate->id);
    EXPECT_EQ(transitive_recipe->conclusion, aggregate->id);
    EXPECT_NE(direct_recipe->id, transitive_recipe->id);
    EXPECT_EQ(direct_recipe->recipe_key, type_aggregate_same_type_fields_rule_version);
    EXPECT_EQ(transitive_recipe->recipe_key, type_aggregate_same_type_fields_rule_version);
    EXPECT_EQ(direct_recipe->conclusion, transitive_recipe->conclusion);
    EXPECT_EQ(project_wide_recipe->conclusion, aggregate->id)
        << "A project-wide equality proof can support a resource-scoped partial aggregate.";
}

/// Verifies a route recipe cannot smuggle mismatched scope, interpretation level, guard, or unrelated relations.
TEST(TypeAggregate, SameTypeRouteRequiresExactUnconditionalPointeeConnectivity) {
    const SubjectRef root{"type-root:route-validation"};
    const SubjectRef source{"function-entry:route-source"};
    const ScopeRef scope{"resource:route-validation"};
    const auto field = make_aggregate_field(source, 0x20U, 4U, scope);
    ASSERT_TRUE(field);
    const std::array fields{*field};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    EXPECT_FALSE(create_type_aggregate_support_derivation({*aggregate, fields, {}}));

    const ScopeRef wrong_scope{"resource:route-other"};
    const auto wrong_scoped = make_aggregate_relation(root, source, wrong_scope);
    ASSERT_TRUE(wrong_scoped);
    const std::array wrong_scope_route{*wrong_scoped};
    EXPECT_FALSE(create_type_aggregate_support_derivation({*aggregate, fields, wrong_scope_route}));

    const auto guarded = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{root, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{source, TypeInterpretationLevel::pointee},
                                  ConditionExpressionId{"guard:route"}, GuardPrecision::exact,
                                  ConditionContextRef{"context:route"}},
        scope);
    ASSERT_TRUE(guarded);
    const std::array guarded_route{*guarded};
    EXPECT_FALSE(create_type_aggregate_support_derivation({*aggregate, fields, guarded_route}));

    const SubjectRef unrelated{"type-unrelated:route"};
    const auto disconnected = make_aggregate_relation(root, unrelated, scope);
    ASSERT_TRUE(disconnected);
    const std::array disconnected_route{*disconnected};
    EXPECT_FALSE(create_type_aggregate_support_derivation({*aggregate, fields, disconnected_route}));
}

/// Verifies composed callsite routes preserve order, match their starting context, and reject path splicing.
TEST(TypeAggregate, ContextualSameTypeRouteRequiresOrderedCallerPath) {
    const SubjectRef root{"type-root:context-route"};
    const SubjectRef middle{"type-middle:context-route"};
    const SubjectRef leaf{"type-leaf:context-route"};
    const ScopeRef scope{"resource:context-route"};
    const ConditionContextRef first_context{"callsite:root-to-middle"};
    const ConditionContextRef second_context{"callsite:middle-to-leaf"};
    const auto conclusion = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{root, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{leaf, TypeInterpretationLevel::pointee}, std::nullopt,
                                  GuardPrecision::exact, first_context},
        scope);
    const auto first = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{root, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{middle, TypeInterpretationLevel::pointee}, std::nullopt,
                                  GuardPrecision::exact, first_context},
        scope);
    const auto second = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{middle, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{leaf, TypeInterpretationLevel::pointee}, std::nullopt,
                                  GuardPrecision::exact, second_context},
        scope);
    ASSERT_TRUE(conclusion);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    const std::array ordered_route{*first, *second};
    const auto valid = create_type_aggregate_same_type_route_derivation({*conclusion, ordered_route});
    ASSERT_TRUE(valid) << (valid ? "" : valid.error().message);
    EXPECT_NE(valid->recipe_key.find(":ordered-v1:"), std::string::npos);

    const std::array reversed_route{*second, *first};
    EXPECT_FALSE(create_type_aggregate_same_type_route_derivation({*conclusion, reversed_route}));
    const auto replayed = create_type_aggregate_same_type_route_derivation(
        TypeAggregateSameTypeRouteInput{*conclusion, reversed_route, valid->recipe_key});
    ASSERT_TRUE(replayed) << (replayed ? "" : replayed.error().message);
    EXPECT_EQ(replayed->id, valid->id)
        << "Persisted ordered-path identity must recover traversal even though AND premises are stored sorted";

    const auto wrong_start = create_same_type_hypothesis_record(
        SameTypeHypothesisPayload{TypeOccurrenceRef{root, TypeInterpretationLevel::pointee},
                                  TypeOccurrenceRef{middle, TypeInterpretationLevel::pointee}, std::nullopt,
                                  GuardPrecision::exact, ConditionContextRef{"callsite:other-root"}},
        scope);
    ASSERT_TRUE(wrong_start);
    const std::array mismatched_route{*wrong_start, *second};
    EXPECT_FALSE(create_type_aggregate_same_type_route_derivation({*conclusion, mismatched_route}));
}

} // namespace recode::core::tests
