// Module purpose: These tests define the consumer boundary for turning immutable aggregate candidates into canonical
// types. They protect explicit extent/alignment requirements, user-declared unions, width-only byte storage, and
// rejection paths that could otherwise invent an unsupported member interpretation.
module;

#include <gtest/gtest.h>

export module recode.core.tests.type_aggregate_materializer;

import std;
import recode.core;

namespace recode::core::tests {

/// Creates one supported-looking unconditional field proposition with an optional observed value type.
/// @param subject Stable type subject that owns the proposed member.
/// @param offset Byte offset of the observed member from its nominated object start.
/// @param width Positive storage width retained by the access observation.
/// @param scope Exact resource/history scope shared by the field and aggregate.
/// @param field_type Optional candidate value type whose interpretation needs a user-selected canonical binding.
/// @return Immutable field proposition with canonical payload and identity.
[[nodiscard]] HypothesisRecord make_materializer_field(const SubjectRef& subject, std::uint64_t offset,
                                                       std::uint32_t width, const ScopeRef& scope,
                                                       std::optional<TypeOccurrenceRef> field_type = std::nullopt) {
    const auto result = create_struct_field_hypothesis_record(
        StructFieldHypothesisPayload{subject, offset, width, std::move(field_type), std::nullopt,
                                     GuardPrecision::exact, {}},
        scope);
    if (!result)
        throw std::runtime_error(result.error().message);
    return *result;
}

/// Returns the exact features implemented by the generated type-header consumer.
/// @return Capabilities for packed C++ structures, explicit unions, byte storage, and user extent/alignment.
[[nodiscard]] TypeAggregateConsumerCapabilities materializer_test_consumer() {
    return TypeAggregateConsumerCapabilities{true, true, true, true, true, true};
}

/// Verifies untyped field observations remain explicit byte arrays in the final descriptor graph.
TEST(TypeAggregateMaterializer, RequiresUserExtentAndPreservesUnknownMembersAsBytes) {
    const SubjectRef root{"type-root:materializer-unknown"};
    const ScopeRef scope{"resource:materializer-unknown"};
    const std::array fields{make_materializer_field(root, 4U, 4U, scope),
                            make_materializer_field(root, 16U, 8U, scope)};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    const auto output = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:unknown", "ObservedObject", 24U, 8U, {}, true,
        materializer_test_consumer()});
    ASSERT_TRUE(output) << (output ? "" : output.error().message);
    ASSERT_EQ(output->byte_storage_field_count, 2U);
    ASSERT_EQ(output->union_group_count, 0U);
    ASSERT_EQ(output->types.size(), 4U);
    const auto& structure = output->types.back();
    EXPECT_EQ(structure.name, "ObservedObject");
    EXPECT_EQ(structure.kind, DataTypeKind::structure);
    EXPECT_EQ(structure.size, 24U);
    EXPECT_EQ(structure.alignment, 8U);
    ASSERT_EQ(structure.fields.size(), 2U);
    EXPECT_EQ(structure.fields[0].offset, 4U);
    EXPECT_EQ(structure.fields[1].offset, 16U);
    EXPECT_NE(structure.fields[0].comment.find("Raw bytes"), std::string::npos);
    const auto byte_array = std::ranges::find(output->types, structure.fields[0].type_id, &DataTypeDescriptor::id);
    ASSERT_NE(byte_array, output->types.end());
    EXPECT_EQ(byte_array->kind, DataTypeKind::array);
    EXPECT_EQ(byte_array->element_count, 4U);
    EXPECT_EQ(byte_array->size, 4U);
}

/// Verifies overlap becomes a nested union only when the immutable aggregate records the caller's exact group.
TEST(TypeAggregateMaterializer, CarriesExplicitOverlapGroupIntoUnionDescriptor) {
    const SubjectRef root{"type-root:materializer-union"};
    const ScopeRef scope{"resource:materializer-union"};
    const std::array fields{make_materializer_field(root, 4U, 4U, scope),
                            make_materializer_field(root, 4U, 8U, scope),
                            make_materializer_field(root, 16U, 4U, scope)};
    const TypeAggregateUnionMemberGroup group{{fields[0].id, fields[1].id}};
    const std::array groups{group};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({
        root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, groups});
    ASSERT_TRUE(aggregate) << (aggregate ? "" : aggregate.error().message);
    const auto output = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:union", "UnionObject", 24U, 8U, {}, true,
        materializer_test_consumer()});
    ASSERT_TRUE(output) << (output ? "" : output.error().message);
    ASSERT_EQ(output->union_group_count, 1U);
    const auto& structure = output->types.back();
    ASSERT_EQ(structure.fields.size(), 2U);
    EXPECT_EQ(structure.fields.front().offset, 4U);
    const auto union_type = std::ranges::find(output->types, structure.fields.front().type_id, &DataTypeDescriptor::id);
    ASSERT_NE(union_type, output->types.end());
    EXPECT_EQ(union_type->kind, DataTypeKind::union_type);
    EXPECT_EQ(union_type->size, 8U);
    ASSERT_EQ(union_type->fields.size(), 2U);
    EXPECT_EQ(union_type->fields[0].offset, 0U);
    EXPECT_EQ(union_type->fields[1].offset, 0U);
    EXPECT_NE(union_type->comment.find("Caller-declared alternatives"), std::string::npos);
}

/// Verifies typed candidate evidence cannot be silently materialized as an invented canonical scalar type.
TEST(TypeAggregateMaterializer, RequiresAnExplicitRepresentationForObservedType) {
    const SubjectRef root{"type-root:materializer-typed"};
    const ScopeRef scope{"resource:materializer-typed"};
    const std::array fields{make_materializer_field(
        root, 0U, 4U, scope,
        TypeOccurrenceRef{SubjectRef{"candidate:u32"}, TypeInterpretationLevel::value})};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    const auto rejected = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:typed", "TypedObject", 4U, 4U, {}, false,
        materializer_test_consumer()});
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::unsupported);

    const auto raw_bytes = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:typed", "TypedObject", 4U, 4U, {}, true,
        materializer_test_consumer()});
    ASSERT_TRUE(raw_bytes) << (raw_bytes ? "" : raw_bytes.error().message);
    EXPECT_NE(raw_bytes->types.back().fields.front().comment.find("candidate:u32"), std::string::npos);
}

/// Verifies user-selected canonical field types must match the observed storage width exactly.
TEST(TypeAggregateMaterializer, RejectsCanonicalFieldTypeWithDifferentWidth) {
    const SubjectRef root{"type-root:materializer-binding"};
    const ScopeRef scope{"resource:materializer-binding"};
    const std::array fields{make_materializer_field(root, 0U, 4U, scope)};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    DataTypeDescriptor selected_type;
    selected_type.id = "type.selected-u64";
    selected_type.name = "uint64";
    selected_type.kind = DataTypeKind::unsigned_integer;
    selected_type.size = 8U;
    selected_type.alignment = 8U;
    const std::array bindings{TypeAggregateFieldTypeBinding{fields[0].id, selected_type}};
    const auto rejected = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:binding", "BindingObject", 8U, 8U, bindings, false,
        materializer_test_consumer()});
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies layouts that extend past the user's asserted object size fail before descriptor publication.
TEST(TypeAggregateMaterializer, RejectsObservedMemberPastExplicitExtent) {
    const SubjectRef root{"type-root:materializer-extent"};
    const ScopeRef scope{"resource:materializer-extent"};
    const std::array fields{make_materializer_field(root, 8U, 4U, scope)};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({root, fields, scope});
    ASSERT_TRUE(aggregate);
    const auto rejected = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:extent", "ExtentObject", 8U, 4U, {}, true,
        materializer_test_consumer()});
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies an explicit union cannot be flattened when the destination consumer lacks union support.
TEST(TypeAggregateMaterializer, RejectsExplicitUnionForUnsupportedConsumer) {
    const SubjectRef root{"type-root:materializer-capability"};
    const ScopeRef scope{"resource:materializer-capability"};
    const std::array fields{make_materializer_field(root, 0U, 4U, scope),
                            make_materializer_field(root, 0U, 8U, scope)};
    const std::array groups{TypeAggregateUnionMemberGroup{{fields[0].id, fields[1].id}}};
    const auto aggregate = create_partial_type_aggregate_hypothesis_record({
        root, fields, scope, TypeAggregateCompleteness::partial, std::nullopt, groups});
    ASSERT_TRUE(aggregate);
    auto consumer = materializer_test_consumer();
    consumer.explicit_unions = false;
    const auto rejected = materialize_type_aggregate(TypeAggregateMaterializationInput{
        *aggregate, fields, "materialized:capability", "CapabilityObject", 8U, 8U, {}, true, consumer});
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::unsupported);
}

} // namespace recode::core::tests
