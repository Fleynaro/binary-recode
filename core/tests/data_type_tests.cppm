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
    type.function_signature =
        DataTypeFunctionSignature{"type.void", {{"parameter.callback", "callback", "type.callback", 0, "rcx", ""}},
                                  "cdecl",     true,
                                  false,       false,
                                  false,       ""};

    const auto fields = events::decode_fields(events::encode_data_type(type));
    EXPECT_EQ(fields.at("id"), "type.player");
    EXPECT_EQ(fields.at("field.0.id"), "field.health");
    EXPECT_EQ(fields.at("field.0.offset"), "8");
    EXPECT_EQ(fields.at("enum.0.value"), "-1");
    EXPECT_EQ(fields.at("signature.parameter.0.type_id"), "type.callback");
    EXPECT_EQ(fields.at("file_id"), "type-file.player");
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

} // namespace
} // namespace recode::core::tests
