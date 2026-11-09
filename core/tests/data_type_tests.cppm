// Module purpose: This module verifies data-type descriptor invariants and canonical serialization behavior. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.data_types;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Verifies that a complete structure graph survives the deterministic event field codec.
/// Stable child IDs and layout metadata are asserted because replay must not reconstruct them from display text.
TEST(CoreDataTypeTest, CompleteStructurePayloadPreservesStableChildren) {
    DataTypeDescriptor type;
    type.id = "type.player";
    type.path = "game";
    type.name = "Player";
    type.kind = DataTypeKind::structure;
    type.size = 16;
    type.alignment = 8;
    type.file_id = "type-file.player";
    type.fields.push_back(DataTypeField{"field.health", "health", "type.uint64", 8, 8, 0, 0, 1, "Health points"});
    type.enum_values.push_back(DataTypeEnumValue{"enum.unused", "Unused", -1, 0, "Sentinel"});
    type.function_signature = DataTypeFunctionSignature{
        "type.void", {{"parameter.callback", "callback", "type.callback", 0, "rcx", "Callback argument"}},
        "cdecl",     true,
        false,       false,
        false,       ""};

    const auto fields = events::decode_fields(events::encode_data_type(ProjectId{"test-project"}, type));
    EXPECT_EQ(fields.at("id"), "type.player");
    EXPECT_EQ(fields.at("field.0.id"), "field.health");
    EXPECT_EQ(fields.at("field.0.offset"), "8");
    EXPECT_EQ(fields.at("field.0.bit_offset"), "0");
    EXPECT_EQ(fields.at("field.0.bit_size"), "0");
    EXPECT_EQ(fields.at("field.0.comment"), "Health points");
    EXPECT_EQ(fields.at("enum.0.value"), "-1");
    EXPECT_EQ(fields.at("enum.0.comment"), "Sentinel");
    EXPECT_EQ(fields.at("signature.parameter.0.type_id"), "type.callback");
    EXPECT_EQ(fields.at("signature.parameter.0.comment"), "Callback argument");
    EXPECT_EQ(fields.at("file_id"), "type-file.player");
}

/// Verifies that adjacent bit ranges may share storage while actual bit overlap and ordinary-field overlap remain
/// invalid.
TEST(CoreDataTypeTest, CompositeLayoutAllowsDisjointBitFieldsToShareStorage) {
    DataTypeDescriptor type;
    type.id = "type.flags";
    type.name = "Flags";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.alignment = 4;
    type.fields = {
        {"field.ready", "ready", "type.uint32", 0, 4, 0, 1, 0, "Ready flag"},
        {"field.mode", "mode", "type.uint32", 0, 4, 1, 3, 1, "Mode bits"},
        {"field.count", "count", "type.uint32", 4, 4, 0, 0, 2, "Item count"},
    };

    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.fields[1].bit_offset = 0;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("overlap"), std::string::npos);

    type.fields[1].bit_size = 0;
    type.fields[1].bit_offset = 0;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("overlap"), std::string::npos);
}

/// Verifies that generated file bindings preserve multiple type order and readonly policy in events.
TEST(CoreDataTypeTest, TypeFilePayloadPreservesOrderedMembers) {
    const DataTypeFileBinding file{"file.player", "types/player.h", {"type.enum", "type.player"}, true};
    const auto draft = events::type_file_state_changed(ProjectId{"project"}, file, CorrelationId{"correlation"});
    const auto fields = events::decode_fields(draft.payload);
    EXPECT_EQ(fields.at("relative_path"), "types/player.h");
    EXPECT_EQ(fields.at("type.0"), "type.enum");
    EXPECT_EQ(fields.at("type.1"), "type.player");
    EXPECT_EQ(fields.at("readonly"), "1");
}

/// Verifies a generated file owns mixed entity membership and deterministic manual layout metadata.
TEST(CoreGeneratedSourceTest, FileLayoutKeepsMixedMembersAndOrderPolicy) {
    GeneratedSourceFile file;
    file.id = "source-file.module-header";
    file.relative_path = "modules/player.h";
    file.kind = GeneratedSourceFileKind::header;
    file.order_mode = GeneratedSourceOrderMode::manual;
    file.sort_key = "name";
    file.group_by_namespace = true;
    file.namespace_order = {"game", "game::detail"};
    file.members = {
        {GeneratedSourceEntityKind::function, "function.open", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::data_type, "type.player", GeneratedSourceEntityRole::definition},
        {GeneratedSourceEntityKind::function, "function.close", GeneratedSourceEntityRole::declaration},
        {GeneratedSourceEntityKind::global, "global.count", GeneratedSourceEntityRole::declaration},
    };

    EXPECT_FALSE(validate_generated_source_file(file).has_value());
    const auto draft = events::generated_source_file_state_changed(
        ProjectId{"project"}, file, CorrelationId{"correlation"}, true);
    const auto fields = events::decode_fields(draft.payload);
    EXPECT_EQ(draft.event_type, "GeneratedSourceFileStateChanged");
    EXPECT_EQ(fields.at("relative_path"), "modules/player.h");
    EXPECT_EQ(fields.at("order_mode"), "manual");
    EXPECT_EQ(fields.at("namespace.0"), "game");
    EXPECT_EQ(fields.at("member_count"), "4");
    EXPECT_EQ(fields.at("member.1.kind"), "type");
    EXPECT_EQ(fields.at("member.2.id"), "function.close");
    EXPECT_EQ(fields.at("member.3.role"), "declaration");
}

/// Verifies adding or moving a generated-source member persists only one indexed owner row.
TEST(CoreGeneratedSourceTest, MemberAssignmentEventsAreIncrementalAndValidated) {
    const GeneratedSourceFileMember member{
        GeneratedSourceEntityKind::global, "global.score", GeneratedSourceEntityRole::declaration};
    const auto assigned = events::generated_source_member_state_changed(
        ProjectId{"project"}, "global-shard-0001", member, 3U, CorrelationId{"move"});
    const auto assigned_fields = events::decode_fields(assigned.payload);
    EXPECT_EQ(assigned.event_type, "GeneratedSourceMemberStateChanged");
    EXPECT_TRUE(events::has_supported_generated_source_member_state_fields_v1(assigned_fields));
    EXPECT_EQ(assigned_fields.at("entity_id"), "global.score");
    EXPECT_EQ(assigned_fields.at("ordinal"), "3");

    const auto removed = events::generated_source_member_removed(
        ProjectId{"project"}, "global-shard-0000", member, CorrelationId{"move"});
    const auto removed_fields = events::decode_fields(removed.payload);
    EXPECT_EQ(removed.event_type, "GeneratedSourceMemberRemoved");
    EXPECT_TRUE(events::has_supported_generated_source_member_removed_fields_v1(removed_fields));
}

/// Rejects generated-source paths and function role/extension mismatches before event persistence.
TEST(CoreGeneratedSourceTest, FileLayoutRejectsEscapesAndInvalidFunctionRoles) {
    GeneratedSourceFile file;
    file.id = "source-file.bad";
    file.relative_path = "../outside.cpp";
    file.kind = GeneratedSourceFileKind::implementation;
    EXPECT_TRUE(validate_generated_source_file(file).has_value());

    file.relative_path = "functions/f.h";
    file.kind = GeneratedSourceFileKind::header;
    file.members = {{GeneratedSourceEntityKind::function, "function.f", GeneratedSourceEntityRole::definition}};
    ASSERT_TRUE(validate_generated_source_file(file).has_value());
}

/// Verifies that structure fields cannot overlap or extend beyond an explicitly declared size.
TEST(CoreDataTypeTest, CompositeLayoutRejectsOverlapsAndOutOfBoundsFields) {
    DataTypeDescriptor type;
    type.id = "type.layout";
    type.name = "Layout";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.fields = {
        {"field.first", "first", "type.uint32", 0, 4, 0, 0, 0, ""},
        {"field.second", "second", "type.uint32", 2, 4, 0, 0, 1, ""},
    };
    const auto overlap = validate_data_type_layout(type);
    ASSERT_TRUE(overlap.has_value());
    EXPECT_NE(overlap->find("overlap"), std::string::npos);

    type.fields[1].offset = 6;
    const auto out_of_bounds = validate_data_type_layout(type);
    ASSERT_TRUE(out_of_bounds.has_value());
    EXPECT_NE(out_of_bounds->find("declared type size"), std::string::npos);

    type.fields[1].offset = 4;
    EXPECT_FALSE(validate_data_type_layout(type).has_value());
}

/// Verifies union bitfields are rejected consistently with the runtime provider and structure-only editor.
TEST(CoreDataTypeTest, UnionLayoutRejectsBitFields) {
    DataTypeDescriptor type;
    type.id = "type.union-flags";
    type.name = "UnionFlags";
    type.kind = DataTypeKind::union_type;
    type.size = 4;
    type.alignment = 4;
    type.fields = {DataTypeField{"field.ready", "ready", "type.uint4", 0, 4, 0, 1, 0, "Ready flag"}};

    const auto validation = validate_data_type_layout(type);
    ASSERT_TRUE(validation.has_value());
    EXPECT_NE(validation->find("not supported in unions"), std::string::npos);
}

/// Verifies enum values are checked against their declared signed underlying width and duplicate identifiers fail.
TEST(CoreDataTypeTest, EnumValidationRejectsDuplicateNamesAndUnderlyingRangeErrors) {
    DataTypeDescriptor type;
    type.id = "type.small-enum";
    type.name = "SmallEnum";
    type.kind = DataTypeKind::enumeration;
    type.size = 1;
    type.alignment = 1;
    type.signed_value = true;
    type.enum_values = {{"enum.low", "Low", -128, 0, ""}, {"enum.high", "High", 127, 1, ""}};
    EXPECT_FALSE(validate_data_type_layout(type).has_value());

    type.enum_values[1].value = 128;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("underlying type range"), std::string::npos);

    type.enum_values[1].name = "Low";
    type.enum_values[1].value = 0;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("duplicated"), std::string::npos);
}

/// Verifies fixed enum storage rejects unsupported widths and unsigned negative constants.
TEST(CoreDataTypeTest, EnumValidationRejectsUnsupportedWidthAndNegativeUnsignedValues) {
    DataTypeDescriptor type;
    type.id = "type.wide-enum";
    type.name = "WideEnum";
    type.kind = DataTypeKind::enumeration;
    type.size = 3;
    type.alignment = 1;
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("size must be 1, 2, 4, or 8"), std::string::npos);

    type.size = 2;
    type.alignment = 2;
    type.enum_values = {{"enum.negative", "Negative", -1, 0, ""}};
    ASSERT_TRUE(validate_data_type_layout(type).has_value());
    EXPECT_NE(validate_data_type_layout(type)->find("unsigned underlying type range"), std::string::npos);
}

/// Verifies fields that overlap in bytes cannot claim separate bitfield storage units inside one composite.
TEST(CoreDataTypeTest, CompositeLayoutRejectsBitFieldsFromDifferentOverlappingStorageUnits) {
    DataTypeDescriptor type;
    type.id = "type.storage-units";
    type.name = "StorageUnits";
    type.kind = DataTypeKind::structure;
    type.size = 8;
    type.alignment = 4;
    type.fields = {
        {"field.low", "low", "type.uint32", 0, 4, 0, 1, 0, ""},
        {"field.high", "high", "type.uint32", 1, 4, 0, 1, 1, ""},
    };
    const auto validation = validate_data_type_layout(type);
    ASSERT_TRUE(validation.has_value());
    EXPECT_NE(validation->find("overlap"), std::string::npos);
}

/// Verifies union members retain the common zero offset required by a C++ union declaration.
TEST(CoreDataTypeTest, UnionLayoutRejectsNonzeroMemberOffset) {
    DataTypeDescriptor type;
    type.id = "type.offset-union";
    type.name = "OffsetUnion";
    type.kind = DataTypeKind::union_type;
    type.size = 8;
    type.alignment = 4;
    type.fields = {{"field.member", "member", "type.uint32", 4, 4, 0, 0, 0, ""}};
    const auto validation = validate_data_type_layout(type);
    ASSERT_TRUE(validation.has_value());
    EXPECT_NE(validation->find("offset zero"), std::string::npos);
}

} // namespace
} // namespace recode::core::tests
