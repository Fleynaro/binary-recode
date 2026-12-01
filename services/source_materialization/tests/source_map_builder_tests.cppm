// Module purpose: Verifies source-map ranges remain attached to exact generated entity identities and file generations.
// These tests exercise service-owned mapping without creating a project, opening SQLite, or serializing RPC values.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.source_map_builder;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace source = recode::services::source_materialization;

namespace {

/// Returns one generated-source line by its zero-based range coordinate for exact mapping assertions.
[[nodiscard]] std::string_view source_line_at(std::string_view source, std::uint32_t line_index) {
    std::size_t line_start{};
    for (std::uint32_t line{}; line < line_index; ++line) {
        const auto line_end = source.find('\n', line_start);
        if (line_end == std::string_view::npos)
            return {};
        line_start = line_end + 1U;
    }
    const auto line_end = source.find('\n', line_start);
    return source.substr(line_start, line_end == std::string_view::npos ? std::string_view::npos
                                                                        : line_end - line_start);
}

/// Builds one namespaced aggregate with two same-spelled fields and a bitfield for range-mapping coverage.
[[nodiscard]] core::DataTypeDescriptor make_player_type() {
    core::DataTypeDescriptor type;
    type.id = "type.player";
    type.name = "Player";
    type.namespace_name = "game";
    type.kind = core::DataTypeKind::structure;
    type.fields = {
        core::DataTypeField{.id = "field.health", .name = "value", .type_id = "type.i32",
                            .offset = 0U, .length = 4U, .ordinal = 0U},
        core::DataTypeField{.id = "field.flags", .name = "value", .type_id = "type.i32",
                            .offset = 4U, .length = 4U, .bit_size = 3U, .ordinal = 1U},
    };
    core::resolve_data_type_field_names(type);
    type.enum_values = {};
    return type;
}

TEST(SourceMaterializationSourceMap, SelectsTheNarrowestCursorRangeAndPrefersAnEditableFacetOnTies) {
    const std::array entries{
        core::SourceMapEntry{.entity_id = "function.f", .start_line = 12U, .start_column = 0U,
                             .end_line = 12U, .end_column = 50U},
        core::SourceMapEntry{.entity_id = "type.integer", .start_line = 12U, .start_column = 20U,
                             .end_line = 12U, .end_column = 28U},
        core::SourceMapEntry{.entity_id = "field.value", .edit_target = "type", .start_line = 12U,
                             .start_column = 20U, .end_line = 12U, .end_column = 28U},
    };
    const source::SourceMaterializationService materializer;

    const auto selected = materializer.resolve_source_cursor(entries, 12U, 23U);
    ASSERT_TRUE(selected.has_value());
    ASSERT_TRUE(selected->has_value());
    EXPECT_EQ(**selected, 2U);

    const auto exclusive_end = materializer.resolve_source_cursor(entries, 12U, 28U);
    ASSERT_TRUE(exclusive_end.has_value());
    ASSERT_TRUE(exclusive_end->has_value());
    EXPECT_EQ(**exclusive_end, 0U);

    const auto outside = materializer.resolve_source_cursor(entries, 13U, 0U);
    ASSERT_TRUE(outside.has_value());
    EXPECT_FALSE(outside->has_value());
}

TEST(SourceMaterializationSourceMap, MapsTypeFieldsAndBitWidthsToStableIdsAndCurrentGeneration) {
    auto type = make_player_type();
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    const std::vector<core::DataTypeDescriptor> types{type, integer};
    constexpr std::string_view source_text =
        "#pragma once\n"
        "namespace game {\n"
        "// <recode-type id=\"type.player\">\n"
        "struct Player {\n"
        "    int32 value; // offset 0\n"
        "    std::uint32_t value_ : 3; // offset 4\n"
        "};\n"
        "// </recode-type>\n"
        "} // namespace game\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 42U,
        .maximum_entries = 32U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto find = [&](std::string_view id, core::SourceMaterializationRangeRole role) {
        return std::ranges::find_if(*mapped, [&](const auto& entry) {
            return entry.entity_id == id && entry.role == role;
        });
    };
    const auto type_range = find("type.player", core::SourceMaterializationRangeRole::declaration);
    ASSERT_NE(type_range, mapped->end());
    EXPECT_EQ(type_range->file_id, "generated.type.player");
    EXPECT_EQ(type_range->file_generation, 42U);
    EXPECT_EQ(type_range->column_encoding, core::SourceMaterializationColumnEncoding::utf8_byte);

    const auto first_field = find("field.health", core::SourceMaterializationRangeRole::field_name);
    ASSERT_NE(first_field, mapped->end());
    EXPECT_EQ(first_field->owner_id, "type.player");
    EXPECT_EQ(first_field->name, "value");
    EXPECT_EQ(first_field->edit_target, "name");

    const auto second_field = find("field.flags", core::SourceMaterializationRangeRole::field_name);
    ASSERT_NE(second_field, mapped->end());
    EXPECT_EQ(second_field->start_line, 5U);
    EXPECT_EQ(second_field->name, "value_");
    const auto bit_width = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "field.flags" && entry.edit_target == "bit-size";
    });
    ASSERT_NE(bit_width, mapped->end());
    EXPECT_EQ(bit_width->numeric_value, 3);
    EXPECT_EQ(source_text.substr(
                  source_text.find("3; // offset 4"),
                  bit_width->end_column - bit_width->start_column),
              "3");

}

/// Forward declarations are emitted before type markers, so they need an identity mapping of their own for F2.
TEST(SourceMaterializationSourceMap, MapsNamespacedTypeForwardDeclarationsToTheirCanonicalType) {
    auto type = make_player_type();
    const std::vector<core::DataTypeDescriptor> types{type};
    constexpr std::string_view source_text =
        "namespace other {\n"
        "struct Player;\n"
        "} // namespace other\n"
        "namespace emitted_game {\n"
        "struct Player;\n"
        "} // namespace emitted_game\n"
        "namespace emitted_game {\n"
        "// <recode-type id=\"type.player\">\n"
        "struct Player {};\n"
        "// </recode-type>\n"
        "} // namespace emitted_game\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 43U,
        .source_namespace_name = [](std::string_view) { return std::string{"emitted_game"}; },
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto forward_declaration = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "type.player" && entry.edit_target == "name" && entry.start_line == 4U;
    });
    ASSERT_NE(forward_declaration, mapped->end());
    EXPECT_EQ(forward_declaration->start_column, 7U);
    const auto forward_line = source_line_at(source_text, forward_declaration->start_line);
    EXPECT_EQ(forward_line.substr(forward_declaration->start_column,
                                  forward_declaration->end_column - forward_declaration->start_column),
              "Player");
    EXPECT_FALSE(std::ranges::any_of(*mapped, [](const auto& entry) {
        return entry.entity_id == "type.player" && entry.start_line == 1U;
    })) << "Same-spelled declarations in other namespaces must not map to this type";
}

/// Root structure overlays are spelled as `union` in C++, and the incomplete declaration must still map canonically.
TEST(SourceMaterializationSourceMap, MapsUnionForwardDeclarationToCanonicalStructureType) {
    auto type = make_player_type();
    const std::vector<core::DataTypeDescriptor> types{type};
    constexpr std::string_view source_text =
        "namespace emitted_game {\n"
        "union Player;\n"
        "} // namespace emitted_game\n"
        "namespace emitted_game {\n"
        "// <recode-type id=\"type.player\">\n"
        "union Player {};\n"
        "// </recode-type>\n"
        "} // namespace emitted_game\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 43U,
        .source_namespace_name = [](std::string_view) { return std::string{"emitted_game"}; },
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto forward_declaration = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "type.player" && entry.edit_target == "name" && entry.start_line == 1U;
    });
    ASSERT_NE(forward_declaration, mapped->end());
    EXPECT_EQ(forward_declaration->start_column, 6U);
    EXPECT_EQ(forward_declaration->end_column, 12U);
}

/// Verifies a generated namespace token has its own editable mapping and keeps the canonical path separate from the
/// emitted C++ identifier used by F2.
TEST(SourceMaterializationSourceMap, MapsNamespaceTokenToItsCurrentCanonicalPath) {
    auto type = make_player_type();
    const std::vector<core::DataTypeDescriptor> types{type};
    constexpr std::string_view source_text =
        "namespace game_ {\n"
        "// <recode-type id=\"type.player\">\n"
        "struct Player {};\n"
        "// </recode-type>\n"
        "} // namespace game_\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 43U,
        .source_namespace_name = [](std::string_view) { return std::string{"game_"}; },
        .current_namespace_path = [](std::string_view) { return std::string{"renamed_game"}; },
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto namespace_entry = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_kind == core::SourceMaterializationEntityKind::name_space;
    });
    ASSERT_NE(namespace_entry, mapped->end());
    EXPECT_EQ(namespace_entry->entity_id, "renamed_game");
    EXPECT_EQ(namespace_entry->namespace_path, "renamed_game");
    EXPECT_EQ(namespace_entry->name, "game_");
    EXPECT_EQ(namespace_entry->edit_target, "name");
    EXPECT_EQ(namespace_entry->start_line, 0U);
    EXPECT_EQ(source_text.substr(namespace_entry->start_column,
                                 namespace_entry->end_column - namespace_entry->start_column),
              "game_");
    const auto selected = source::SourceMapBuilder::resolve_source_cursor(
        *mapped, namespace_entry->start_line, namespace_entry->start_column + 4U);
    ASSERT_TRUE(selected.has_value());
    ASSERT_TRUE(selected->has_value());
    EXPECT_EQ((*mapped)[**selected].entity_kind, core::SourceMaterializationEntityKind::name_space);
}

/// Verifies grouped function wrappers map unchanged namespace tokens back to their canonical nested path.
TEST(SourceMaterializationSourceMap, MapsGroupedFunctionNamespaceWrappersToCanonicalPrefixes) {
    constexpr std::string_view source_text =
        "namespace engine {\n"
        "} // namespace engine\n"
        "namespace engine {\n"
        "namespace Ped {\n"
        "void damage();\n"
        "} // namespace Ped\n"
        "} // namespace engine\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.classes.Ped.header",
        .relative_path = "classes/Ped/Ped.h",
        .file_generation = 44U,
    };
    const core::SourceMaterializationNamespaceMapRequest request{
        .source = source_text,
        .current_namespace_path = "engine::Ped",
        .emitted_namespace_path = "engine::Ped",
        .context = context,
    };

    const auto mapped = source::SourceMapBuilder::map_namespace_declarations(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 3U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& entry) {
                  return entry.entity_kind == core::SourceMaterializationEntityKind::name_space &&
                         entry.namespace_path == "engine" && entry.name == "engine";
              }), 2U);
    const auto nested = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_kind == core::SourceMaterializationEntityKind::name_space &&
               entry.namespace_path == "engine::Ped";
    });
    ASSERT_NE(nested, mapped->end());
    EXPECT_EQ(nested->name, "Ped");
    EXPECT_EQ(nested->edit_target, "name");
    const auto nested_declaration = source_text.find("namespace Ped");
    ASSERT_NE(nested_declaration, std::string_view::npos);
    const auto preceding_newline = source_text.rfind('\n', nested_declaration);
    ASSERT_NE(preceding_newline, std::string_view::npos);
    const auto nested_line_start = preceding_newline + 1U;
    EXPECT_EQ(source_text.substr(nested_line_start + nested->start_column,
                                 nested->end_column - nested->start_column),
              "Ped");
}

/// Verifies a global header can map several namespace paths, including safe aliases, in one source pass.
TEST(SourceMaterializationSourceMap, MapsBatchedGlobalNamespacePrefixesToStableIdentities) {
    constexpr std::string_view source_text =
        "namespace std_ {\n"
        "inline void_t first_global{};\n"
        "} // namespace std_\n"
        "namespace std_ {\n"
        "inline void_t second_global{};\n"
        "} // namespace std_\n"
        "namespace std22 {\n"
        "inline void_t third_global{};\n"
        "} // namespace std22\n"
        "namespace engine {\n"
        "namespace Ped_1 {\n"
        "inline void_t fourth_global{};\n"
        "} // namespace Ped_1\n"
        "} // namespace engine\n";
    const std::vector<core::SourceMaterializationNamespaceMapTarget> targets{
        {"std", "std_", core::NamespaceId{"namespace.std"}},
        {"std22", "std22", core::NamespaceId{"namespace.std22"}},
        {"engine", "engine", core::NamespaceId{"namespace.engine"}},
        {"engine::Ped", "engine::Ped_1", core::NamespaceId{"namespace.engine.ped"}},
    };
    const core::SourceMaterializationNamespaceBatchMapRequest request{
        .source = source_text,
        .targets = targets,
        .context = core::SourceMaterializationSourceMapContext{
            .file_id = "generated.globals.default",
            .relative_path = "globals/default.h",
            .file_generation = 45U,
        },
    };

    const auto mapped = source::SourceMapBuilder::map_namespace_declarations_batch(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 5U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& entry) {
                  return entry.namespace_id == core::NamespaceId{"namespace.std"} &&
                         entry.namespace_path == "std" && entry.name == "std_";
              }),
              2U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& entry) {
                  return entry.namespace_id == core::NamespaceId{"namespace.std22"} &&
                         entry.namespace_path == "std22";
              }),
              1U);
    const auto nested = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.namespace_id == core::NamespaceId{"namespace.engine.ped"};
    });
    ASSERT_NE(nested, mapped->end());
    EXPECT_EQ(nested->namespace_path, "engine::Ped");
    EXPECT_EQ(nested->name, "Ped_1");
    EXPECT_EQ(nested->start_line, 10U);
    const auto nested_line_start = source_text.rfind('\n', source_text.find("namespace Ped_1")) + 1U;
    const auto nested_line_end = source_text.find('\n', nested_line_start);
    const auto nested_line = source_text.substr(nested_line_start, nested_line_end - nested_line_start);
    EXPECT_EQ(nested_line.substr(nested->start_column, nested->end_column - nested->start_column), "Ped_1");
}

/// Verifies a caret on the canonical GZF field type token resolves to the editable field-type facet.
TEST(SourceMaterializationSourceMap, MapsCanonicalGzfFieldTypeTokensAtTheCaret) {
    core::DataTypeDescriptor entity;
    entity.id = "type.entity";
    entity.name = "Entity";
    entity.namespace_name = "engine::entities";
    entity.kind = core::DataTypeKind::structure;
    entity.size = 12U;
    entity.fields = {core::DataTypeField{.id = "field.entity.id", .name = "id", .type_id = "ghidra.type.115",
                                         .offset = 8U, .length = 4U, .ordinal = 0U}};

    core::DataTypeDescriptor imported_integer;
    imported_integer.id = "ghidra.type.115";
    imported_integer.name = "int";
    imported_integer.kind = core::DataTypeKind::signed_integer;
    imported_integer.size = 4U;
    imported_integer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor builtin_integer;
    builtin_integer.id = "type.int4";
    builtin_integer.name = "int4";
    builtin_integer.kind = core::DataTypeKind::signed_integer;
    builtin_integer.size = 4U;

    const std::vector types{entity, imported_integer, builtin_integer};
    const auto source_type_names = source::TypeRendering::index_source_type_names(types);
    EXPECT_FALSE(source_type_names.contains(imported_integer.id));
    constexpr std::string_view source_text =
        "// <recode-type id=\"type.entity\">\n"
        "struct Entity {\n"
        "    int4 id; // offset 8\n"
        "};\n"
        "// </recode-type>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.entity",
        .relative_path = "types/engine.h",
        .file_generation = 7U,
        .source_type_name = [source_type_names](const core::DataTypeDescriptor& type) {
            const auto collision_name = source_type_names.find(type.id);
            return collision_name != source_type_names.end() ? collision_name->second
                                                             : source::TypeRendering::source_name(type);
        },
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto type_use = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.related_entity_id == "field.entity.id" && entry.edit_target == "type";
    });
    ASSERT_NE(type_use, mapped->end());
    EXPECT_EQ(type_use->referenced_type_id, "ghidra.type.115");
    const auto type_token_start = source_text.find("int4");
    ASSERT_NE(type_token_start, std::string_view::npos);
    EXPECT_EQ(source_text.substr(type_token_start, type_use->end_column - type_use->start_column), "int4");

    const auto selected = source::SourceMapBuilder::resolve_source_cursor(
        *mapped, type_use->start_line, type_use->start_column + 2U);
    ASSERT_TRUE(selected.has_value());
    ASSERT_TRUE(selected->has_value());
    EXPECT_EQ((*mapped)[**selected].edit_target, "type");
    EXPECT_EQ((*mapped)[**selected].related_entity_id, "field.entity.id");
}

/// Verifies GZF callable aliases expose named parameter names and type tokens as independent cursor targets.
TEST(SourceMaterializationSourceMap, MapsGzfFunctionSignatureParameterNamesAndTypes) {
    core::DataTypeDescriptor integer;
    integer.id = "ghidra.type.uint4";
    integer.name = "uint4";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    integer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback;
    callback.id = "ghidra.type.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = integer.id,
        .parameters = {core::DataTypeParameter{
            .id = "ghidra.parameter.callback.value", .name = "value", .type_id = integer.id,
            .ordinal = 0U, .comment = "Input value"}},
        .calling_convention = "__thiscall",
    };

    const std::vector<core::DataTypeDescriptor> types{callback, integer};
    constexpr std::string_view source_text =
        "// <recode-type id=\"ghidra.type.callback\">\n"
        "// Parameter value: Input value\n"
        "using Callback = uint4 (__thiscall *)(uint4 value);\n"
        "// </recode-type>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.callback",
        .relative_path = "types/callback.h",
        .file_generation = 3U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto parameter_name = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "ghidra.parameter.callback.value" && entry.edit_target == "name";
    });
    ASSERT_NE(parameter_name, mapped->end());
    EXPECT_EQ(parameter_name->start_line, 2U);
    const auto parameter_name_start = source_text.find("value);");
    ASSERT_NE(parameter_name_start, std::string_view::npos);
    EXPECT_EQ(source_text.substr(parameter_name_start, parameter_name->end_column - parameter_name->start_column),
              "value");

    const auto parameter_type = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.related_entity_id == "ghidra.parameter.callback.value" && entry.edit_target == "type";
    });
    ASSERT_NE(parameter_type, mapped->end());
    EXPECT_EQ(parameter_type->referenced_type_id, integer.id);
    const auto parameter_type_start = source_text.find("uint4 value)", source_text.find("using Callback"));
    ASSERT_NE(parameter_type_start, std::string_view::npos);
    EXPECT_EQ(source_text.substr(parameter_type_start, parameter_type->end_column - parameter_type->start_column),
              "uint4");

    const auto parameter_comment = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "ghidra.parameter.callback.value" && entry.edit_target == "comment";
    });
    ASSERT_NE(parameter_comment, mapped->end());
    EXPECT_EQ(parameter_comment->comment_value, "Input value");
    const auto selected_comment = source::SourceMapBuilder::resolve_source_cursor(
        *mapped, parameter_comment->start_line, parameter_comment->start_column + 2U);
    ASSERT_TRUE(selected_comment.has_value());
    ASSERT_TRUE(selected_comment->has_value());
    EXPECT_EQ((*mapped)[**selected_comment].entity_id, "ghidra.parameter.callback.value");
    EXPECT_EQ((*mapped)[**selected_comment].edit_target, "comment");

    const auto selected_name = source::SourceMapBuilder::resolve_source_cursor(
        *mapped, parameter_name->start_line, parameter_name->start_column + 1U);
    ASSERT_TRUE(selected_name.has_value());
    ASSERT_TRUE(selected_name->has_value());
    EXPECT_EQ((*mapped)[**selected_name].entity_id, "ghidra.parameter.callback.value");
    EXPECT_EQ((*mapped)[**selected_name].edit_target, "name");
    const auto selected_type = source::SourceMapBuilder::resolve_source_cursor(
        *mapped, parameter_type->start_line, parameter_type->start_column + 1U);
    ASSERT_TRUE(selected_type.has_value());
    ASSERT_TRUE(selected_type->has_value());
    EXPECT_EQ((*mapped)[**selected_type].related_entity_id, "ghidra.parameter.callback.value");
    EXPECT_EQ((*mapped)[**selected_type].edit_target, "type");
}

/// Verifies comments in generated type declarations map to their type, field, enum, and signature parameter.
TEST(SourceMaterializationSourceMap, MapsEditableCommentsInGeneratedTypeHeaders) {
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor structure;
    structure.id = "type.entity";
    structure.name = "Entity";
    structure.kind = core::DataTypeKind::structure;
    structure.comment = "Stable entity";
    structure.fields = {
        core::DataTypeField{.id = "field.entity.id", .name = "id", .type_id = integer.id,
                            .offset = 0U, .length = 4U, .ordinal = 0U},
        core::DataTypeField{.id = "field.entity.health", .name = "health", .type_id = integer.id,
                            .offset = 4U, .length = 4U, .ordinal = 1U, .comment = "Current health"},
    };

    core::DataTypeDescriptor enumeration;
    enumeration.id = "type.mode";
    enumeration.name = "Mode";
    enumeration.kind = core::DataTypeKind::enumeration;
    enumeration.size = 4U;
    enumeration.alignment = 4U;
    enumeration.enum_values = {
        core::DataTypeEnumValue{.id = "enum.mode.ready", .name = "Ready", .value = 0, .ordinal = 0U},
        core::DataTypeEnumValue{.id = "enum.mode.sleeping", .name = "Sleeping", .value = 1, .ordinal = 1U,
                                .comment = "Waiting for input"},
    };

    core::DataTypeDescriptor callback;
    callback.id = "type.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = integer.id,
        .parameters = {core::DataTypeParameter{.id = "parameter.callback.context", .name = "context",
                                               .type_id = integer.id, .ordinal = 0U}},
        .calling_convention = "__cdecl",
    };

    core::DataTypeDescriptor overlay;
    overlay.id = "type.overlay";
    overlay.name = "Overlay";
    overlay.kind = core::DataTypeKind::structure;
    overlay.fields = {
        core::DataTypeField{.id = "field.overlay.wide", .name = "wide", .type_id = integer.id,
                            .offset = 0U, .length = 8U, .ordinal = 0U, .comment = "Wide storage"},
        core::DataTypeField{.id = "field.overlay.narrow", .name = "narrow", .type_id = integer.id,
                            .offset = 0U, .length = 4U, .ordinal = 1U},
    };

    const std::vector<core::DataTypeDescriptor> types{structure, enumeration, callback, overlay, integer};
    constexpr std::string_view source_text =
        "// Stable entity\n"
        "// <recode-type id=\"type.entity\">\n"
        "struct Entity {\n"
        "    int32 id; // offset 0 | No comment\n"
        "    int32 health; // offset 4 | Current health\n"
        "};\n"
        "// </recode-type>\n"
        "// <recode-type id=\"type.mode\">\n"
        "enum class Mode : std::int32_t {\n"
        "    Ready = 0, // No comment\n"
        "    Sleeping = 1, // Waiting for input\n"
        "};\n"
        "// </recode-type>\n"
        "// <recode-type id=\"type.callback\">\n"
        "// Parameter context: No comment\n"
        "using Callback = int32 (__cdecl *)(int32 context);\n"
        "// </recode-type>\n"
        "// <recode-type id=\"type.overlay\">\n"
        "struct Overlay {\n"
        "    union {\n"
        "        int32 wide; // offset 0 | Wide storage\n"
        "        int32 narrow; // offset 0 | No comment\n"
        "    };\n"
        "};\n"
        "// </recode-type>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.types.comments",
        .relative_path = "types/comments.h",
        .file_generation = 4U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto find_comment = [&](std::string_view entity_id) {
        return std::ranges::find_if(*mapped, [&](const auto& entry) {
            return entry.entity_id == entity_id && entry.edit_target == "comment";
        });
    };
    const auto expect_comment_target = [&](std::string_view entity_id, std::string_view expected_comment) {
        const auto entry = find_comment(entity_id);
        ASSERT_NE(entry, mapped->end());
        EXPECT_EQ(entry->comment_value, expected_comment);
        ASSERT_LT(entry->start_line, entry->end_line + 1U);
        const auto selected = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, entry->start_line, entry->start_column + 1U);
        ASSERT_TRUE(selected.has_value());
        ASSERT_TRUE(selected->has_value());
        EXPECT_EQ((*mapped)[**selected].entity_id, entity_id);
        EXPECT_EQ((*mapped)[**selected].edit_target, "comment");
    };

    expect_comment_target("type.entity", "Stable entity");
    expect_comment_target("field.entity.id", "");
    expect_comment_target("field.entity.health", "Current health");
    expect_comment_target("enum.mode.ready", "");
    expect_comment_target("enum.mode.sleeping", "Waiting for input");
    expect_comment_target("parameter.callback.context", "");
    expect_comment_target("field.overlay.wide", "Wide storage");
    expect_comment_target("field.overlay.narrow", "");
}

TEST(SourceMaterializationSourceMap, SeparatesEnumMemberNamesFromSignedNumericValues) {
    core::DataTypeDescriptor flags;
    flags.id = "type.flags";
    flags.name = "SectionFlags";
    flags.kind = core::DataTypeKind::enumeration;
    flags.size = 4U;
    flags.alignment = 4U;
    flags.signed_value = true;
    flags.enum_values = {
        core::DataTypeEnumValue{.id = "enum.flags.no_pad", .name = "NO_PAD", .value = 8, .ordinal = 0U},
        core::DataTypeEnumValue{.id = "enum.flags.negative", .name = "NEGATIVE", .value = -1, .ordinal = 1U},
    };
    const std::vector<core::DataTypeDescriptor> types{flags};
    constexpr std::string_view source_text =
        "// <recode-type id=\"type.flags\">\n"
        "enum class SectionFlags : std::int32_t {\n"
        "    NO_PAD = 8, // no padding\n"
        "    NEGATIVE = -1, // sentinel\n"
        "};\n"
        "// </recode-type>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.flags",
        .relative_path = "types/flags.h",
        .file_generation = 1U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto find = [&](std::string_view id, std::string_view target) {
        return std::ranges::find_if(*mapped, [&](const auto& entry) {
            return entry.entity_id == id && entry.edit_target == target;
        });
    };
    for (const auto& expected : {std::tuple{"enum.flags.no_pad", "NO_PAD", "8"},
                                 std::tuple{"enum.flags.negative", "NEGATIVE", "-1"}}) {
        const auto [id, name, value] = expected;
        const auto name_entry = find(id, "name");
        ASSERT_NE(name_entry, mapped->end());
        const auto value_entry = find(id, "value");
        ASSERT_NE(value_entry, mapped->end());
        EXPECT_EQ(source_text.substr(source_text.find(name), name_entry->end_column - name_entry->start_column), name);
        ASSERT_TRUE(value_entry->numeric_value.has_value());
        EXPECT_EQ(std::to_string(*value_entry->numeric_value), value);
        EXPECT_EQ(source_text.substr(source_text.find(value, source_text.find(name)),
                                     value_entry->end_column - value_entry->start_column),
                  value);

        const auto selected_name = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, name_entry->start_line, name_entry->start_column + 1U);
        ASSERT_TRUE(selected_name.has_value());
        ASSERT_TRUE(selected_name->has_value());
        EXPECT_EQ((*mapped)[**selected_name].edit_target, "name");
        const auto selected_value = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, value_entry->start_line, value_entry->start_column);
        ASSERT_TRUE(selected_value.has_value());
        ASSERT_TRUE(selected_value->has_value());
        EXPECT_EQ((*mapped)[**selected_value].edit_target, "value");
    }
}

TEST(SourceMaterializationSourceMap, UsesUtf8ByteColumnsForNonAsciiSourceLines) {
    auto type = make_player_type();
    type.fields.resize(1U);
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    const std::vector<core::DataTypeDescriptor> types{type, integer};
    constexpr std::string_view source_text =
        "// <recode-type id=\"type.player\">\n"
        "struct Player {\n"
        "    /* λ */ int32 value; // offset 0\n"
        "};\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 8U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto field = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "field.health" && entry.role == core::SourceMaterializationRangeRole::field_name;
    });
    ASSERT_NE(field, mapped->end());
    EXPECT_EQ(field->column_encoding, core::SourceMaterializationColumnEncoding::utf8_byte);
    EXPECT_EQ(field->start_column,
              source_text.substr(source_text.find("    /*")).find("value"));
}

TEST(SourceMaterializationSourceMap, MapsGlobalDeclarationsAndRejectsOversizedMaps) {
    const std::vector<core::GeneratedGlobalSymbol> globals{
        core::GeneratedGlobalSymbol{"global.counter", "counter", "type.i32", "ram", 0x1000U, 4U, "game"},
    };
    constexpr std::string_view global_text =
        "#pragma once\n"
        "namespace game {\n"
        "// <recode-global id=\"global.counter\">\n"
        "extern int32 counter;\n"
        "// </recode-global>\n"
        "} // namespace game\n";
    const core::SourceMaterializationSourceMapContext global_context{
        .file_id = "generated.globals",
        .relative_path = "globals/default.h",
        .file_generation = 11U,
    };

    const auto globals_mapped = source::SourceMapBuilder::map_global_file(global_text, globals, global_context);
    ASSERT_TRUE(globals_mapped.has_value());
    ASSERT_EQ(globals_mapped->size(), 1U);
    EXPECT_EQ(globals_mapped->front().entity_kind, core::SourceMaterializationEntityKind::global);
    EXPECT_EQ(globals_mapped->front().entity_id, "global.counter");
    EXPECT_EQ(globals_mapped->front().owner_id, "");

    auto type = make_player_type();
    const std::vector<core::DataTypeDescriptor> types{type};
    const core::SourceMaterializationSourceMapContext constrained{
        .file_id = "generated.type.player",
        .relative_path = "types/player.h",
        .file_generation = 1U,
        .maximum_entries = 1U,
    };
    const auto too_many = source::SourceMapBuilder::map_type_declarations(
        "// <recode-type id=\"type.player\">\nstruct Player { int value; };\n", types, constrained);
    EXPECT_FALSE(too_many.has_value());
    EXPECT_EQ(too_many.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationSourceMap, RemapsMemberLinesAfterIncludeAndNamespaceComposition) {
    constexpr std::string_view header_source =
        "#include \"types/player.h\"\n"
        "#pragma once\n"
        "namespace game {\n"
        "// <recode-function id=\"function.update\">\n"
        "int update() { return 1; }\n"
        "} // namespace game\n";

    const auto header_lines = source::SourceMapBuilder::map_composed_member_source_lines(
        header_source, true, true, "game");

    EXPECT_EQ(header_lines, (std::vector<std::uint32_t>{0U, 0U, 0U, 0U, 1U, 2U}));
    const auto implementation_lines = source::SourceMapBuilder::map_composed_member_source_lines(
        header_source, false, true, "game");
    EXPECT_EQ(implementation_lines, (std::vector<std::uint32_t>{0U, 0U, 1U, 1U, 2U, 3U}));
}

TEST(SourceMaterializationSourceMap, MapsFunctionPrototypeSignatureNamesTypesAndComments) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.update_entity"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
    function.name = "update_entity";
    function.namespace_name = "game";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.i32"};
    signature.comment = "Updates an entity";
    signature.parameters = {
        core::FunctionParameter{.name = "entity", .type = core::DataTypeId{"type.entity_ptr"}, .ordinal = 0U,
                                .comment = "Input entity"},
        core::FunctionParameter{.name = "flags", .type = core::DataTypeId{"type.i32"}, .ordinal = 1U},
    };
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    core::DataTypeDescriptor entity;
    entity.id = "type.entity";
    entity.name = "Entity";
    entity.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor entity_pointer;
    entity_pointer.id = "type.entity_ptr";
    entity_pointer.name = "Entity *";
    entity_pointer.kind = core::DataTypeKind::pointer;
    entity_pointer.element_type = entity.id;
    const std::vector<core::DataTypeDescriptor> types{integer, entity, entity_pointer};
    constexpr std::string_view text =
        "// Function comment: Updates an entity\n"
        "// Parameter comment (entity): Input entity\n"
        "namespace game {\n"
        "int32 __cdecl update_entity(engine::entities::Entity* entity, int32 flags);\n"
        "}\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "functions.update.header",
        .relative_path = "functions/update_entity.h",
        .file_generation = 9U,
    };

    const auto mapped = source::SourceMapBuilder::map_function_declaration(text, function, signature, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto find = [&](std::string_view id, std::string_view target) {
        return std::ranges::find_if(*mapped, [&](const auto& entry) {
            return entry.entity_id == id && entry.edit_target == target;
        });
    };
    const auto prototype = find(function.key.entity.value(), "prototype");
    ASSERT_NE(prototype, mapped->end());
    EXPECT_EQ(prototype->file_generation, 9U);
    const auto parameter_name = find("function.update_entity.parameter.0", "");
    ASSERT_NE(parameter_name, mapped->end());
    EXPECT_EQ(parameter_name->entity_kind, core::SourceMaterializationEntityKind::function_parameter);
    EXPECT_EQ(parameter_name->owner_id, function.key.entity.value());
    EXPECT_EQ(parameter_name->name, "entity");
    const auto parameter_type = find("type.entity_ptr", "type");
    ASSERT_NE(parameter_type, mapped->end());
    EXPECT_EQ(parameter_type->related_entity_id, "function.update_entity.parameter.0");
    EXPECT_EQ(parameter_type->referenced_type_id, "type.entity_ptr");
    const auto parameter_type_line = source_line_at(text, parameter_type->start_line);
    const auto parameter_type_spelling = parameter_type_line.substr(
        parameter_type->start_column, parameter_type->end_column - parameter_type->start_column);
    EXPECT_EQ(parameter_type_spelling, "engine::entities::Entity");
    for (const auto component_offset : {std::size_t{1U}, std::string_view{"engine::"}.size() + 1U,
                                        std::string_view{"engine::entities::"}.size() + 1U}) {
        const auto selected_type = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, parameter_type->start_line,
            parameter_type->start_column + static_cast<std::uint32_t>(component_offset));
        ASSERT_TRUE(selected_type.has_value());
        ASSERT_TRUE(selected_type->has_value());
        EXPECT_EQ((*mapped)[**selected_type].entity_id, "type.entity_ptr");
        EXPECT_EQ((*mapped)[**selected_type].edit_target, "type");
    }
    const auto return_type = find("type.i32", "type");
    ASSERT_NE(return_type, mapped->end());
    EXPECT_EQ(return_type->related_entity_id, "");
    const auto function_comment = find(function.key.entity.value(), "comment");
    ASSERT_NE(function_comment, mapped->end());
    EXPECT_EQ(function_comment->comment_value, "Updates an entity");
    const auto parameter_comment = find("function.update_entity.parameter.0", "comment");
    ASSERT_NE(parameter_comment, mapped->end());
    EXPECT_EQ(parameter_comment->comment_value, "Input entity");
}

/// Verifies qualified parameter types in implementation definitions resolve through namespace components.
TEST(SourceMaterializationSourceMap, MapsQualifiedParameterTypesInFunctionDefinitions) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"FUN_140002080"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140002080U}};
    function.name = "damage";
    function.namespace_name = "engine::Ped";

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.this_call = true;
    signature.parameters = {
        core::FunctionParameter{.name = "this_", .type = core::DataTypeId{"type.ped_ptr"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped_";
    ped.namespace_name = "engine";
    ped.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.ped_ptr";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped.id;
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    const std::vector<core::DataTypeDescriptor> types{ped, ped_pointer, int4};
    constexpr std::string_view source_text =
        "void_t __thiscall engine::Ped::damage(engine::Ped_* this_, int4 param_1) {\n"
        "    return;\n"
        "}\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "function.damage.source",
        .relative_path = "functions/FUN_140002080/FUN_140002080.cpp",
        .file_generation = 1U,
    };

    const auto mapped =
        source::SourceMapBuilder::map_function_declaration(source_text, function, signature, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto receiver_type = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "type.ped_ptr" && entry.related_entity_id == "FUN_140002080.parameter.0" &&
               entry.edit_target == "type";
    });
    ASSERT_NE(receiver_type, mapped->end());
    EXPECT_EQ(source_line_at(source_text, receiver_type->start_line)
                  .substr(receiver_type->start_column, receiver_type->end_column - receiver_type->start_column),
              "engine::Ped_");
    for (const auto component_offset : {std::size_t{1U}, std::string_view{"engine::"}.size() + 1U}) {
        const auto selected_type = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, receiver_type->start_line,
            receiver_type->start_column + static_cast<std::uint32_t>(component_offset));
        ASSERT_TRUE(selected_type.has_value());
        ASSERT_TRUE(selected_type->has_value());
        EXPECT_EQ((*mapped)[**selected_type].entity_id, "type.ped_ptr");
        EXPECT_EQ((*mapped)[**selected_type].edit_target, "type");
    }
}

/// Verifies the emitted `this_` token keeps the Ghidra receiver's stable parameter and type mapping.
TEST(SourceMaterializationSourceMap, MapsReservedThisParameterAfterHeaderIdentifierRewrite) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"FUN_140002080"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140002080U}};
    function.name = "damage";
    function.namespace_name = "engine::Ped";

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.this_call = true;
    signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.ped_ptr"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped_";
    ped.namespace_name = "engine";
    ped.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.ped_ptr";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped.id;
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    const std::vector<core::DataTypeDescriptor> types{ped, ped_pointer, int4};
    constexpr std::string_view source_text =
        "void_t __thiscall engine::Ped::damage(engine::Ped_* this_, int4 param_1) {\n"
        "    return;\n"
        "}\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "function.damage.header",
        .relative_path = "functions/FUN_140002080/FUN_140002080.h",
        .file_generation = 1U,
    };

    const auto mapped =
        source::SourceMapBuilder::map_function_declaration(source_text, function, signature, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto receiver = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "FUN_140002080.parameter.0" &&
               entry.entity_kind == core::SourceMaterializationEntityKind::function_parameter;
    });
    ASSERT_NE(receiver, mapped->end());
    EXPECT_EQ(source_line_at(source_text, receiver->start_line)
                  .substr(receiver->start_column, receiver->end_column - receiver->start_column),
              "this_");
    const auto receiver_type = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "type.ped_ptr" &&
               entry.related_entity_id == "FUN_140002080.parameter.0" && entry.edit_target == "type";
    });
    ASSERT_NE(receiver_type, mapped->end());
    EXPECT_EQ(source_line_at(source_text, receiver_type->start_line)
                  .substr(receiver_type->start_column, receiver_type->end_column - receiver_type->start_column),
              "engine::Ped_");
}

/// Verifies structure field type ranges include every namespace component of a qualified emitted type.
TEST(SourceMaterializationSourceMap, MapsQualifiedFieldTypesAcrossNestedNamespaces) {
    core::DataTypeDescriptor holder;
    holder.id = "type.holder";
    holder.name = "Holder";
    holder.kind = core::DataTypeKind::structure;
    holder.fields = {core::DataTypeField{.id = "field.holder.actor", .name = "actor", .type_id = "type.ped_ptr",
                                         .offset = 0U, .length = 8U, .ordinal = 0U}};

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped_";
    ped.namespace_name = "engine::entities";
    ped.kind = core::DataTypeKind::structure;

    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.ped_ptr";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped.id;

    const std::vector<core::DataTypeDescriptor> types{holder, ped, ped_pointer};
    constexpr std::string_view source_text =
        "// <recode-type id=\"type.holder\">\n"
        "struct Holder {\n"
        "    engine::entities::Ped_* actor; // offset 0\n"
        "};\n"
        "// </recode-type>\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "generated.type.holder",
        .relative_path = "types/holder.h",
        .file_generation = 10U,
    };

    const auto mapped = source::SourceMapBuilder::map_type_declarations(source_text, types, context);

    ASSERT_TRUE(mapped.has_value());
    const auto field_type = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.related_entity_id == "field.holder.actor" && entry.edit_target == "type";
    });
    ASSERT_NE(field_type, mapped->end());
    EXPECT_EQ(source_line_at(source_text, field_type->start_line)
                  .substr(field_type->start_column, field_type->end_column - field_type->start_column),
              "engine::entities::Ped_");
    for (const auto component_offset : {std::size_t{1U}, std::string_view{"engine::"}.size() + 1U,
                                        std::string_view{"engine::entities::"}.size() + 1U}) {
        const auto selected_type = source::SourceMapBuilder::resolve_source_cursor(
            *mapped, field_type->start_line,
            field_type->start_column + static_cast<std::uint32_t>(component_offset));
        ASSERT_TRUE(selected_type.has_value());
        ASSERT_TRUE(selected_type->has_value());
        EXPECT_EQ((*mapped)[**selected_type].entity_id, "type.ped");
        EXPECT_EQ((*mapped)[**selected_type].related_entity_id, "field.holder.actor");
        EXPECT_EQ((*mapped)[**selected_type].edit_target, "type");
    }
}

TEST(SourceMaterializationSourceMap, MapsMemberDeclarationsUsingTheCanonicalNamespaceAndStoredNames) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.engine.ped_ctor"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x140001000U}};
    function.name = "Ped";
    function.namespace_name = "engine::Ped";
    core::FunctionSignature signature;
    signature.this_call = true;
    // The renderer prefixes common ABI aliases; source-map lookup must use the emitted `__thiscall` spelling.
    signature.calling_convention.name = "thiscall";
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.ped_pointer"}, .ordinal = 0U},
    };
    function.signature = signature;
    constexpr std::string_view source_text =
        "namespace engine {\n"
        "namespace Ped {\n"
        "// <recode-function id=\"function.engine.ped_ctor\">\n"
        "void_t __thiscall Ped(engine::Ped_* this_);\n"
        "// </recode-function>\n"
        "} // namespace Ped\n"
        "} // namespace engine\n";
    constexpr std::string_view implementation_text =
        "namespace engine {\n"
        "namespace Ped {\n"
        "// <recode-function id=\"function.engine.ped_ctor\">\n"
        "engine::Ped_* __thiscall engine::Ped::Ped(engine::Ped_* this_) {\n"
        "    return this_;\n"
        "}\n"
        "// </recode-function>\n"
        "} // namespace Ped\n"
        "} // namespace engine\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "classes.Ped.header",
        .relative_path = "classes/Ped/Ped.h",
        .file_generation = 12U,
        .source_namespace_name = [](std::string_view) { return std::string{"engine::Ped"}; },
    };

    const auto header_mapping = source::SourceMapBuilder::map_function_header(
        source_text, std::span<const core::FunctionSnapshot>{std::addressof(function), 1U}, context);
    const auto declaration_mapping = source::SourceMapBuilder::map_function_declaration(
        source_text, function, std::optional<core::FunctionSignature>{signature}, {}, context);
    const auto implementation_mapping = source::SourceMapBuilder::map_function_declaration(
        implementation_text, function, std::optional<core::FunctionSignature>{signature}, {}, context);

    ASSERT_TRUE(header_mapping.has_value());
    ASSERT_TRUE(declaration_mapping.has_value());
    ASSERT_TRUE(implementation_mapping.has_value());
    EXPECT_TRUE(std::ranges::any_of(*header_mapping, [&](const auto& entry) {
        return entry.entity_id == function.key.entity.value() && entry.edit_target == "prototype";
    })) << "Grouped member declarations must map using their persisted namespace spelling";
    EXPECT_TRUE(std::ranges::any_of(*declaration_mapping, [&](const auto& entry) {
        return entry.entity_id == function.key.entity.value() && entry.edit_target == "prototype";
    })) << "Runtime declaration mapping must use the same namespace spelling as generated source";
    EXPECT_TRUE(std::ranges::any_of(*implementation_mapping, [&](const auto& entry) {
        return entry.entity_id == function.key.entity.value() && entry.edit_target == "prototype";
    })) << "Grouped implementation mapping must use the canonical qualified method spelling";
    const auto convention = [&](const auto& entries) {
        return std::ranges::find_if(entries, [&](const auto& entry) {
            return entry.entity_id == function.key.entity.value() && entry.edit_target == "calling-convention";
        });
    };
    const auto declaration_convention = convention(*declaration_mapping);
    const auto implementation_convention = convention(*implementation_mapping);
    ASSERT_NE(declaration_convention, declaration_mapping->end());
    ASSERT_NE(implementation_convention, implementation_mapping->end());
    const auto declaration_line = source_line_at(source_text, declaration_convention->start_line);
    const auto implementation_line = source_line_at(implementation_text, implementation_convention->start_line);
    EXPECT_EQ(declaration_line.substr(declaration_convention->start_column,
                                      declaration_convention->end_column - declaration_convention->start_column),
              "__thiscall");
    EXPECT_EQ(implementation_line.substr(
                  implementation_convention->start_column,
                  implementation_convention->end_column - implementation_convention->start_column),
              "__thiscall");
    const auto parameter = [&](const auto& entries) {
        return std::ranges::find_if(entries, [&](const auto& entry) {
            return entry.entity_id == function.key.entity.value() + ".parameter.0" && entry.name == "this";
        });
    };
    const auto declaration_parameter = parameter(*declaration_mapping);
    const auto implementation_parameter = parameter(*implementation_mapping);
    ASSERT_NE(declaration_parameter, declaration_mapping->end());
    ASSERT_NE(implementation_parameter, implementation_mapping->end());
    const auto declaration_parameter_line = source_line_at(source_text, declaration_parameter->start_line);
    const auto implementation_parameter_line = source_line_at(implementation_text, implementation_parameter->start_line);
    EXPECT_EQ(declaration_parameter_line.substr(
                  declaration_parameter->start_column,
                  declaration_parameter->end_column - declaration_parameter->start_column),
              "this_");
    EXPECT_EQ(implementation_parameter_line.substr(
                  implementation_parameter->start_column,
                  implementation_parameter->end_column - implementation_parameter->start_column),
              "this_");
    EXPECT_TRUE(declaration_convention->end_column <= declaration_parameter->start_column ||
                declaration_parameter->end_column <= declaration_convention->start_column);
    EXPECT_TRUE(implementation_convention->end_column <= implementation_parameter->start_column ||
                implementation_parameter->end_column <= implementation_convention->start_column);
}

TEST(SourceMaterializationSourceMap, MapsResolvedFunctionMarkupToNarrowAddressAndStatementRanges) {
    constexpr std::string_view source_text =
        "void update_state() {\n"
        "    left_value + right_value;\n"
        "}\n";
    constexpr std::array<std::uint64_t, 1> left_addresses{0x100U};
    constexpr std::array<std::uint64_t, 2> expression_addresses{0x100U, 0x104U};
    constexpr std::array<std::uint64_t, 1> right_addresses{0x100U};
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U, .element = "function", .emitted_text = "update_state"},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U, .element = "var", .emitted_text = "left_value",
                                                     .statement_id = 1U, .originating_addresses = left_addresses},
        core::SourceMaterializationFunctionMarkupText{.node_id = 3U, .element = "expression",
                                                     .emitted_text = "left_value + right_value",
                                                     .statement_id = 1U,
                                                     .originating_addresses = expression_addresses},
        core::SourceMaterializationFunctionMarkupText{.node_id = 4U, .element = "var", .emitted_text = "right_value",
                                                     .statement_id = 1U, .originating_addresses = right_addresses},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("left_value"),
        .statement_search_start = source_text.find("left_value"),
        .declaration_search_start = source_text.find("void update_state"),
        .nodes = nodes,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->node_locations.size(), 3U);
    ASSERT_EQ(mapped->address_locations.size(), 2U);
    ASSERT_EQ(mapped->statement_locations.size(), 1U);
    const auto left_start = source_text.find("left_value");
    const auto left_end = left_start + std::string_view{"left_value"}.size();
    const auto address = mapped->address_locations.find(0x100U);
    ASSERT_NE(address, mapped->address_locations.end());
    EXPECT_EQ(address->second.first, left_start);
    EXPECT_EQ(address->second.second, left_end);
    const auto statement = mapped->statement_locations.find(1U);
    ASSERT_NE(statement, mapped->statement_locations.end());
    EXPECT_EQ(source_text.substr(statement->second.first, statement->second.second - statement->second.first),
              "left_value + right_value");
    ASSERT_TRUE(mapped->function_declaration.has_value());
    EXPECT_EQ(source_text.substr(mapped->function_declaration->first,
                                 mapped->function_declaration->second - mapped->function_declaration->first),
              "void update_state() {");
}

TEST(SourceMaterializationSourceMap, RecoversOutOfOrderStatementTokensWithinBoundedLookback) {
    constexpr std::string_view source_text =
        "void select_value() {\n"
        "    if (param_1 < pxVar6) {\n"
        "        auStack_438[iStack_448] = (uint8)param_1;\n"
        "    }\n"
        "    later_marker();\n"
        "}\n";
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 100U,
                                                     .element = "funcname",
                                                     .emitted_text = "later_marker",
                                                     .statement_id = 90U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                     .element = "op",
                                                     .emitted_text = "if",
                                                     .statement_id = 1U,
                                                     .primary_operation_ref = 10U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                     .element = "variable",
                                                     .emitted_text = "param_1",
                                                     .statement_id = 1U,
                                                     .primary_operation_ref = 11U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 3U,
                                                     .element = "op",
                                                     .emitted_text = "<",
                                                     .statement_id = 1U,
                                                     .primary_operation_ref = 11U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 4U,
                                                     .element = "variable",
                                                     .emitted_text = "pxVar6",
                                                     .statement_id = 1U,
                                                     .primary_operation_ref = 11U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 5U,
                                                     .element = "variable",
                                                     .emitted_text = "auStack_438",
                                                     .statement_id = 2U,
                                                     .primary_operation_ref = 30U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 6U,
                                                     .element = "variable",
                                                     .emitted_text = "iStack_448",
                                                     .statement_id = 2U,
                                                     .primary_operation_ref = 31U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 7U,
                                                     .element = "op",
                                                     .emitted_text = "=",
                                                     .statement_id = 2U,
                                                     .primary_operation_ref = 32U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 8U,
                                                     .element = "type",
                                                     .emitted_text = "uint8",
                                                     .statement_id = 2U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 9U,
                                                     .element = "variable",
                                                     .emitted_text = "param_1",
                                                     .statement_id = 2U,
                                                     .primary_operation_ref = 33U},
    };
    const std::array pcode_provenance{
        core::DecompilationPcodeOperationProvenance{.sequence = 11U,
                                                    .opcode = "INT_LESS",
                                                    .address = 0x100U,
                                                    .clang_node_ids = {2U, 3U, 4U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 30U,
                                                    .opcode = "STORE",
                                                    .address = 0x102U,
                                                    .clang_node_ids = {5U, 6U, 7U, 8U, 9U}},
    };
    const std::array instruction_provenance{
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = 0x100U, .pcode_operations = {11U}},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = 0x102U, .pcode_operations = {30U}},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("if ("),
        .statement_search_start = source_text.find("if ("),
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    const auto condition = std::ranges::find_if(mapped->instruction_mappings, [](const auto& mapping) {
        return std::ranges::find(mapping.addresses, 0x100U) != mapping.addresses.end();
    });
    ASSERT_NE(condition, mapped->instruction_mappings.end());
    EXPECT_EQ(condition->range.first, source_text.find("<", source_text.find("param_1")));
    const auto body = std::ranges::find_if(mapped->instruction_mappings, [](const auto& mapping) {
        return std::ranges::find(mapping.addresses, 0x102U) != mapping.addresses.end();
    });
    ASSERT_NE(body, mapped->instruction_mappings.end());
    EXPECT_EQ(body->range.first, source_text.find("=", source_text.find("auStack_438")));
}

TEST(SourceMaterializationSourceMap, DoesNotMapIdentifierMarkupInsideAnotherIdentifier) {
    constexpr std::string_view source_text = "void_t __thiscall engine::Ped::damage(engine::Ped_* this_)\n";
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 1U, .element = "var", .emitted_text = "this", .varnode_ref = 1U},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 2U, .element = "var", .emitted_text = "this_", .varnode_ref = 2U},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    EXPECT_FALSE(mapped->node_locations.contains(1U))
        << "A `this` markup node must not bind to the `this` substring inside `__thiscall` or `this_`";
    const auto parameter = mapped->node_locations.find(2U);
    ASSERT_NE(parameter, mapped->node_locations.end());
    EXPECT_EQ(source_text.substr(parameter->second.first, parameter->second.second - parameter->second.first), "this_");
}

TEST(SourceMaterializationSourceMap, MapsNestedStatementTokensBeyondANarrowParentRange) {
    constexpr std::string_view source_text = "void select_value() {\n"
                                             "    if (ready) {\n"
                                             "        perform_work();\n"
                                             "    }\n"
                                             "}\n";
    constexpr std::array<std::uint64_t, 1> addresses{0x140001010U};
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                     .element = "statement",
                                                     .emitted_text = "if",
                                                     .statement_id = 7U},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                     .element = "var",
                                                     .emitted_text = "ready",
                                                     .statement_id = 7U,
                                                     .originating_addresses = addresses,
                                                     .parent_id = 1U,
                                                     .primary_operation_ref = 10U},
    };
    const std::array instruction_provenance{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = addresses.front(), .pcode_operations = {10U}}};
    const std::array debug_mappings{core::DecompilationDebugInstructionMapping{
        .address = addresses.front(), .source_anchor_id = 7U}};
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 10U, .opcode = "INT_EQUAL", .address = addresses.front(), .clang_node_ids = {2U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("if (ready)"),
        .statement_search_start = source_text.find("if (ready)"),
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .debug_instruction_mappings = debug_mappings,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->instruction_mappings.size(), 1U);
    const auto ready_offset = source_text.find("ready");
    EXPECT_EQ(mapped->instruction_mappings.front().addresses,
              (std::vector<std::uint64_t>{addresses.front()}));
    EXPECT_EQ(mapped->instruction_mappings.front().range.first, ready_offset);
    EXPECT_EQ(mapped->instruction_mappings.front().range.second, ready_offset + 5U);
}

TEST(SourceMaterializationSourceMap, MapsUnanchoredNestedTokensBeyondANarrowParentRange) {
    constexpr std::string_view source_text = "void compare() { if (param_1 < pxVar6) { perform_work(); } }";
    constexpr std::uint64_t address = 0x140001018U;
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U, .element = "op", .emitted_text = "if"},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                     .element = "variable",
                                                     .emitted_text = "param_1",
                                                     .parent_id = 1U,
                                                     .primary_operation_ref = 10U},
    };
    const std::array instruction_provenance{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = address, .pcode_operations = {10U}}};
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 10U, .opcode = "INT_LESS", .address = address, .clang_node_ids = {2U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->instruction_mappings.size(), 1U);
    const auto token_offset = source_text.find("param_1");
    EXPECT_EQ(mapped->instruction_mappings.front().range.first, token_offset);
    EXPECT_EQ(source_text.substr(mapped->instruction_mappings.front().range.first,
                                 mapped->instruction_mappings.front().range.second -
                                     mapped->instruction_mappings.front().range.first),
              "param_1");
}

TEST(SourceMaterializationSourceMap, MapsConditionalBranchAndComparisonToFallthroughCondition) {
    constexpr std::string_view source_text =
        "void compare() {\n"
        "    if (target) {\n"
        "        first_work();\n"
        "    }\n"
        "    if (unrelated) {\n"
        "        second_work();\n"
        "    }\n"
        "}";
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.compare"}, core::Address{ram, 0x1010U}};
    function.body.add(core::AddressRange{core::Address{ram, 0x1010U}, core::Address{ram, 0x1012U}});
    constexpr std::array<std::uint64_t, 3> addresses{0x1010U, 0x1011U, 0x1012U};
    const std::array instructions{
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, addresses[0]}},
                          .mnemonic = "CMP"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, addresses[1]}},
                          .mnemonic = "JNC"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, addresses[2]}},
                          .mnemonic = "MOV"},
    };
    constexpr std::array<std::uint64_t, 1> body_addresses{addresses[2]};
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                                        .element = "statement",
                                                                        .emitted_text = "first_work();",
                                                                        .statement_id = 10U,
                                                                        .originating_addresses = body_addresses,
                                                                        .primary_operation_ref = 30U}};
    const std::array instruction_provenance{
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[0]},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[1]},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[2],
                                                 .pcode_operations = {30U}},
    };
    const std::array debug_mappings{
        core::DecompilationDebugInstructionMapping{.address = addresses[0], .source_anchor_id = 10U},
        core::DecompilationDebugInstructionMapping{.address = addresses[1], .source_anchor_id = 10U},
        core::DecompilationDebugInstructionMapping{.address = addresses[2], .source_anchor_id = 10U},
    };
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 30U, .opcode = "STORE", .address = addresses[2], .clang_node_ids = {1U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .function = &function,
        .function_instructions = instructions,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .debug_instruction_mappings = debug_mappings,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->instruction_mappings.size(), 3U);
    const auto target_condition = source_text.find("if (target)");
    ASSERT_NE(target_condition, std::string_view::npos);
    const auto body = source_text.find("first_work();");
    ASSERT_NE(body, std::string_view::npos);
    const auto mapped_line = [&](std::uint64_t address) {
        const auto mapping = std::ranges::find_if(mapped->instruction_mappings, [&](const auto& candidate) {
            return std::ranges::find(candidate.addresses, address) != candidate.addresses.end();
        });
        return mapping == mapped->instruction_mappings.end()
                   ? std::string_view::npos
                   : source_text.rfind('\n', mapping->range.first);
    };
    EXPECT_EQ(mapped_line(addresses[0]), source_text.rfind('\n', target_condition));
    EXPECT_EQ(mapped_line(addresses[1]), source_text.rfind('\n', target_condition));
    EXPECT_EQ(mapped_line(addresses[2]), source_text.rfind('\n', body));
    for (const auto address : {addresses[0], addresses[1]}) {
        const auto mapping = std::ranges::find_if(mapped->instruction_mappings, [&](const auto& candidate) {
            return std::ranges::find(candidate.addresses, address) != candidate.addresses.end();
        });
        ASSERT_NE(mapping, mapped->instruction_mappings.end());
        const auto mapped_text = source_text.substr(mapping->range.first, mapping->range.second - mapping->range.first);
        EXPECT_EQ(mapped_text, "if (target)");
    }
}

TEST(SourceMaterializationSourceMap, MapsConditionalBranchFromPcodeWithoutDecodedInstructions) {
    constexpr std::string_view source_text =
        "void update() {\n"
        "    if (target) {\n"
        "        first_work();\n"
        "    }\n"
        "}\n";
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.pcode_branch"}, core::Address{ram, 0x1010U}};
    function.body.add(core::AddressRange{core::Address{ram, 0x1010U}, core::Address{ram, 0x1012U}});
    constexpr std::array<std::uint64_t, 3> addresses{0x1010U, 0x1011U, 0x1012U};
    constexpr std::array<std::uint64_t, 1> body_addresses{addresses[2]};
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                                        .element = "statement",
                                                                        .emitted_text = "first_work();",
                                                                        .statement_id = 10U,
                                                                        .originating_addresses = body_addresses,
                                                                        .primary_operation_ref = 30U}};
    const std::array instruction_provenance{
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[0],
                                                 .pcode_operations = {20U}},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[1],
                                                 .pcode_operations = {21U, 22U}},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = addresses[2],
                                                 .pcode_operations = {30U}},
    };
    const std::array debug_mappings{
        core::DecompilationDebugInstructionMapping{.address = addresses[0], .source_anchor_id = 10U},
        core::DecompilationDebugInstructionMapping{.address = addresses[1], .source_anchor_id = 10U},
        core::DecompilationDebugInstructionMapping{.address = addresses[2], .source_anchor_id = 10U},
    };
    const std::array pcode_provenance{
        core::DecompilationPcodeOperationProvenance{.sequence = 20U,
                                                    .opcode = "<",
                                                    .opcode_value = static_cast<std::uint32_t>(core::PcodeOpcode::int_less),
                                                    .address_space = "ram",
                                                    .address = addresses[0],
                                                    .output_varnode = 1U,
                                                    .input_varnodes = {2U, 3U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 21U,
                                                    .opcode = "goto",
                                                    .opcode_value = static_cast<std::uint32_t>(core::PcodeOpcode::cbranch),
                                                    .address_space = "ram",
                                                    .address = addresses[1],
                                                    .input_varnodes = {4U, 1U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 22U,
                                                    .opcode = "INT_ADD",
                                                    .opcode_value = static_cast<std::uint32_t>(core::PcodeOpcode::int_add),
                                                    .address_space = "ram",
                                                    .address = addresses[1],
                                                    .output_varnode = 5U,
                                                    .input_varnodes = {2U, 3U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 30U,
                                                    .opcode = "STORE",
                                                    .opcode_value = static_cast<std::uint32_t>(core::PcodeOpcode::store),
                                                    .address_space = "ram",
                                                    .address = addresses[2],
                                                    .clang_node_ids = {1U}},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .function = &function,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .debug_instruction_mappings = debug_mappings,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->instruction_mappings.size(), 3U);
    for (const auto address : {addresses[0], addresses[1]}) {
        const auto mapping = std::ranges::find_if(mapped->instruction_mappings, [&](const auto& candidate) {
            return std::ranges::find(candidate.addresses, address) != candidate.addresses.end();
        });
        ASSERT_NE(mapping, mapped->instruction_mappings.end());
        const auto mapped_text = source_text.substr(mapping->range.first, mapping->range.second - mapping->range.first);
        EXPECT_EQ(mapped_text, "if (target)");
    }
    const auto body_mapping = std::ranges::find_if(mapped->instruction_mappings, [&](const auto& candidate) {
        return std::ranges::find(candidate.addresses, addresses[2]) != candidate.addresses.end();
    });
    ASSERT_NE(body_mapping, mapped->instruction_mappings.end());
    EXPECT_EQ(source_text.substr(body_mapping->range.first, body_mapping->range.second - body_mapping->range.first),
              "first_work();");
}

TEST(SourceMaterializationSourceMap, KeepsStatementSearchIndependentFromLaterUnscopedMarkup) {
    constexpr std::string_view source_text =
        "void update_state() {\n"
        "    first_statement();\n"
        "    later_expression();\n"
        "}\n";
    constexpr std::array<std::uint64_t, 1> addresses{0x140001020U};
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                     .element = "var",
                                                     .emitted_text = "later_expression"},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                     .element = "statement",
                                                     .emitted_text = "first_statement();",
                                                     .statement_id = 10U,
                                                     .originating_addresses = addresses,
                                                     .primary_operation_ref = 20U},
    };
    const std::array instruction_provenance{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = addresses.front(), .pcode_operations = {20U}}};
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 20U, .opcode = "CALL", .address = addresses.front(), .clang_node_ids = {2U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("void update_state"),
        .statement_search_start = source_text.find("void update_state"),
        .declaration_search_start = source_text.find("void update_state"),
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->instruction_mappings.size(), 1U);
    const auto statement_offset = source_text.find("first_statement");
    EXPECT_EQ(mapped->instruction_mappings.front().addresses,
              (std::vector<std::uint64_t>{addresses.front()}));
    EXPECT_EQ(mapped->instruction_mappings.front().range.first, statement_offset);
}

TEST(SourceMaterializationSourceMap, MapsFieldMarkupToACompleteCodeToken) {
    constexpr std::string_view source_text =
        "void read_health() {\n"
        "    // health is also present in this comment.\n"
        "    const char* note = \"health\";\n"
        "    const char* raw = R\"tag(health)tag\";\n"
        "    return ped->health;\n"
        "}\n";
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{
        .node_id = 15U,
        .element = "field",
        .emitted_text = "health",
        .selectable = true,
    }};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
    };
    const source::SourceMaterializationService materializer;

    const auto mapped = materializer.map_function_markup(request);

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->node_locations.size(), 1U);
    const auto member_access_start = source_text.find("->health");
    ASSERT_NE(member_access_start, std::string_view::npos);
    const auto expected_start = member_access_start + 2U;
    EXPECT_EQ(mapped->node_locations.at(15U).first, expected_start);
    EXPECT_EQ(mapped->node_locations.at(15U).second, expected_start + 6U);
}

TEST(SourceMaterializationSourceMap, IndexesPreviousBranchComparisonsInOneFunctionPass) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.branching"}, core::Address{ram, 0x1000U}};
    function.body.add(core::AddressRange{core::Address{ram, 0x1000U}, core::Address{ram, 0x10FFU}});
    const std::array instructions{
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1010U}},
                          .mnemonic = "CMP"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1011U}},
                          .mnemonic = "MOV"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1012U}},
                          .mnemonic = "JNZ"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1013U}},
                          .mnemonic = "RET"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1020U}},
                          .mnemonic = "TEST"},
        core::Instruction{.key = core::InstructionKey{function.key.entity, core::Address{ram, 0x1021U}},
                          .mnemonic = "BNE"},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = "void branching() {}",
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .function = &function,
        .function_instructions = instructions,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->branch_condition_addresses.size(), 2U);
    EXPECT_EQ(result->branch_condition_addresses.at(0x1012U), 0x1010U);
    EXPECT_EQ(result->branch_condition_addresses.at(0x1021U), 0x1020U);
}

TEST(SourceMaterializationSourceMap, BuildsTypedFunctionNodeInstructionAndCoverageMappings) {
    constexpr std::string_view source_text =
        "void update_state() {\n"
        "    left_value + right_value;\n"
        "}\n";
    constexpr std::array<std::uint64_t, 1> address_offsets{0x100U};
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                     .element = "function",
                                                     .emitted_text = "update_state"},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                     .element = "expression",
                                                     .emitted_text = "left_value + right_value",
                                                     .statement_id = 7U,
                                                     .originating_addresses = address_offsets,
                                                     .selectable = true,
                                                     .parent_id = 4U,
                                                     .primary_operation_ref = 10U},
    };
    const std::array instruction_provenance{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = 0x100U, .pcode_operations = {10U}}};
    const std::array debug_mappings{
        core::DecompilationDebugInstructionMapping{.address = 0x100U, .source_anchor_id = 7U},
        core::DecompilationDebugInstructionMapping{
            .address = 0x104U, .source_anchor_id = 7U, .kind = core::DecompilationDebugMappingKind::coverage},
    };
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{.sequence = 10U, .address = 0x100U}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .debug_instruction_mappings = debug_mappings,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->source_nodes.size(), 1U);
    EXPECT_EQ(result->source_nodes.front().node_id, 2U);
    EXPECT_EQ(result->source_nodes.front().range.first, source_text.find("left_value"));
    ASSERT_EQ(result->instruction_mappings.size(), 1U);
    EXPECT_EQ(result->instruction_mappings.front().range.first, source_text.find("left_value"));
    EXPECT_EQ(result->instruction_mappings.front().addresses, (std::vector<std::uint64_t>{0x100U}));
    ASSERT_EQ(result->instruction_coverage_mappings.size(), 1U);
    EXPECT_EQ(result->instruction_coverage_mappings.front().address, 0x104U);
    EXPECT_EQ(source_text.substr(result->instruction_coverage_mappings.front().range.first,
                                 result->instruction_coverage_mappings.front().range.second -
                                     result->instruction_coverage_mappings.front().range.first),
              "left_value + right_value");
}

TEST(SourceMaterializationSourceMap, PrefersExactOperationRangeOverBroaderDebugStatementAnchor) {
    constexpr std::string_view source_text = "void update_state() {\n"
                                             "    if (left_value < right_value) {\n"
                                             "        update_state();\n"
                                             "    }\n"
                                             "    return;\n"
                                             "}\n";
    constexpr std::array<std::uint64_t, 1> address_offsets{0x100U};
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                      .element = "op",
                                                      .emitted_text = "<",
                                                      .statement_id = 10U,
                                                      .originating_addresses = address_offsets},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 3U, .element = "statement", .emitted_text = "return;", .statement_id = 11U},
    };
    const std::array instruction_provenance{
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = 0x100U, .pcode_operations = {20U}}};
    const std::array debug_mappings{
        core::DecompilationDebugInstructionMapping{.address = 0x100U, .source_anchor_id = 11U}};
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 20U, .opcode = "INT_LESS", .address_space = "ram", .address = 0x100U, .clang_node_ids = {2U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("<"),
        .statement_search_start = source_text.find("if"),
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .debug_instruction_mappings = debug_mappings,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->instruction_mappings.size(), 1U);
    const auto& range = result->instruction_mappings.front().range;
    EXPECT_EQ(source_text.substr(range.first, range.second - range.first), "<");
    EXPECT_LT(range.first, source_text.find("return;"));
}

TEST(SourceMaterializationSourceMap, FallsBackToMappedStatementAncestorForRewrittenMarkupToken) {
    constexpr std::string_view source_text = "void update_state() {\n"
                                             "    local_value = replacement;\n"
                                             "}\n";
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                      .element = "statement",
                                                      .emitted_text = "local_value = replacement;"},
        core::SourceMaterializationFunctionMarkupText{.node_id = 2U,
                                                      .element = "var",
                                                      .emitted_text = "",
                                                      .parent_id = 1U,
                                                      .primary_operation_ref = 10U},
    };
    const std::array instructions{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = 0x100U, .pcode_operations = {10U}}};
    const std::array operations{core::DecompilationPcodeOperationProvenance{
        .sequence = 10U, .opcode = "STORE", .address_space = "ram", .address = 0x100U, .clang_node_ids = {2U}}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instructions,
        .pcode_provenance = operations,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->instruction_mappings.size(), 1U);
    EXPECT_EQ(result->instruction_mappings.front().addresses, (std::vector<std::uint64_t>{0x100U}));
    const auto& range = result->instruction_mappings.front().range;
    EXPECT_EQ(source_text.substr(range.first, range.second - range.first), "local_value = replacement;");
}

TEST(SourceMaterializationSourceMap, PrefersSelectedDataOperationOverSyntheticBranchAtSharedAddress) {
    constexpr std::string_view source_text = "void choose_value() {\n"
                                             "    first_assignment;\n"
                                             "    if (condition) {\n"
                                             "        selected_assignment;\n"
                                             "    }\n"
                                             "    first_expression + second_expression;\n"
                                             "}\n";
    const std::array nodes{
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 1U, .element = "op", .emitted_text = "first_assignment", .primary_operation_ref = 20U},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 2U, .element = "op", .emitted_text = "condition", .primary_operation_ref = 10U},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 3U, .element = "op", .emitted_text = "selected_assignment", .primary_operation_ref = 30U},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 4U, .element = "op", .emitted_text = "first_expression", .primary_operation_ref = 40U},
        core::SourceMaterializationFunctionMarkupText{
            .node_id = 5U, .element = "op", .emitted_text = "second_expression", .primary_operation_ref = 50U},
    };
    const std::array instruction_provenance{
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = 0x100U},
        core::DecompilationInstructionProvenance{.address_space = "ram", .address = 0x200U},
    };
    const std::array pcode_provenance{
        core::DecompilationPcodeOperationProvenance{.sequence = 10U,
                                                    .opcode = "CBRANCH",
                                                    .opcode_value = std::to_underlying(core::PcodeOpcode::cbranch),
                                                    .address = 0x100U,
                                                    .clang_node_ids = {2U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 20U,
                                                    .opcode = "COPY",
                                                    .opcode_value = std::to_underlying(core::PcodeOpcode::copy),
                                                    .address = 0x100U,
                                                    .clang_node_ids = {1U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 30U,
                                                    .opcode = "COPY",
                                                    .opcode_value = std::to_underlying(core::PcodeOpcode::copy),
                                                    .address = 0x100U,
                                                    .clang_node_ids = {3U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 40U,
                                                    .opcode = "COPY",
                                                    .opcode_value = std::to_underlying(core::PcodeOpcode::copy),
                                                    .address = 0x200U,
                                                    .clang_node_ids = {4U}},
        core::DecompilationPcodeOperationProvenance{.sequence = 50U,
                                                    .opcode = "COPY",
                                                    .opcode_value = std::to_underlying(core::PcodeOpcode::copy),
                                                    .address = 0x200U,
                                                    .clang_node_ids = {5U}},
    };
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->instruction_mappings.size(), 2U);
    const auto selected_assignment = std::ranges::find_if(result->instruction_mappings, [](const auto& mapping) {
        return std::ranges::find(mapping.addresses, 0x100U) != mapping.addresses.end();
    });
    ASSERT_NE(selected_assignment, result->instruction_mappings.end());
    EXPECT_EQ(source_text.substr(selected_assignment->range.first,
                                 selected_assignment->range.second - selected_assignment->range.first),
              "selected_assignment");
    const auto first_expression = std::ranges::find_if(result->instruction_mappings, [](const auto& mapping) {
        return std::ranges::find(mapping.addresses, 0x200U) != mapping.addresses.end();
    });
    ASSERT_NE(first_expression, result->instruction_mappings.end());
    EXPECT_EQ(source_text.substr(first_expression->range.first,
                                 first_expression->range.second - first_expression->range.first),
              "first_expression");
}

TEST(SourceMaterializationSourceMap, MapsCallOperationToItsBalancedCallExpression) {
    constexpr std::string_view source_text = R"source(void caller() {
    target(nested(1), ")"); // ')' inside this string must not close the call.
}
)source";
    constexpr std::array<std::uint64_t, 1> addresses{0x100U};
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{
        .node_id = 2U,
        .element = "funcname",
        .emitted_text = "target",
        .originating_addresses = addresses,
        .selectable = true,
        .parent_id = 1U,
        .primary_operation_ref = 10U,
    }};
    const std::array instruction_provenance{core::DecompilationInstructionProvenance{
        .address_space = "ram", .address = 0x100U, .pcode_operations = {10U}}};
    const std::array pcode_provenance{core::DecompilationPcodeOperationProvenance{
        .sequence = 10U, .opcode = "CALL", .address_space = "ram", .address = 0x100U}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = source_text.find("target"),
        .statement_search_start = source_text.find("target"),
        .declaration_search_start = 0U,
        .nodes = nodes,
        .instruction_provenance = instruction_provenance,
        .pcode_provenance = pcode_provenance,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->instruction_mappings.size(), 1U);
    const auto& range = result->instruction_mappings.front().range;
    EXPECT_EQ(source_text.substr(range.first, range.second - range.first), "target(nested(1), \")\")");
}

TEST(SourceMaterializationSourceMap, AlignsPublishedLinesAcrossAddedAndRemovedLinesWithDuplicateStatements) {
    constexpr std::string_view source_text =
        "void f() {\n"
        "    stale_declaration_one;\n"
        "    stale_declaration_two;\n"
        "    if (same_condition) {\n"
        "        first_body();\n"
        "    }\n"
        "    if (same_condition) {\n"
        "        second_body();\n"
        "    }\n"
        "}\n";
    constexpr std::string_view document_text =
        "#include \"fixture.hpp\"\n"
        "void f() {\n"
        "    if (same_condition) {\n"
        "        first_body();\n"
        "    }\n"
        "    if (same_condition) {\n"
        "        second_body();\n"
        "    }\n"
        "}\n";
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_document_source_lines(source_text, document_text, 4096U, 128U);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 11U);
    EXPECT_TRUE(std::ranges::is_sorted(*result));
    EXPECT_EQ(result->at(3U), 2U);
    EXPECT_EQ(result->at(4U), 3U);
    EXPECT_EQ(result->at(6U), 5U);
    EXPECT_EQ(result->at(7U), 6U);
    EXPECT_EQ(result->at(9U), 8U);

    const auto byte_budget = materializer.map_document_source_lines(source_text, document_text, 8U, 128U);
    ASSERT_FALSE(byte_budget.has_value());
    EXPECT_NE(byte_budget.error().message.find("byte budget"), std::string::npos);
    const auto line_budget = materializer.map_document_source_lines(source_text, document_text, 4096U, 4U);
    ASSERT_FALSE(line_budget.has_value());
    EXPECT_NE(line_budget.error().message.find("line budget"), std::string::npos);
}

TEST(SourceMaterializationSourceMap, KeepsFunctionRangesInsideMarkedBlockAfterRepeatedBlankLines) {
    constexpr std::string_view source_text =
        "#include \"functions/FUN_140001000/FUN_140001000.h\"\n"
        "#include \"globals/default_0001.h\"\n"
        "\n"
        "\n"
        "void_t __cdecl filler_engine_a(void)\n"
        "\n"
        "{\n"
        "  engine_state = engine_state + 0x11;\n"
        "  return;\n"
        "}\n";
    constexpr std::string_view document_text =
        "// Generated by ReCode C++23 source projection.\n"
        "#include \"functions/FUN_140001000/FUN_140001000.h\"\n"
        "#include \"globals/default_0001.h\"\n"
        "\n"
        "// <recode-function id=\"FUN_140001000\">\n"
        "void_t __cdecl filler_engine_a(void)\n"
        "{\n"
        "  engine_state = engine_state + 0x11;\n"
        "  return;\n"
        "}\n"
        "// </recode-function>\n"
        "\n";
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_document_source_lines(source_text, document_text, 4096U, 128U);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 11U);
    EXPECT_TRUE(std::ranges::is_sorted(*result));
    EXPECT_EQ(result->at(4U), 5U);
    EXPECT_EQ(result->at(7U), 7U);
    EXPECT_EQ(result->at(8U), 8U);
    EXPECT_EQ(result->at(9U), 9U);
}

TEST(SourceMaterializationSourceMap, SkipsAbsorbedIncludesAndMapsChangedDeclarationsAfterFunctionMarker) {
    constexpr std::string_view source_text =
        "#include \"functions/FUN_140001300/FUN_140001300.h\"\n"
        "#include \"globals/default.h\"\n"
        "\n"
        "int4 __cdecl update_entity_pointer(Entity* entity, int4 param_2)\n"
        "{\n"
        "  entity->id = entity->id + 1;\n"
        "  return entity->id;\n"
        "}\n";
    constexpr std::string_view document_text =
        "// Generated by ReCode C++23 source projection.\n"
        "#include \"classes/grouped/EntityMethods.h\"\n"
        "#include \"functions/FUN_140001300/FUN_140001300.h\"\n"
        "\n"
        "// <recode-function id=\"FUN_140001300\">\n"
        "int4 __cdecl update_entity_pointer(Entity* entity,int4 param_2)\n"
        "{\n"
        "  entity->id = entity->id + 1;\n"
        "  return entity->id;\n"
        "}\n"
        "// </recode-function>\n";
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_document_source_lines(source_text, document_text, 4096U, 128U);

    ASSERT_TRUE(result.has_value());
    ASSERT_GE(result->size(), 8U);
    EXPECT_EQ(result->at(3U), 5U);
    EXPECT_EQ(result->at(4U), 6U);
    EXPECT_EQ(result->at(5U), 7U);
}

TEST(SourceMaterializationSourceMap, RejectsFunctionMarkupRequestsOutsideExplicitBudgets) {
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                                         .element = "var",
                                                                         .emitted_text = "value"}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = "void f() { value; }",
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .maximum_source_bytes = 4U,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().message.find("exceeds its configured budget"), std::string::npos);
}

TEST(SourceMaterializationSourceMap, AcceptsExactlyOneFunctionDeclarationMappingEntry) {
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                                         .element = "function",
                                                                         .emitted_text = "f"}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = "void f() {}",
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .maximum_output_entries = 1U,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->function_declaration.has_value());
    EXPECT_EQ(result->function_declaration->first, 0U);
    EXPECT_EQ(result->function_declaration->second, request.source.size());
}

TEST(SourceMaterializationSourceMap, StopsMarkupSearchWhenAggregateSourceWorkExceedsBudget) {
    const std::string source_text(4096U, 'x');
    const std::array nodes{core::SourceMaterializationFunctionMarkupText{.node_id = 1U,
                                                                         .element = "statement",
                                                                         .emitted_text = "not_present",
                                                                         .statement_id = 7U}};
    const core::SourceMaterializationFunctionMarkupRequest request{
        .source = source_text,
        .search_start = 0U,
        .statement_search_start = 0U,
        .declaration_search_start = 0U,
        .nodes = nodes,
        .maximum_search_work_bytes = 1024U,
    };
    const source::SourceMaterializationService materializer;

    const auto result = materializer.map_function_markup(request);

    ASSERT_FALSE(result.has_value());
    EXPECT_NE(result.error().message.find("search exceeds its configured work budget"), std::string::npos);
}

TEST(SourceMaterializationSourceMap, MapsOnlySignatureTokensWhenAddingToAnExistingArtifact) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.transform"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x2000U}};
    function.name = "transform";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.i32"};
    signature.comment = "Must not be remapped here";
    signature.parameters = {core::FunctionParameter{.name = "value", .type = core::DataTypeId{"type.i32"},
                                                    .ordinal = 0U}};
    core::DataTypeDescriptor integer;
    integer.id = "type.i32";
    integer.name = "int32";
    integer.kind = core::DataTypeKind::signed_integer;
    const std::vector<core::DataTypeDescriptor> types{integer};
    constexpr std::string_view text =
        "// Function comment: Must not be remapped here\n"
        "int32 transform(int32 value) { return value; }\n";
    const core::SourceMaterializationSourceMapContext context{
        .file_id = "functions.transform.cpp",
        .relative_path = "functions/transform.cpp",
        .file_generation = 3U,
    };

    const auto mapped = source::SourceMapBuilder::map_function_declaration(
        text, function, signature, types, context, 0U, nullptr, false, false);

    ASSERT_TRUE(mapped.has_value());
    EXPECT_FALSE(std::ranges::any_of(*mapped, [](const auto& entry) {
        return entry.entity_kind == core::SourceMaterializationEntityKind::function ||
               entry.edit_target == "comment";
    }));
    EXPECT_TRUE(std::ranges::any_of(*mapped, [](const auto& entry) {
        return entry.entity_kind == core::SourceMaterializationEntityKind::function_parameter &&
               entry.entity_id == "function.transform.parameter.0";
    }));
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& entry) {
                  return entry.entity_kind == core::SourceMaterializationEntityKind::data_type;
              }), 2);
}

TEST(SourceMaterializationSourceMap, MapsFunctionLocalsAndParametersInOneCodeOnlyPass) {
    constexpr std::string_view text =
        "int transform(int value) { int total = value; total += 1; // total value\n"
        "const char* ordinary = \"total value\"; /* total value */\n"
        "const char* raw = R\"tag(total value)tag\"; return total; }\n"
        "int myvalue = 0;\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "total", .entity_id = "function.transform.local.total",
         .entity_kind = core::SourceMaterializationEntityKind::local, .name = "total"},
        {.token = "value", .entity_id = "function.transform.parameter.0",
         .entity_kind = core::SourceMaterializationEntityKind::function_parameter, .name = "value"},
    };
    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{.source = text, .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 5U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& mapping) {
                  return mapping.entity_id == "function.transform.local.total";
              }), 3U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& mapping) {
                  return mapping.entity_id == "function.transform.parameter.0";
              }), 2U);
    for (const auto& mapping : *mapped) {
        EXPECT_EQ(text.substr(mapping.range.first, mapping.range.second - mapping.range.first), mapping.name);
        EXPECT_EQ(mapping.range.second - mapping.range.first, mapping.name.size());
    }
}

TEST(SourceMaterializationSourceMap, KeepsDuplicateSpellingsAttachedToBothStableSymbols) {
    constexpr std::string_view text = "int item = 0; item++;\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "item", .entity_id = "local.item", .entity_kind = core::SourceMaterializationEntityKind::local,
         .name = "item"},
        {.token = "item", .entity_id = "parameter.item",
         .entity_kind = core::SourceMaterializationEntityKind::function_parameter, .name = "item"},
    };

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{.source = text, .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 4U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& mapping) { return mapping.entity_id == "local.item"; }),
              2U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& mapping) {
                  return mapping.entity_id == "parameter.item";
              }), 2U);
    EXPECT_EQ((*mapped)[0].range, (*mapped)[1].range);
}

TEST(SourceMaterializationSourceMap, MapsQualifiedFunctionCallsFromCodeButSkipsCommentsAndLiterals) {
    constexpr std::string_view text =
        "void caller() { engine::tick(); other_tick(); // engine::tick()\n"
        "const char* note = \"engine::tick()\"; }\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "engine::tick", .entity_id = "function.engine.tick",
         .entity_kind = core::SourceMaterializationEntityKind::function, .name = "engine::tick"},
    };

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{.source = text, .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 1U);
    EXPECT_EQ(mapped->front().entity_kind, core::SourceMaterializationEntityKind::function);
    EXPECT_EQ(mapped->front().entity_id, "function.engine.tick");
    EXPECT_EQ(text.substr(mapped->front().range.first, mapped->front().range.second - mapped->front().range.first),
              "engine::tick");
}

TEST(SourceMaterializationSourceMap, MapsQualifiedGlobalsFromCodeToTheirAddressBackedIdentity) {
    constexpr std::string_view text =
        "void construct() { *(void**)this = engine::Ped::vftable; // engine::Ped::vftable\n"
        "    const char* note = \"engine::Ped::vftable\"; }\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "engine::Ped::vftable",
         .entity_id = "pdb-ped-vftable",
         .entity_kind = core::SourceMaterializationEntityKind::global,
         .name = "vftable"},
    };

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{.source = text, .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 1U);
    EXPECT_EQ(mapped->front().entity_kind, core::SourceMaterializationEntityKind::global);
    EXPECT_EQ(mapped->front().entity_id, "pdb-ped-vftable");
    EXPECT_EQ(text.substr(mapped->front().range.first, mapped->front().range.second - mapped->front().range.first),
              "engine::Ped::vftable");
}

TEST(SourceMaterializationSourceMap, MapsLocalDeclarationAndDeclaratorTypeTokensInsideTheService) {
    constexpr std::string_view text =
        "void update_state() {\n"
        "    int matrix[2][3] = {};\n"
        "    consume(matrix);\n"
        "}\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "matrix",
         .entity_id = "function.update_state.local.matrix",
         .entity_kind = core::SourceMaterializationEntityKind::local,
         .name = "matrix",
         .map_local_declaration = true,
         .type_id = "type.i32"},
    };

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{
            .source = text, .function_name = "update_state", .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 4U);
    EXPECT_EQ(std::ranges::count_if(*mapped, [](const auto& mapping) {
                  return mapping.entity_id == "function.update_state.local.matrix" && mapping.edit_target.empty();
              }), 2U);
    std::vector<std::string_view> type_tokens;
    for (const auto& mapping : *mapped) {
        if (mapping.edit_target != "type")
            continue;
        ASSERT_EQ(mapping.entity_kind, core::SourceMaterializationEntityKind::local);
        ASSERT_EQ(mapping.type_id, std::optional<std::string>{"type.i32"});
        type_tokens.push_back(text.substr(mapping.range.first, mapping.range.second - mapping.range.first));
    }
    std::ranges::sort(type_tokens);
    EXPECT_EQ(type_tokens, (std::vector<std::string_view>{"[2][3]", "int"}));
}

/// Verifies namespaced type spellings remain one editable local declaration range.
TEST(SourceMaterializationSourceMap, MapsQualifiedLocalDeclarationTypesAcrossNestedNamespaces) {
    constexpr std::string_view text =
        "void inspect() {\n"
        "    engine::entities::Ped_* actor;\n"
        "    consume(actor);\n"
        "}\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "actor",
         .entity_id = "function.inspect.local.actor",
         .entity_kind = core::SourceMaterializationEntityKind::local,
         .name = "actor",
         .map_local_declaration = true,
         .type_id = "type.ped_ptr"},
    };

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(
        core::SourceMaterializationFunctionSymbolMapRequest{
            .source = text, .function_name = "inspect", .candidates = candidates});

    ASSERT_TRUE(mapped.has_value());
    const auto type = std::ranges::find_if(*mapped, [](const auto& entry) {
        return entry.entity_id == "function.inspect.local.actor" && entry.edit_target == "type";
    });
    ASSERT_NE(type, mapped->end());
    EXPECT_EQ(text.substr(type->range.first, type->range.second - type->range.first),
              "engine::entities::Ped_*");
}

TEST(SourceMaterializationSourceMap, MapsTypedMemberAccessesAndSkipsCommentsAndLiterals) {
    constexpr std::string_view text =
        "void inspect(Ped* ped) {\n"
        "    auto health = ped /* spaced */ -> health; // ped->health\n"
        "    auto via_markup = (*ped).health;\n"
        "    const char* note = \"ped->health\";\n"
        "    const char* raw = R\"tag(ped->health)tag\";\n"
        "}\n";
    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health", .name = "health", .type_id = "type.int4"});
    core::DataTypeDescriptor ped_array;
    ped_array.id = "type.array.ped";
    ped_array.kind = core::DataTypeKind::array;
    ped_array.element_type = ped.id;
    core::DataTypeDescriptor ped_alias;
    ped_alias.id = "type.alias.ped";
    ped_alias.kind = core::DataTypeKind::typedef_type;
    ped_alias.element_type = ped_array.id;
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped_alias.id;
    const std::array types{ped, ped_array, ped_alias, ped_pointer};
    const std::vector<core::SourceMaterializationFunctionVariableTypeCandidate> variables{
        {.token = "ped", .type_id = "type.pointer.ped"},
    };
    const auto markup_start = text.find("health", text.find("(*ped)"));
    const std::vector<core::SourceMaterializationFunctionFieldTokenCandidate> markup_fields{
        {.start_offset = markup_start,
         .end_offset = markup_start + std::string_view{"health"}.size(),
         .name = "health",
         .root_type_id = "type.pointer.ped",
         .field_offset = 0},
    };
    const auto body_start = text.find('{') + 1U;
    const auto mapped = source::FunctionSourceMapBuilder::map_function_member_accesses(
        core::SourceMaterializationFunctionMemberAccessMapRequest{
            .source = text,
            .search_start = body_start,
            .variables = variables,
            .markup_fields = markup_fields,
            .find_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
                const auto type = std::ranges::find(types, type_id, &core::DataTypeDescriptor::id);
                return type == types.end() ? nullptr : std::addressof(*type);
            },
        });

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 2U);
    for (const auto& mapping : *mapped) {
        EXPECT_EQ(mapping.entity_id, "field.ped.health");
        EXPECT_EQ(mapping.name, "health");
        EXPECT_EQ(mapping.type_id, "type.int4");
        EXPECT_EQ(mapping.owner_type_id, "type.ped");
        EXPECT_EQ(text.substr(mapping.range.first, mapping.range.second - mapping.range.first), "health");
    }

    constexpr std::string_view bounded_source = "void inspect() { ped->health; ped->health; }";
    const auto bounded = source::FunctionSourceMapBuilder::map_function_member_accesses(
        core::SourceMaterializationFunctionMemberAccessMapRequest{
            .source = bounded_source,
            .search_start = bounded_source.find('{') + 1U,
            .variables = variables,
            .find_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
                const auto type = std::ranges::find(types, type_id, &core::DataTypeDescriptor::id);
                return type == types.end() ? nullptr : std::addressof(*type);
            },
            .maximum_output_entries = 1U,
        });
    EXPECT_FALSE(bounded.has_value());
}

TEST(SourceMaterializationSourceMap, DoesNotMapFieldMarkupToSubstringInsideFunctionName) {
    constexpr std::string_view text = "void read_health(Ped* ped) { return ped->health; }";
    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health", .name = "health", .type_id = "type.int4"});
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped.id;
    const std::array types{ped, ped_pointer};
    const std::vector<core::SourceMaterializationFunctionVariableTypeCandidate> variables{
        {.token = "ped", .type_id = "type.pointer.ped"},
    };
    const auto misleading_markup_start = text.find("health");
    const std::vector<core::SourceMaterializationFunctionFieldTokenCandidate> markup_fields{
        {.start_offset = misleading_markup_start,
         .end_offset = misleading_markup_start + std::string_view{"health"}.size(),
         .name = "health",
         .root_type_id = "type.pointer.ped"},
    };
    const auto direct_field_start = text.find("->health") + 2U;
    const auto mapped = source::FunctionSourceMapBuilder::map_function_member_accesses(
        core::SourceMaterializationFunctionMemberAccessMapRequest{
            .source = text,
            .search_start = text.find('{') + 1U,
            .variables = variables,
            .markup_fields = markup_fields,
            .find_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
                const auto type = std::ranges::find(types, type_id, &core::DataTypeDescriptor::id);
                return type == types.end() ? nullptr : std::addressof(*type);
            },
        });

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 1U);
    EXPECT_EQ(mapped->front().range, (core::SourceMaterializationTextRange{direct_field_start, direct_field_start + 6U}));
    EXPECT_EQ(mapped->front().entity_id, "field.ped.health");
}

TEST(SourceMaterializationSourceMap, ResolvesFieldMarkupOwnersThroughTypedVarnodeParents) {
    constexpr std::string_view text = "void inspect(Ped* ped) { return ped->health; }";
    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health", .name = "health", .type_id = "type.int4"});
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.element_type = ped.id;
    const std::array types{ped, ped_pointer};
    const auto field_start = text.find("->health") + 2U;
    const std::array markup_nodes{
        core::DecompilationMarkupNode{.id = 10U, .varnode_ref = 41U},
        core::DecompilationMarkupNode{.id = 11U, .element = "field", .content = "health", .parent_id = 10U},
    };
    const std::array varnode_types{
        core::SourceMaterializationFunctionVarnodeTypeCandidate{.create_index = 41U, .type_id = "type.pointer.ped"},
    };
    const std::array markup_fields{core::SourceMaterializationFunctionFieldTokenCandidate{
        .markup_node_id = 11U,
        .start_offset = field_start,
        .end_offset = field_start + 6U,
        .name = "health",
    }};
    const auto find_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
        const auto type = std::ranges::find(types, type_id, &core::DataTypeDescriptor::id);
        return type == types.end() ? nullptr : std::addressof(*type);
    };
    const auto mapped = source::FunctionSourceMapBuilder::map_function_member_accesses(
        core::SourceMaterializationFunctionMemberAccessMapRequest{
            .source = text,
            .search_start = text.find('{') + 1U,
            .markup_nodes = markup_nodes,
            .varnode_types = varnode_types,
            .markup_fields = markup_fields,
            .find_type = find_type,
        });

    ASSERT_TRUE(mapped.has_value());
    ASSERT_EQ(mapped->size(), 1U);
    EXPECT_EQ(mapped->front().range, (core::SourceMaterializationTextRange{field_start, field_start + 6U}));
    EXPECT_EQ(mapped->front().entity_id, "field.ped.health");

    const auto missing_owner = source::FunctionSourceMapBuilder::map_function_member_accesses(
        core::SourceMaterializationFunctionMemberAccessMapRequest{
            .source = text,
            .search_start = text.find('{') + 1U,
            .markup_nodes = markup_nodes,
            .markup_fields = markup_fields,
            .find_type = find_type,
        });
    ASSERT_TRUE(missing_owner.has_value());
    EXPECT_TRUE(missing_owner->empty());

    auto node_budget_request = core::SourceMaterializationFunctionMemberAccessMapRequest{
        .source = text,
        .search_start = text.find('{') + 1U,
        .markup_nodes = markup_nodes,
        .varnode_types = varnode_types,
        .markup_fields = markup_fields,
        .find_type = find_type,
        .maximum_markup_nodes = 1U,
    };
    EXPECT_FALSE(source::FunctionSourceMapBuilder::map_function_member_accesses(node_budget_request).has_value());

    node_budget_request.maximum_markup_nodes = 250000U;
    node_budget_request.maximum_varnode_types = 0U;
    EXPECT_FALSE(source::FunctionSourceMapBuilder::map_function_member_accesses(node_budget_request).has_value());
}

TEST(SourceMaterializationSourceMap, RejectsSymbolMapBudgetOverflow) {
    constexpr std::string_view text = "int item = 0; item++;\n";
    const std::vector<core::SourceMaterializationFunctionSymbolCandidate> candidates{
        {.token = "item", .entity_id = "local.item", .entity_kind = core::SourceMaterializationEntityKind::local,
         .name = "item"},
    };
    const auto request = core::SourceMaterializationFunctionSymbolMapRequest{
        .source = text, .candidates = candidates, .maximum_output_entries = 1U};

    const auto mapped = source::FunctionSourceMapBuilder::map_function_symbols(request);

    EXPECT_FALSE(mapped.has_value());
}

} // namespace
} // namespace recode::services::source_materialization::tests
